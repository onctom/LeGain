#include "ui/KnobComponent.h"

#include <cmath>

namespace legain::ui
{
namespace
{
constexpr float pi = 3.14159265358979323846f;

//==============================================================================
/** Scalloped grip outline. Local 0 degrees is the pointer direction. */
juce::Path makeScallopPath (juce::Point<float> centre, float meanRadius, float amplitude,
                            int lobes, float rotationRadians)
{
    constexpr int steps = 384;
    juce::Path path;

    for (int i = 0; i < steps; ++i)
    {
        const auto theta = 2.0f * pi * static_cast<float> (i) / static_cast<float> (steps);
        const auto localTheta = theta - rotationRadians;
        // Scalloped grip: an inward notch faces the pointer, with a rounded
        // grip lobe between each pair of notches (as on the photographed knob).
        const auto radius = meanRadius - amplitude * std::cos (static_cast<float> (lobes) * localTheta);
        const auto point = pointOnCircle (centre, radius, juce::radiansToDegrees (theta));

        if (i == 0)
            path.startNewSubPath (point);
        else
            path.lineTo (point);
    }

    path.closeSubPath();
    return path;
}

/** A section of the scalloped outer edge, selected by global direction. */
juce::Path makeScallopEdgeArc (juce::Point<float> centre, float meanRadius, float amplitude,
                               int lobes, float rotationRadians, float fromDegreesFromTop,
                               float toDegreesFromTop, float inset)
{
    const auto steps = juce::jmax (4, static_cast<int> (std::ceil (std::abs (toDegreesFromTop
                                                                             - fromDegreesFromTop) / 2.0f)));
    juce::Path path;

    for (int i = 0; i <= steps; ++i)
    {
        const auto degrees = fromDegreesFromTop
                             + (toDegreesFromTop - fromDegreesFromTop)
                                   * static_cast<float> (i) / static_cast<float> (steps);
        const auto theta = juce::degreesToRadians (degrees);
        const auto radius = meanRadius
                            - amplitude * std::cos (static_cast<float> (lobes) * (theta - rotationRadians))
                            - inset;
        const auto point = pointOnCircle (centre, radius, degrees);

        if (i == 0)
            path.startNewSubPath (point);
        else
            path.lineTo (point);
    }

    return path;
}

/** Rounded bar along the pointer axis, from innerRadius to outerRadius. */
juce::Path makePointerPath (juce::Point<float> centre, float width, float innerRadius,
                            float outerRadius, float rotationRadians)
{
    juce::Path path;
    const auto height = outerRadius - innerRadius;
    path.addRoundedRectangle (centre.x - width * 0.5f, centre.y - outerRadius,
                              width, height, width * 0.5f, width * 0.5f);
    path.applyTransform (juce::AffineTransform::rotation (rotationRadians, centre.x, centre.y));
    return path;
}

//==============================================================================
void drawBaseRing (juce::Graphics& g, juce::Point<float> centre)
{
    constexpr auto outerRadius = layout::knobOuterRadius;
    constexpr auto wellRadius = layout::knobWellRadius;
    constexpr auto lipRadius = layout::knobLipRadius;

    // Machined outer flange. Static lighting comes from the upper left.
    {
        juce::ColourGradient body (juce::Colour (0xff73736e), centre.x - 96.0f, centre.y - 112.0f,
                                   juce::Colour (0xff060707), centre.x + 104.0f, centre.y + 124.0f,
                                   false);
        body.addColour (0.17, juce::Colour (0xff555550));
        body.addColour (0.40, juce::Colour (0xff353633));
        body.addColour (0.66, juce::Colour (0xff1d1e1d));
        body.addColour (0.86, juce::Colour (0xff101111));
        g.setGradientFill (body);
        g.fillEllipse (centre.x - outerRadius, centre.y - outerRadius,
                       outerRadius * 2.0f, outerRadius * 2.0f);
    }

    {
        juce::Path outerClip;
        outerClip.addEllipse (centre.x - outerRadius + 0.5f, centre.y - outerRadius + 0.5f,
                              (outerRadius - 0.5f) * 2.0f, (outerRadius - 0.5f) * 2.0f);
        juce::Graphics::ScopedSaveState clipped (g);
        g.reduceClipRegion (outerClip);

        drawRadialGlow (g, { centre.x - 68.0f, centre.y - 78.0f }, 132.0f,
                        juce::Colours::white.withAlpha (0.19f));
        drawRadialGlow (g, { centre.x - 80.0f, centre.y + 74.0f }, 136.0f,
                        juce::Colours::black.withAlpha (0.54f));
        drawRadialGlow (g, { centre.x + 76.0f, centre.y + 88.0f }, 152.0f,
                        juce::Colours::black.withAlpha (0.42f));

        // Fine concentric lathe grooves across the flange.
        auto index = 0;

        for (auto radius = lipRadius + 1.6f; radius < outerRadius - 0.8f; radius += 2.05f, ++index)
        {
            g.setColour ((index % 2 == 0) ? juce::Colours::white.withAlpha (0.036f)
                                          : juce::Colours::black.withAlpha (0.105f));
            g.drawEllipse (centre.x - radius, centre.y - radius,
                           radius * 2.0f, radius * 2.0f, 0.65f);
        }

        // Two polished bevel rings catch the key light on the upper-left.
        for (const auto radius : { lipRadius + 5.0f, lipRadius + 16.4f })
        {
            g.setColour (juce::Colours::white.withAlpha (0.22f));
            g.strokePath (makeArcPath (centre, radius, -152.0f, -26.0f),
                          juce::PathStrokeType (1.25f, juce::PathStrokeType::curved,
                                                juce::PathStrokeType::rounded));
            g.setColour (juce::Colours::black.withAlpha (0.42f));
            g.strokePath (makeArcPath (centre, radius, 32.0f, 150.0f),
                          juce::PathStrokeType (1.7f, juce::PathStrokeType::curved,
                                                juce::PathStrokeType::rounded));
        }
    }

    // Outer contour and rim light.
    g.setColour (juce::Colours::black.withAlpha (0.88f));
    g.drawEllipse (centre.x - outerRadius, centre.y - outerRadius,
                   outerRadius * 2.0f, outerRadius * 2.0f, 2.2f);
    g.setColour (juce::Colours::white.withAlpha (0.34f));
    g.strokePath (makeArcPath (centre, layout::knobRimRadius, -154.0f, -25.0f),
                  juce::PathStrokeType (1.6f, juce::PathStrokeType::curved,
                                        juce::PathStrokeType::rounded));
    g.setColour (juce::Colours::black.withAlpha (0.62f));
    g.strokePath (makeArcPath (centre, layout::knobRimRadius, 32.0f, 150.0f),
                  juce::PathStrokeType (2.2f, juce::PathStrokeType::curved,
                                        juce::PathStrokeType::rounded));

    // Raised inner lip around the recessed well.
    {
        juce::ColourGradient lip (juce::Colour (0xff4c4d49), centre.x - 72.0f, centre.y - 82.0f,
                                  juce::Colour (0xff060707), centre.x + 78.0f, centre.y + 84.0f,
                                  false);
        lip.addColour (0.44, juce::Colour (0xff242524));
        g.setGradientFill (lip);
        g.fillEllipse (centre.x - lipRadius, centre.y - lipRadius,
                       lipRadius * 2.0f, lipRadius * 2.0f);

        g.setColour (juce::Colours::black.withAlpha (0.78f));
        g.drawEllipse (centre.x - lipRadius, centre.y - lipRadius,
                       lipRadius * 2.0f, lipRadius * 2.0f, 1.8f);
        g.setColour (juce::Colours::white.withAlpha (0.21f));
        g.strokePath (makeArcPath (centre, lipRadius - 1.3f, -148.0f, -31.0f),
                      juce::PathStrokeType (1.1f, juce::PathStrokeType::curved,
                                            juce::PathStrokeType::rounded));
        g.setColour (juce::Colours::black.withAlpha (0.70f));
        g.strokePath (makeArcPath (centre, lipRadius - 1.3f, 34.0f, 148.0f),
                      juce::PathStrokeType (1.9f, juce::PathStrokeType::curved,
                                            juce::PathStrokeType::rounded));
    }

    // Deep recessed well that holds the rotating cap.
    {
        juce::ColourGradient well (juce::Colour (0xff181918), centre.x - 38.0f, centre.y - 44.0f,
                                   juce::Colour (0xff010101), centre.x + 44.0f, centre.y + 48.0f,
                                   true);
        g.setGradientFill (well);
        g.fillEllipse (centre.x - wellRadius, centre.y - wellRadius,
                       wellRadius * 2.0f, wellRadius * 2.0f);

        g.setColour (juce::Colours::black.withAlpha (0.88f));
        g.drawEllipse (centre.x - wellRadius, centre.y - wellRadius,
                       wellRadius * 2.0f, wellRadius * 2.0f, 2.2f);
        g.setColour (juce::Colours::black.withAlpha (0.72f));
        g.strokePath (makeArcPath (centre, wellRadius - 1.7f, -152.0f, -28.0f),
                      juce::PathStrokeType (2.6f, juce::PathStrokeType::curved,
                                            juce::PathStrokeType::rounded));
    }
}

//==============================================================================
void drawGrip (juce::Graphics& g, juce::Point<float> centre, float rotationRadians)
{
    const auto mean = layout::knobCapMeanRadius;
    const auto amplitude = layout::knobCapLobeAmp;
    const auto lobes = layout::knobCapLobes;
    const auto ridgeMean = layout::knobGripRidgeMeanRadius;
    const auto ridgeAmplitude = layout::knobGripRidgeAmplitude;

    // Nearly circular outer silhouette with a gentle eight-lobe modulation.
    const auto gripPath = makeScallopPath (centre, mean, amplitude, lobes, rotationRadians);

    // The strongly scalloped inner ridge forms the eight milled finger tabs
    // around the face. The cavity inside the ridge is deeply recessed and dark.
    const auto ridgePath = makeScallopPath (centre, ridgeMean, ridgeAmplitude, lobes,
                                            rotationRadians);

    // Sculpted, dark gunmetal grip ring.
    juce::ColourGradient body (juce::Colour (0xffa3a49e), centre.x - 98.0f, centre.y - 110.0f,
                               juce::Colour (0xff090a0a), centre.x + 100.0f, centre.y + 112.0f,
                               false);
    body.addColour (0.16, juce::Colour (0xff6a6b67));
    body.addColour (0.39, juce::Colour (0xff414340));
    body.addColour (0.64, juce::Colour (0xff242625));
    body.addColour (0.85, juce::Colour (0xff111212));
    g.setGradientFill (body);
    g.fillPath (gripPath);

    {
        juce::Graphics::ScopedSaveState clipped (g);
        g.reduceClipRegion (gripPath);

        // Static key light and lower-right core shadow.
        drawRadialGlow (g, { centre.x - 56.0f, centre.y - 72.0f }, 138.0f,
                        juce::Colours::white.withAlpha (0.20f));
        drawRadialGlow (g, { centre.x + 68.0f, centre.y + 82.0f }, 158.0f,
                        juce::Colours::black.withAlpha (0.45f));

        // Deepest part of the scalloped cavity, where the rotated cap meets the
        // fixed seat. The face is drawn on top of this afterwards.
        {
            juce::ColourGradient recess (juce::Colour (0xff212220), centre.x - 22.0f,
                                         centre.y - 26.0f, juce::Colour (0xff050505),
                                         centre.x + 42.0f, centre.y + 46.0f, true);
            g.setGradientFill (recess);
            g.fillPath (ridgePath);

            drawRadialGlow (g, { centre.x + 34.0f, centre.y + 40.0f }, 94.0f,
                            juce::Colours::black.withAlpha (0.48f));
        }

        // The scalloped ridge: a dark undercut, a bright chamfer on the edge
        // facing the upper-left key light, and a soft secondary catchlight.
        g.setColour (juce::Colours::black.withAlpha (0.66f));
        g.strokePath (ridgePath, juce::PathStrokeType (3.2f, juce::PathStrokeType::curved,
                                                       juce::PathStrokeType::rounded));
        g.setColour (juce::Colours::white.withAlpha (0.44f));
        g.strokePath (makeScallopEdgeArc (centre, ridgeMean, ridgeAmplitude, lobes,
                                          rotationRadians, -156.0f, -22.0f, 1.25f),
                      juce::PathStrokeType (1.75f, juce::PathStrokeType::curved,
                                            juce::PathStrokeType::rounded));
        g.setColour (juce::Colours::white.withAlpha (0.12f));
        g.strokePath (makeScallopEdgeArc (centre, ridgeMean, ridgeAmplitude, lobes,
                                          rotationRadians, 30.0f, 142.0f, 1.25f),
                      juce::PathStrokeType (1.25f, juce::PathStrokeType::curved,
                                            juce::PathStrokeType::rounded));

        // Bright chamfer along the outer edge facing the upper-left key light,
        // and a dark cut on the opposite edge. Both stay stationary as the knob
        // turns, so the light model stays anchored to the panel.
        g.setColour (juce::Colours::white.withAlpha (0.46f));
        g.strokePath (makeScallopEdgeArc (centre, mean, amplitude, lobes, rotationRadians,
                                          -154.0f, -24.0f, 1.8f),
                      juce::PathStrokeType (1.65f, juce::PathStrokeType::curved,
                                            juce::PathStrokeType::rounded));
        g.setColour (juce::Colours::black.withAlpha (0.66f));
        g.strokePath (makeScallopEdgeArc (centre, mean, amplitude, lobes, rotationRadians,
                                          32.0f, 150.0f, 1.6f),
                      juce::PathStrokeType (2.3f, juce::PathStrokeType::curved,
                                            juce::PathStrokeType::rounded));
    }

    g.setColour (juce::Colours::black.withAlpha (0.92f));
    g.strokePath (gripPath, juce::PathStrokeType (1.9f, juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));
}

//==============================================================================
void drawFace (juce::Graphics& g, juce::Point<float> centre)
{
    constexpr auto faceRadius = layout::knobFaceRadius;
    constexpr auto seatRadius = layout::knobFaceSeatRadius;
    const juce::Rectangle<float> faceBounds (centre.x - faceRadius, centre.y - faceRadius,
                                             faceRadius * 2.0f, faceRadius * 2.0f);

    // Recessed seat and contact shadow under the brushed face.
    {
        drawEllipticalGlow (g, centre.translated (1.5f, 3.5f), seatRadius + 2.2f, seatRadius + 1.6f,
                            juce::Colours::black.withAlpha (0.72f));

        juce::ColourGradient seat (juce::Colour (0xff3a3b37), centre.x - 44.0f, centre.y - 48.0f,
                                   juce::Colour (0xff020202), centre.x + 50.0f, centre.y + 54.0f,
                                   false);
        g.setGradientFill (seat);
        g.fillEllipse (centre.x - seatRadius, centre.y - seatRadius,
                       seatRadius * 2.0f, seatRadius * 2.0f);
        g.setColour (juce::Colours::black.withAlpha (0.86f));
        g.drawEllipse (centre.x - seatRadius, centre.y - seatRadius,
                       seatRadius * 2.0f, seatRadius * 2.0f, 1.8f);
        g.setColour (juce::Colours::white.withAlpha (0.18f));
        g.strokePath (makeArcPath (centre, seatRadius - 1.3f, -150.0f, -30.0f),
                      juce::PathStrokeType (1.1f, juce::PathStrokeType::curved,
                                            juce::PathStrokeType::rounded));
    }

    juce::Path facePath;
    facePath.addEllipse (faceBounds);

    {
        juce::Graphics::ScopedSaveState clipped (g);
        g.reduceClipRegion (facePath);

        // Brushed-steel base. Spun metal behaves like a pair of opposing
        // reflectors, so the face carries two soft sheen lobes along the
        // top-left to bottom-right diagonal, with darker quadrants between.
        juce::ColourGradient base (juce::Colour (0xff63625c), centre.x - 92.0f, centre.y - 100.0f,
                                   juce::Colour (0xff191a18), centre.x + 96.0f, centre.y + 104.0f,
                                   false);
        base.addColour (0.20, juce::Colour (0xff565550));
        base.addColour (0.45, juce::Colour (0xff464541));
        base.addColour (0.70, juce::Colour (0xff343432));
        base.addColour (0.90, juce::Colour (0xff242524));
        g.setGradientFill (base);
        g.fillEllipse (faceBounds);

        drawRadialGlow (g, { centre.x + 42.0f, centre.y - 46.0f }, 108.0f,
                        juce::Colours::black.withAlpha (0.56f));
        drawRadialGlow (g, { centre.x - 44.0f, centre.y + 48.0f }, 108.0f,
                        juce::Colours::black.withAlpha (0.58f));
        drawRadialGlow (g, { centre.x - 38.0f, centre.y - 44.0f }, 110.0f,
                        juce::Colours::white.withAlpha (0.09f));
        drawRadialGlow (g, { centre.x + 42.0f, centre.y + 46.0f }, 112.0f,
                        juce::Colours::white.withAlpha (0.22f));

        // Conic spun-metal brushing: fine radial streaks, brightest along the
        // two opposing sheen lobes and darkening toward the side quadrants.
        constexpr int numStreaks = 252;
        const auto highlightAxis = juce::degreesToRadians (-45.0f);

        for (int i = 0; i < numStreaks; ++i)
        {
            const auto fraction = (static_cast<float> (i) + 0.5f) / static_cast<float> (numStreaks);
            const auto hash = std::sin (static_cast<float> (i) * 12.9898f + 4.1414f);
            const auto theta = 2.0f * pi * fraction + hash * 0.008f;
            const auto degrees = juce::radiansToDegrees (theta);

            auto light = 0.5f + 0.5f * std::cos (2.0f * (theta - highlightAxis));
            light = std::pow (juce::jlimit (0.0f, 1.0f, light), 1.35f);
            const auto grain = 0.55f + 0.45f * std::sin (static_cast<float> (i) * 3.731f + 1.7f);

            const auto inner = pointOnCircle (centre, 3.0f, degrees);
            const auto outer = pointOnCircle (centre, faceRadius - 1.0f, degrees);

            if (i % 3 != 0)
                g.setColour (juce::Colours::white.withAlpha (0.008f + 0.060f * light * grain));
            else
                g.setColour (juce::Colours::black.withAlpha (0.022f + 0.040f * (1.0f - light) * grain));

            g.drawLine (inner.x, inner.y, outer.x, outer.y, 0.7f);
        }

        // Fine concentric lathe rings across the spun face.
        auto ringIndex = 0;

        for (auto radius = 3.5f; radius < faceRadius - 1.0f; radius += 1.65f, ++ringIndex)
        {
            g.setColour ((ringIndex % 2 == 0) ? juce::Colours::white.withAlpha (0.026f)
                                              : juce::Colours::black.withAlpha (0.042f));
            g.drawEllipse (centre.x - radius, centre.y - radius,
                           radius * 2.0f, radius * 2.0f, 0.6f);
        }

        // A restrained broad highlight across the upper-left keeps the face
        // reading as a domed, machined disc without flattening the sheen lobes.
        {
            juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.035f),
                                        centre.x - 96.0f, centre.y - 102.0f,
                                        juce::Colours::white.withAlpha (0.0f),
                                        centre.x + 8.0f, centre.y + 24.0f, false);
            g.setGradientFill (sheen);
            g.fillRect (faceBounds);
        }

