#include "PluginEditor.h"

AmpSimAudioProcessorEditor::AmpSimAudioProcessorEditor (AmpSimAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p), genericEditor (p)
{
    addAndMakeVisible (loadCabButton);
    addAndMakeVisible (clearCabButton);
    addAndMakeVisible (cabFileLabel);
    addAndMakeVisible (genericEditor);

    cabFileLabel.setJustificationType (juce::Justification::centredLeft);
    updateCabLabel();

    loadCabButton.onClick = [this]
    {
        fileChooser = std::make_unique<juce::FileChooser> (
            "Elegi un IR de gabinete (WAV corto, no archivos .nam)",
            juce::File(),
            "*.wav;*.aif;*.aiff;*.flac");

        const auto chooserFlags = juce::FileBrowserComponent::openMode
                                 | juce::FileBrowserComponent::canSelectFiles;

        fileChooser->launchAsync (chooserFlags, [this] (const juce::FileChooser& fc)
        {
            const auto file = fc.getResult();
            if (file.existsAsFile())
            {
                audioProcessor.loadCabIRFile (file);
                updateCabLabel();
            }
        });
    };

    clearCabButton.onClick = [this]
    {
        audioProcessor.clearCabIR();
        updateCabLabel();
    };

    setSize (420, 520);
}

AmpSimAudioProcessorEditor::~AmpSimAudioProcessorEditor()
{
}

void AmpSimAudioProcessorEditor::updateCabLabel()
{
    const auto name = audioProcessor.getLoadedCabName();
    cabFileLabel.setText (name.isEmpty() ? "Gabinete: preset (ver menu Cabinet abajo)" : "IR cargado: " + name,
                          juce::dontSendNotification);
}

void AmpSimAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (8);

    auto topRow = area.removeFromTop (30);
    loadCabButton.setBounds (topRow.removeFromLeft (130));
    topRow.removeFromLeft (6);
    clearCabButton.setBounds (topRow.removeFromLeft (90));
    topRow.removeFromLeft (8);
    cabFileLabel.setBounds (topRow);

    area.removeFromTop (8);
    genericEditor.setBounds (area);
}
