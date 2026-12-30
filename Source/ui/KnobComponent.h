#pragma once

#include "Parameters.h"
#include "ui/Theme.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <atomic>
#include <memory>

namespace legain::ui
{
//==============================================================================
/**
    The one and only control: a large machined rotary gain knob.

    - Drag vertically or use the mouse wheel / arrow keys to change gain.
    - Click without dragging to bypass or re-activate the plug-in.
    - Home resets the gain to 0 dB; Space / Return toggles bypass.

    The knob is painted entirely in vectors over the photographed knob, with
    stationary key lighting so only the scalloped grip and ivory pointer turn.
*/
class KnobComponent final : public juce::Slider,
                            private juce::Timer
{
public:
    explicit KnobComponent (juce::AudioProcessorValueTreeState& state);
    ~KnobComponent() override;

    //==========================================================================
    juce::String getTooltip() override;
    void paint (juce::Graphics& g) override;
    void valueChanged() override;
    bool hitTest (int x, int y) override;

    void mouseEnter (const juce::MouseEvent& event) override;
    void mouseExit (const juce::MouseEvent& event) override;
    void mouseDown (const juce::MouseEvent& event) override;
    void mouseDrag (const juce::MouseEvent& event) override;
    void mouseUp (const juce::MouseEvent& event) override;
    void focusGained (FocusChangeType cause) override;
    void focusLost (FocusChangeType cause) override;
    bool keyPressed (const juce::KeyPress& key) override;

    //==========================================================================
    /** True while the plug-in is processing (not bypassed). */
    bool isEngaged() const noexcept;

    /** Current gain in decibels (the slider's plain value). */
    float getGainDb() const noexcept;

    /** Pointer direction in degrees clockwise from 12 o'clock (-90 ... +90). */
    float getPointerAngleDegrees() const noexcept;

    /** Current gain display (read-only helper for the panel). */
    static float gainDbToPointerAngle (float gainDb) noexcept;

    /** True after a click/drag gesture changed the gain (used by tests). */
    bool wasLastGestureADrag() const noexcept { return lastGestureWasDrag; }

private:
    void timerCallback() override;

    void setGainFromUi (float newGainDb);
    void nudgeGain (float deltaDb);
    void toggleActive();
    void updateDescription();

    juce::RangedAudioParameter* gainParameter = nullptr;
    juce::RangedAudioParameter* activeParameter = nullptr;
    std::atomic<float>* activeRaw = nullptr;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;

    bool hovered = false;
    bool lastActiveState = true;

    // Click-versus-drag tracking.
    juce::Point<float> pressPosition;
    double valueAtPress = 0.0;
    bool pressCanToggle = false;
    bool dragExceeded = false;
    bool lastGestureWasDrag = false;

    static constexpr float clickSlopInDesignPixels = 4.5f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KnobComponent)
};
} // namespace legain::ui