        drawRadialGlow (g, { centre.x + 10.0f, centre.y + 13.0f }, 17.0f,
                        juce::Colours::white.withAlpha (0.06f));
    }

    // Dark contour, top-left rim light and lower-right occlusion edge.
    g.setColour (juce::Colours::black.withAlpha (0.94f));
    g.strokePath (facePath, juce::PathStrokeType (2.2f));
    g.setColour (juce::Colours::white.withAlpha (0.45f));
    g.strokePath (makeArcPath (centre, faceRadius - 1.7f, -152.0f, -28.0f),
                  juce::PathStrokeType (1.45f, juce::PathStrokeType::curved,
                                        juce::PathStrokeType::rounded));
    g.setColour (juce::Colours::black.withAlpha (0.62f));
    g.strokePath (makeArcPath (centre, faceRadius - 1.7f, 31.0f, 150.0f),
                  juce::PathStrokeType (2.05f, juce::PathStrokeType::curved,
                                        juce::PathStrokeType::rounded));
}

//==============================================================================
void drawPointer (juce::Graphics& g, juce::Point<float> centre, float pointerDegrees,
                  float rotationRadians, bool engaged)
{
    constexpr auto width = layout::knobPointerWidth;
    constexpr auto inner = layout::knobPointerInner;
    constexpr auto outer = layout::knobPointerOuter;

    // Soft cast shadow onto the face.
    {
        auto shadow = makePointerPath (centre, width + 4.4f, inner - 2.2f, outer + 2.4f,
                                       rotationRadians);
        shadow.applyTransform (juce::AffineTransform::translation (1.1f, 2.0f));
        g.setColour (juce::Colours::black.withAlpha (0.24f));
        g.fillPath (shadow);

        auto contact = makePointerPath (centre, width + 2.6f, inner - 1.3f, outer + 1.3f,
                                        rotationRadians);
        contact.applyTransform (juce::AffineTransform::translation (1.9f, 2.9f));
        g.setColour (juce::Colours::black.withAlpha (0.50f));
        g.fillPath (contact);
    }

    // Dark metal bezel around the inlaid pointer.
    auto bezel = makePointerPath (centre, width + 2.8f, inner - 1.4f, outer + 1.4f,
                                  rotationRadians);
    g.setColour (juce::Colour (0xff171613).withAlpha (0.96f));
    g.fillPath (bezel);

    // Ivory inlay, brighter at the tip so it catches the light when rotated.
    auto body = makePointerPath (centre, width, inner, outer, rotationRadians);
    const auto tip = pointOnCircle (centre, outer - 3.0f, pointerDegrees);
    const auto root = pointOnCircle (centre, inner + 3.0f, pointerDegrees);

    juce::ColourGradient ivoryFill (engaged ? juce::Colour (0xfffff8e8) : juce::Colour (0xffe4d7bf),
                                    tip.x, tip.y,
                                    engaged ? juce::Colour (0xffc7b28a) : juce::Colour (0xffb6a487),
                                    root.x, root.y, false);
    ivoryFill.addColour (0.42, engaged ? juce::Colour (0xfff1e1c0) : juce::Colour (0xffd7c8ad));
    ivoryFill.addColour (0.76, engaged ? juce::Colour (0xffd8c59e) : juce::Colour (0xffc0ae90));
    g.setGradientFill (ivoryFill);
    g.fillPath (body);

    // Subtle raised highlight down the middle of the inlay.
    g.setColour (juce::Colours::white.withAlpha (engaged ? 0.26f : 0.12f));
    g.strokePath (makePointerPath (centre, width - 4.2f, inner + 3.2f, outer - 3.2f,
                                   rotationRadians),
                  juce::PathStrokeType (0.8f, juce::PathStrokeType::curved,
                                        juce::PathStrokeType::rounded));
}
} // namespace

