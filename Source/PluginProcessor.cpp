#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace ids
{
    static const juce::String key = "key", scale = "scale", retune = "retune", humanize = "humanize",
                              shift = "shift", fine = "fine", mix = "mix";
}

juce::AudioProcessorValueTreeState::ParameterLayout ReTuneProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> params;

    params.push_back (std::make_unique<AudioParameterChoice> (ParameterID { ids::key, 1 }, "Key",
        StringArray { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 0));

    StringArray scales;
    for (int i = 0; i < (int) retune::Scale::NumScales; ++i) scales.add (retune::scaleName (i));
    params.push_back (std::make_unique<AudioParameterChoice> (ParameterID { ids::scale, 1 }, "Scale", scales, 0));

    NormalisableRange<float> retuneRange (0.0f, 400.0f, 1.0f);
    retuneRange.setSkewForCentre (60.0f);
    params.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ids::retune, 1 }, "Retune Speed", retuneRange, 20.0f,
        AudioParameterFloatAttributes().withLabel ("ms")
            .withStringFromValueFunction ([] (float v, int) { return v < 0.5f ? String ("Instant") : String (juce::roundToInt (v)) + " ms"; })));

    params.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ids::humanize, 1 }, "Humanize",
        NormalisableRange<float> (0.0f, 100.0f, 1.0f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("%")
            .withStringFromValueFunction ([] (float v, int) { return String (juce::roundToInt (v)) + "%"; })));

    params.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ids::shift, 1 }, "Shift",
        NormalisableRange<float> (-12.0f, 12.0f, 1.0f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("st")
            .withStringFromValueFunction ([] (float v, int)
            {
                const int s = juce::roundToInt (v);
                return (s > 0 ? "+" : "") + String (s) + " st";
            })));

    params.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ids::fine, 1 }, "Fine",
        NormalisableRange<float> (-100.0f, 100.0f, 1.0f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("ct")
            .withStringFromValueFunction ([] (float v, int)
            {
                const int c = juce::roundToInt (v);
                return (c > 0 ? "+" : "") + String (c) + " ct";
            })));

    params.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ids::mix, 1 }, "Mix",
        NormalisableRange<float> (0.0f, 100.0f, 1.0f), 100.0f,
        AudioParameterFloatAttributes().withLabel ("%")
            .withStringFromValueFunction ([] (float v, int) { return String (juce::roundToInt (v)) + "%"; })));

    return { params.begin(), params.end() };
}

ReTuneProcessor::ReTuneProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ReTune", createLayout())
{
    pKey      = apvts.getRawParameterValue (ids::key);
    pScale    = apvts.getRawParameterValue (ids::scale);
    pRetune   = apvts.getRawParameterValue (ids::retune);
    pHumanize = apvts.getRawParameterValue (ids::humanize);
    pShift    = apvts.getRawParameterValue (ids::shift);
    pFine     = apvts.getRawParameterValue (ids::fine);
    pMix      = apvts.getRawParameterValue (ids::mix);
}

bool ReTuneProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void ReTuneProcessor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate, juce::jmax (1, getTotalNumOutputChannels()));
    setLatencySamples (engine.getLatency());   // Ableton uses this for delay compensation
}

void ReTuneProcessor::reset()
{
    engine.reset();
}

void ReTuneProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numIn  = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    for (int ch = numIn; ch < numOut; ++ch)
        buffer.clear (ch, 0, buffer.getNumSamples());

    retune::EngineParams p;
    p.key        = (int) pKey->load();
    p.scale      = (int) pScale->load();
    p.retuneMs   = pRetune->load();
    p.humanize   = pHumanize->load() / 100.0;
    p.shiftSemis = pShift->load();
    p.fineCents  = pFine->load();
    p.mix        = pMix->load() / 100.0;

    engine.process (buffer.getArrayOfWritePointers(),
                    juce::jmin (numOut, buffer.getNumChannels(), retune::PsolaShifter::maxChannels),
                    buffer.getNumSamples(), p);
}

juce::AudioProcessorEditor* ReTuneProcessor::createEditor()
{
    return new ReTuneEditor (*this);
}

void ReTuneProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void ReTuneProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ReTuneProcessor();
}
