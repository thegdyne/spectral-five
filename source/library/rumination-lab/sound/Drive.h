#pragma once

#include "Frame.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>

namespace rumination
{
// Level into a soft ceiling, like a compressor's input. Up, it pushes the sound into a tanh at 1, which fades
// in over the first 6 dB; down, it only turns the level down. At 0 dB the sound comes out untouched.
//
// The tanh runs at 4 times the rate, so the harmonics it adds don't fold back as wrong notes. The filters for
// that make the sound `latencySamples` late at every setting: add it to the capsule's own.
class Drive
{
public:
    static constexpr int latencySamples = 48;

    struct Settings
    {
        float db = 0.0f;
    };

    // Starts at the last settings given, without gliding to them.
    void prepare (double rate)
    {
        glide = at48k (0.01f, rate);
        makeFilters();
        sides = {};
        gain = gainTo;
        soft = softTo;
        filling = 0;
        resting = softTo <= 0.0f;
    }

    void set (const Settings& s) noexcept
    {
        gainTo = std::pow (10.0f, s.db / 20.0f);
        softTo = std::clamp (s.db / 6.0f, 0.0f, 1.0f);
    }

    Frame tick (Frame in) noexcept
    {
        gain += (gainTo - gain) * glide;
        if (resting && softTo > 0.0f)
        {
            // The filter holds sound from before the rest: it is filled again before any of it is heard, a millisecond.
            resting = false;
            filling = latencySamples + 1;
        }
        if (filling > 0)
            --filling;
        else
            soft += (softTo - soft) * glide;
        if (softTo <= 0.0f && soft < 1.0e-6f)
        {
            soft = 0.0f;
            resting = true;
        }
        if (resting)
            return { late (sides[0], in.left * gain), late (sides[1], in.right * gain) };
        return { shape (sides[0], in.left * gain), shape (sides[1], in.right * gain) };
    }

private:
    static constexpr std::size_t times = 4;
    static constexpr std::size_t slowTaps = static_cast<std::size_t> (latencySamples) + 1;
    static constexpr std::size_t fastTaps = static_cast<std::size_t> (latencySamples) * times + 1;

    // The last `length` samples. Each is written twice, so they are always in one piece.
    template <std::size_t length>
    struct Recent
    {
        std::array<float, 2 * length> line {};
        std::size_t at = 0;

        void push (float sample) noexcept
        {
            line[at] = line[at + length] = sample;
            at = at + 1 == length ? 0 : at + 1;
        }

        float oldest() const noexcept { return line[at]; }

        // Filtered: the taps are oldest first.
        float through (const std::array<float, length>& taps) const noexcept
        {
            auto sum = 0.0f;
            for (std::size_t i = 0; i < length; ++i)
                sum += taps[i] * line[at + i];
            return sum;
        }
    };

    struct Side
    {
        Recent<slowTaps> slow;   // as it came in
        Recent<fastTaps> fast;   // at 4 times the rate, after the tanh
    };

    // As late as ever, and untouched.
    static float late (Side& side, float sample) noexcept
    {
        side.slow.push (sample);
        return side.slow.oldest();
    }

    float shape (Side& side, float sample) noexcept
    {
        side.slow.push (sample);
        side.fast.push (std::tanh (side.slow.through (up[0])));
        const auto shaped = side.fast.through (down);
        for (std::size_t phase = 1; phase < times; ++phase)
            side.fast.push (std::tanh (side.slow.through (up[phase])));
        // Both are equally late, so fading between them doesn't comb.
        const auto clean = side.slow.oldest();
        return clean + (shaped - clean) * soft;
    }

    // One low-pass at half the original rate (a Kaiser-windowed sinc, about 80 dB down), used both ways: whole on
    // the way down, and on the way up split into the four samples it makes of each one.
    void makeFilters()
    {
        constexpr auto middle = static_cast<double> (fastTaps / 2);
        std::array<double, fastTaps> taps {};
        auto total = 0.0;
        for (std::size_t i = 0; i < fastTaps; ++i)
        {
            const auto from = static_cast<double> (i) - middle;
            const auto angle = std::numbers::pi * from / static_cast<double> (times);
            const auto sinc = i == fastTaps / 2 ? 1.0 : std::sin (angle) / angle;
            const auto across = from / middle;
            taps[i] = sinc * bessel (7.86 * std::sqrt (std::max (0.0, 1.0 - across * across)));
            total += taps[i];
        }
        for (std::size_t i = 0; i < fastTaps; ++i)
            down[i] = static_cast<float> (taps[i] / total);
        for (std::size_t phase = 0; phase < times; ++phase)
        {
            for (std::size_t i = 0; i < slowTaps; ++i)
            {
                const auto tap = (slowTaps - 1 - i) * times + phase;
                up[phase][i] = tap < fastTaps ? static_cast<float> (static_cast<double> (times) * taps[tap] / total) : 0.0f;
            }
        }
    }

    // The zeroth modified Bessel function, for the Kaiser window.
    static double bessel (double x) noexcept
    {
        auto sum = 1.0, term = 1.0;
        for (int k = 1; k < 32; ++k)
        {
            const auto next = x / (2.0 * static_cast<double> (k));
            term *= next * next;
            sum += term;
        }
        return sum;
    }

    float glide = 0.01f, gain = 1.0f, gainTo = 1.0f, soft = 0.0f, softTo = 0.0f;
    bool resting = true;
    int filling = 0;
    std::array<std::array<float, slowTaps>, times> up {};
    std::array<float, fastTaps> down {};
    std::array<Side, 2> sides;
};
}
