#include "Processor.h"

juce::AudioProcessorEditor* Scratch::createEditor() { return new juce::GenericAudioProcessorEditor(*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Scratch; }
