#include "PluginEditor.h"

namespace legain
{
LeGainAudioProcessorEditor::LeGainAudioProcessorEditor (LeGainAudioProcessor& processorToControl)
    : AudioProcessorEditor (&processorToControl),
      processorRef (processorToControl),
      mainPanel (processorToControl.getValueTreeState()),
      tooltipWindow (this, 650)
{
    setOpaque (true);
    setWantsKeyboardFocus (false);
    setName (productName);

    addAndMakeVisible (mainPanel);
    mainPanel.setBounds (0, 0, ui::layout::designWidth, ui::layout::designHeight);

    setResizable (true, false);
    setResizeLimits (ui::layout::minimumWidth, ui::layout::minimumHeight,
                     ui::layout::maximumWidth, ui::layout::maximumHeight);

    if (auto* boundsConstrainer = getConstrainer())
        boundsConstrainer->setFixedAspectRatio (ui::layout::aspectRatio);

    // Open in reduced size mode: half the artwork size (512 x 512).
    setSize (ui::layout::preferredWidth, ui::layout::preferredHeight);
}

LeGainAudioProcessorEditor::~LeGainAudioProcessorEditor() = default;

void LeGainAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (ui::palette::backdrop);
}

void LeGainAudioProcessorEditor::resized()
{
    const auto width = static_cast<float> (getWidth());
    const auto height = static_cast<float> (getHeight());
    const auto scale = juce::jmin (width / static_cast<float> (ui::layout::designWidth),
                                   height / static_cast<float> (ui::layout::designHeight));

    const auto offsetX = (width - static_cast<float> (ui::layout::designWidth) * scale) * 0.5f;
    const auto offsetY = (height - static_cast<float> (ui::layout::designHeight) * scale) * 0.5f;

    mainPanel.setBounds (0, 0, ui::layout::designWidth, ui::layout::designHeight);
    mainPanel.setTransform (juce::AffineTransform::scale (scale).translated (offsetX, offsetY));
}
} // namespace legain
