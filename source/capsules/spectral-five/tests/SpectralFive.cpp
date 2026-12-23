// Spectral Five's own tests: how Drive, the spectrum, Mix and Delta are joined. The blocks have theirs in
// tests/Library.cpp. Run them with ./Tests "[capsule]".

#include <Capsule.h>
#include <algorithm>
#include <array>
#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include <vector>

namespace
{
constexpr double rate = 48000.0;
constexpr auto late = static_cast<std::size_t> (capsule::Capsule::latencySamples);

// The capsule, with everything it has been given and has given back, on the left.
struct Rig
{
    capsule::Capsule capsule;
    capsule::Settings settings;
    std::vector<float> in, out;

    explicit Rig (const capsule::Settings& s) : settings (s) { capsule.prepare (rate, settings); }

    // 220 Hz this loud, in blocks of 64.
    void run (int blocks, float level)
    {
        for (int b = 0; b < blocks; ++b)
        {
            std::array<float, 64> left {}, right {};
            for (std::size_t i = 0; i < left.size(); ++i)
            {
                const auto turn = static_cast<float> ((in.size() + i) % 2400) * 220.0f / 48000.0f;
                left[i] = level * std::sin (6.2831853f * turn);
            }
            right = left;
            in.insert (in.end(), left.begin(), left.end());
            capsule.process (left.data(), right.data(), static_cast<int> (left.size()), settings);
            out.insert (out.end(), left.begin(), left.end());
        }
    }

    // The loudest of the last `count` samples.
    float loudest (std::size_t count) const
    {
        auto most = 0.0f;
        for (auto i = out.size() - count; i < out.size(); ++i)
            most = std::max (most, std::abs (out[i]));
        return most;
    }

    // How far the last `count` samples are from the input, latencySamples late.
    float furthest (std::size_t count) const
    {
        auto most = 0.0f;
        for (auto i = out.size() - count; i < out.size(); ++i)
            most = std::max (most, std::abs (out[i] - in[i - late]));
        return most;
    }
};
}

TEST_CASE ("At its defaults the plugin gives the sound back, and Delta is silent", "[capsule]")
{
    Rig rig { capsule::Settings {} };
    rig.run (400, 0.5f);
    CHECK (rig.loudest (4800) > 0.49f);
    CHECK (rig.furthest (4800) < 0.001f);

    rig.settings.delta = true;
    rig.run (400, 0.5f);
    CHECK (rig.loudest (4800) < 0.001f);
}

TEST_CASE ("Mix at 0 is the input, in line, whatever the rest is doing", "[capsule]")
{
    capsule::Settings settings;
    settings.mix = 0.0f;
    settings.driveDb = 24.0f;
    settings.tilt.slope = 12.0f;
    Rig rig { settings };
    rig.run (100, 0.5f);
    CHECK (rig.furthest (4800) < 0.00001f);
}

TEST_CASE ("Drive pushes the sound into the gate's threshold", "[capsule]")
{
    capsule::Settings settings;
    settings.gate.thresholdDb = -20.0f;
    Rig rig { settings };
    rig.run (400, 0.02f);   // -34 dB
    CHECK (rig.loudest (4800) < 0.001f);
    rig.settings.driveDb = 24.0f;
    rig.run (400, 0.02f);
    CHECK (rig.loudest (4800) > 0.2f);
}

TEST_CASE ("Freeze holds the sound after it stops, and lets it go", "[capsule]")
{
    Rig rig { capsule::Settings {} };
    rig.run (200, 0.5f);
    rig.settings.freeze.freeze = true;
    rig.settings.freeze.blend = 1.0f;
    rig.run (50, 0.5f);
    rig.run (750, 0.0f);
    CHECK (rig.loudest (4800) > 0.1f);
    CHECK (rig.loudest (4800) < 2.0f);
    rig.settings.freeze.freeze = false;
    rig.run (100, 0.0f);
    CHECK (rig.loudest (4800) < 0.0001f);
}

TEST_CASE ("Input sets the level going in, Mute silences it, and a freeze carries on under Mute", "[capsule]")
{
    capsule::Settings settings;
    settings.inputDb = 6.0f;
    Rig rig { settings };
    rig.run (400, 0.1f);
    CHECK (std::abs (rig.loudest (4800) - 0.1995f) < 0.004f);

    rig.settings.muted = true;
    rig.run (400, 0.1f);
    CHECK (rig.loudest (4800) < 0.0001f);

    rig.settings.muted = false;
    rig.run (200, 0.1f);
    rig.settings.freeze.freeze = true;
    rig.settings.freeze.blend = 1.0f;
    rig.run (50, 0.1f);
    rig.settings.muted = true;
    rig.run (750, 0.1f);
    CHECK (rig.loudest (4800) > 0.02f);
}

TEST_CASE ("A freeze goes on sounding when the host changes its buffer size or restarts its audio", "[capsule]")
{
    Rig rig { capsule::Settings {} };
    rig.run (200, 0.5f);
    rig.settings.freeze.freeze = true;
    rig.settings.freeze.blend = 1.0f;
    rig.run (50, 0.5f);
    rig.run (400, 0.0f);
    const auto before = rig.loudest (4800);
    CHECK (before > 0.1f);

    rig.capsule.prepare (rate, rig.settings);
    rig.run (400, 0.0f);
    CHECK (rig.loudest (4800) > 0.5f * before);

    rig.settings.freeze.freeze = false;
    rig.run (100, 0.0f);
    CHECK (rig.loudest (4800) < 0.0001f);
}
