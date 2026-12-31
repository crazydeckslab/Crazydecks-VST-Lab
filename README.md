# Crazydecks Lab ADSR v0.4.0

Sample-focused audio-triggered ADSR envelope shaper (VST3).

## v0.4.0 — Sample Specialist
- Audio-triggered envelope: incoming audio crosses the adjustable threshold to start the ADSR.
- Adjustable trigger threshold control (-60 dB to 0 dB).
- Input level meter and trigger activity indicator.
- Interactive envelope graph for Attack, Decay/Sustain, and Release.
- Dark charcoal interface with burnt-orange accents.
- Stereo and mono audio support.

## Build
This is a JUCE CMake project. The GitHub Actions workflow builds the x64 VST3 on Windows and publishes it as a workflow artifact.

Build status: see the Actions tab for the v0.4.0 sample-specialist branch.