//==============================================================================
KnobComponent::KnobComponent (juce::AudioProcessorValueTreeState& state)
{
    setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    setMouseDragSensitivity (360);
    setVelocityBasedMode (false);
    setScrollWheelEnabled (true);
    setSliderSnapsToMousePosition (false);
    setDoubleClickReturnValue (false, 0.0);
    setPopupMenuEnabled (false);
    setWantsKeyboardFocus (true);
    setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
    setName ("Gain");
    setTitle ("Gain");
    setDescription ("Gain knob. Drag up or down to adjust gain from -60 to +60 dB. "
                    "Click without dragging to bypass or activate.");
    setExplicitFocusOrder (1);

    gainParameter = state.getParameter (ParamID::gainDb);
    activeParameter = state.getParameter (ParamID::active);
    activeRaw = state.getRawParameterValue (ParamID::active);
    jassert (gainParameter != nullptr);
    jassert (activeParameter != nullptr);

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        state, ParamID::gainDb, *this);

    lastActiveState = isEngaged();
    startTimerHz (30);
}

KnobComponent::~KnobComponent()
{
    stopTimer();
}

//==============================================================================
bool KnobComponent::isEngaged() const noexcept
{
    return activeRaw == nullptr || activeRaw->load (std::memory_order_relaxed) >= 0.5f;
}

