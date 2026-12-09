# Crazydecks Lab ADSR v0.2.0

Source project for the Crazydecks Lab ADSR audio-triggered envelope effect.

## v0.2.0 changes
- Preserves the existing dark charcoal / orange interface and envelope graph concept.
- Four exposed rotary controls only: Attack (A), Decay (D), Sustain (S), Release (R).
- A/D/S/R letter marks are drawn centered over the knob area.
- Version label `v0.2.0` added to the GUI and project version.
- Trigger threshold remains an internal parameter; its fifth control is removed from the editor.

## Build
This is a JUCE CMake project. Place a JUCE checkout in a folder named `JUCE` beside `CMakeLists.txt`, then configure/build for x64 with CMake and Visual Studio. The build workflow from the repository may also be used.
