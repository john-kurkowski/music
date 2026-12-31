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