float KnobComponent::getGainDb() const noexcept
{
    return static_cast<float> (getValue());
}

float KnobComponent::gainDbToPointerAngle (float gainDb) noexcept
{
    const auto proportion = juce::jlimit (0.0f, 1.0f,
                                          (Params::clampGainDb (gainDb) - Params::gainMinDb)
                                              / (Params::gainMaxDb - Params::gainMinDb));
    return -layout::knobSweepDegrees + 2.0f * layout::knobSweepDegrees * proportion;
}

float KnobComponent::getPointerAngleDegrees() const noexcept
{
    return gainDbToPointerAngle (getGainDb());
}

juce::String KnobComponent::getTooltip()
{
    const auto gainText = Params::formatGainDb (getGainDb());

    if (isEngaged())
        return "Gain " + gainText + " - drag to adjust, click to bypass, Home resets to 0 dB";

    return "Bypassed - gain " + gainText + " - click to activate, drag to adjust";
}

void KnobComponent::updateDescription()
{
    setDescription (isEngaged()
                        ? "Gain knob, active. Drag up or down to adjust gain from -60 to +60 dB. "
                          "Click without dragging to bypass. Home resets to 0 dB."
                        : "Gain knob, bypassed. Click without dragging to activate. "
                          "Drag up or down to adjust gain from -60 to +60 dB. Home resets to 0 dB.");
}

