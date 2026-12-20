# SPEC

What the plugin does. Human-owned: agents propose changes in a PR description, and a human
edits this file (CONTRIBUTING.md).

## What it is

A stereo spectral effect: drive into a 512-point FFT, then tilt, a gate on each frequency bin, and a freeze.
It is the Spectral Five sketch (`source/capsules/spectral-five/handoff/sketch.html`) as a plugin.

## Targets

AU, AUv3, VST3, CLAP and Standalone on macOS 11 or newer. VST3 and Standalone on Windows and Linux.

## Fixed identifiers

Product name `Spectral Five`, bundle and CLAP id `com.ruminationlab.spectralfive`, AU `aumf` `Spc5` `Rmlb`.
Final from the first release, as are the parameter ids and ranges.

## Parameters

Each one's id, range and default is in [CONTROLS.md](CONTROLS.md).

- **Drive:** up pushes the sound into a soft ceiling, which fades in over the first 6 dB; down only turns it
  down. 0 dB is untouched. It is ahead of the gate, so it also pushes the sound into the Threshold.
- **Tilt Slope, Tilt Pivot:** tips the spectrum about the pivot, in dB per octave, up to 24 dB either way.
- **Gate Threshold, Smooth, Mode:** Keep lets through the bins above the threshold, Inverse the ones below.
  A bin opens over 6 dB centred on the threshold. Smooth is how slowly it opens and shuts.
- **Freeze:** holds the spectrum from the moment it goes on. **Blend** fades from the live sound to the held one.
  **Phase** is how the held sound moves: Live follows the input, Locked carries on at the pitches that were
  frozen, Jitter is the same but rougher and wider.
- **Mix:** the input to the wet sound. **Audition** on Delta plays the wet less the input, whatever Mix is.
- **Bypass** on Tilt, Gate and Freeze takes that one out.

## Signal path

Input, Drive, FFT, Tilt, Gate, Freeze, two empty slots, inverse FFT, then Mix or Delta with the input. Mix and
Delta use the input from before Drive, in line with the wet sound. Latency is 560 samples, told to the host.

## MIDI control

As the code does it today (`engine/MidiLearn.h`, `params/MidiMap.h`, `midi/MidiMap.cmake`,
`PluginProcessor.cpp`, `ui/midi.js`).

**Messages.** Only Control Change messages (status `0xBn`) are read, on all 16 channels.
Notes and every other message are ignored. The AU is a MIDI-controlled effect (`aumf`) so
that it receives MIDI at all.

**Thread.** A CC changes its parameter on the audio thread, inside `processBlock` (and
`processBlockBypassed`, so MIDI works while bypassed), as each CC arrives. The change is a
plain `setValueNotifyingHost` with no change gesture, made only when the value differs, so
a VST3 host hears about it through that process call's output parameter changes. The message
thread never moves a parameter for MIDI: on a 10 ms timer it installs a mapping that MIDI
learn has caught, and it answers the UI (arm, cancel, forget, list). The audio-thread side
is lock-free and does not allocate.

**Default map.** The capsule's `midi-map.json` (`source/capsules/<name>/midi-map.json`) gives
every host parameter one default CC, which works on any channel, or none (`"cc": null`). The configure step stops if the file is malformed: `channel` must be `all`,
`message` must be `cc`, each kind must be one of `continuous`, `toggle`, `trigger` or
`choice`, each CC must be 0 to 127, no id or CC may appear twice, a choice needs at least two
`options`, `values: "pedal"` is allowed only on a choice, and `reaction` may only be
`continuous` on a choice or `momentary` on a toggle or trigger. The build then stops if the
map and the parameter table disagree: every parameter needs an entry of a matching kind
(a float knob `continuous`, a stepped knob a `choice` with the same number of options, an
on/off control a `toggle` or `trigger`), and there must be no entry left over. At most 512
controls.

**How a CC moves each kind of control.**

| Kind | Reaction |
|---|---|
| continuous | Value 0 to 127 maps linearly across the range; the control jumps to it (no pickup). While a capsule's fine button (`midiFine`) is held, it moves from where it is, 12 times less; after that it goes on from there at full speed until the knob reaches either end |
| choice | 0 to 127 split evenly between the positions |
| choice, `values: "pedal"` | 0 to 1, 2, above 2 pick the three positions; a press (0 then 127) steps to the next and wraps; the release (127 then 0) is ignored |
| toggle | Flips on each press: the value crossing from below 64 to 64 or above. The release is ignored |
| trigger | Set on at 64 or above; the release is ignored, so turning it off again is up to the code that acts on it |
| `reaction: "continuous"` on a choice | As continuous; the plugin rounds |
| `reaction: "momentary"` on a toggle or trigger | On while held: 64 or above on, below 64 off |

**MIDI learn.** Right-click (or Ctrl-click) a control and choose MIDI Learn. The first CC to
arrive, by channel and number, is mapped to it; that CC, and more on the same CC until the
mapping is installed, does not move the control. Arming another control disarms the first.
Choosing Cancel MIDI Learn, right-clicking the armed control again, or pressing Escape
cancels. Learning a control again replaces its learned mapping. One CC may drive several
controls. The menu also forgets one control's mapping, or all of them.

**Learned and default together.** A learned CC (that channel and number) moves only the
controls learned on it. A control with a learned mapping no longer follows its default CC on
any channel. A default CC still moves its control on every channel where nothing is learned
on that CC. Forgetting gives the default back.

**Saved with the project.** Learned mappings are saved in the plugin state beside the
parameters (`<MIDI_MAP><MAP param channel cc/></MIDI_MAP>`, channel 1 to 16). On load, entries
naming an unknown parameter or an out-of-range channel or CC are skipped; a state with no
mappings loads with none.

## State

Every parameter and learned MIDI mapping is saved with the project except Freeze: what was frozen isn't saved, so
a project that came back frozen would hold silence.

## UI

The sketch's panel and display, with the panel and nameplate rendered in Blender.

## Out of scope

Host tempo: nothing in it is timed. Slots 4 and 5 are empty, for later.
