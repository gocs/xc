#include "PluginEditor.h"

namespace
{
    void setupRotary (juce::Slider& slider, juce::Label& label, const juce::String& text,
                       juce::Component& parent)
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 20);
        parent.addAndMakeVisible (slider);

        label.setText (text, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        parent.addAndMakeVisible (label);
    }
}

//==============================================================================
XcAudioProcessorEditor::XcAudioProcessorEditor (XcAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setupRotary (thresholdSlider, thresholdLabel, "Threshold", *this);
    setupRotary (ratioSlider,     ratioLabel,     "Ratio",     *this);
    setupRotary (mixSlider,       mixLabel,       "Dry/Wet",   *this);

    modeLabel.setText ("Mode", juce::dontSendNotification);
    modeLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (modeLabel);

    modeSwitch.setClickingTogglesState (true);
    addAndMakeVisible (modeSwitch);

    gainReductionLabel.setJustificationType (juce::Justification::centred);
    gainReductionLabel.setFont (juce::Font (14.0f));
    addAndMakeVisible (gainReductionLabel);

    auto& apvts = processor.apvts;
    thresholdAttachment = std::make_unique<SliderAttachment> (apvts, ParamIDs::threshold, thresholdSlider);
    ratioAttachment     = std::make_unique<SliderAttachment> (apvts, ParamIDs::ratio, ratioSlider);
    mixAttachment       = std::make_unique<SliderAttachment> (apvts, ParamIDs::mix, mixSlider);
    modeAttachment      = std::make_unique<ButtonAttachment> (apvts, ParamIDs::mode, modeSwitch);

    setSize (420, 260);
    startTimerHz (15);
}

void XcAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff2b2b2b));

    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (20.0f, juce::Font::bold));
    g.drawFittedText ("xc", getLocalBounds().removeFromTop (36),
                       juce::Justification::centred, 1);
}

void XcAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (16);
    area.removeFromTop (36); // title

    auto knobArea = area.removeFromTop (150);
    const int knobWidth = knobArea.getWidth() / 3;

    auto layoutKnob = [] (juce::Rectangle<int> bounds, juce::Slider& slider, juce::Label& label)
    {
        auto labelArea = bounds.removeFromTop (20);
        label.setBounds (labelArea);
        slider.setBounds (bounds);
    };

    layoutKnob (knobArea.removeFromLeft (knobWidth), thresholdSlider, thresholdLabel);
    layoutKnob (knobArea.removeFromLeft (knobWidth), ratioSlider, ratioLabel);
    layoutKnob (knobArea, mixSlider, mixLabel);

    area.removeFromTop (8);
    auto switchRow = area.removeFromTop (30);
    modeLabel.setBounds (switchRow.removeFromLeft (60));
    modeSwitch.setBounds (switchRow.removeFromLeft (100));

    area.removeFromTop (8);
    gainReductionLabel.setBounds (area.removeFromTop (24));
}

void XcAudioProcessorEditor::timerCallback()
{
    const float gainDb = processor.currentGainDb.load();
    const bool upward = processor.apvts.getRawParameterValue (ParamIDs::mode)->load() > 0.5f;

    juce::String text = upward ? "Gain boost: " : "Gain reduction: ";
    text << juce::String (std::abs (gainDb), 1) << " dB";
    gainReductionLabel.setText (text, juce::dontSendNotification);
}