//==============================================================================
void KnobComponent::valueChanged()
{
    repaint();
}

void KnobComponent::timerCallback()
{
    const auto engagedNow = isEngaged();

    if (engagedNow != lastActiveState)
    {
        lastActiveState = engagedNow;
        updateDescription();
        repaint();
    }
}

bool KnobComponent::hitTest (int x, int y)
{
    const auto dx = static_cast<float> (x) - layout::knobLocalCentre;
    const auto dy = static_cast<float> (y) - layout::knobLocalCentre;
    return dx * dx + dy * dy <= layout::knobHitRadius * layout::knobHitRadius;
}

//==============================================================================
void KnobComponent::mouseEnter (const juce::MouseEvent& event)
{
    juce::Slider::mouseEnter (event);
    hovered = true;
    repaint();
}

void KnobComponent::mouseExit (const juce::MouseEvent& event)
{
    juce::Slider::mouseExit (event);
    hovered = false;
    repaint();
}

void KnobComponent::focusGained (FocusChangeType cause)
{
    juce::Slider::focusGained (cause);
    repaint();
}

void KnobComponent::focusLost (FocusChangeType cause)
{
    juce::Slider::focusLost (cause);
    repaint();
}

void KnobComponent::mouseDown (const juce::MouseEvent& event)
{
    pressPosition = event.position;
    valueAtPress = getValue();
    pressCanToggle = event.mods.isLeftButtonDown() && ! event.mods.isPopupMenu() && isEnabled();
    dragExceeded = false;
    lastGestureWasDrag = false;

    // Let the slider handle focus, mouse capture and drag setup natively.
    juce::Slider::mouseDown (event);
}

