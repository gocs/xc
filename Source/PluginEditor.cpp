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
    : AudioProcessorEditor (&p), audioProcessor (p)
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
    gainReductionLabel.setFont (juce::Font (juce::FontOptions().withHeight (14.0f)));
    addAndMakeVisible (gainReductionLabel);

    auto& apvts = audioProcessor.apvts;
    thresholdAttachment = std::make_unique<SliderAttachment> (apvts, ParamIDs::threshold, thresholdSlider);
    ratioAttachment     = std::make_unique<SliderAttachment> (apvts, ParamIDs::ratio, ratioSlider);
    mixAttachment       = std::make_unique<SliderAttachment> (apvts, ParamIDs::mix, mixSlider);
    modeAttachment      = std::make_unique<ButtonAttachment> (apvts, ParamIDs::mode, modeSwitch);

    visualiser.setBufferSize (256);
    visualiser.setSamplesPerBlock (32);
    visualiser.setColours (juce::Colours::black, juce::Colour (0xff5cd6a0));
    visualiser.setRepaintRate (30);
    addAndMakeVisible (visualiser);

    // Give the processor a raw pointer so it can push post-processing audio
    // into the scope directly from the audio thread. Cleared in the destructor.
    audioProcessor.setVisualiser (&visualiser);

    setSize (420, 380);
    startTimerHz (15);
}

XcAudioProcessorEditor::~XcAudioProcessorEditor()
{
    // Must happen before this component (and the visualiser) is destroyed —
    // the audio thread could otherwise call pushBuffer() on a dangling pointer.
    audioProcessor.setVisualiser (nullptr);
}

void XcAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff2b2b2b));

    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (juce::FontOptions().withHeight (20.0f).withStyle ("Bold")));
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

    area.removeFromTop (8);
    visualiser.setBounds (area.removeFromTop (100));
}

void XcAudioProcessorEditor::timerCallback()
{
    const float gainDb = audioProcessor.currentGainDb.load();
    const bool upward = audioProcessor.apvts.getRawParameterValue (ParamIDs::mode)->load() > 0.5f;

    juce::String text = upward ? "Gain boost: " : "Gain reduction: ";
    text << juce::String (std::abs (gainDb), 1) << " dB";
    gainReductionLabel.setText (text, juce::dontSendNotification);
}
