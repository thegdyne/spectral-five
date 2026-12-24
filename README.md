# Spectral Five

A spectral effect, by Rumination Lab. It splits the sound into its frequencies, then lets you tip the
balance from dark to bright, gate away every frequency that is too quiet (or keep only those), and
freeze what is playing into a held chord that carries on under you.

![The Spectral Five panel](docs/images/panel.png)

For macOS (AU and VST3), Windows and Linux (VST3 and a standalone app). Free and open source.

## Install

### macOS 11 or newer, Apple Silicon or Intel

Paste this into Terminal, then quit and reopen your DAW:

```bash
curl -fsSL https://raw.githubusercontent.com/thegdyne/spectral-five/main/scripts/install-mac.sh | bash
```

It installs the AU and the VST3 for you only, with no password. Logic uses the AU; Ableton and Bitwig
can use the VST3. The plugin isn't signed by Apple. If you download the zip with a browser instead,
macOS will block it until you clear that.

### Windows 10 or 11, 64-bit

Windows is still on 0.1.0, which has no Input or Mute.

1. Download the Windows zip from the
   [0.1.0 release](https://github.com/thegdyne/spectral-five/releases/tag/v0.1.0). Right-click it,
   Properties, tick Unblock, then extract it.
2. Copy `Spectral Five.vst3` into `C:\Program Files\Common Files\VST3` and rescan in your DAW, or
   run `Spectral Five.exe` on its own.

It isn't signed. If Windows warns you, press More info, then Run anyway. The window needs Microsoft's
WebView2, which Windows 11 includes.

### Linux (x86_64, glibc 2.38 or newer: Ubuntu 24.04, Mint 22, Fedora 40)

From the [latest release](https://github.com/thegdyne/spectral-five/releases/latest):

- **Ubuntu and Mint:** install the `.deb`, which has the standalone app and the VST3:
  `sudo apt install ./spectral-five_0.2.1_amd64.deb`
- **Other systems, for Bitwig and the like:** unpack the VST3 into `~/.vst3`:
  `mkdir -p ~/.vst3 && tar -xzf spectral-five-0.2.1-vst3-linux.tar.gz -C ~/.vst3`.
  The window needs WebKitGTK 4.1 (`webkit2gtk4.1` on Fedora).

## Start

It opens close to transparent: Drive at 0 dB, Tilt flat, the gate fully open and Freeze off.

1. Put it on a track with something sustained: pads, a guitar chord, a vocal.
2. Turn **Tilt Slope** down for darker, up for brighter. **Tilt Pivot** is the frequency it tips around.
3. Raise **Gate Threshold** until the quieter frequencies drop out. What is left is the strongest part of
   the sound, thin and glassy. Switch **Gate Mode** to **Inverse** to hear the opposite: only what was
   removed.
4. Play a chord and press **Freeze**. The held chord carries on, mixed with what you play next by
   **Freeze Blend**. Try **Freeze Phase** on Live, Locked and Jitter.
5. Turn **Drive** up to push the sound harder into the gate, the way a compressor's input does.

## The controls

- **Input:** the level going in, with a **Mute** and a meter. At 0 dB the sound goes in as it came. A freeze
  carries on while it is muted.
- **Drive:** up pushes the sound into a soft ceiling, which fades in over the first 6 dB; down only turns
  it down. It sits before the gate, so it also moves where the Threshold catches.
- **Tilt:** **Slope** tips the spectrum, up to 12 dB per octave either way, around **Pivot**
  (100 to 8000 Hz). **Bypass** takes it out.
- **Gate:** works on each frequency on its own. **Threshold** (-96 to +24 dB), **Mode** (Keep lets
  through what is above it, Inverse what is below), and **Smooth** for how slowly each one opens and
  shuts. **Bypass** takes it out.
- **Freeze:** holds the spectrum from the moment it goes on. **Blend** fades from the live sound to the
  held one. **Phase** is how the held sound moves: Live follows the input, Locked carries on at the
  pitches that were frozen, Jitter is the same but rougher and wider. **Bypass** takes it out.
- **Mix:** from the dry input (after Input) to the effect.
- **Audition:** **Wet** is the normal sound. **Delta** plays only the difference the effect makes,
  whatever Mix is, so you can hear exactly what the gate or the tilt is doing.

Hold Shift while dragging for fine control, and double-click to reset. Double-click a control's name or
number to type a value. Right-click a control to learn a MIDI CC. Every control, its range and default:
[docs/CONTROLS.md](docs/CONTROLS.md). How it works, in full: [docs/SPEC.md](docs/SPEC.md).

It adds 560 samples of latency (about 12 ms at 48 kHz), which it tells your DAW, so the track stays in
line. Freeze is always off when a project opens again.

## Build it

It is a JUCE plugin made from [Open Starter](https://github.com/thegdyne/open-starter) and
[Pamplejuce](https://github.com/sudara/pamplejuce).

- macOS: `scripts/build-local.sh` builds and installs the AU and the VST3, and validates the AU.
- Tests: `cmake --build Builds/local --target Tests` then `./Builds/local/Tests`, or
  `scripts/full-test.sh` for Release and Debug in the Linux container.
- Linux: [docs/LINUX.md](docs/LINUX.md), or `scripts/release.sh` for the `.deb` and the tarball.
- Windows: `.github/workflows/windows.yml`, run by hand from the Actions tab.
- How the code works: [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md). Contributing:
  [CONTRIBUTING.md](CONTRIBUTING.md).

## Licence

[AGPL-3.0](LICENSE).
