# Scratch

A single-deck VST3 instrument for REAPER on Apple Silicon. Install Xcode Command Line Tools and uv. From the repository root run

```sh
uvx --from cmake==3.31.6 cmake -S plugins/scratch -B build/scratch -DCMAKE_BUILD_TYPE=Release
uvx --from cmake==3.31.6 cmake --build build/scratch -j 4
uvx --from cmake==3.31.6 ctest --test-dir build/scratch --output-on-failure
mkdir -p ~/Library/Audio/Plug-Ins/VST3
ditto build/scratch/Scratch_artefacts/Release/VST3/Scratch.vst3 ~/Library/Audio/Plug-Ins/VST3/Scratch.vst3
```

The first configure downloads JUCE 8.0.8. Review its license before distribution. Restart REAPER or rescan VST3 plug-ins after installing.

## Record a phrase

1. Connect the DDJ-FLX4 by USB. Enable it as a MIDI input in REAPER. Select the controller on an armed track with all MIDI channels preserved. Enable input monitoring and record the MIDI input without quantization. Leave the data on its original channels so the mixer reaches the instrument.
2. Insert "VST3i: Scratch (Music Tools)" as a normal track effect. Drop a mono or stereo WAV on the editor or use "Load WAV". Wait for the waveform before saving. Click the waveform to select the orange cue. Increase "Zoom" to refine it. The white line shows playback.
3. Start recording with your hand off the platter. Press deck one's cue button to park the sample and close the gate. Move the crossfader from right to left to open it. A stationary fader sends no initial position. Record both gestures at the start of each phrase.
4. Touch the top of the left platter and move it. Holding still stops the sound. Letting go starts normal playback. To audition from the cue, touch and release without moving. Use "Travel per tick" to adjust the distance per jog message. Higher values move through more audio.
5. Cut at the right edge, or enable "Reverse" to cut at the left edge. "Cut-in" sets how far to move from the closed edge in MIDI steps. Close the fader or cue again to finish.
6. Replay or duplicate the entire MIDI phrase including the cue and initial fader motion. Start playback before the cue. Seeking into a scratch cannot reconstruct the preceding movements. Avoid thinning repeated controllers or drawing interpolated ramps over jog events.

Keep the WAV with the project. The instrument remembers its absolute path, normalized cue and deck settings. It loads up to 64 million frames into memory (about 22 minutes at 48 kHz). Use "Relink WAV" after moving a sample. Dropping a WAV while the source is missing also relinks it. Replacing a loaded sample resets the cue.

## Check the controller

Use REAPER's MIDI logger before Scratch to compare incoming events and recorded playback. The [FLX4 MIDI chart](https://downloads.support.alphatheta.com/software_info/dj-controllers/DDJ-FLX4/DDJ-FLX4_MIDI_message_List_E1.pdf) gives the following mapping.

| Control | Channel | Message |
| --- | --- | --- |
| Deck one cue | 1 | Note 12 on |
| Platter touch | 1 | Note 54 on and off |
| Platter in vinyl mode | 1 | CC 34, subtract 64 from each value |
| Crossfader | 7 | CC 31, coarse position from 0 to 127 |

If the platter sends CC 35, check vinyl mode. The instrument does not change the controller's mode. Compare a recorded take against a simultaneous audio print, then reopen with the controller disconnected and render two copies. Check cut timing and the word reached after releasing the platter.

## Verification

Tested on Apple Silicon with REAPER 7.86 at 48 kHz using a generated ramp WAV and MIDI items. Jog values 65, 65, 63 spaced 25 frames apart produced one net forward tick. Two copies rendered identically, including a silent fader cut with continued motion. Native tests also cover project recall and relinking.

Physical FLX4 input, live latency and sensitivity still need testing. Other hosts can handle relative CC timing differently.
