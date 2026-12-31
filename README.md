# Crazydecks Lab ADSR v0.3.0

Audio-triggered ADSR envelope effect for shaping incoming audio. The plugin detects transients directly from its audio input; it does not require MIDI.

## v0.3.0 changes
- Replaced the earlier detector logic with a smoothed audio-level detector.
- Added trigger hysteresis to reduce repeated triggering around the threshold.
- Added retriggering on new threshold crossings during Attack, Decay, Sustain, or Release.
- Made Attack, Decay, and Release timing sample-accurate.
- Retained the four exposed controls: Attack, Decay, Sustain, and Release.
- Trigger threshold remains a host-visible parameter but is not shown as a fifth GUI control.

## Build
This is a JUCE CMake project. Place a JUCE checkout in a folder named `JUCE` beside `CMakeLists.txt`, then configure and build for x64 with CMake and Visual Studio. The GitHub Actions workflow can also build the VST3 automatically.

## Plugin
- Format: VST3
- Input: Mono or stereo audio
- MIDI input: Not required
- Product name: Crazydecks Lab ADSR v0.3.0
