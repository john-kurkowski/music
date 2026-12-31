# Design

## Context

REAPER owns MIDI input and recording. The instrument receives host events so the same path works during monitoring and offline playback.

## Goals / Non-Goals

**Goals**

Keep the engine portable and prove the full gesture path on the user's Mac.

**Non-Goals**

Defer standalone builds, other controllers, dual decks, beat sync and seeking into a gesture.

## Decisions

- Pin JUCE in an independent CMake project for VST3 hosting integration and waveform UI. Keep the C++ playback engine independent of JUCE, CoreMIDI and REAPER.
- Decode deck one and the mixer in a separate adapter using the [FLX4 chart](https://downloads.support.alphatheta.com/software_info/dj-controllers/DDJ-FLX4/DDJ-FLX4_MIDI_message_List_E1.pdf). In vinyl mode, channel 1 CC 34 contributes value minus 64 ticks per event. Preserve repeats and sample offsets. Verify touch, cue and mixer messages on hardware.
- Accumulate displacement in source frames. Smooth travel toward the target with a short sample-rate-aware interpolator. Stop silently at rest, ramp to normal speed on release and apply a separate short gain ramp for cuts. Decode WAV files and reclaim replaced buffers outside the audio callback.
- Begin each take with a recorded cue press that resets motion, closes the gate and parks at the cue. Move the fader after cueing to establish gain. Store source path, cue and settings in versioned project state. Leave MIDI in the arrangement.

## Risks / Trade-offs

VST3 controller mapping may collapse identical messages. Compare a known repeat sequence before and after the plug-in boundary during live input, replay and render. If data is lost, prototype a REAPER MIDI encoder ahead of the instrument using discrete note events. Keep that workaround outside the engine.

External WAV references require relinking moved files. Review JUCE licensing before distributing builds.
