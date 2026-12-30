#pragma once

#include "PluginProcessor.h"
#include "ui/MainPanel.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace legain
{
//==============================================================================
/**
    Resizable editor hosting the 1024 x 1024 LeGain panel.

    The editor opens in reduced size mode at 512 x 512 and can be resized from
    384 x 384 up to 1024 x 1024 with a locked 1:1 aspect ratio.  The panel is
    laid out once in artwork coordinates and uniformly scaled, keeping the knob,
    lamp, readout and branding aligned with the photographed artwork.
*/
class LeGainAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit LeGainAudioProcessorEditor (LeGainAudioProcessor& processorToControl);
    ~LeGainAudioProcessorEditor() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

    ui::MainPanel& getMainPanel() noexcept { return mainPanel; }
    const ui::MainPanel& getMainPanel() const noexcept { return mainPanel; }

private:
    LeGainAudioProcessor& processorRef;
    ui::MainPanel mainPanel;
    juce::TooltipWindow tooltipWindow;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LeGainAudioProcessorEditor)
};
} // namespace legain
