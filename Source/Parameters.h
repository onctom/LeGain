#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace legain
{
//==============================================================================
/** Parameter identifiers shared by the processor, editor, DSP and tests. */
namespace ParamID
{
inline constexpr const char* gainDb = "gainDb";
inline constexpr const char* active = "active";

inline constexpr int numParameters = 2;
} // namespace ParamID

//==============================================================================
/** Fixed gain range, defaults and value formatting. */
namespace Params
{
inline constexpr float gainMinDb     = -60.0f;
inline constexpr float gainMaxDb     = 60.0f;
inline constexpr float gainDefaultDb = 0.0f;
inline constexpr float gainIntervalDb = 0.1f;

inline constexpr bool activeDefault = true;

/** Linear -60 ... +60 dB range with 0 dB exactly at the midpoint. */
juce::NormalisableRange<float> makeGainRange();

/** Formats the numeric readout only, e.g. "+12.0", "0.0", "-60.0". */
juce::String formatGainNumber (float gainDb);

/** Formats the host-facing value, e.g. "+12.0 dB". */
juce::String formatGainDb (float gainDb);

/** Formats the bypass state ("Active" or "Bypassed"). */
juce::String formatActive (bool active);

/** Parses a host text value into a clamped gain in decibels. */
float parseGainDb (const juce::String& text) noexcept;

/** Parses text such as "Bypassed", "off" or "0" into the active flag. */
bool parseActive (const juce::String& text) noexcept;

float clampGainDb (float gainDb) noexcept;

/** Converts decibels to a linear amplitude multiplier. */
float gainDbToLinear (float gainDb) noexcept;
} // namespace Params

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
} // namespace legain
