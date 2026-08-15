#pragma once

#include "PluginProcessor.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h> // juce::AudioVisualiserComponent

//==============================================================================
class XcAudioProcessorEditor : public juce::AudioProcessorEditor,
                                private juce::Timer
{
public:
    explicit XcAudioProcessorEditor (XcAudioProcessor&);
    ~XcAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    XcAudioProcessor& audioProcessor;

    juce::Slider thresholdSlider, ratioSlider, mixSlider;
    juce::Label  thresholdLabel, ratioLabel, mixLabel, modeLabel, gainReductionLabel;
    juce::ToggleButton modeSwitch { "Upward" };

    juce::AudioVisualiserComponent visualiser { 2 }; // stereo

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAttachment> thresholdAttachment, ratioAttachment, mixAttachment;
    std::unique_ptr<ButtonAttachment> modeAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (XcAudioProcessorEditor)
};
