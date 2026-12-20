// The shared sound blocks (source/library/), on their own. The example capsule uses none of them,
// so this is what builds and runs them here.

#include "../source/library/rumination-lab/sound/Capacitors.h"
#include "../source/library/rumination-lab/sound/Drive.h"
#include "../source/library/rumination-lab/sound/Echo.h"
#include "../source/library/rumination-lab/sound/Looper.h"
#include "../source/library/rumination-lab/sound/Lorenz.h"
#include "../source/library/rumination-lab/sound/Reverb.h"
#include "../source/library/rumination-lab/sound/Slip.h"
#include "../source/library/rumination-lab/sound/SpectralNodes.h"
#include "engine/DryDelay.h"
#include <algorithm>
#include <array>
#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include <memory>

namespace
{
constexpr double rate = 48000.0;
constexpr int second = 48000;

// A tenth of a second of 220 Hz, then silence.
float burstAt (int i)
{
    return i < second / 10 ? 0.5f * std::sin (6.2831853f * 220.0f * static_cast<float> (i) / 48000.0f) : 0.0f;
}

// What came out: how loud it got, and whether every sample was a sensible number.
struct Heard
{
    float peak = 0.0f;
    bool sensible = true;

    void add (float sample)
    {
        sensible = sensible && std::abs (sample) < 8.0f;   // false for a NaN too
        peak = std::max (peak, std::abs (sample));
    }
    void add (rumination::Frame frame)
    {
        add (frame.left);
        add (frame.right);
    }
};
}

TEST_CASE ("Library: the effects sound, and stay in bounds", "[library]")
{
    Heard reverb, echo, slip;
    const auto rev = std::make_unique<rumination::Reverb>();
    rumination::Echo dly;
    rumination::Slip slp;
    rev->prepare (rate);
    rev->set ({});
    dly.prepare (rate);
    dly.set ({});
    slp.prepare (rate);
    slp.set ({});
    for (int i = 0; i < second; ++i)
    {
        const auto in = burstAt (i);
        reverb.add (rev->tick ({ in, in }));
        echo.add (dly.tick ({ in, in }));
        slip.add (slp.tick (in));
    }
    for (const auto& heard : { reverb, echo, slip })
    {
        CHECK (heard.sensible);
        CHECK (heard.peak > 0.001f);
    }
}

TEST_CASE ("Library: the looper plays back what it recorded", "[library]")
{
    const auto looper = std::make_unique<rumination::Looper>();
    looper->prepare (rate);
    rumination::Looper::Settings settings;
    settings.heads[0].loop = true;
    Heard whileRecording, after;
    for (int i = 0; i < second; ++i)
    {
        settings.record = i < second / 2;
        if (i % 32 == 0)
            looper->update (settings);
        (settings.record ? whileRecording : after).add (looper->play ([] (std::size_t, float sample, bool) { return sample; }));
        looper->record (burstAt (i), std::abs (burstAt (i)));
    }
    CHECK (whileRecording.sensible);
    CHECK (whileRecording.peak < 0.001f);
    CHECK (after.sensible);
    CHECK (after.peak > 0.05f);
}

TEST_CASE ("Library: the Lorenz sources move, and a capacitor fires", "[library]")
{
    rumination::Lorenz lorenz;
    auto lowest = lorenz.sources(), highest = lowest;
    for (int i = 0; i < 20000; ++i)
    {
        lorenz.advance (0.001, 1.0);
        const auto now = lorenz.sources();
        for (std::size_t q = 0; q < now.size(); ++q)
        {
            lowest[q] = std::min (lowest[q], now[q]);
            highest[q] = std::max (highest[q], now[q]);
        }
    }
    for (std::size_t q = 0; q < lowest.size(); ++q)
    {
        CHECK (highest[q] - lowest[q] > 0.1f);
        CHECK (lowest[q] >= -1.0f);
        CHECK (highest[q] <= 1.0f);
    }

    rumination::Capacitors capacitors;
    capacitors.prepare (rate);
    rumination::Capacitors::Settings settings;
    capacitors.advance (0.001, settings, lorenz);
    CHECK (capacitors.burst (0) < 0.001f);
    settings.fire[0] = true;
    capacitors.advance (0.001, settings, lorenz);
    CHECK (capacitors.burst (0) > 0.5f);
    Heard burst;
    for (int i = 0; i < second / 10; ++i)
    {
        capacitors.listen (burstAt (i));
        burst.add (capacitors.process (0, burstAt (i), false));
    }
    CHECK (burst.sensible);
    CHECK (burst.peak > 0.001f);
}

