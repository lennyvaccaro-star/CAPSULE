#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace capsule;

juce::AudioProcessorValueTreeState::ParameterLayout CapsuleProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    StringArray sources, targets;
    for (int i = 0; i < kNumSources; ++i) sources.add (kSources[i].name);
    for (int i = 0; i < kNumTargets; ++i) targets.add (kTargets[i].name);

    auto cm = [] (float v, int) { return String (v < 10 ? v : std::round (v), v < 10 ? 1 : 0) + " cm"; };
    NormalisableRange<float> distRange (1.0f, 100.0f);
    distRange.setSkewForCentre (15.0f);

    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "source", 1 }, "My Mic", sources, 0));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "target", 1 }, "Target Mic", targets, 0));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "pattern", 1 }, "Pattern", StringArray { "cardio", "omni", "fig-8" }, 0));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "pro", 1 }, "Distance Pro Mode", false));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "distance", 1 }, "Distance", distRange, 15.0f,
                 AudioParameterFloatAttributes().withStringFromValueFunction (cm)));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "yourDist", 1 }, "Your Distance", distRange, 15.0f,
                 AudioParameterFloatAttributes().withStringFromValueFunction (cm)));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "micDist", 1 }, "Mic Distance", distRange, 15.0f,
                 AudioParameterFloatAttributes().withStringFromValueFunction (cm)));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "preamp", 1 }, "Preamp", StringArray { "clean", "tube", "brit", "US" }, 0));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "drive", 1 }, "Drive", NormalisableRange<float> (0.0f, 10.0f, 0.01f), 3.0f,
                 AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 1); })));
    NormalisableRange<float> lcRange (20.0f, 300.0f);
    lcRange.setSkewForCentre (80.0f);
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "lowcut", 1 }, "Low Cut", lcRange, 20.0f,
                 AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return v <= 21.0f ? String ("off") : String (juce::roundToInt (v)) + " Hz"; })));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "output", 1 }, "Output", NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f,
                 AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return (v > 0.04f ? "+" : "") + String (v, 1) + " dB"; })));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "ab", 1 }, "A/B (B = raw mic)", false));
    return { p.begin(), p.end() };
}

CapsuleProcessor::CapsuleProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "CAPSULE", createLayout())
{
    pSource = apvts.getRawParameterValue ("source");
    pTarget = apvts.getRawParameterValue ("target");
    pPattern = apvts.getRawParameterValue ("pattern");
    pPro = apvts.getRawParameterValue ("pro");
    pDist = apvts.getRawParameterValue ("distance");
    pYour = apvts.getRawParameterValue ("yourDist");
    pMic = apvts.getRawParameterValue ("micDist");
    pPreamp = apvts.getRawParameterValue ("preamp");
    pDrive = apvts.getRawParameterValue ("drive");
    pLowcut = apvts.getRawParameterValue ("lowcut");
    pOut = apvts.getRawParameterValue ("output");
    pAB = apvts.getRawParameterValue ("ab");
}

Settings CapsuleProcessor::readSettings() const
{
    Settings s;
    s.source = juce::jlimit (0, kNumSources - 1, (int) pSource->load());
    s.target = juce::jlimit (0, kNumTargets - 1, (int) pTarget->load());
    s.pattern = juce::jlimit (0, 2, (int) pPattern->load());
    s.pro = pPro->load() > 0.5f;
    s.distCm = pDist->load(); s.yourCm = pYour->load(); s.micCm = pMic->load();
    s.preamp = juce::jlimit (0, 3, (int) pPreamp->load());
    s.drive = pDrive->load();
    s.lowcutHz = pLowcut->load();
    s.outDb = pOut->load();
    s.b = pAB->load() > 0.5f;
    return s;
}

void CapsuleProcessor::prepareToPlay (double sampleRate, int)
{
    sampleRateForDisplay = sampleRate;
    engine.prepare (sampleRate, juce::jmax (getTotalNumInputChannels(), getTotalNumOutputChannels()));
    setLatencySamples (0); // aucune latence
}

bool CapsuleProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    return layouts.getMainInputChannelSet() == out;
}

void CapsuleProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    for (int c = getTotalNumInputChannels(); c < getTotalNumOutputChannels(); ++c)
        buffer.clear (c, 0, buffer.getNumSamples());

    engine.setSettings (readSettings());
    engine.process (buffer.getArrayOfWritePointers(), buffer.getNumChannels(), buffer.getNumSamples());
}

void CapsuleProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, dest);
}

void CapsuleProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* CapsuleProcessor::createEditor() { return new CapsuleEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new CapsuleProcessor(); }
