#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class ConvolutionReverbAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit ConvolutionReverbAudioProcessorEditor (ConvolutionReverbAudioProcessor&);
    ~ConvolutionReverbAudioProcessorEditor() override;

    void resized() override;

private:
    ConvolutionReverbAudioProcessor& audioProcessor;

    juce::TextButton loadButton { "Cargar IR..." };
    juce::Label fileLabel;
    juce::GenericAudioProcessorEditor genericEditor;
    std::unique_ptr<juce::FileChooser> fileChooser;

    void updateFileLabel();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ConvolutionReverbAudioProcessorEditor)
};
