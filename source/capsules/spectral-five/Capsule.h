#pragma once

#include "../../engine/DryDelay.h"
#include "../../library/rumination-lab/sound/Drive.h"
#include "../../library/rumination-lab/sound/Input.h"
#include "../../library/rumination-lab/sound/SpectralNodes.h"
#include "Parameters.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <numbers>
#include <span>

// Spectral Five. The library's input stage (Input and Mute) and Drive, then the sound as frequency bins through Tilt, Bin Gate and Freeze, and back. Slots 4
// and 5 are empty: a new effect goes in change(), after the freeze. Drive is on the wet path only, so Mix and
// Delta use the input as it left the input stage, held back to line up. The page is ui/index.html.
namespace capsule
{
using rumination::Bins, rumination::Frame;

// The window's opening size, 0.8 of the page's stage (1120 x 750): the page scales itself to fit.
inline constexpr int editorWidth = 896;
inline constexpr int editorHeight = 600;

struct Settings
{
    float driveDb = param::drive.defaultValue;
    rumination::SpectralTilt::Settings tilt;
    rumination::SpectralGate::Settings gate;
    rumination::SpectralFreeze::Settings freeze;
    float mix = 1.0f;       // 0 input, 1 wet
    bool delta = false;     // only what the plugin changes: the wet less the input, whatever Mix is
    float inputDb = 0.0f;
    bool muted = false;
};

class Capsule
{
public:
    static constexpr int size = 512;   // of the FFT: 11 ms at 48 kHz
    static constexpr int latencySamples = size + rumination::Drive::latencySamples;
    // A freeze sounds on with nothing coming in. An hour, not infinity: release builds use fast maths, where infinity
    // isn't safe to pass on.
    static constexpr double tailSeconds = 3600.0;
    // What is frozen isn't saved, so a project that came back frozen would hold silence.
    static constexpr std::array notSaved { param::freezeLatch.id };

    template <typename Get>
    static Settings read (Get&& get) noexcept
    {
        const auto isOn = [&] (const auto& button) { return get (button) >= 0.5f; };
        const auto index = [&] (const auto& choice) { return static_cast<int> (std::lround (get (choice))); };
        return {
            get (param::drive),
            { get (param::tiltSlope), get (param::tiltPivot), isOn (param::tiltBypass) },
            { get (param::gateThreshold), get (param::gateSmooth) / 100.0f, index (param::gateMode) > 0, isOn (param::gateBypass) },
            { isOn (param::freezeLatch), get (param::freezeBlend) / 100.0f,
              static_cast<rumination::SpectralFreeze::Motion> (std::clamp (index (param::freezePhase), 0, 2)), isOn (param::freezeBypass) },
            get (param::mix) / 100.0f,
            index (param::audition) > 0,
            get (param::input),
            isOn (param::inputMute)
        };
    }

    void prepare (double sampleRate, const Settings& settings)
    {
        input.prepare (sampleRate, settings.inputDb, settings.muted);
        drive.set ({ settings.driveDb });   // before prepare, which starts there
        drive.prepare (sampleRate);
        spectrum.prepare (size);
        tilt.prepare (size, sampleRate);
        gate.prepare (size, sampleRate);
        freeze.prepare (size, sampleRate);
        dry.prepare (latencySamples);
        glide = static_cast<float> (1.0 - std::exp (-1.0 / (0.01 * sampleRate)));
        dryLevel = dryLevelOf (settings);
        wetLevel = wetLevelOf (settings);
        lastPhases = {};
        // Evenly spaced by pitch, from the first bin to the last.
        for (std::size_t i = 0; i < shownCount; ++i)
            shownBins[i] = static_cast<std::size_t> (std::lround (std::pow (static_cast<double> (size / 2), static_cast<double> (i) / static_cast<double> (shownCount - 1))));
        shownRate.store (static_cast<float> (sampleRate), std::memory_order_relaxed);
    }

    // In place, stereo.
    void process (float* left, float* right, int samples, const Settings& settings) noexcept
    {
        input.set (settings.inputDb, settings.muted);
        drive.set ({ settings.driveDb });
        tilt.set (settings.tilt);
        gate.set (settings.gate);
        freeze.set (settings.freeze);
        const auto dryTo = dryLevelOf (settings), wetTo = wetLevelOf (settings);
        auto peakLeft = 0.0f, peakRight = 0.0f;
        for (int i = 0; i < samples; ++i)
        {
            const auto in = input.tick ({ left[i], right[i] });
            const auto [dryLeft, dryRight] = dry.tick (in.left, in.right);
            const auto wet = spectrum.tick (drive.tick (in), [this] (Bins l, Bins r) { change (l, r); });
            dryLevel += (dryTo - dryLevel) * glide;
            wetLevel += (wetTo - wetLevel) * glide;
            left[i] = dryLeft * dryLevel + wet.left * wetLevel;
            right[i] = dryRight * dryLevel + wet.right * wetLevel;
            peakLeft = std::max (peakLeft, std::abs (left[i]));
            peakRight = std::max (peakRight, std::abs (right[i]));
        }
        input.publish();
        raise (outLeft, peakLeft);
        raise (outRight, peakRight);
    }