void KnobComponent::mouseDrag (const juce::MouseEvent& event)
{
    juce::Slider::mouseDrag (event);

    if (pressCanToggle && event.position.getDistanceFrom (pressPosition) > clickSlopInDesignPixels)
        dragExceeded = true;
}

void KnobComponent::mouseUp (const juce::MouseEvent& event)
{
    juce::Slider::mouseUp (event);

    const auto isClick = pressCanToggle && ! dragExceeded;
    pressCanToggle = false;
    lastGestureWasDrag = dragExceeded;

    if (! isClick)
        return;

    // Remove any sub-slop jitter picked up during the press so a plain click
    // never changes the gain, then toggle the active state.
    if (std::abs (getValue() - valueAtPress) > 1.0e-9)
        setValue (valueAtPress, juce::sendNotificationSync);

    toggleActive();
}

void KnobComponent::toggleActive()
{
    if (activeParameter == nullptr)
        return;

    const auto shouldBeActive = ! isEngaged();

    activeParameter->beginChangeGesture();
    activeParameter->setValueNotifyingHost (shouldBeActive ? 1.0f : 0.0f);
    activeParameter->endChangeGesture();

    lastActiveState = shouldBeActive;
    updateDescription();
    repaint();
}

void KnobComponent::setGainFromUi (float newGainDb)
{
    const auto clamped = Params::clampGainDb (newGainDb);

    if (gainParameter != nullptr)
    {
        gainParameter->beginChangeGesture();
        gainParameter->setValueNotifyingHost (gainParameter->convertTo0to1 (clamped));
        gainParameter->endChangeGesture();
    }
    else
    {
        setValue (clamped, juce::sendNotificationSync);
    }
}

