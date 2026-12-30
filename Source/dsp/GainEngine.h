#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

namespace legain::dsp
{
//==============================================================================
/** Parameters consumed by the audio engine for one block. */
struct EngineParams
{
    float gainDb = 0.0f;
    bool engaged = true;
};

//==============================================================================
/**
    Stereo-linked gain stage with click-free parameter and bypass smoothing.

    The gain is smoothed in the decibel domain (20 ms) so host automation and
    knob drags never produce zipper noise.  Bypass cross-fades between the
    gained signal and the untouched dry signal over 6 ms; once the fade has
    completed, bypass is bit-exact dry passthrough.
*/
class GainEngine
{
public:
    GainEngine() = default;

    /** Prepares the smoothers for a sample rate. Call reset() after setParams(). */
    void prepare (double sampleRate, int maximumBlockSize);

    /** Snaps all smoothers to their current targets (used at start-up). */
    void reset() noexcept;

    /** Updates the targets for the next processed block. */
    void setParams (const EngineParams& newParams) noexcept;

    /** Applies linked gain, in place, to every channel of the buffer. */
    void process (juce::AudioBuffer<float>& buffer) noexcept;

    bool isEngaged() const noexcept { return engaged; }
    float getTargetGainDb() const noexcept { return targetGainDb; }

    float getCurrentGainDb() const noexcept { return gainDb.getCurrentValue(); }
    float getCurrentWetMix() const noexcept { return wetMix.getCurrentValue(); }

private:
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> gainDb;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> wetMix;

    float targetGainDb = 0.0f;
    bool engaged = true;
    bool prepared = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GainEngine)
};
} // namespace legain::dsp
