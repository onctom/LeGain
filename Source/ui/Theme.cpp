#include "ui/Theme.h"

#include "LeGainAssets.h"

#include <cmath>

namespace legain::ui
{
namespace
{
juce::Typeface::Ptr makeTypeface (const void* data, int size)
{
    if (data == nullptr || size <= 0)
        return {};

    return juce::Typeface::createSystemTypefaceFor (data, static_cast<size_t> (size));
}

const juce::Typeface::Ptr& mediumTypeface()
{
    static const auto typeface = makeTypeface (LeGainAssets::BarlowSemiCondensedMedium_ttf,
                                               LeGainAssets::BarlowSemiCondensedMedium_ttfSize);
    return typeface;
}

const juce::Typeface::Ptr& semiBoldTypeface()
{
    static const auto typeface = makeTypeface (LeGainAssets::BarlowSemiCondensedSemiBold_ttf,
                                               LeGainAssets::BarlowSemiCondensedSemiBold_ttfSize);
    return typeface;
}

juce::Font fontFromTypeface (const juce::Typeface::Ptr& typeface, float height)
{
    if (typeface == nullptr)
        return juce::Font (juce::FontOptions (height));

    return juce::Font (juce::FontOptions (typeface).withHeight (height));
}

juce::Image decodePng (const void* data, int size)
{
    if (data == nullptr || size <= 0)
        return {};

    return juce::ImageFileFormat::loadFrom (data, static_cast<size_t> (size));
}
} // namespace

//==============================================================================
juce::Font mediumFont (float height)
{
    return fontFromTypeface (mediumTypeface(), height);
}

juce::Font semiBoldFont (float height)
{
    return fontFromTypeface (semiBoldTypeface(), height);
}

//==============================================================================
juce::Point<float> pointOnCircle (juce::Point<float> centre, float radius,
                                  float degreesFromTop) noexcept
{
    const auto radians = juce::degreesToRadians (degreesFromTop);
    return { centre.x + radius * std::sin (radians),
             centre.y - radius * std::cos (radians) };
}

juce::Path makeArcPath (juce::Point<float> centre, float radius,
                        float fromDegreesFromTop, float toDegreesFromTop)
{
    juce::Path path;
    const auto sweep = toDegreesFromTop - fromDegreesFromTop;

    if (std::abs (sweep) <= 0.0001f || radius <= 0.0f)
        return path;

    const auto steps = juce::jmax (2, static_cast<int> (std::ceil (std::abs (sweep) / 2.0f)));
    const auto first = pointOnCircle (centre, radius, fromDegreesFromTop);
    path.startNewSubPath (first);

    for (int i = 1; i <= steps; ++i)
    {
        const auto degrees = fromDegreesFromTop + sweep * static_cast<float> (i)
                                                       / static_cast<float> (steps);
        path.lineTo (pointOnCircle (centre, radius, degrees));
    }

    return path;
}

//==============================================================================
void drawRadialGlow (juce::Graphics& g, juce::Point<float> centre, float radius,
                     juce::Colour colour)
{
    if (radius <= 0.0f || colour.getAlpha() == 0)
        return;

    juce::ColourGradient gradient (colour, centre.x, centre.y,
                                   colour.withAlpha (0.0f), centre.x + radius, centre.y, true);
    gradient.addColour (0.35, colour.withMultipliedAlpha (0.62f));
    gradient.addColour (0.68, colour.withMultipliedAlpha (0.20f));
    g.setGradientFill (gradient);
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);
}

void drawEllipticalGlow (juce::Graphics& g, juce::Point<float> centre, float rx, float ry,
                         juce::Colour colour)
{
    if (rx <= 0.0f || ry <= 0.0f || colour.getAlpha() == 0)
        return;

    juce::ColourGradient gradient (colour, centre.x, centre.y,
                                   colour.withAlpha (0.0f), centre.x + rx, centre.y, true);
    gradient.addColour (0.42, colour.withMultipliedAlpha (0.55f));
    gradient.addColour (0.72, colour.withMultipliedAlpha (0.18f));
    g.setGradientFill (gradient);
    g.fillEllipse (centre.x - rx, centre.y - ry, rx * 2.0f, ry * 2.0f);
}

//==============================================================================
const juce::Image& skinImage()
{
    static const auto image = decodePng (LeGainAssets::LeGainPanel_png,
                                         LeGainAssets::LeGainPanel_pngSize);
    return image;
}

const juce::Image& brandLockupImage()
{
    static const auto image = decodePng (LeGainAssets::onctom_lockup_png,
                                         LeGainAssets::onctom_lockup_pngSize);
    return image;
}
} // namespace legain::ui
