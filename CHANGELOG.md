# Changelog

## Unreleased

- **Lighter:** Drive rests at 0 dB and below, where it changes nothing. That was half of what the plugin did as it opens. It sounds the same.
- **Linux:** a message to the panel is always sent whole. One cut short could kill the panel.
- **Lighter on Linux while it plays:** the screen is drawn in turn with the rest of the panel, not on every frame.

## 0.2.1

- **Light on Linux:** the panel is drawn with far less work. On Linux it could lag, and take most of a processor core.

## 0.2.0

Projects saved with 0.1.0 open as they were: Input starts at 0 dB with Mute off.

- **Input:** a level, a Mute and a meter at the top left, before Drive. CC 28 and CC 88.
- **Which build is it?** Hover over the nameplate for the version and build number.
- **Freeze is kept** when your DAW changes its buffer size or restarts its audio. The held sound used to be lost.
- **The tail is an hour,** not infinite, which some VST3 hosts mishandle.
- **Linux app:** it starts at 48000 Hz and 512 samples. It used to start at 8000 and 16.

## 0.1.0

First build, from the Spectral Five sketch (v2.4).

- **Drive** into the spectrum, 4 times oversampled.
- **Tilt / Weight, Bin Gate and Freeze / Blend,** on a 512-point FFT.
- **Mix,** and **Delta** to hear only what the plugin changes.
- **MIDI:** the sketch's CCs, and MIDI learn.
