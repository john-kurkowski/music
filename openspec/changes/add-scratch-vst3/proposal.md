# Proposal

## Why

Recording a scratch chorus currently requires Rekordbox, audio capture and manual alignment. Keeping the gestures as MIDI lets the producer edit cuts and repeat phrases against the active REAPER arrangement.

## What Changes

- Add a single-deck VST3 instrument with WAV loading, waveform cueing and live DDJ-FLX4 control.
- Support repeatable MIDI takes and offline rendering without connected hardware.

## Capabilities

### New Capabilities

- `scratch-instrument` covers live scratching, fader cuts and recall of recorded performances.

### Modified Capabilities

None.

## Impact

Build independently in `plugins/scratch/` with CMake and JUCE. Target Apple Silicon macOS and REAPER first. Keep Python packaging, CLI commands and render contracts unchanged.
