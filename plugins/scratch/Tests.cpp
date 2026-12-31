#include "Processor.h"
#include <cstdlib>
#include <iostream>

void check(bool pass, const char* name) {
    if (!pass) {
        std::cerr << name << '\n';
        std::exit(1);
    }
}

void testMapping() {
    check(decode(0x90, 12, 127).type == Action::cue, "deck one cue");
    check(decode(0x91, 12, 127).type == Action::ignore, "deck two isolation");
    check(decode(0x90, 54, 0).type == Action::release, "zero velocity release");
    check(decode(0x80, 54, 64).type == Action::release, "note off");
    check(decode(0xb6, 31, 125).value == 125, "mixer position");
    check(decode(0xb0, 31, 125).type == Action::ignore, "mixer channel isolation");

    check(decode(0xb0, 123, 0).type == Action::cue, "transport stop parks the deck");
}

void testJog() {
    Deck deck;
    deck.prepare(1000, 1000);
    Settings settings{1};
    deck.handle({Action::touch}, settings, 0);

    for (int value : {65, 65, 63})
        deck.handle(decode(0xb0, 34, value), settings, 0);

    for (int i = 0; i < 30; ++i)
        deck.advance(settings, 100);

    check(deck.position == 1, "signed repeated ticks");

    deck.handle(decode(0x90, 12, 127), settings, 15);
    check(deck.position == 15 && deck.advance(settings, 100) == 0, "cue closes gate and resets position");
}

void testCutDuringPlayback() {
    Deck deck;
    Settings settings{1};
    deck.prepare(1000, 2000);
    deck.handle({Action::touch}, settings, 0);
    deck.handle({Action::release}, settings, 0);
    deck.handle({Action::fader, 0}, settings, 0);

    const float ramp[]{0, 1, 2, 3};
    check(deck.advance(settings, 4) == 0.5, "half-open after half a millisecond");
    check(deck.read(ramp, 4) == 0.25f, "fractional frame after release");
    check(deck.advance(settings, 4) == 1, "full gain after one millisecond");

    deck.handle({Action::fader, 127}, settings, 0);
    deck.advance(settings, 4);
    check(deck.advance(settings, 4) == 0 && deck.position == 1.75, "closed cut preserves motion");

    for (int i = 0; i < 10; ++i)
        deck.advance(settings, 4);

    check(deck.read(ramp, 4) == 3, "last frame is safe");

    deck.handle({Action::touch}, settings, 0);
    deck.handle({Action::move, -20}, settings, 0);
    deck.handle({Action::fader, 0}, settings, 0);
    deck.advance(settings, 4);

    check(deck.position == 2.25, "backward motion");

    for (int i = 0; i < 100; ++i)
        deck.advance(settings, 4);

    check(deck.position == 0 && deck.advance(settings, 4) == 0, "silent hold at first frame");
}

void testReverse() {
    Deck deck;
    Settings settings{1, 3, true};
    deck.prepare(1000, 2000);
    deck.handle({Action::touch}, settings, 0);
    deck.handle({Action::fader, 0}, settings, 0);
    deck.handle({Action::release}, settings, 0);
    check(deck.advance(settings, 4) == 0, "reverse closes at left edge");

    deck.handle({Action::fader, 3}, settings, 0);
    check(deck.advance(settings, 4) == 0.5, "reverse opens at cut-in");
}

void waitForLoad(Scratch& instrument) {
    for (int i = 0; i < 500 && instrument.revision == 0; ++i)
        juce::Thread::sleep(10);

    check(instrument.revision > 0, "WAV load finished");
}

juce::MemoryBlock makeProject(const juce::File& file) {
    {
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatWriter> writer(
            wav.createWriterFor(file.createOutputStream().release(), 48000, 1, 16, {}, 0));
        juce::AudioBuffer<float> sound(1, 48001);
        for (int i = 0; i < sound.getNumSamples(); ++i)
            sound.setSample(0, i, 0.5f);

        check(writer && writer->writeFromAudioSampleBuffer(sound, 0, 48001), "write test WAV");
    }

    Scratch instrument;
    instrument.choose(file, true);
    waitForLoad(instrument);

    instrument.cue = 0.25;
    instrument.sensitivity = 2.0;
    instrument.cut = 5;
    instrument.reverse = true;

    juce::MemoryBlock state;
    instrument.getStateInformation(state);

    return state;
}

void testReplay(const juce::MemoryBlock& state) {
    Scratch restored;
    restored.prepareToPlay(48000, 512);
    restored.setStateInformation(state.getData(), int(state.getSize()));

    check(restored.cue == 0.25 && restored.sensitivity == 2 && restored.cut == 5 && restored.reverse,
          "restore controls");

    juce::AudioBuffer<float> audio(2, 512);
    juce::MidiBuffer events;
    auto send = [&](int offset, int status, int key, int value) {
        const unsigned char bytes[]{(unsigned char)status, (unsigned char)key, (unsigned char)value};
        events.addEvent(bytes, 3, offset);
    };

    for (int take = 0; take < 2; ++take) {
        send(0, 0x90, 12, 127);
        send(1, 0x90, 54, 127);
        send(2, 0xb6, 31, 127);
        send(100, 0xb0, 34, 65);
        send(110, 0xb0, 34, 65);
        send(120, 0xb0, 34, 63);
        restored.processBlock(audio, events);

        check(audio.getMagnitude(0, 100) == 0, "silence before jog offset");
        check(std::abs(audio.getSample(1, 147) - 0.5f) < 0.001f, "mono to stereo at full gain");

        for (int i = 0; i < 3; ++i)
            restored.processBlock(audio, events);

        check(restored.head == 0.252, "repeatable net displacement across blocks");
        check(audio.getMagnitude(0, 512) == 0, "stationary silence");
    }
}

void testRelink(const juce::MemoryBlock& state, const juce::File& file) {
    juce::AudioBuffer<float> audio(2, 512);
    juce::MidiBuffer events;
    juce::TemporaryFile relocated(".wav");
    auto moved = relocated.getFile();
    check(file.moveFileTo(moved), "move fixture");

    Scratch missing;
    missing.setStateInformation(state.getData(), int(state.getSize()));
    bool available;
    check(missing.source(available) == file.getFullPathName() && !available, "retain missing path");

    audio.setSample(0, 0, 1);
    missing.processBlock(audio, events);
    check(audio.getMagnitude(0, 512) == 0, "missing file is silent");

    missing.revision = 0;
    missing.choose(moved, false);
    waitForLoad(missing);
    missing.source(available);
    check(available && missing.cue == 0.25 && missing.cut == 5, "relink preserves edits");
}

int main() {
    juce::ScopedJuceInitialiser_GUI init;
    testMapping();
    testJog();
    testCutDuringPlayback();
    testReverse();

    juce::TemporaryFile source(".wav");
    const auto state = makeProject(source.getFile());

    testReplay(state);
    testRelink(state, source.getFile());
}
