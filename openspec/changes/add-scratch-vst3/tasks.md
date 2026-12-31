# Tasks

## 1. Verify the MIDI path

- [ ] 1.1 Create the independent CMake/JUCE VST3 target and native tests under `plugins/scratch/`. Document prerequisites and local installation.
- [ ] 1.2 Trace FLX4 deck one and mixer events through REAPER. Compare repeated deltas and timing on input, MIDI replay and offline render. Resolve any losses before tuning playback.

## 2. Implement the instrument

- [ ] 2.1 Map touch, jog, cue and fader to portable engine events. Test signed repeats, channel isolation and reset.
- [ ] 2.2 Implement bidirectional playback, hold, release and fader ramps. Test fixed ramp samples across rates, block boundaries, file edges and cuts.
- [ ] 2.3 Add asynchronous WAV loading, zoomable waveform cueing, sensitivity, cut-in and reverse. Test state restoration and missing-file relinking.

## 3. Verify the production workflow

- [ ] 3.1 Record a phrase on the FLX4, tune response by ear and compare duplicated takes after reopening and rendering with hardware disconnected.
- [ ] 3.2 Document REAPER routing, cue and fader initialization, sample management and tested configurations.
