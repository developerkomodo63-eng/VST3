#include "PluginEditor.h"

ConvolutionReverbAudioProcessorEditor::ConvolutionReverbAudioProcessorEditor (ConvolutionReverbAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p), genericEditor (p)
{
    addAndMakeVisible (loadButton);
    addAndMakeVisible (fileLabel);
    addAndMakeVisible (genericEditor);

    fileLabel.setJustificationType (juce::Justification::centredLeft);
    updateFileLabel();

    loadButton.onClick = [this]
    {
        fileChooser = std::make_unique<juce::FileChooser> (
            "Elegi un archivo de audio para usar como impulso de reverb",
            juce::File(),
            "*.wav;*.aif;*.aiff;*.flac");

        const auto chooserFlags = juce::FileBrowserComponent::openMode
                                 | juce::FileBrowserComponent::canSelectFiles;

        fileChooser->launchAsync (chooserFlags, [this] (const juce::FileChooser& fc)
        {
            const auto file = fc.getResult();
            if (file.existsAsFile())
            {
                audioProcessor.loadImpulseResponseFile (file);
                updateFileLabel();
            }
        });
    };

    // tamaño fijo, generoso para que entre la lista de parametros generica
    setSize (420, 480);
}

ConvolutionReverbAudioProcessorEditor::~ConvolutionReverbAudioProcessorEditor()
{
}

void ConvolutionReverbAudioProcessorEditor::updateFileLabel()
{
    const auto name = audioProcessor.getLoadedFileName();
    fileLabel.setText (name.isEmpty() ? "Sin impulso cargado" : name, juce::dontSendNotification);
}

void ConvolutionReverbAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (8);

    auto topRow = area.removeFromTop (30);
    loadButton.setBounds (topRow.removeFromLeft (120));
    topRow.removeFromLeft (8);
    fileLabel.setBounds (topRow);

    area.removeFromTop (8);
    genericEditor.setBounds (area);
}
