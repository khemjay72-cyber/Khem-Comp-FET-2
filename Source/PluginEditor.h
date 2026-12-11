#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class FETCompEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit FETCompEditor (FETCompAudioProcessor&);
    ~FETCompEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override { repaint (meterBounds); }

    FETCompAudioProcessor& processor;

    juce::Slider sIn, sOut, sAtk, sRel, sMix;
    juce::ComboBox ratioBox;
    juce::Label lIn, lOut, lAtk, lRel, lMix, lRatio;

    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    std::unique_ptr<SliderAtt> aIn, aOut, aAtk, aRel, aMix;
    std::unique_ptr<ComboAtt> aRatio;

    juce::Rectangle<int> meterBounds;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FETCompEditor)
};