TEST_CASE ("Library: drive is untouched at 0 dB, turns down below it, and stays under its ceiling above", "[library]")
{
    const auto play = [] (float db, float level) {
        rumination::Drive drive;
        drive.set ({ db });
        drive.prepare (rate);
        Heard heard;
        for (int i = 0; i < second / 10; ++i)
            heard.add (drive.tick ({ level * burstAt (i), level * burstAt (i) }));
        return heard;
    };

    rumination::Drive drive;
    engine::DryDelay dry;
    drive.prepare (rate);
    dry.prepare (rumination::Drive::latencySamples);
    auto furthest = 0.0f;
    for (int i = 0; i < second / 5; ++i)
    {
        const auto out = drive.tick ({ burstAt (i), -0.5f * burstAt (i + 50) });
        const auto [left, right] = dry.tick (burstAt (i), -0.5f * burstAt (i + 50));
        furthest = std::max ({ furthest, std::abs (out.left - left), std::abs (out.right - right) });
    }
    CHECK (furthest < 0.00001f);

    // The burst peaks at 0.5. Quietly, 12 dB up is 4 times; loudly, 24 dB up meets the ceiling.
    CHECK (std::abs (play (-12.0f, 1.0f).peak - 0.5f * 0.2512f) < 0.002f);
    CHECK (std::abs (play (12.0f, 0.01f).peak - 0.005f * 3.981f) < 0.0005f);
    const auto loud = play (24.0f, 2.0f);
    CHECK (loud.sensible);
    CHECK (loud.peak > 0.9f);
    CHECK (loud.peak < 1.3f);   // the filter overshoots a little on an almost square wave
}

TEST_CASE ("Library: the drive's harmonics don't fold back as wrong notes", "[library]")
{
    // 7 kHz, 12 dB up. Its fifth harmonic, 35 kHz, would fold to 13 kHz.
    const auto tone = [] (int i, float hz) { return 6.2831853f * static_cast<float> (i % 480) * hz / 48000.0f; };
    rumination::Drive drive;
    drive.set ({ 12.0f });
    drive.prepare (rate);
    std::array<float, 2> plain {}, ours {};
    for (int i = 0; i < 9600; ++i)
    {
        const auto in = std::sin (tone (i, 7000.0f));
        const auto out = drive.tick ({ in, in }).left;
        if (i < 4800)
            continue;
        const auto folded = std::tanh (3.981f * in);
        const std::array at { std::cos (tone (i, 13000.0f)), std::sin (tone (i, 13000.0f)) };
        for (std::size_t k = 0; k < at.size(); ++k)
        {
            plain[k] += folded * at[k] / 2400.0f;
            ours[k] += out * at[k] / 2400.0f;
        }
    }
    CHECK (std::hypot (plain[0], plain[1]) > 0.05f);
    CHECK (std::hypot (ours[0], ours[1]) < 0.001f);
}

TEST_CASE ("Library: a spectrum left alone gives the sound back, its size late", "[library]")
{
    for (const auto size : { 512, 2048 })
    {
        rumination::Spectrum spectrum;
        engine::DryDelay dry;
        spectrum.prepare (size);
        dry.prepare (size);
        auto furthest = 0.0f;
        for (int i = 0; i < second / 2; ++i)
        {
            const rumination::Frame in { burstAt (i), -0.5f * burstAt (i + 50) };
            const auto out = spectrum.tick (in, [] (rumination::Bins, rumination::Bins) {});
            const auto [left, right] = dry.tick (in.left, in.right);
            furthest = std::max ({ furthest, std::abs (out.left - left), std::abs (out.right - right) });
        }
        CHECK (furthest < 0.0001f);
    }
}

TEST_CASE ("Library: the spectral gate shuts, and the freeze holds after the sound stops", "[library]")
{
    for (const auto size : { 512, 2048 })
    {
        rumination::Spectrum spectrum;
        rumination::SpectralTilt tilt;
        rumination::SpectralGate gate;
        rumination::SpectralFreeze freeze;
        spectrum.prepare (size);
        tilt.prepare (size, rate);
        gate.prepare (size, rate);
        freeze.prepare (size, rate);

        // The burst is frozen part way through. Near the end the freeze goes off and the gate shuts.
        Heard held, released;
        for (int i = 0; i < second; ++i)
        {
            const auto holding = i > second / 12 && i < second / 2;
            freeze.set ({ .freeze = holding, .blend = 1.0f });
            const auto out = spectrum.tick ({ burstAt (i), burstAt (i) }, [&] (rumination::Bins left, rumination::Bins right) {
                tilt.apply (left, right);
                gate.apply (left, right);
                freeze.apply (left, right);
            });
            if (i > second / 4 && i < second / 2)
                held.add (out);
            if (i > second / 2 + size)
                released.add (out);
        }
        CHECK (held.sensible);
        CHECK (held.peak > 0.1f);
        CHECK (released.peak < 0.0001f);

        gate.set ({ .thresholdDb = 12.0f });
        Heard shut;
        for (int i = 0; i < second / 10; ++i)
        {
            const auto out = spectrum.tick ({ burstAt (i), burstAt (i) }, [&] (rumination::Bins left, rumination::Bins right) { gate.apply (left, right); });
            if (i > 2 * size)
                shut.add (out);
        }
        CHECK (shut.peak < 0.01f);
    }
}
