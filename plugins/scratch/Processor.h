#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "Deck.h"

class Scratch final : public juce::AudioProcessor {
    struct Sample {
        juce::AudioBuffer<float> audio;
        double rate = 0;
        juce::String path;
    };

    Deck deck;
    Sample sample;
    std::atomic<int> generation{0};
    juce::ThreadPool loader{1};

    double hostRate = 48000;

    void resetDeck() {
        deck.prepare(sample.rate > 0 ? sample.rate : 48000, hostRate);
        deck.park(cue.load() * std::max(0, sample.audio.getNumSamples() - 1));
    }

    void load(juce::String path, int ticket, bool replace) {
        Sample next;
        next.path = path;

        if (juce::File::isAbsolutePath(path)) {
            juce::WavAudioFormat format;
            std::unique_ptr<juce::AudioFormatReader> reader(
                format.createReaderFor(new juce::FileInputStream(juce::File(path)), true));

            if (reader && reader->sampleRate > 0 && reader->lengthInSamples > 0
                && reader->lengthInSamples <= 64000000 && reader->numChannels <= 2) {
                next.audio.setSize(2, int(reader->lengthInSamples));

                if (reader->read(&next.audio, 0, next.audio.getNumSamples(), 0, true, true))
                    next.rate = reader->sampleRate;
                else
                    next.audio.setSize(0, 0);
            }
        }

        // Release the previous buffer on the loading thread after unlocking.
        const juce::ScopedLock lock(getCallbackLock());
        if (ticket != generation)
            return;

        std::swap(sample, next);
        if (replace)
            cue = 0;

        resetDeck();
        head = cue.load();
        ++revision;
    }

public:
    std::atomic<double> cue{0}, sensitivity{1.5}, head{0};
    std::atomic<int> cut{3}, revision{0};
    std::atomic<bool> reverse{false};

    Scratch() : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)) {}

    ~Scratch() override {
        ++generation;
        loader.removeAllJobs(true, -1);
    }

    void choose(juce::File file, bool replace) {
        loader.addJob([this, path = file.getFullPathName(), ticket = ++generation, replace] {
            load(path, ticket, replace);
        });
    }

    juce::String source(bool& available) {
        const juce::ScopedLock lock(getCallbackLock());
        available = sample.rate > 0;

        return sample.path;
    }

    void prepareToPlay(double rate, int) override {
        const juce::ScopedLock lock(getCallbackLock());
        hostRate = rate;
        resetDeck();
    }

    void reset() override {
        const juce::ScopedLock lock(getCallbackLock());
        resetDeck();
    }

    void releaseResources() override {}

    void processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi) override {
        juce::ScopedNoDenormals guard;
        audio.clear();

        const auto length = sample.audio.getNumSamples();
        if (!length || !audio.getNumChannels()) {
            midi.clear();
            return;
        }

        const Settings settings{sensitivity.load(), cut.load(), reverse.load()};
        const double start = cue.load() * (length - 1);
        auto event = midi.begin();

        for (int i = 0; i < audio.getNumSamples(); ++i) {
            while (event != midi.end() && (*event).samplePosition <= i) {
                const auto message = *event;
                const auto* bytes = message.data;
                if (message.numBytes == 3)
                    deck.handle(decode(bytes[0], bytes[1], bytes[2]), settings, start);

                ++event;
            }

            const auto left = deck.read(sample.audio.getReadPointer(0), length);
            const auto right = deck.read(sample.audio.getReadPointer(1), length);
            const float gain = float(deck.advance(settings, length));

            audio.setSample(0, i, left * gain);
            if (audio.getNumChannels() > 1)
                audio.setSample(1, i, right * gain);
        }

        head = deck.position / std::max(1, length - 1);
        midi.clear();
    }

    void getStateInformation(juce::MemoryBlock& data) override {
        bool available;
        juce::XmlElement state("Scratch");
        state.setAttribute("version", 1);
        state.setAttribute("path", source(available));
        state.setAttribute("cue", cue.load());
        state.setAttribute("ms", sensitivity.load());
        state.setAttribute("cut", cut.load());
        state.setAttribute("reverse", reverse.load());

        copyXmlToBinary(state, data);
    }

    void setStateInformation(const void* data, int size) override {
        auto state = getXmlFromBinary(data, size);
        if (!state || !state->hasTagName("Scratch") || state->getIntAttribute("version") != 1)
            return;

        cue = std::clamp(state->getDoubleAttribute("cue"), 0.0, 1.0);
        sensitivity = std::clamp(state->getDoubleAttribute("ms", 1.5), 0.05, 10.0);
        cut = std::clamp(state->getIntAttribute("cut", 3), 1, 127);
        reverse = state->getBoolAttribute("reverse");

        // Restore synchronously so an immediate offline bounce starts with audio.
        load(state->getStringAttribute("path"), ++generation, false);
    }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Scratch"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
};
