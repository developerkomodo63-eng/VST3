#pragma once

#include <JuceHeader.h>

// Shared, intentionally lightweight editor for the DevKomodo family.
// The UI is built from native JUCE controls only: no images, animations,
// OpenGL or heavyweight third-party widgets. This keeps editor memory and CPU
// usage low when many plugin instances are open.
class DevKomodoEditor final : public juce::AudioProcessorEditor
{
public:
    DevKomodoEditor (juce::AudioProcessor& processor,
                     juce::AudioProcessorValueTreeState& state,
                     juce::String productName)
        : AudioProcessorEditor (&processor), audioProcessor (processor), apvts (state), title (std::move (productName))
    {
        setOpaque (true);
        setResizable (false, false);
        setSize (460, 320);

        titleLabel.setText ("DEVKOMODO", juce::dontSendNotification);
        titleLabel.setFont (juce::Font (18.0f, juce::Font::bold));
        titleLabel.setJustificationType (juce::Justification::centredLeft);
        addAndMakeVisible (titleLabel);

        pluginLabel.setText (title.toUpperCase(), juce::dontSendNotification);
        pluginLabel.setFont (juce::Font (13.0f, juce::Font::plain));
        pluginLabel.setJustificationType (juce::Justification::centredRight);
        addAndMakeVisible (pluginLabel);

        presetBox.addItem ("Factory: Default", 1);
        presetBox.addItem ("Factory: Warm", 2);
        presetBox.addItem ("Factory: Bright", 3);
        presetBox.addItem ("Factory: Heavy", 4);
        presetBox.addItem ("User preset...", 5);
        presetBox.setSelectedId (1, juce::dontSendNotification);
        presetBox.onChange = [this]
        {
            switch (presetBox.getSelectedId())
            {
                case 1: applyFactoryPreset (0); break;
                case 2: applyFactoryPreset (1); break;
                case 3: applyFactoryPreset (2); break;
                case 4: applyFactoryPreset (3); break;
                case 5: loadPreset(); break;
                default: break;
            }
        };
        addAndMakeVisible (presetBox);

        saveButton.setButtonText ("Save");
        resetButton.setButtonText ("Reset");
        saveButton.onClick = [this] { savePreset(); };
        resetButton.onClick = [this] { applyFactoryPreset (0); presetBox.setSelectedId (1, juce::dontSendNotification); };
        addAndMakeVisible (saveButton);
        addAndMakeVisible (resetButton);

        createParameterControls();
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (0xff101214));
        auto panel = getLocalBounds().toFloat().reduced (8.0f);
        g.setColour (juce::Colour (0xff1d2025));
        g.fillRoundedRectangle (panel, 9.0f);
        g.setColour (juce::Colour (0xff282d34));
        g.fillRoundedRectangle (panel.withHeight (50.0f), 9.0f);
        g.setColour (juce::Colour (0xff3a4048));
        g.drawLine (18.0f, 58.0f, (float) getWidth() - 18.0f, 58.0f, 1.0f);
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced (16);
        auto header = area.removeFromTop (34);
        titleLabel.setBounds (header.removeFromLeft (150));
        pluginLabel.setBounds (header.removeFromRight (210));

        area.removeFromTop (10);
        auto footer = area.removeFromBottom (30);
        presetBox.setBounds (footer.removeFromLeft (210));
        footer.removeFromLeft (6);
        saveButton.setBounds (footer.removeFromLeft (70));
        footer.removeFromLeft (6);
        resetButton.setBounds (footer.removeFromLeft (70));

        area.removeFromBottom (8);
        auto controlsArea = area;
        const int count = (int) controls.size();
        if (count == 0)
            return;

        const int columns = juce::jmin (4, count);
        const int rows = (count + columns - 1) / columns;
        const int cellW = controlsArea.getWidth() / columns;
        const int cellH = juce::jmax (72, controlsArea.getHeight() / rows);

        for (int i = 0; i < count; ++i)
        {
            const int col = i % columns;
            const int row = i / columns;
            auto cell = juce::Rectangle<int> (controlsArea.getX() + col * cellW,
                                               controlsArea.getY() + row * cellH,
                                               cellW, cellH).reduced (5);
            controls[(size_t) i]->setBounds (cell);
        }
    }

