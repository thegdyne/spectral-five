#pragma once

#include "../../params/Params.h"

// Spectral Five's parameters: every control on the page (ui/index.html), with the sketch's ids, ranges,
// defaults and CCs (handoff/sketch.html), and Input and Mute, added since. A percentage is 0 to 100 here and 0 to 1 on the page, which the
// plugin doesn't see: they exchange positions.
namespace capsule::param
{
inline constexpr params::FloatParameter drive { "pre_gate_drive", "Drive", -24.0f, 24.0f, 0.0f, 1.0f, "dB", 1 };
inline constexpr params::FloatParameter tiltSlope { "tilt_slope", "Tilt Slope", -12.0f, 12.0f, 0.0f, 1.0f, "dB", 1 };   // per octave
inline constexpr params::FloatParameter tiltPivot { "tilt_pivot", "Tilt Pivot", 100.0f, 8000.0f, 1000.0f, 0.3f, "Hz", 1 };
inline constexpr params::FloatParameter gateThreshold { "gate_threshold", "Gate Threshold", -96.0f, 24.0f, -96.0f, 1.0f, "dB", 1 };
inline constexpr params::FloatParameter gateSmooth { "gate_smooth", "Gate Smooth", 0.0f, 100.0f, 35.0f, 1.0f, "%", 1 };
inline constexpr params::FloatParameter freezeBlend { "freeze_blend", "Freeze Blend", 0.0f, 100.0f, 65.0f, 1.0f, "%", 1 };
inline constexpr params::FloatParameter mix { "mix", "Mix", 0.0f, 100.0f, 100.0f, 1.0f, "%", 1 };
// The library's input stage. Added after 0.1.0, so its version hint is 2.
inline constexpr params::FloatParameter input { "input_level", "Input", -24.0f, 12.0f, 0.0f, 1.0f, "dB", 2 };

inline constexpr params::SteppedParameter gateMode { "gate_mode", "Gate Mode", { "Keep", "Inverse" }, 2, 0, 1 };
inline constexpr params::SteppedParameter freezePhase { "freeze_phase", "Freeze Phase", { "Live", "Locked", "Jitter" }, 3, 1, 1 };
inline constexpr params::SteppedParameter audition { "audition", "Audition", { "Wet", "Delta" }, 2, 0, 1 };

inline constexpr params::BoolParameter tiltBypass { "tilt_bypass", "Tilt Bypass", false, 1 };
inline constexpr params::BoolParameter gateBypass { "gate_bypass", "Gate Bypass", false, 1 };
inline constexpr params::BoolParameter freezeLatch { "freeze_latch", "Freeze", false, 1 };
inline constexpr params::BoolParameter freezeBypass { "freeze_bypass", "Freeze Bypass", false, 1 };
inline constexpr params::BoolParameter inputMute { "input_mute", "Input Mute", false, 2 };

// Host parameter order: floats, then stepped, then bools.
inline constexpr std::array floats { &drive, &tiltSlope, &tiltPivot, &gateThreshold, &gateSmooth, &freezeBlend, &mix, &input };
inline constexpr std::array stepped { &gateMode, &freezePhase, &audition };
inline constexpr std::array bools { &tiltBypass, &gateBypass, &freezeLatch, &freezeBypass, &inputMute };
}
