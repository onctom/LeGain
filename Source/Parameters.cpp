#include "Parameters.h"

#include <cmath>
#include <memory>
#include <vector>

namespace legain
{
namespace Params
{
juce::NormalisableRange<float> makeGainRange()
{
    return { gainMinDb, gainMaxDb, gainIntervalDb };
}

juce::String formatGainNumber (float gainDb)
{
    // Quantise the display to the parameter's 0.1 dB step so floating point
    // noise can never print "-0.0".
    const auto rounded = std::round (gainDb * 10.0f) * 0.1f;

    if (std::abs (rounded) < 0.05f)
        return "0.0";

    if (rounded > 0.0f)
        return "+" + juce::String (rounded, 1);

    return juce::String (rounded, 1);
}

juce::String formatGainDb (float gainDb)
{
    return formatGainNumber (gainDb) + " dB";
}

juce::String formatActive (bool active)
{
    return active ? "Active" : "Bypassed";
}

float clampGainDb (float gainDb) noexcept
{
    return juce::jlimit (gainMinDb, gainMaxDb, gainDb);
}

float parseGainDb (const juce::String& text) noexcept
{
    return clampGainDb (text.getFloatValue());
}

bool parseActive (const juce::String& text) noexcept
{
    const auto trimmed = text.trim().toLowerCase();

    if (trimmed.isEmpty())
        return activeDefault;

    if (trimmed == "0" || trimmed == "false" || trimmed == "off"
        || trimmed == "no" || trimmed == "bypassed" || trimmed == "bypass")
        return false;

    return true;
}

float gainDbToLinear (float gainDb) noexcept
{
    return std::pow (10.0f, clampGainDb (gainDb) / 20.0f);
}
} // namespace Params

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> parameters;
    parameters.reserve (static_cast<size_t> (ParamID::numParameters));

    parameters.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamID::gainDb, 1 },
        "Gain",
        Params::makeGainRange(),
        Params::gainDefaultDb,
        juce::AudioParameterFloatAttributes()
            .withLabel ("Gain")
            .withCategory (juce::AudioProcessorParameter::genericParameter)
            .withStringFromValueFunction ([] (float value, int)
            {
                return Params::formatGainDb (value);
            })
            .withValueFromStringFunction ([] (const juce::String& text)
            {
                return Params::parseGainDb (text);
            })));

    parameters.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParamID::active, 1 },
        "Active",
        Params::activeDefault,
        juce::AudioParameterBoolAttributes()
            .withLabel ("Active")
            .withStringFromValueFunction ([] (bool value, int)
            {
                return Params::formatActive (value);
            })
            .withValueFromStringFunction ([] (const juce::String& text)
            {
                return Params::parseActive (text);
            })));

    return { parameters.begin(), parameters.end() };
}
} // namespace legain
