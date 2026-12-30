#include "ui/MainPanel.h"

#include <cmath>

namespace legain::ui
{
MainPanel::MainPanel (juce::AudioProcessorValueTreeState& state)
    : gainRaw (state.getRawParameterValue (ParamID::gainDb)),
      activeRaw (state.getRawParameterValue (ParamID::active)),
      knob (state),
      led (state)
{
    setOpaque (true);
    setWantsKeyboardFocus (false);
    setName ("LeGain control panel");
    setInterceptsMouseClicks (false, true);

    addAndMakeVisible (knob);
    addAndMakeVisible (led);

    lastGainDb = getDisplayedGainDb();
    lastActive = isEngaged();

    startTimerHz (30);
}

MainPanel::~MainPanel()
{
    stopTimer();
}

float MainPanel::getDisplayedGainDb() const noexcept
{
    return gainRaw != nullptr ? gainRaw->load (std::memory_order_relaxed) : Params::gainDefaultDb;
}

bool MainPanel::isEngaged() const noexcept
{
    return activeRaw == nullptr || activeRaw->load (std::memory_order_relaxed) >= 0.5f;
}

void MainPanel::snapIndicatorsToState()
{
    lastGainDb = getDisplayedGainDb();
    lastActive = isEngaged();
    led.snapToTarget();
    repaint();
}

void MainPanel::timerCallback()
{
    const auto gainDb = getDisplayedGainDb();
    const auto active = isEngaged();

    if (std::abs (gainDb - lastGainDb) > 0.001f || active != lastActive)
    {
        lastGainDb = gainDb;
        lastActive = active;
        repaint (layout::readoutRepaintBounds.getSmallestIntegerContainer());
    }
}

//==============================================================================
void MainPanel::paint (juce::Graphics& g)
{
    g.fillAll (palette::backdrop);

    const auto width = static_cast<float> (getWidth());
    const auto height = static_cast<float> (getHeight());

    const auto& skin = skinImage();

    if (skin.isValid())
    {
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImage (skin, juce::Rectangle<float> (0.0f, 0.0f, width, height),
                     juce::RectanglePlacement::stretchToFit, false);
    }

    const auto gainDb = getDisplayedGainDb();
    const auto active = isEngaged();

    // Live numeric readout in the cleaned spot of the printed centre-scale "0".
    {
        const auto text = Params::formatGainNumber (gainDb);
        const auto font = semiBoldFont (44.0f);
        const auto area = layout::readoutBounds;

        g.setFont (font);
        g.setColour (juce::Colours::black.withAlpha (0.86f));
        g.drawText (text, area.translated (0.0f, 2.2f), juce::Justification::centred, false);
        g.setColour ((active ? palette::ivoryBright : palette::ivoryDim)
                         .withAlpha (active ? 0.97f : 0.58f));
        g.drawText (text, area, juce::Justification::centred, false);
    }

    // oncTom Audio lock-up sitting in the clear strip below the "dB" legend.
    if (const auto& lockup = brandLockupImage(); lockup.isValid())
    {
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImage (lockup, layout::brandLockupBounds, juce::RectanglePlacement::centred, false);
    }
}

void MainPanel::resized()
{
    const auto knobSize = static_cast<int> (layout::knobComponentSize);
    knob.setBounds (static_cast<int> (layout::knobCentre.x) - knobSize / 2,
                    static_cast<int> (layout::knobCentre.y) - knobSize / 2,
                    knobSize, knobSize);

    const auto ledSize = static_cast<int> (layout::ledComponentSize);
    led.setBounds (juce::roundToInt (layout::ledCentre.x) - ledSize / 2,
                   juce::roundToInt (layout::ledCentre.y) - ledSize / 2,
                   ledSize, ledSize);
}
} // namespace legain::ui
