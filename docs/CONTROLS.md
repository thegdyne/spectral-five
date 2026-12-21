# Controls reference

**Generated from the plugin. Do not edit by hand.** It is regenerated when someone runs this, not on every build, so it can be behind the code:

```bash
scripts/run-in-container.sh ./build-linux/Tests "[.write-controls-doc]"
```

How the signal path works: [ARCHITECTURE.md](ARCHITECTURE.md). Default MIDI CCs: the capsule's `midi-map.json` (`source/capsules/<name>/midi-map.json`).

## Every parameter

| Control | Id | Type | Range | Default |
|---|---|---|---|---|
| Drive | `pre_gate_drive` | Knob | -24 to 24 dB | 0 dB |
| Tilt Slope | `tilt_slope` | Knob | -12 to 12 dB | 0 dB |
| Tilt Pivot | `tilt_pivot` | Knob | 100 to 8000 Hz | 1000 Hz |
| Gate Threshold | `gate_threshold` | Knob | -96 to 24 dB | -96 dB |
| Gate Smooth | `gate_smooth` | Knob | 0 to 100 % | 35 % |
| Freeze Blend | `freeze_blend` | Knob | 0 to 100 % | 65 % |
| Mix | `mix` | Knob | 0 to 100 % | 100 % |
| Input | `input_level` | Knob | -24 to 12 dB | 0 dB |
| Gate Mode | `gate_mode` | Steps | Keep, Inverse | Keep |
| Freeze Phase | `freeze_phase` | Steps | Live, Locked, Jitter | Locked |
| Audition | `audition` | Steps | Wet, Delta | Wet |
| Tilt Bypass | `tilt_bypass` | Switch | Off, On | Off |
| Gate Bypass | `gate_bypass` | Switch | Off, On | Off |
| Freeze | `freeze_latch` | Switch | Off, On | Off |
| Freeze Bypass | `freeze_bypass` | Switch | Off, On | Off |
| Input Mute | `input_mute` | Switch | Off, On | Off |
