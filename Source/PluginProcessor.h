#pragma once
#include <JuceHeader.h>
#include "CapsuleDSP.h"

class CapsuleProcessor : public juce::AudioProcessor
{
public:
    CapsuleProcessor();
    ~CapsuleProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "CAPSULE"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    capsule::Settings readSettings() const;
    double getCurrentSampleRate() const { return sampleRateForDisplay.load(); }

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

private:
    capsule::Engine engine;
    std::atomic<double> sampleRateForDisplay { 48000.0 };

    std::atomic<float>* pSource; std::atomic<float>* pTarget; std::atomic<float>* pPattern;
    std::atomic<float>* pPro; std::atomic<float>* pDist; std::atomic<float>* pYour; std::atomic<float>* pMic;
    std::atomic<float>* pPreamp; std::atomic<float>* pDrive; std::atomic<float>* pLowcut; std::atomic<float>* pOut;
    std::atomic<float>* pAB;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CapsuleProcessor)
};
