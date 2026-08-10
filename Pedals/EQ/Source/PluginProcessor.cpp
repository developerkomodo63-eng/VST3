#include "PluginProcessor.h"
#include "DevKomodoEditor.h"

juce::AudioProcessorValueTreeState::ParameterLayout EQAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // banda 0: low shelf
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "BAND0_FREQ", 1 }, "Band 1 Freq (Low Shelf)",
        juce::NormalisableRange<float> { 30.0f, 500.0f, 0.0f, 0.4f }, 80.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "BAND0_GAIN", 1 }, "Band 1 Gain", -12.0f, 12.0f, 0.0f));

    // bandas 1-4: peak, cada una con su propia frecuencia ajustable
    struct PeakDefault { float freq, freqMin, freqMax; };
    constexpr PeakDefault peakDefaults[4] = {
        { 250.0f,  100.0f,  1000.0f },
        { 800.0f,  300.0f,  3000.0f },
        { 2000.0f, 800.0f,  6000.0f },
        { 4000.0f, 1500.0f, 9000.0f }
    };

    for (int i = 0; i < 4; ++i)
    {
        const int bandIndex = i + 1;
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "BAND" + juce::String (bandIndex) + "_FREQ", 1 },
            "Band " + juce::String (bandIndex + 1) + " Freq",
            juce::NormalisableRange<float> { peakDefaults[i].freqMin, peakDefaults[i].freqMax, 0.0f, 0.4f },
            peakDefaults[i].freq));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "BAND" + juce::String (bandIndex) + "_GAIN", 1 },
            "Band " + juce::String (bandIndex + 1) + " Gain", -12.0f, 12.0f, 0.0f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "BAND" + juce::String (bandIndex) + "_Q", 1 },
            "Band " + juce::String (bandIndex + 1) + " Q", 0.3f, 5.0f, 1.0f));
    }

    // banda 5: high shelf
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "BAND5_FREQ", 1 }, "Band 6 Freq (High Shelf)",
        juce::NormalisableRange<float> { 2000.0f, 16000.0f, 0.0f, 0.4f }, 8000.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "BAND5_GAIN", 1 }, "Band 6 Gain", -12.0f, 12.0f, 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "LEVEL", 1 }, "Level", -12.0f, 12.0f, 0.0f));

    return { params.begin(), params.end() };
}

EQAudioProcessor::EQAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       )
#endif
{
}

EQAudioProcessor::~EQAudioProcessor()
{
}

void EQAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::ignoreUnused (samplesPerBlock);
    currentSampleRate = sampleRate;

    const int numChannels = juce::jmax (1, getTotalNumOutputChannels());
    bands.resize ((size_t) numChannels);
    for (auto& b : bands)
        b.reset();
}

void EQAudioProcessor::releaseResources()
{
}

bool EQAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    return true;
  #endif
}

void EQAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const int totalNumInputChannels  = getTotalNumInputChannels();
    const int totalNumOutputChannels = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, numSamples);

    const float levelDb = apvts.getRawParameterValue ("LEVEL")->load();
    const float outputGain = juce::Decibels::decibelsToGain (levelDb);

    // Coefficient factories allocate. Rebuild the six filters only when an
    // EQ control changed; steady-state processBlock() performs no heap work.
    std::array<float, 16> currentValues {};
    currentValues[0] = apvts.getRawParameterValue ("BAND0_FREQ")->load();
    currentValues[1] = apvts.getRawParameterValue ("BAND0_GAIN")->load();
    int valueIndex = 2;
    for (int band = 1; band <= 4; ++band)
    {
        currentValues[(size_t) valueIndex++] = apvts.getRawParameterValue ("BAND" + juce::String (band) + "_FREQ")->load();
        currentValues[(size_t) valueIndex++] = apvts.getRawParameterValue ("BAND" + juce::String (band) + "_GAIN")->load();
        currentValues[(size_t) valueIndex++] = apvts.getRawParameterValue ("BAND" + juce::String (band) + "_Q")->load();
    }
    currentValues[14] = apvts.getRawParameterValue ("BAND5_FREQ")->load();
    currentValues[15] = apvts.getRawParameterValue ("BAND5_GAIN")->load();

    if (! filtersInitialised || currentValues != lastFilterValues)
    {
        std::array<juce::dsp::IIR::Coefficients<float>::Ptr, numBands> coeffs;
        coeffs[0] = juce::dsp::IIR::Coefficients<float>::makeLowShelf (
            currentSampleRate, currentValues[0], 0.7071f, juce::Decibels::decibelsToGain (currentValues[1]));

        int idx = 2;
        for (int band = 1; band <= 4; ++band)
        {
            const float freq = currentValues[(size_t) idx++];
            const float gain = currentValues[(size_t) idx++];
            const float q = currentValues[(size_t) idx++];
            coeffs[(size_t) band] = juce::dsp::IIR::Coefficients<float>::makePeakFilter (
                currentSampleRate, freq, q, juce::Decibels::decibelsToGain (gain));
        }

        coeffs[5] = juce::dsp::IIR::Coefficients<float>::makeHighShelf (
            currentSampleRate, currentValues[14], 0.7071f, juce::Decibels::decibelsToGain (currentValues[15]));

        for (auto& channel : bands)
            for (int band = 0; band < numBands; ++band)
                *channel.filters[(size_t) band].coefficients = *coeffs[(size_t) band];

        lastFilterValues = currentValues;
        filtersInitialised = true;
    }

    for (int channel = 0; channel < totalNumInputChannels; ++channel)
    {
        float* channelData = buffer.getWritePointer (channel);
        auto& b = bands[(size_t) channel];

        for (int sample = 0; sample < numSamples; ++sample)
        {
            float y = channelData[sample];
            for (int i = 0; i < numBands; ++i)
                y = b.filters[(size_t) i].processSample (y);
            channelData[sample] = y * outputGain;
        }
    }
}

juce::AudioProcessorEditor* EQAudioProcessor::createEditor()
{
    return new DevKomodoEditor(*this, apvts, JucePlugin_Name);
}

void EQAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void EQAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState.get() != nullptr)
        if (xmlState->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new EQAudioProcessor();
}
