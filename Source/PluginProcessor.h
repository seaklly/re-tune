#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PitchEngine.h"

class ReTuneProcessor : public juce::AudioProcessor
{
public:
    ReTuneProcessor();
    ~ReTuneProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return false; }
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

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::AudioProcessorValueTreeState apvts;
    retune::PitchEngine engine;

private:
    std::atomic<float>* pKey      = nullptr;
    std::atomic<float>* pScale    = nullptr;
    std::atomic<float>* pRetune   = nullptr;
    std::atomic<float>* pHumanize = nullptr;
    std::atomic<float>* pShift    = nullptr;
    std::atomic<float>* pFine     = nullptr;
    std::atomic<float>* pMix      = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReTuneProcessor)
};
