#include "PluginProcessor.h"
#include "PluginEditor.h"

FETCompAudioProcessor::FETCompAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout FETCompAudioProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "input", 1 },  "Input",
                 NormalisableRange<float> (0.0f, 40.0f, 0.1f), 12.0f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "output", 1 }, "Output",
                 NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "attack", 1 }, "Attack",
                 NormalisableRange<float> (1.0f, 7.0f, 0.01f), 3.0f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "release", 1 }, "Release",
                 NormalisableRange<float> (1.0f, 7.0f, 0.01f), 5.0f));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "ratio", 1 }, "Ratio",
                 StringArray { "4:1", "8:1", "12:1", "20:1", "ALL" }, 0));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "mix", 1 }, "Mix",
                 NormalisableRange<float> (0.0f, 100.0f, 1.0f), 100.0f));

    return { p.begin(), p.end() };
}

void FETCompAudioProcessor::prepareToPlay (double sr, int)
{
    sampleRate = sr;
    grDb = 0.0f;
    inGain.reset (sr, 0.02);
    outGain.reset (sr, 0.02);
    inGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain ((float) *apvts.getRawParameterValue ("input")));
    outGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain ((float) *apvts.getRawParameterValue ("output")));
    for (int i = 0; i < 2; ++i) { dcX[i] = 0.0f; dcY[i] = 0.0f; }
}

bool FETCompAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return out == layouts.getMainInputChannelSet();
}

// FET-style output stage: slightly asymmetric soft clipping (adds even + odd harmonics)
static inline float fetSaturate (float x)
{
    constexpr float bias = 0.08f;
    static const float offset = std::tanh (bias);
    return std::tanh (x + bias) - offset;
}

void FETCompAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numCh = juce::jmin (2, buffer.getNumChannels());
    const int numSamples = buffer.getNumSamples();

    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);

    const float inDb   = *apvts.getRawParameterValue ("input");
    const float outDb  = *apvts.getRawParameterValue ("output");
    const float atk    = *apvts.getRawParameterValue ("attack");
    const float rel    = *apvts.getRawParameterValue ("release");
    const int ratioIdx = (int) *apvts.getRawParameterValue ("ratio");
    const float mix    = *apvts.getRawParameterValue ("mix") * 0.01f;

    const bool allButtons = (ratioIdx == 4);
    static const float ratios[] = { 4.0f, 8.0f, 12.0f, 20.0f, 20.0f };
    const float ratio = ratios[juce::jlimit (0, 4, ratioIdx)];

    // 1176 knobs: fully clockwise (7) = fastest. Attack 800us..20us, Release 1100ms..50ms
    float atkMs = 0.8f  * std::pow (0.02f / 0.8f,   (atk - 1.0f) / 6.0f);
    float relMs = 1100.0f * std::pow (50.0f / 1100.0f, (rel - 1.0f) / 6.0f);
    float extraDrive = 0.0f;
    if (allButtons) { atkMs *= 0.5f; relMs *= 0.6f; extraDrive = 4.0f; }

    const float atkCoef = std::exp (-1.0f / (atkMs * 0.001f * (float) sampleRate));
    const float relCoef = std::exp (-1.0f / (relMs * 0.001f * (float) sampleRate));

    inGain.setTargetValue  (juce::Decibels::decibelsToGain (inDb + extraDrive));
    outGain.setTargetValue (juce::Decibels::decibelsToGain (outDb));

    constexpr float thresholdDb = -20.0f;
    constexpr float kneeDb = 6.0f;
    const float slope = 1.0f - 1.0f / ratio;

    float* data[2] { nullptr, nullptr };
    for (int ch = 0; ch < numCh; ++ch) data[ch] = buffer.getWritePointer (ch);

    for (int s = 0; s < numSamples; ++s)
    {
        const float ig = inGain.getNextValue();
        const float og = outGain.getNextValue();

        float dry[2] { 0.0f, 0.0f };
        float driven[2] { 0.0f, 0.0f };
        float peak = 0.0f;

        for (int ch = 0; ch < numCh; ++ch)
        {
            dry[ch] = data[ch][s];
            driven[ch] = dry[ch] * ig;
            peak = juce::jmax (peak, std::abs (driven[ch]));
        }

        // Gain computer (stereo-linked, soft knee)
        const float levelDb = juce::Decibels::gainToDecibels (peak, -120.0f);
        const float over = levelDb - thresholdDb;
        float targetGr = 0.0f;
        if (over > kneeDb * 0.5f)
            targetGr = over * slope;
        else if (over > -kneeDb * 0.5f)
        {
            const float t = over + kneeDb * 0.5f;
            targetGr = slope * t * t / (2.0f * kneeDb);
        }

        const float coef = (targetGr > grDb) ? atkCoef : relCoef;
        grDb = coef * grDb + (1.0f - coef) * targetGr;

        const float gain = juce::Decibels::decibelsToGain (-grDb);

        for (int ch = 0; ch < numCh; ++ch)
        {
            float wet = fetSaturate (driven[ch] * gain) * og;

            // DC blocker (removes offset from the asymmetric saturation)
            const float y = wet - dcX[ch] + 0.995f * dcY[ch];
            dcX[ch] = wet;
            dcY[ch] = y;

            data[ch][s] = y * mix + dry[ch] * (1.0f - mix);
        }
    }

    grMeterDb.store (grDb);
}

juce::AudioProcessorEditor* FETCompAudioProcessor::createEditor()
{
    return new FETCompEditor (*this);
}

void FETCompAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void FETCompAudioProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new FETCompAudioProcessor();
}
