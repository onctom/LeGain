#include "ui/LedIndicator.h"

#include <cmath>

namespace legain::ui
{
LedIndicator::LedIndicator (juce::AudioProcessorValueTreeState& state)
    : activeRaw (state.getRawParameterValue (ParamID::active))
{
    setInterceptsMouseClicks (false, false);
    setName ("Active indicator");
    setDescription ("Amber lamp glows while LeGain is active and dims when bypassed");
    target = brightness = targetBrightness();
    startTimerHz (60);
}

float LedIndicator::targetBrightness() const noexcept
{
    return activeRaw != nullptr && activeRaw->load (std::memory_order_relaxed) >= 0.5f ? 1.0f : 0.0f;
}

void LedIndicator::snapToTarget()
{
    target = targetBrightness();
    brightness = target;
    repaint();
}

void LedIndicator::timerCallback()
{
    target = targetBrightness();

    if (std::abs (target - brightness) <= 0.0015f)
        return;

    brightness += (target - brightness) * 0.24f;

    if (std::abs (target - brightness) < 0.003f)
        brightness = target;

    repaint();
}

void LedIndicator::paint (juce::Graphics& g)
{
    const auto centre = juce::Point<float> (layout::ledLocalCentre, layout::ledLocalCentre);
    constexpr auto radius = layout::ledLensRadius;
    const auto lit = juce::jlimit (0.0f, 1.0f, brightness);

    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);

    // Warm halo spilling over the brushed panel and the photographed bezel.
    if (lit > 0.005f)
    {
        drawRadialGlow (g, centre.translated (0.0f, 1.0f), 49.0f,
                        palette::amber.withAlpha (0.36f * lit));
        drawRadialGlow (g, centre, 34.0f, palette::amber.withAlpha (0.38f * lit));
    }

    // Dark seat that hides the boundary between lens and bezel.
    g.setColour (juce::Colours::black.withAlpha (0.72f));
    g.drawEllipse (centre.x - radius - 1.0f, centre.y - radius - 1.0f,
                   (radius + 1.0f) * 2.0f, (radius + 1.0f) * 2.0f, 2.4f);

    juce::Path lens;
    lens.addEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

    {
        juce::Graphics::ScopedSaveState clipped (g);
        g.reduceClipRegion (lens);

        // Unlit amber glass. Opaque, so the photographed lit lens is fully covered.
        juce::ColourGradient off (juce::Colour (0xff4a2b0e), centre.x - 11.0f, centre.y - 13.0f,
                                  juce::Colour (0xff090401), centre.x + 12.0f, centre.y + 14.0f,
                                  true);
        off.addColour (0.55, juce::Colour (0xff1d0d03));
        g.setGradientFill (off);
        g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

        drawRadialGlow (g, centre.translated (-2.0f, 2.0f), 23.0f,
                        juce::Colour (0xffb56a20).withAlpha (0.24f));

        if (lit > 0.004f)
        {
            // Saturated amber glow with a hot filament core slightly below centre.
            juce::ColourGradient on (palette::amberHot.withAlpha (0.98f * lit),
                                     centre.x - 1.5f, centre.y + 3.0f,
                                     juce::Colour (0xff7a3406).withAlpha (0.98f * lit),
                                     centre.x + 27.0f, centre.y + 29.0f, true);
            on.addColour (0.26, juce::Colour (0xffffe4a2).withAlpha (lit));
            on.addColour (0.55, juce::Colour (0xfff5ac43).withAlpha (lit));
            on.addColour (0.82, juce::Colour (0xffd1771a).withAlpha (lit));
            g.setGradientFill (on);
            g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

            drawRadialGlow (g, centre.translated (1.0f, 3.0f), 21.0f,
                            juce::Colour (0xfffff1c4).withAlpha (0.62f * lit));
            drawRadialGlow (g, centre.translated (13.0f, 15.0f), 22.0f,
                            juce::Colour (0xff6a2a05).withAlpha (0.45f * lit));
        }

        // Glossy glass reflection in the upper-left, matching the original lamp.
        {
            juce::Path glint;
            glint.addEllipse (-6.8f, -3.7f, 13.6f, 7.4f);
            glint.applyTransform (juce::AffineTransform::rotation (-0.62f)
                                      .translated (centre.x - 7.4f, centre.y - 10.2f));
            g.setColour (juce::Colours::white.withAlpha (0.26f + 0.26f * lit));
            g.fillPath (glint);
        }

        {
            juce::Path catchlight;
            catchlight.addEllipse (centre.x + 6.2f, centre.y + 9.6f, 5.0f, 2.6f);
            g.setColour (juce::Colours::white.withAlpha (0.08f + 0.12f * lit));
            g.fillPath (catchlight);
        }
    }

    // Lens rim and top-left edge highlight.
    g.setColour (juce::Colours::black.withAlpha (0.84f));
    g.drawEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 1.8f);
    g.setColour (palette::amber.withAlpha (0.20f + 0.46f * lit));
    g.strokePath (makeArcPath (centre, radius - 1.4f, -150.0f, -34.0f),
                  juce::PathStrokeType (1.15f, juce::PathStrokeType::curved,
                                        juce::PathStrokeType::rounded));
    g.setColour (juce::Colours::black.withAlpha (0.40f));
    g.strokePath (makeArcPath (centre, radius - 1.5f, 34.0f, 148.0f),
                  juce::PathStrokeType (1.6f, juce::PathStrokeType::curved,
                                        juce::PathStrokeType::rounded));
}
} // namespace legain::ui
