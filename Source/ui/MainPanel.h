#pragma once

#include "Parameters.h"
#include "ui/KnobComponent.h"
#include "ui/LedIndicator.h"
#include "ui/Theme.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <atomic>

namespace legain::ui
{
//==============================================================================
/**
    Fixed 1024 x 1024 control panel built from the supplied artwork.

    The brushed-metal photograph supplies the enclosure, scale and legends.
    A single vector knob, a live amber lamp, a numeric gain readout in place of
    the printed centre "0", and the oncTom lock-up are drawn over it at fixed
    artwork coordinates.  The whole canvas is scaled as one piece by the editor.
*/
class MainPanel final : public juce::Component,
                        private juce::Timer
{
public:
    explicit MainPanel (juce::AudioProcessorValueTreeState& state);
    ~MainPanel() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

    KnobComponent& getKnob() noexcept { return knob; }
    const KnobComponent& getKnob() const noexcept { return knob; }

    LedIndicator& getLed() noexcept { return led; }
    const LedIndicator& getLed() const noexcept { return led; }

    /** Displays the current gain in decibels. */
    float getDisplayedGainDb() const noexcept;

    /** True while the plug-in is processing. */
    bool isEngaged() const noexcept;

    /** Snaps the lamp brightness to its target (for previews and tests). */
    void snapIndicatorsToState();

private:
    void timerCallback() override;

    std::atomic<float>* gainRaw = nullptr;
    std::atomic<float>* activeRaw = nullptr;

    KnobComponent knob;
    LedIndicator led;

    float lastGainDb = 0.0f;
    bool lastActive = true;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainPanel)
};
} // namespace legain::ui
