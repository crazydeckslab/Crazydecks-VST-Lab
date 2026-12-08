# ADSR — Crazydecks Lab

A 64-bit Windows VST3 audio effect for OpenMPT. It detects the level of incoming audio
and uses that signal to trigger an ADSR gain envelope. It is not a synth and does not
need MIDI.

## Controls
- Attack, Decay, Release: 1–5000 ms
- Sustain: 0–100%
- Trigger: -60–0 dB
- Drag the graph's attack, decay/sustain and release handles.

## Important behavior
The incoming audio is used as the trigger detector and is multiplied by the generated
envelope. A signal above the threshold starts the attack; when it falls below threshold,
the envelope enters release. This is an amplitude-triggered gate/envelope follower style
effect, not a conventional MIDI note envelope.

## Build (Windows 64-bit)
1. Install Visual Studio 2022 with **Desktop development with C++**.
2. Download/install JUCE 8 (or a compatible JUCE 7/8 release).
3. Open an x64 Developer PowerShell in this folder.
4. Configure, replacing the path with your JUCE installation:
   `cmake -S . -B build -A x64 -DJUCE_DIR="C:/JUCE/lib/cmake/JUCE"`
5. Build:
   `cmake --build build --config Release`
6. The VST3 should be produced under:
   `build/ADSR_artefacts/Release/VST3/ADSR.vst3`

Copy the `.vst3` bundle to:
`C:\Program Files\Common Files\VST3`
Then rescan plugins in OpenMPT.

## Notes
- This is source code, not a precompiled VST3 binary.
- The graph provides draggable handles; numeric values are available in the sliders.
- Test at low monitoring volume first. The envelope multiplies the whole incoming signal,
  so a high threshold can keep quiet material muted.
- Build and host testing are still required. No claim is made that this source has already
  been compiled or validated in OpenMPT.
