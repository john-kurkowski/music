#include "Processor.h"

using namespace juce;

class Editor final : public AudioProcessorEditor, public FileDragAndDropTarget, private Timer {
    Scratch& synth;
    AudioFormatManager formats;
    AudioThumbnailCache cache{2};
    AudioThumbnail waveform{64, formats, cache};
    Slider sensitivity, cut, zoom;
    ToggleButton reverse{"Reverse"};
    TextButton browse{"Load WAV"};
    std::unique_ptr<FileChooser> chooser;
    Rectangle<int> plot{24, 78, 672, 164};
    String title;
    bool missing = false;
    int revision = -1;

    double leftEdge() const {
        const auto width = 1.0 / zoom.getValue();

        return std::clamp(synth.cue.load() - width / 2, 0.0, 1.0 - width);
    }

    void changed() {
        synth.updateHostDisplay(AudioProcessorListener::ChangeDetails().withNonParameterStateChanged(true));
    }

    void timerCallback() override {
        const int current = synth.revision;
        if (revision != current) {
            bool ready;
            const auto path = synth.source(ready);
            missing = !ready && path.isNotEmpty();
            title = path.isEmpty() ? "Drop a WAV here" : File(path).getFileName();
            browse.setButtonText(missing ? "Relink WAV" : "Load WAV");

            waveform.clear();
            if (ready)
                waveform.setSource(new FileInputSource(File(path)));

            sensitivity.setValue(synth.sensitivity, dontSendNotification);
            cut.setValue(synth.cut, dontSendNotification);
            reverse.setToggleState(synth.reverse, dontSendNotification);
            revision = current;
        }

        repaint();
    }

    void select(const File& file) {
        if (file.hasFileExtension("wav")) {
            synth.choose(file, !missing);
            title = "Loading…";
            changed();
        }
    }

public:
    explicit Editor(Scratch& processor) : AudioProcessorEditor(processor), synth(processor) {
        formats.registerBasicFormats();
        setSize(720, 364);

        for (auto* slider : {&sensitivity, &cut, &zoom}) {
            addAndMakeVisible(slider);
            slider->setSliderStyle(Slider::LinearHorizontal);
            slider->setTextBoxStyle(Slider::TextBoxRight, false, 68, 24);
            slider->setColour(Slider::trackColourId, Colour(0xff52d6bb));
        }

        sensitivity.setBounds(20, 305, 218, 32);
        sensitivity.setRange(0.05, 10, 0.05);
        sensitivity.setTextValueSuffix(" ms");
        sensitivity.onValueChange = [this] {
            synth.sensitivity = sensitivity.getValue();
            changed();
        };

        cut.setBounds(252, 305, 150, 32);
        cut.setRange(1, 127, 1);
        cut.onValueChange = [this] {
            synth.cut = int(cut.getValue());
            changed();
        };

        zoom.setBounds(488, 305, 210, 32);
        zoom.setRange(1, 1024, 1);
        zoom.setSkewFactorFromMidPoint(32);
        zoom.setTextValueSuffix("x");

        addAndMakeVisible(reverse);
        reverse.setBounds(406, 305, 86, 32);
        reverse.onClick = [this] {
            synth.reverse = reverse.getToggleState();
            changed();
        };

        addAndMakeVisible(browse);
        browse.setBounds(584, 22, 112, 34);
        browse.onClick = [this] {
            chooser = std::make_unique<FileChooser>("Choose a sample", File{}, "*.wav");
            chooser->launchAsync(FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
                                 [this](const FileChooser& result) { select(result.getResult()); });
        };

        timerCallback();
        startTimerHz(30);
    }

    void paint(Graphics& g) override {
        g.fillAll(Colour(0xff151920));
        g.setColour(Colour(0xff52d6bb));
        g.setFont(22);
        g.drawText("SCRATCH", 24, 18, 130, 42, Justification::centredLeft);
        g.setColour(Colours::white);
        g.setFont(16);
        g.drawText(title, 165, 18, 400, 42, Justification::centredLeft);

        g.setColour(Colour(0xff090d12));
        g.fillRoundedRectangle(plot.toFloat(), 6);
        const auto duration = waveform.getTotalLength();
        if (duration > 0) {
            const auto start = leftEdge();
            const auto scale = zoom.getValue();
            g.setColour(Colour(0xff52d6bb));
            waveform.drawChannels(g, plot, start * duration, (start + 1 / scale) * duration, 1);

            auto marker = [&](double position, Colour colour) {
                const int x = plot.getX() + roundToInt((position - start) * scale * (plot.getWidth() - 1));
                if (x >= plot.getX() && x < plot.getRight()) {
                    g.setColour(colour);
                    g.fillRect(x, plot.getY(), 2, plot.getHeight());
                }
            };

            marker(synth.head, Colours::white);
            marker(synth.cue, Colour(0xffffb756));
        } else {
            g.setColour(Colours::white);
            g.drawText(missing ? "Sample unavailable. Relink a readable WAV." : title, plot, Justification::centred);
        }

        g.setColour(Colour(0xffffb756));
        g.setFont(14);
        g.drawText("Cue   " + String(synth.cue * duration, 3) + " s     /     Click waveform to set cue",
                   24, 246, 660, 24, Justification::centredLeft);

        g.setColour(Colours::lightgrey);
        g.drawText("Travel per tick", 24, 282, 200, 22, Justification::centredLeft);
        g.drawText("Cut-in", 256, 282, 120, 22, Justification::centredLeft);
        g.drawText("Zoom", 492, 282, 130, 22, Justification::centredLeft);
    }

    void mouseDown(const MouseEvent& event) override {
        if (plot.contains(event.getPosition()) && waveform.getTotalLength() > 0) {
            const auto fraction = double(event.x - plot.getX()) / (plot.getWidth() - 1);
            synth.cue = std::clamp(leftEdge() + fraction / zoom.getValue(), 0.0, 1.0);
            changed();
        }
    }

    bool isInterestedInFileDrag(const StringArray& files) override {
        return files.size() == 1 && files[0].endsWithIgnoreCase(".wav");
    }

    void filesDropped(const StringArray& files, int, int) override {
        if (isInterestedInFileDrag(files))
            select(File(files[0]));
    }
};

AudioProcessorEditor* Scratch::createEditor() { return new Editor(*this); }

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Scratch; }
