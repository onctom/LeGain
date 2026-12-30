#include "dsp/GainEngine.h"

#include <cmath>

namespace legain::dsp
{
namespace
{
constexpr float gainMinDb = -60.0f;
constexpr float gainMaxDb = 60.0f;
constexpr double gainRampSeconds = 0.020;
constexpr double bypassRampSeconds = 0.006;
} // namespace

void GainEngine::prepare (double newSampleRate, int maximumBlockSize)
{
    juce::ignoreUnused (maximumBlockSize);

    const auto sampleRate = juce::jmax (1.0, newSampleRate);
    gainDb.reset (sampleRate, gainRampSeconds);
    wetMix.reset (sampleRate, bypassRampSeconds);
    prepared = true;

    gainDb.setCurrentAndTargetValue (targetGainDb);
    wetMix.setCurrentAndTargetValue (engaged ? 1.0f : 0.0f);
}

void GainEngine::reset() noexcept
{
    if (! prepared)
        return;

    gainDb.setCurrentAndTargetValue (targetGainDb);
    wetMix.setCurrentAndTargetValue (engaged ? 1.0f : 0.0f);
}

void GainEngine::setParams (const EngineParams& newParams) noexcept
{
    engaged = newParams.engaged;
    targetGainDb = juce::jlimit (gainMinDb, gainMaxDb, newParams.gainDb);

    if (! prepared)
        return;

    // While fully bypassed the gain smoother is inaudible, so keep it parked
    // on the latest target. Activating the stage then fades in the right gain
    // immediately instead of ramping towards it after the fade has begun.
    if (! engaged && ! wetMix.isSmoothing() && wetMix.getCurrentValue() <= 0.0f)
        gainDb.setCurrentAndTargetValue (targetGainDb);
    else
        gainDb.setTargetValue (targetGainDb);

    wetMix.setTargetValue (engaged ? 1.0f : 0.0f);
}

void GainEngine::process (juce::AudioBuffer<float>& buffer) noexcept
{
    const auto numSamples = buffer.getNumSamples();
    const auto numChannels = buffer.getNumChannels();

    if (numSamples <= 0 || numChannels <= 0)
        return;

    // Fully settled bypass leaves the input samples untouched, bit for bit.
    if (! engaged && ! wetMix.isSmoothing() && wetMix.getCurrentValue() <= 0.0f)
    {
        gainDb.setCurrentAndTargetValue (targetGainDb);
        return;
    }

    auto* const* channels = buffer.getArrayOfWritePointers();

    for (int sample = 0; sample < numSamples; ++sample)
    {
        const auto db = gainDb.getNextValue();
        const auto linearGain = std::pow (10.0f, db * 0.05f);
        const auto mix = wetMix.getNextValue();

        const auto factor = mix >= 1.0f ? linearGain
                                        : (mix <= 0.0f ? 1.0f
                                                       : 1.0f + (linearGain - 1.0f) * mix);

        // One shared gain factor keeps left and right perfectly linked.
        for (int channel = 0; channel < numChannels; ++channel)
            channels[channel][sample] *= factor;
    }
}
} // namespace legain::dsp
