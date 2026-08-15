// PluginProcessor.cpp
#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
XcAudioProcessor::XcAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout XcAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        ParamIDs::threshold, "Threshold",
        juce::NormalisableRange<float> (-60.0f, 0.0f, 0.1f), -18.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        ParamIDs::ratio, "Ratio",
        juce::NormalisableRange<float> (1.0f, 20.0f, 0.1f, 0.5f), 4.0f,
        juce::AudioParameterFloatAttributes().withLabel (":1")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        ParamIDs::mix, "Dry/Wet",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        ParamIDs::mode, "Upward Mode", false));

    return { params.begin(), params.end() };
}

void XcAudioProcessor::prepareToPlay (double sampleRate, int /*samplesPerBlock*/)
{
    for (auto& env : envelopes)
        env.prepare (sampleRate);
}

bool XcAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    return layouts.getMainOutputChannelSet() == layouts.getMainInputChannelSet();
}

void XcAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const float thresholdDb = apvts.getRawParameterValue (ParamIDs::threshold)->load();
    const float ratio       = apvts.getRawParameterValue (ParamIDs::ratio)->load();
    const float mixPercent  = apvts.getRawParameterValue (ParamIDs::mix)->load();
    const bool  upwardMode  = apvts.getRawParameterValue (ParamIDs::mode)->load() > 0.5f;

    const float mix = mixPercent / 100.0f;
    const int numChannels = buffer.getNumChannels();
    const int numSamples  = buffer.getNumSamples();

    float lastGainDb = 0.0f;

    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto* data = buffer.getWritePointer (ch);
        auto& env = envelopes[(size_t) juce::jmin (ch, 1)];

        for (int i = 0; i < numSamples; ++i)
        {
            const float inSample = data[i];
            const float envelope = env.processSample (std::abs (inSample));
            const float levelDb  = juce::Decibels::gainToDecibels (envelope, -100.0f);

            float gainDb = 0.0f;

            if (! upwardMode)
            {
                // Downward compression: pull level above threshold back down.
                if (levelDb > thresholdDb)
                    gainDb = (thresholdDb + (levelDb - thresholdDb) / ratio) - levelDb;
            }
            else
            {
                // Upward compression: push level below threshold up toward it.
                if (levelDb < thresholdDb)
                    gainDb = (thresholdDb - (thresholdDb - levelDb) / ratio) - levelDb;
            }

            const float gainLinear = juce::Decibels::decibelsToGain (gainDb);
            const float wetSample  = inSample * gainLinear;

            data[i] = mix * wetSample + (1.0f - mix) * inSample;
            lastGainDb = gainDb;
        }
    }

    currentGainDb.store (lastGainDb);

    // Feed the post-processing (wet/dry-blended) output into the editor's scope, if open.
    // pushBuffer() is safe to call from the audio thread.
    if (auto* vis = visualiser.load())
        vis->pushBuffer (buffer);
}

//==============================================================================
juce::AudioProcessorEditor* XcAudioProcessor::createEditor()
{
    return new XcAudioProcessorEditor (*this);
}

void XcAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto state = apvts.copyState(); true)
    {
        std::unique_ptr<juce::XmlElement> xml (state.createXml());
        copyXmlToBinary (*xml, destData);
    }
}

void XcAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new XcAudioProcessor();
}