void KnobComponent::nudgeGain (float deltaDb)
{
    const auto current = gainParameter != nullptr
                             ? gainParameter->convertFrom0to1 (gainParameter->getValue())
                             : static_cast<float> (getValue());
    setGainFromUi (current + deltaDb);
}

bool KnobComponent::keyPressed (const juce::KeyPress& key)
{
    const auto code = key.getKeyCode();
    const auto fine = key.getModifiers().isShiftDown();

    if (code == juce::KeyPress::upKey || code == juce::KeyPress::rightKey)
    {
        nudgeGain (fine ? Params::gainIntervalDb : 1.0f);
        return true;
    }

    if (code == juce::KeyPress::downKey || code == juce::KeyPress::leftKey)
    {
        nudgeGain (fine ? -Params::gainIntervalDb : -1.0f);
        return true;
    }

    if (code == juce::KeyPress::pageUpKey)
    {
        nudgeGain (6.0f);
        return true;
    }

    if (code == juce::KeyPress::pageDownKey)
    {
        nudgeGain (-6.0f);
        return true;
    }

    if (code == juce::KeyPress::homeKey)
    {
        setGainFromUi (Params::gainDefaultDb);
        return true;
    }

    if (code == juce::KeyPress::spaceKey || code == juce::KeyPress::returnKey)
    {
        toggleActive();
        return true;
    }

    return juce::Slider::keyPressed (key);
}

