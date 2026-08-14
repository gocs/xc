#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

//==============================================================================
// Parameter IDs
namespace ParamIDs
{
    static const juce::String threshold { "threshold" }; // dB, range -60..0
    static const juce::String ratio     { "ratio" };      // 1..20
    static const juce::String mix       { "mix" };        // 0..100 %
    static const juce::String mode      { "mode" };       // false = downward, true = upward
}

//==============================================================================
/** Simple one-pole peak envelope follower, used to drive the gain computer. */
class EnvelopeFollower
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        setTimes (10.0f, 100.0f); // fixed attack/release, ms
        envelope = 0.0f;
    }

    void setTimes (float attackMs, float releaseMs)
    {
        attackCoeff  = std::exp (-1.0f / (0.001f * attackMs  * (float) sr));
        releaseCoeff = std::exp (-1.0f / (0.001f * releaseMs * (float) sr));
    }

    float processSample (float inputAbs)
    {
        if (inputAbs > envelope)
            envelope = attackCoeff * envelope + (1.0f - attackCoeff) * inputAbs;
        else
            envelope = releaseCoeff * envelope + (1.0f - releaseCoeff) * inputAbs;

        return envelope;
    }

private:
    double sr = 44100.0;
    float envelope = 0.0f;
    float attackCoeff = 0.0f;
    float releaseCoeff = 0.0f;
};

//==============================================================================
class XcAudioProcessor : public juce::AudioProcessor
{
public:
    XcAudioProcessor();
    ~XcAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "xc"; }

    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    // Latest computed gain reduction/increase in dB, for optional metering in the UI.
    std::atomic<float> currentGainDb { 0.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    std::array<EnvelopeFollower, 2> envelopes;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (XcAudioProcessor)
};
