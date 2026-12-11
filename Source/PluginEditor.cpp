#include "PluginEditor.h"

FETCompEditor::FETCompEditor (FETCompAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    auto setupKnob = [this] (juce::Slider& s, juce::Label& l, const juce::String& name)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 18);
        s.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xffe8a33d));
        s.setColour (juce::Slider::thumbColourId, juce::Colour (0xffeeeeee));
        s.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff3a3a3a));
        s.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
        s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        addAndMakeVisible (s);
        l.setText (name, juce::dontSendNotification);
        l.setJustificationType (juce::Justification::centred);
        l.setColour (juce::Label::textColourId, juce::Colour (0xffcccccc));
        l.setFont (juce::FontOptions (14.0f, juce::Font::bold));
        addAndMakeVisible (l);
    };

    setupKnob (sIn,  lIn,  "INPUT");
    setupKnob (sOut, lOut, "OUTPUT");
    setupKnob (sAtk, lAtk, "ATTACK");
    setupKnob (sRel, lRel, "RELEASE");
    setupKnob (sMix, lMix, "MIX");

    sIn.setTextValueSuffix  (" dB");
    sOut.setTextValueSuffix (" dB");
    sMix.setTextValueSuffix (" %");

    ratioBox.addItemList ({ "4:1", "8:1", "12:1", "20:1", "ALL" }, 1);
    addAndMakeVisible (ratioBox);
    lRatio.setText ("RATIO", juce::dontSendNotification);
    lRatio.setJustificationType (juce::Justification::centred);
    lRatio.setColour (juce::Label::textColourId, juce::Colour (0xffcccccc));
    lRatio.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    addAndMakeVisible (lRatio);

    auto& ap = processor.apvts;
    aIn    = std::make_unique<SliderAtt> (ap, "input",   sIn);
    aOut   = std::make_unique<SliderAtt> (ap, "output",  sOut);
    aAtk   = std::make_unique<SliderAtt> (ap, "attack",  sAtk);
    aRel   = std::make_unique<SliderAtt> (ap, "release", sRel);
    aMix   = std::make_unique<SliderAtt> (ap, "mix",     sMix);
    aRatio = std::make_unique<ComboAtt>  (ap, "ratio",   ratioBox);

    setSize (680, 320);
    startTimerHz (30);
}

void FETCompEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1b1b1d));

    g.setColour (juce::Colour (0xff2a2a2d));
    g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (6.0f), 8.0f);

    g.setColour (juce::Colour (0xffe8a33d));
    g.setFont (juce::FontOptions (26.0f, juce::Font::bold));
    g.drawText ("FET COMP 76", 24, 14, 300, 32, juce::Justification::left);

    g.setColour (juce::Colour (0xff888888));
    g.setFont (juce::FontOptions (12.0f));
    g.drawText ("FET-style peak limiting amplifier", 24, 44, 300, 16, juce::Justification::left);

    // GR meter
    const float gr = juce::jlimit (0.0f, 20.0f, processor.grMeterDb.load());
    auto m = meterBounds.toFloat();
    g.setColour (juce::Colour (0xff0e0e0f));
    g.fillRoundedRectangle (m, 4.0f);
    const float w = m.getWidth() * (gr / 20.0f);
    g.setColour (juce::Colour (0xffe8a33d));
    g.fillRoundedRectangle (m.getRight() - w, m.getY(), w, m.getHeight(), 4.0f);
    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText ("GR  " + juce::String (gr, 1) + " dB", meterBounds.reduced (8, 0), juce::Justification::centredLeft);
}

void FETCompEditor::resized()
{
    auto area = getLocalBounds().reduced (20);
    area.removeFromTop (50);

    meterBounds = area.removeFromTop (24).withTrimmedLeft (260);
    meterBounds.setY (22);
    area.removeFromTop (20);

    const int colW = area.getWidth() / 6;
    auto place = [&] (juce::Label& l, juce::Component& c, int col, int height)
    {
        auto cell = juce::Rectangle<int> (area.getX() + col * colW, area.getY(), colW, area.getHeight()).reduced (4);
        l.setBounds (cell.removeFromTop (20));
        c.setBounds (cell.removeFromTop (height));
    };

    place (lIn,  sIn,  0, 150);
    place (lOut, sOut, 1, 150);
    place (lAtk, sAtk, 2, 150);
    place (lRel, sRel, 3, 150);
    place (lMix, sMix, 4, 150);

    auto cell = juce::Rectangle<int> (area.getX() + 5 * colW, area.getY(), colW, area.getHeight()).reduced (4);
    lRatio.setBounds (cell.removeFromTop (20));
    ratioBox.setBounds (cell.removeFromTop (60).withSizeKeepingCentre (colW - 12, 28));
}