//==============================================================================
void KnobComponent::paint (juce::Graphics& g)
{
    const juce::Point<float> centre { layout::knobLocalCentre, layout::knobLocalCentre };
    const auto engaged = isEngaged();
    const auto pointerDegrees = getPointerAngleDegrees();
    const auto rotationRadians = juce::degreesToRadians (pointerDegrees);
    const auto active = hovered || isMouseOverOrDragging() || hasKeyboardFocus (false);

    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);

    // Ambient occlusion on the panel around the base ring.
    drawEllipticalGlow (g, centre.translated (0.0f, 4.0f), 195.0f, 194.0f,
                        juce::Colours::black.withAlpha (0.55f));
    drawEllipticalGlow (g, centre.translated (1.0f, 2.0f), 187.0f, 186.0f,
                        juce::Colours::black.withAlpha (0.50f));

    // Stationary machined flange and recessed well.
    drawBaseRing (g, centre);

    // Moving cap: shadow, scalloped grip, spun face, ivory pointer.
    const auto gripPath = makeScallopPath (centre, layout::knobCapMeanRadius,
                                           layout::knobCapLobeAmp, layout::knobCapLobes,
                                           rotationRadians);
    {
        auto softShadow = makeScallopPath (centre.translated (2.2f, 7.4f),
                                           layout::knobCapMeanRadius + 1.8f,
                                           layout::knobCapLobeAmp, layout::knobCapLobes,
                                           rotationRadians);
        g.setColour (juce::Colours::black.withAlpha (0.26f));
        g.fillPath (softShadow);

        auto contactShadow = gripPath;
        contactShadow.applyTransform (juce::AffineTransform::translation (1.4f, 5.2f));
        g.setColour (juce::Colours::black.withAlpha (0.58f));
        g.fillPath (contactShadow);
    }

    drawGrip (g, centre, rotationRadians);
    drawFace (g, centre);
    drawPointer (g, centre, pointerDegrees, rotationRadians, engaged);

    // Bypass dims the unlit knob as a single physical object.
    if (! engaged)
    {
        juce::Graphics::ScopedSaveState dimmed (g);
        juce::Path outerClip;
        outerClip.addEllipse (centre.x - layout::knobOuterRadius, centre.y - layout::knobOuterRadius,
                              layout::knobOuterRadius * 2.0f, layout::knobOuterRadius * 2.0f);
        g.reduceClipRegion (outerClip);
        g.setColour (juce::Colours::black.withAlpha (0.33f));
        g.fillRect (centre.x - layout::knobOuterRadius, centre.y - layout::knobOuterRadius,
                    layout::knobOuterRadius * 2.0f, layout::knobOuterRadius * 2.0f);
    }

    // Hover / drag / keyboard-focus halo just outside the flange.
    if (active)
    {
        const auto glowColour = engaged ? palette::amber : palette::ivoryDim;

        g.setColour (glowColour.withAlpha (engaged ? 0.16f : 0.07f));
        g.strokePath (makeArcPath (centre, layout::knobOuterRadius + 3.4f, -154.0f, 154.0f),
                      juce::PathStrokeType (6.0f, juce::PathStrokeType::curved,
                                            juce::PathStrokeType::rounded));
        g.setColour (glowColour.withAlpha (engaged ? 0.62f : 0.26f));
        g.strokePath (makeArcPath (centre, layout::knobOuterRadius + 2.6f, -154.0f, -26.0f),
                      juce::PathStrokeType (1.35f, juce::PathStrokeType::curved,
                                            juce::PathStrokeType::rounded));
        g.setColour (glowColour.withAlpha (engaged ? 0.42f : 0.18f));
        g.strokePath (makeArcPath (centre, layout::knobOuterRadius + 2.6f, 154.0f, 26.0f),
                      juce::PathStrokeType (1.35f, juce::PathStrokeType::curved,
                                            juce::PathStrokeType::rounded));
    }
}
} // namespace legain::ui
