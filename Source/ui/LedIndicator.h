#pragma once

#include "Parameters.h"
#include "ui/Theme.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <atomic>

namespace legain::ui
{
//==============================================================================
/**
    Live amber pilot lamp seated inside the photographed bezel.

    It glows warm while LeGain is active and falls back to a dark, unlit amber
    lens in bypass. Brightness is eased at 60 Hz so toggling feels like a real
    filament lamp rather than a hard on/off pixel switch.
*/
class LedIndicator final : public juce::Component,
                           private juce::Timer
{
public:
    explicit LedIndicator (juce::AudioProcessorValueTreeState& state);

    void paint (juce::Graphics& g) override;

    /** Sets the displayed brightness immediately; used by tests and preview renders. */
    void snapToTarget();

    /** Current displayed brightness (0 = unlit bypass, 1 = fully lit). */
    float getBrightness() const noexcept { return brightness; }

private:
    void timerCallback() override;
    float targetBrightness() const noexcept;

    std::atomic<float>* activeRaw = nullptr;
    float target = 1.0f;
    float brightness = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LedIndicator)
};
} // namespace legain::ui
