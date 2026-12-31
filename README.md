# Crazydecks Lab ADSR — v0.4.0

**Sample Specialist** · Audio-triggered ADSR envelope shaper · VST3

Crazydecks Lab ADSR is an audio-effect plugin that detects incoming audio transients and uses them to trigger an ADSR gain envelope. It is designed for shaping sampled sounds, breaks, drums, and other audio material. **No MIDI input is required.**

## v0.4.0 — Sample Specialist

This release focuses on making the plugin useful and responsive in sample-based production.

### What's included
- **Audio-triggered envelope:** the incoming signal triggers the envelope when its smoothed level crosses the threshold.
- **Trigger Threshold:** adjustable from -60 dB to 0 dB.
- **Input meter:** visual feedback for the incoming signal level.
- **Trigger indicator:** visual feedback when the detector fires.
- **Interactive envelope graph:** drag the graph handles to adjust Attack, Decay, and Release.
- **Four envelope controls:** Attack, Decay, Sustain, and Release.
- **Mono and stereo:** matching mono or stereo input/output layouts are supported.
- **VST3:** built with JUCE and CMake for Windows x64 through GitHub Actions.

### Signal and envelope behaviour
The detector uses a smoothed input-level envelope and hysteresis to help avoid repeated triggers around the threshold. A new threshold crossing can retrigger the ADSR while the envelope is active. The envelope shapes the incoming audio amplitude; it does not generate sound or require MIDI notes.

## Controls

| Control | Function |
|---|---|
| Attack | Time for the gain envelope to rise |
| Decay | Time for the envelope to move from peak to Sustain |
| Sustain | Held envelope level, in percent |
| Release | Time for the envelope to fall after the input drops below the detector reset level |
| Trigger Threshold | Input level required to trigger the envelope |

Attack, Decay, and Release range from 1 ms to 5000 ms. Sustain ranges from 0% to 100%. Trigger Threshold ranges from -60 dB to 0 dB.

## Build from source

Requirements:
- Windows with Visual Studio C++ build tools
- CMake 3.22 or newer
- A JUCE checkout in a folder named `JUCE` beside `CMakeLists.txt`

Configure and build:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
```

The GitHub Actions workflow **Build Crazydecks Lab ADSR VST3** also builds the Windows x64 VST3 and uploads it as an Actions artifact when a supported branch is pushed.

## Version and source

- Current development release: **v0.4.0**
- Release branch: `adsr-v0.4.0-sample-specialist`
- Plugin format: VST3
- Product name: Crazydecks Lab ADSR v0.4.0

See the [v0.4.0 source branch](https://github.com/crazydeckslab/Crazydecks-VST-Lab/tree/adsr-v0.4.0-sample-specialist) and [GitHub Actions build history](https://github.com/crazydeckslab/Crazydecks-VST-Lab/actions).

---

Made by **Crazydecks Lab**.