private:
    struct ParameterInfo
    {
        juce::RangedAudioParameter* parameter = nullptr;
        juce::String name;
    };

    static float clampNormalised (juce::RangedAudioParameter& p, float plainValue)
    {
        return p.convertTo0to1 (plainValue);
    }

    static float valueForName (const juce::String& rawName, int preset, juce::RangedAudioParameter& p)
    {
        const auto name = rawName.toLowerCase();
        const auto range = p.getNormalisableRange();
        const float def = p.convertFrom0to1 (p.getDefaultValue());
        const float lo = range.start;
        const float hi = range.end;
        const float mid = lo + (hi - lo) * 0.5f;

        // Only touch parameters with recognizable musical semantics. Unknown
        // controls remain at their carefully chosen plugin defaults.
        if (name.contains ("mix") || name.contains ("wet"))
        {
            const float values[] = { 1.0f, 0.75f, 0.8f, 1.0f };
            return juce::jlimit (lo, hi, values[preset]);
        }
        if (name.contains ("tone") || name.contains ("cutoff") || name.contains ("frequency"))
        {
            const float values[] = { def, 0.40f * hi + 0.60f * lo, 0.72f * hi + 0.28f * lo, 0.58f * hi + 0.42f * lo };
            return juce::jlimit (lo, hi, values[preset]);
        }
        if (name.contains ("drive") || name.contains ("gain") || name.contains ("amount") || name.contains ("intensity"))
        {
            const float values[] = { 0.35f, 0.45f, 0.55f, 0.78f };
            return lo + (hi - lo) * values[preset];
        }
        if (name.contains ("depth") || name.contains ("feedback") || name.contains ("resonance"))
        {
            const float values[] = { 0.25f, 0.35f, 0.45f, 0.60f };
            return lo + (hi - lo) * values[preset];
        }
        if (name.contains ("rate") || name.contains ("speed"))
        {
            const float values[] = { 0.20f, 0.28f, 0.38f, 0.25f };
            return lo + (hi - lo) * values[preset];
        }
        if (name.contains ("level") || name.contains ("output") || name.contains ("volume"))
            return juce::jlimit (lo, hi, preset == 3 ? juce::jmin (hi, def + 1.0f) : def);

        return def;
    }

    void createParameterControls()
    {
        for (auto* parameter : audioProcessor.getParameters())
        {
            auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (parameter);
            if (ranged == nullptr)
                continue;

            const auto labelText = ranged->getName (100);

            if (dynamic_cast<juce::AudioParameterBool*> (ranged) != nullptr)
            {
                auto button = std::make_unique<juce::ToggleButton> (labelText);
                button->setClickingTogglesState (true);
                auto attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
                    apvts, ranged->getParameterID(), *button);
                addAndMakeVisible (*button);
                controls.push_back (std::move (button));
                buttonAttachments.push_back (std::move (attachment));
                continue;
            }

            if (dynamic_cast<juce::AudioParameterChoice*> (ranged) != nullptr)
            {
                auto combo = std::make_unique<juce::ComboBox>();
                if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (ranged))
                    combo->addItemList (choice->choices, 1);
                auto attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
                    apvts, ranged->getParameterID(), *combo);
                addAndMakeVisible (*combo);
                controls.push_back (std::move (combo));
                comboAttachments.push_back (std::move (attachment));
                continue;
            }

            auto slider = std::make_unique<juce::Slider>();
            slider->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            slider->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 76, 18);
            slider->setRange (ranged->getNormalisableRange().start,
                              ranged->getNormalisableRange().end,
                              ranged->getNormalisableRange().interval);
            slider->setDoubleClickReturnValue (true, ranged->convertFrom0to1 (ranged->getDefaultValue()));
            slider->setTooltip (labelText);
            slider->setTextValueSuffix (parameterSuffix (labelText));
            auto attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
                apvts, ranged->getParameterID(), *slider);
            addAndMakeVisible (*slider);
            controls.push_back (std::move (slider));
            sliderAttachments.push_back (std::move (attachment));
        }

        const int count = (int) controls.size();
        const int rows = (count + 3) / 4;
        setSize (460, juce::jlimit (300, 620, 118 + rows * 100));
    }

    static juce::String parameterSuffix (const juce::String& name)
    {
        const auto n = name.toLowerCase();
        if (n.contains ("frequency") || n.contains ("cutoff") || n.contains ("tone")) return " Hz";
        if (n.contains ("level") || n.contains ("output") || n.contains ("gain")) return " dB";
        return {};
    }

    void applyFactoryPreset (int preset)
    {
        for (auto* parameter : audioProcessor.getParameters())
        {
            if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (parameter))
            {
                if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (ranged))
                {
                    const int num = choice->choices.size();
                    if (num > 0)
                    {
                        const int selected = preset == 0 ? (int) std::round (ranged->getDefaultValue() * (num - 1))
                                                          : juce::jlimit (0, num - 1, preset);
                        ranged->setValueNotifyingHost ((float) selected / (float) juce::jmax (1, num - 1));
                    }
                }
                else if (dynamic_cast<juce::AudioParameterBool*> (ranged) != nullptr)
                {
                    ranged->setValueNotifyingHost (preset == 3 ? 1.0f : ranged->getDefaultValue());
                }
                else
                {
                    const float plain = valueForName (ranged->getName (100), preset, *ranged);
                    ranged->setValueNotifyingHost (clampNormalised (*ranged, plain));
                }
            }
        }
    }

    juce::File presetDirectory() const
    {
        auto dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                     .getChildFile ("DevKomodo").getChildFile ("Presets").getChildFile (title);
        dir.createDirectory();
        return dir;
    }

    void savePreset()
    {
        auto chooser = std::make_shared<juce::FileChooser> (
            "Save DevKomodo preset", presetDirectory().getChildFile (title + ".dkpreset"), "*.dkpreset");
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
                              [this, chooser] (const juce::FileChooser& fc)
        {
            const auto file = fc.getResult();
            if (!file.getParentDirectory().createDirectory().wasOk() && !file.getParentDirectory().isDirectory())
                return;
            auto xml = apvts.copyState().createXml();
            if (xml != nullptr)
                xml->writeToFile (file, {});
        });
    }

    void loadPreset()
    {
        auto chooser = std::make_shared<juce::FileChooser> (
            "Load DevKomodo preset", presetDirectory(), "*.dkpreset");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this, chooser] (const juce::FileChooser& fc)
        {
            const auto file = fc.getResult();
            if (!file.existsAsFile())
                return;
            auto xml = juce::XmlDocument::parse (file);
            if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
                apvts.replaceState (juce::ValueTree::fromXml (*xml));
        });
    }

    juce::AudioProcessor& audioProcessor;
    juce::AudioProcessorValueTreeState& apvts;
    juce::String title;
    juce::Label titleLabel, pluginLabel;
    juce::ComboBox presetBox;
    juce::TextButton saveButton, resetButton;
    std::vector<std::unique_ptr<juce::Component>> controls;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> comboAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> buttonAttachments;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DevKomodoEditor)
};
