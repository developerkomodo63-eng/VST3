#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class AmpSimAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit AmpSimAudioProcessorEditor (AmpSimAudioProcessor&);
    ~AmpSimAudioProcessorEditor() override;

    void resized() override;

private:
    AmpSimAudioProcessor& audioProcessor;

    juce::TextButton loadCabButton { "Cargar Cab IR..." };
    juce::TextButton clearCabButton { "Quitar IR" };
    juce::Label cabFileLabel;
    juce::GenericAudioProcessorEditor genericEditor;
    std::unique_ptr<juce::FileChooser> fileChooser;

    void updateCabLabel();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AmpSimAudioProcessorEditor)
};
