#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace legain
{
LeGainAudioProcessor::LeGainAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, stateTypeName, createParameterLayout())
{
    cacheRawParameterPointers();
}

LeGainAudioProcessor::~LeGainAudioProcessor() = default;

void LeGainAudioProcessor::cacheRawParameterPointers()
{
    raw.gainDb = apvts.getRawParameterValue (ParamID::gainDb);
    raw.active = apvts.getRawParameterValue (ParamID::active);
}

dsp::EngineParams LeGainAudioProcessor::readEngineParams() const noexcept
{
    dsp::EngineParams params;
    params.gainDb = raw.gainDb != nullptr ? raw.gainDb->load (std::memory_order_relaxed)
                                          : Params::gainDefaultDb;
    params.engaged = raw.active == nullptr || raw.active->load (std::memory_order_relaxed) >= 0.5f;
    return params;
}

//==============================================================================
void LeGainAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
    engine.setParams (readEngineParams());
    engine.reset();
}

void LeGainAudioProcessor::releaseResources() {}

bool LeGainAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();

    if (output != juce::AudioChannelSet::mono() && output != juce::AudioChannelSet::stereo())
        return false;

    return layouts.getMainInputChannelSet() == output;
}

void LeGainAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                         juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    midiMessages.clear();

    const auto numInputChannels = getTotalNumInputChannels();
    const auto numOutputChannels = getTotalNumOutputChannels();

    for (auto channel = numInputChannels; channel < numOutputChannels; ++channel)
        buffer.clear (channel, 0, buffer.getNumSamples());

    engine.setParams (readEngineParams());
    engine.process (buffer);
}

//==============================================================================
juce::AudioProcessorEditor* LeGainAudioProcessor::createEditor()
{
    return new LeGainAudioProcessorEditor (*this);
}

bool LeGainAudioProcessor::hasEditor() const { return true; }

const juce::String LeGainAudioProcessor::getName() const { return productName; }

bool LeGainAudioProcessor::acceptsMidi() const { return false; }
bool LeGainAudioProcessor::producesMidi() const { return false; }
bool LeGainAudioProcessor::isMidiEffect() const { return false; }
double LeGainAudioProcessor::getTailLengthSeconds() const { return 0.0; }

int LeGainAudioProcessor::getNumPrograms() { return 1; }
int LeGainAudioProcessor::getCurrentProgram() { return 0; }
void LeGainAudioProcessor::setCurrentProgram (int) {}

const juce::String LeGainAudioProcessor::getProgramName (int)
{
    return "LeGain Default";
}

void LeGainAudioProcessor::changeProgramName (int, const juce::String&) {}

//==============================================================================
void LeGainAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (const auto state = apvts.copyState(); state.isValid())
        if (const auto xml = state.createXml())
            copyXmlToBinary (*xml, destData);
}

void LeGainAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (sizeInBytes <= 0 || data == nullptr)
        return;

    if (const auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);

            if (tree.isValid())
                apvts.replaceState (tree);
        }
    }
}

} // namespace legain

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new legain::LeGainAudioProcessor();
}
