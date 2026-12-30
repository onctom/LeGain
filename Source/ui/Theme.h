#pragma once

#include "Parameters.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace legain::ui
{
//==============================================================================
/** Fixed 1024 x 1024 design canvas matching the supplied panel artwork. */
namespace layout
{
inline constexpr int designWidth  = 1024;
inline constexpr int designHeight = 1024;

/** Opens in reduced size mode at half the artwork size (512 x 512). */
inline constexpr int preferredWidth  = 512;
inline constexpr int preferredHeight = 512;
inline constexpr int minimumWidth    = 384;
inline constexpr int minimumHeight   = 384;
inline constexpr int maximumWidth    = 1024;
inline constexpr int maximumHeight   = 1024;

inline constexpr double aspectRatio = static_cast<double> (designWidth)
                                      / static_cast<double> (designHeight);

//------------------------------------------------------------------------------
/** Rotary control geometry, in artwork coordinates. */
inline constexpr juce::Point<float> knobCentre { 512.0f, 616.0f };
inline constexpr float knobComponentSize = 420.0f;
inline constexpr float knobLocalCentre  = 210.0f;
inline constexpr float knobHitRadius    = 188.0f;

/** Painted radii, local to the 420 x 420 knob component. */
inline constexpr float knobOuterRadius   = 181.0f;
inline constexpr float knobRimRadius     = 179.4f;
inline constexpr float knobLipRadius     = 153.8f;
inline constexpr float knobWellRadius    = 151.0f;
inline constexpr float knobCapMeanRadius = 146.5f;
inline constexpr float knobCapLobeAmp    = 2.8f;
inline constexpr int   knobCapLobes      = 8;
inline constexpr float knobGripRidgeMeanRadius = 138.0f;
inline constexpr float knobGripRidgeAmplitude  = 8.3f;
inline constexpr float knobFaceRadius    = 126.0f;
inline constexpr float knobFaceSeatRadius = 129.4f;
inline constexpr float knobPointerInner  = 17.0f;
inline constexpr float knobPointerOuter  = 124.5f;
inline constexpr float knobPointerWidth  = 13.0f;

/** The dial is marked from 0 degrees (top) to +/-90 degrees (3 and 9 o'clock). */
inline constexpr float knobSweepDegrees = 90.0f;

//------------------------------------------------------------------------------
/** Pilot lamp lens, centred inside the photographed bezel. */
inline constexpr juce::Point<float> ledCentre { 510.0f, 271.0f };
inline constexpr float ledComponentSize = 100.0f;
inline constexpr float ledLocalCentre   = 50.0f;
inline constexpr float ledLensRadius    = 25.0f;

//------------------------------------------------------------------------------
/** Live numeric readout occupying the spot of the printed centre-scale "0". */
inline const juce::Rectangle<float> readoutBounds { 362.0f, 318.0f, 300.0f, 76.0f };
inline const juce::Rectangle<float> readoutRepaintBounds { 352.0f, 308.0f, 320.0f, 96.0f };

/** oncTom lock-up drawn in the clear area below the "dB" legend. */
inline const juce::Rectangle<float> brandLockupBounds { 428.0f, 921.0f, 168.0f, 42.0f };
} // namespace layout

//==============================================================================
/** Warm amber lamp, ivory engraving and dark brushed-steel neutrals. */
namespace palette
{
inline const juce::Colour amber       { 0xffffb552 };
inline const juce::Colour amberBright { 0xffffe6aa };
inline const juce::Colour amberDeep   { 0xffb96312 };
inline const juce::Colour amberHot    { 0xfffff8e2 };
inline const juce::Colour ivory       { 0xfff1e3c6 };
inline const juce::Colour ivoryBright { 0xfffff8e8 };
inline const juce::Colour ivoryDim    { 0xffcdbfa3 };
inline const juce::Colour ink         { 0xff0b0c0c };
inline const juce::Colour backdrop    { 0xff0d0e0e };
inline const juce::Colour brandBlue   { 0xff2f9bff };
} // namespace palette

//==============================================================================
juce::Font mediumFont (float height);
juce::Font semiBoldFont (float height);

/** Point on a circle; degrees are measured clockwise from 12 o'clock. */
juce::Point<float> pointOnCircle (juce::Point<float> centre, float radius,
                                  float degreesFromTop) noexcept;

/** Arc swept clockwise from fromDegreesFromTop to toDegreesFromTop. */
juce::Path makeArcPath (juce::Point<float> centre, float radius,
                        float fromDegreesFromTop, float toDegreesFromTop);

/** Draws a soft radial glow fading to transparent. */
void drawRadialGlow (juce::Graphics& g, juce::Point<float> centre, float radius,
                     juce::Colour colour);

/** Draws an elliptical radial glow (rx, ry radii). */
void drawEllipticalGlow (juce::Graphics& g, juce::Point<float> centre, float rx, float ry,
                         juce::Colour colour);

/** Embedded panel artwork and oncTom brand lock-up. */
const juce::Image& skinImage();
const juce::Image& brandLockupImage();
} // namespace legain::ui