    // For the page, from the message thread. The spectrum is the left side's, at shownCount bins.
    template <typename Out>
    void live (Out&& out)
    {
        // The output's peaks since the last call.
        const std::array peaks { outLeft.exchange (0.0f, std::memory_order_relaxed), outRight.exchange (0.0f, std::memory_order_relaxed) };
        out ("out", peaks);
        out ("in", input.takePeaks());
        const std::array rateNow { shownRate.load (std::memory_order_relaxed) };
        out ("rate", rateNow);
        std::array<float, shownCount> now {};
        const auto send = [&] (const char* name, const Shown& values) {
            for (std::size_t i = 0; i < shownCount; ++i)
                now[i] = values[i].load (std::memory_order_relaxed);
            out (name, now);
        };
        const auto sendDb = [&] (const char* name, const Shown& values) {
            for (std::size_t i = 0; i < shownCount; ++i)
                now[i] = 20.0f * std::log10 (std::max (1.0e-5f, values[i].load (std::memory_order_relaxed)));
            out (name, now);
        };
        sendDb ("before", shownBefore);
        sendDb ("gateIn", shownGateIn);
        sendDb ("after", shownAfter);
        sendDb ("held", shownHeld);
        send ("gate", shownGate);
        send ("drift", shownDrift);
    }

private:
    static constexpr std::size_t shownCount = 64;
    using Shown = std::array<std::atomic<float>, shownCount>;

    static float dryLevelOf (const Settings& settings) noexcept { return settings.delta ? -1.0f : 1.0f - settings.mix; }
    static float wetLevelOf (const Settings& settings) noexcept { return settings.delta ? 1.0f : settings.mix; }

    // Once per hop, with each side's bins.
    void change (Bins left, Bins right) noexcept
    {
        showLevels (shownBefore, left);
        tilt.apply (left, right);
        showLevels (shownGateIn, left);
        gate.apply (left, right);
        freeze.apply (left, right);
        // Slots 4 and 5: nothing yet.
        showLevels (shownAfter, left);

        const auto gains = gate.gains (0), held = freeze.held (0), phases = freeze.phases (0);
        for (std::size_t i = 0; i < shownCount; ++i)
        {
            const auto k = shownBins[i];
            shownGate[i].store (gains[k], std::memory_order_relaxed);
            shownHeld[i].store (held[k], std::memory_order_relaxed);
            // How far the held phase turned this hop, 0 to 1 for half a circle.
            constexpr auto circle = 2.0f * std::numbers::pi_v<float>;
            const auto turned = (phases[k] - lastPhases[i]) / circle;
            shownDrift[i].store (2.0f * std::abs (turned - std::round (turned)), std::memory_order_relaxed);
            lastPhases[i] = phases[k];
        }
    }

    void showLevels (Shown& shown, Bins bins) const noexcept
    {
        for (std::size_t i = 0; i < shownCount; ++i)
            shown[i].store (std::abs (bins[shownBins[i]]), std::memory_order_relaxed);
    }

    static void raise (std::atomic<float>& peak, float value) noexcept
    {
        auto now = peak.load (std::memory_order_relaxed);
        while (value > now && ! peak.compare_exchange_weak (now, value, std::memory_order_relaxed)) {}
    }

    rumination::Input input;
    rumination::Drive drive;
    rumination::Spectrum spectrum;
    rumination::SpectralTilt tilt;
    rumination::SpectralGate gate;
    rumination::SpectralFreeze freeze;
    engine::DryDelay dry;
    float glide = 0.002f, dryLevel = 0.0f, wetLevel = 1.0f;

    std::array<std::size_t, shownCount> shownBins {};
    std::array<float, shownCount> lastPhases {};
    Shown shownBefore {}, shownGateIn {}, shownAfter {}, shownHeld {}, shownGate {}, shownDrift {};
    std::atomic<float> outLeft { 0.0f }, outRight { 0.0f }, shownRate { 48000.0f };
};
}
