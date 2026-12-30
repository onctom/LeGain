#include "Parameters.h"
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "Version.h"

#include <juce_gui_extra/juce_gui_extra.h>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <memory>
#include <vector>

namespace
{
int failures = 0;

#define CHECK_TRUE(expression, message)                                         \
    do                                                                          \
    {                                                                           \
        if (! (expression))                                                     \
        {                                                                       \
            std::cerr << "FAIL: " << message << "  [" #expression "]\n";       \
            ++failures;                                                         \
        }                                                                       \
    } while (false)

//==============================================================================
void setParameter (legain::LeGainAudioProcessor& processor, const char* id, float plainValue)
{
    auto& state = processor.getValueTreeState();

    if (auto* parameter = state.getParameter (id))
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (plainValue));
}

float getParameter (legain::LeGainAudioProcessor& processor, const char* id)
{
    return processor.getValueTreeState().getRawParameterValue (id)->load();
}

void fillConstant (juce::AudioBuffer<float>& buffer, float left, float right)
{
    for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
    {
        if (buffer.getNumChannels() > 0)
            buffer.setSample (0, sample, left);

        if (buffer.getNumChannels() > 1)
            buffer.setSample (1, sample, right);
    }
}

void fillSine (juce::AudioBuffer<float>& buffer, double sampleRate, float frequency,
               float amplitude = 0.5f)
{
    constexpr double twoPi = 6.283185307179586;

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
            buffer.setSample (channel, sample,
                              amplitude * static_cast<float> (std::sin (twoPi * frequency
                                                                        * sample / sampleRate)));
}

void prepare (legain::LeGainAudioProcessor& processor, double sampleRate = 48000.0,
              int blockSize = 512)
{
    processor.setPlayConfigDetails (2, 2, sampleRate, blockSize);
    processor.prepareToPlay (sampleRate, blockSize);
}

//==============================================================================
juce::MouseEvent makeMouseEvent (juce::Component& component, juce::Point<float> position,
                                 juce::Point<float> downPosition, bool buttonDown,
                                 bool wasDragged)
{
    const auto source = juce::Desktop::getInstance().getMainMouseSource();
    const auto now = juce::Time::getCurrentTime();
    const auto modifiers = buttonDown ? juce::ModifierKeys (juce::ModifierKeys::leftButtonModifier)
                                      : juce::ModifierKeys();

    return juce::MouseEvent (source, position, modifiers, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                             &component, &component, now, downPosition, now, 1, wasDragged);
}

void clickKnob (legain::ui::KnobComponent& knob)
{
    const juce::Point<float> centre { 210.0f, 210.0f };

    knob.mouseDown (makeMouseEvent (knob, centre, centre, true, false));
    knob.mouseUp (makeMouseEvent (knob, centre, centre, false, false));
}

void dragKnob (legain::ui::KnobComponent& knob, float distanceY)
{
    const juce::Point<float> start { 210.0f, 210.0f };
    const juce::Point<float> end { 210.0f, 210.0f + distanceY };

    knob.mouseDown (makeMouseEvent (knob, start, start, true, false));
    knob.mouseDrag (makeMouseEvent (knob, end, start, true, true));
    knob.mouseUp (makeMouseEvent (knob, end, start, false, true));
}

std::unique_ptr<legain::LeGainAudioProcessorEditor> createEditor (
    legain::LeGainAudioProcessor& processor)
{
    std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
    return std::unique_ptr<legain::LeGainAudioProcessorEditor> (
        dynamic_cast<legain::LeGainAudioProcessorEditor*> (editor.release()));
}

//==============================================================================
void testParameterMetadata()
{
    legain::LeGainAudioProcessor processor;
    CHECK_TRUE (static_cast<int> (processor.getParameters().size())
                    == legain::ParamID::numParameters,
                "processor exposes the gain and active parameters");

    auto& state = processor.getValueTreeState();
    auto* gain = state.getParameter (legain::ParamID::gainDb);
    auto* active = state.getParameter (legain::ParamID::active);

    CHECK_TRUE (gain != nullptr, "gain parameter exists");
    CHECK_TRUE (active != nullptr, "active parameter exists");

    if (gain != nullptr)
    {
        CHECK_TRUE (gain->getName (100) == "Gain", "gain parameter name");
        CHECK_TRUE (gain->getLabel() == "Gain", "gain parameter label");
        CHECK_TRUE (std::abs (gain->getNormalisableRange().start - (-60.0f)) < 1.0e-5f,
                    "gain range starts at -60 dB");
        CHECK_TRUE (std::abs (gain->getNormalisableRange().end - 60.0f) < 1.0e-5f,
                    "gain range ends at +60 dB");
        CHECK_TRUE (std::abs (gain->getNormalisableRange().interval - 0.1f) < 1.0e-5f,
                    "gain interval is 0.1 dB");
        CHECK_TRUE (gain->getText (gain->convertTo0to1 (0.0f), 32) == "0.0 dB",
                    "0 dB host text");
        CHECK_TRUE (gain->getText (gain->convertTo0to1 (12.0f), 32) == "+12.0 dB",
                    "+12 dB host text");
        CHECK_TRUE (gain->getText (gain->convertTo0to1 (-60.0f), 32) == "-60.0 dB",
                    "-60 dB host text");
    }

    if (active != nullptr)
    {
        CHECK_TRUE (active->getName (100) == "Active", "active parameter name");
        CHECK_TRUE (active->getText (1.0f, 32) == "Active", "active host text");
        CHECK_TRUE (active->getText (0.0f, 32) == "Bypassed", "bypassed host text");
    }

    CHECK_TRUE (legain::Params::formatGainNumber (0.0f) == "0.0", "zero readout");
    CHECK_TRUE (legain::Params::formatGainNumber (-0.04f) == "0.0", "negative zero readout");
    CHECK_TRUE (legain::Params::formatGainNumber (6.0f) == "+6.0", "positive readout");
    CHECK_TRUE (legain::Params::formatGainNumber (-6.0f) == "-6.0", "negative readout");
    CHECK_TRUE (legain::Params::formatGainDb (60.0f) == "+60.0 dB", "maximum host text");
    CHECK_TRUE (std::abs (legain::Params::parseGainDb ("+12.5 dB") - 12.5f) < 1.0e-4f,
                "gain text parsed");
    CHECK_TRUE (std::abs (legain::Params::parseGainDb ("200 dB") - 60.0f) < 1.0e-4f,
                "gain text clamped high");
    CHECK_TRUE (std::abs (legain::Params::parseGainDb ("-200 dB") - (-60.0f)) < 1.0e-4f,
                "gain text clamped low");
    CHECK_TRUE (! legain::Params::parseActive ("Bypassed"), "bypassed text parsed");
    CHECK_TRUE (! legain::Params::parseActive ("off"), "off text parsed");
    CHECK_TRUE (legain::Params::parseActive ("Active"), "active text parsed");
    CHECK_TRUE (std::abs (legain::Params::gainDbToLinear (0.0f) - 1.0f) < 1.0e-6f,
                "0 dB linear gain");
    CHECK_TRUE (std::abs (legain::Params::gainDbToLinear (6.0206f) - 2.0f) < 1.0e-4f,
                "+6 dB linear gain");
}

void testDefaults()
{
    legain::LeGainAudioProcessor processor;
    CHECK_TRUE (std::abs (getParameter (processor, legain::ParamID::gainDb)
                          - legain::Params::gainDefaultDb) < 0.001f,
                "gain defaults to 0 dB");
    CHECK_TRUE (getParameter (processor, legain::ParamID::active) > 0.5f,
                "plug-in is active by default");

    juce::MemoryBlock state;
    processor.getStateInformation (state);
    CHECK_TRUE (state.getSize() > 0, "default state is serialisable");
}

void testBypassIsExactDry()
{
    {
        legain::LeGainAudioProcessor processor;
        setParameter (processor, legain::ParamID::gainDb, 18.0f);
        setParameter (processor, legain::ParamID::active, 0.0f);
        prepare (processor);

        juce::AudioBuffer<float> buffer (2, 2048);
        fillSine (buffer, 48000.0, 440.0f);
        const auto dry = juce::AudioBuffer<float> (buffer);
        juce::MidiBuffer midi;
        processor.processBlock (buffer, midi);

        CHECK_TRUE (buffer.getMagnitude (0, buffer.getNumSamples()) > 0.0f,
                    "bypassed signal is not silent");

        for (int channel = 0; channel < 2; ++channel)
            for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
                CHECK_TRUE (juce::exactlyEqual (buffer.getSample (channel, sample),
                                                dry.getSample (channel, sample)),
                            "bypass leaves every sample bit-exact");
    }

    {
        legain::LeGainAudioProcessor processor;
        prepare (processor);
        setParameter (processor, legain::ParamID::gainDb, 12.0f);

        juce::AudioBuffer<float> buffer (2, 2048);
        fillSine (buffer, 48000.0, 440.0f);
        juce::MidiBuffer midi;

        // Settle the gain, then bypass mid-stream. The 6 ms fade must land
        // on an exactly dry signal.
        processor.processBlock (buffer, midi);
        setParameter (processor, legain::ParamID::active, 0.0f);

        juce::AudioBuffer<float> fadeBlock (2, 1024);
        fillSine (fadeBlock, 48000.0, 440.0f);
        processor.processBlock (fadeBlock, midi);

        juce::AudioBuffer<float> afterBypass (2, 1024);
        fillSine (afterBypass, 48000.0, 440.0f);
        const auto dry = juce::AudioBuffer<float> (afterBypass);
        processor.processBlock (afterBypass, midi);

        for (int channel = 0; channel < 2; ++channel)
            for (int sample = 0; sample < afterBypass.getNumSamples(); ++sample)
                CHECK_TRUE (juce::exactlyEqual (afterBypass.getSample (channel, sample),
                                                dry.getSample (channel, sample)),
                            "settled bypass is bit-exact dry");
    }
}

void testGainAccuracy()
{
    struct Case
    {
        float gainDb;
        float inputLeft;
        float inputRight;
    };

    const Case cases[] = {
        { -60.0f, 0.9f, -0.45f },
        { -12.0f, 0.5f, 0.25f },
        { 0.0f, 0.5f, -0.25f },
        { 12.0f, 0.1f, -0.05f },
        { 60.0f, 0.001f, -0.0005f },
    };

    for (const auto& testCase : cases)
    {
        legain::LeGainAudioProcessor processor;
        prepare (processor);
        setParameter (processor, legain::ParamID::gainDb, testCase.gainDb);

        juce::MidiBuffer midi;

        // Let the 20 ms dB-domain gain ramp settle completely.
        juce::AudioBuffer<float> warmup (2, 2048);
        warmup.clear();
        processor.processBlock (warmup, midi);

        juce::AudioBuffer<float> buffer (2, 256);
        fillConstant (buffer, testCase.inputLeft, testCase.inputRight);
        processor.processBlock (buffer, midi);

        const auto expectedFactor = std::pow (10.0f, testCase.gainDb / 20.0f);

        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
        {
            const auto expectedLeft = testCase.inputLeft * expectedFactor;
            const auto expectedRight = testCase.inputRight * expectedFactor;
            CHECK_TRUE (std::abs (buffer.getSample (0, sample) - expectedLeft)
                            <= std::max (1.0e-6f, std::abs (expectedLeft) * 2.0e-5f),
                        "left channel gain matches the dB target");
            CHECK_TRUE (std::abs (buffer.getSample (1, sample) - expectedRight)
                            <= std::max (1.0e-6f, std::abs (expectedRight) * 2.0e-5f),
                        "right channel gain matches the dB target");
        }
    }
}

void testStereoLinking()
{
    legain::LeGainAudioProcessor processor;
    prepare (processor);
    setParameter (processor, legain::ParamID::gainDb, 6.0f);

    juce::MidiBuffer midi;
    juce::AudioBuffer<float> warmup (2, 2048);
    warmup.clear();
    processor.processBlock (warmup, midi);

    juce::AudioBuffer<float> buffer (2, 128);
    fillConstant (buffer, 0.25f, -0.75f);
    processor.processBlock (buffer, midi);

    const auto left = buffer.getSample (0, 0);
    const auto right = buffer.getSample (1, 0);
    const auto expectedFactor = std::pow (10.0f, 6.0f / 20.0f);

    CHECK_TRUE (std::abs (left - 0.25f * expectedFactor) < 1.0e-4f,
                "left channel receives the +6 dB factor");
    CHECK_TRUE (std::abs (right + 0.75f * expectedFactor) < 1.0e-4f,
                "right channel receives the +6 dB factor");
    CHECK_TRUE (std::abs (right / left - (-3.0f)) < 0.001f,
                "one shared gain keeps the stereo image linked");

    // Cross-check that no independent per-channel gain creep exists.
    for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
    {
        const auto ratio = buffer.getSample (0, sample) / 0.25f;
        CHECK_TRUE (std::abs (buffer.getSample (1, sample) + 0.75f * ratio) < 1.0e-5f,
                    "stereo channels receive identical gain at every sample");
    }
}

void testGainSmoothingIsClickFree()
{
    legain::LeGainAudioProcessor processor;
    prepare (processor);

    juce::MidiBuffer midi;
    setParameter (processor, legain::ParamID::gainDb, 60.0f);

    constexpr float input = 0.001f;
    constexpr int numSamples = 1400;
    juce::AudioBuffer<float> buffer (2, numSamples);
    fillConstant (buffer, input, input);
    processor.processBlock (buffer, midi);

    // A 60 dB jump must not appear as an instantaneous step.
    CHECK_TRUE (std::abs (buffer.getSample (0, 0) - input) < input * 0.01f,
                "first sample after a +60 dB jump is still near unity gain");

    auto maxStep = 0.0f;

    for (int sample = 1; sample < numSamples; ++sample)
        maxStep = juce::jmax (maxStep, std::abs (buffer.getSample (0, sample)
                                                 - buffer.getSample (0, sample - 1)));

    CHECK_TRUE (maxStep < 0.02f, "gain ramp has no abrupt click-sized step");

    for (int sample = 0; sample < numSamples; ++sample)
        CHECK_TRUE (buffer.getSample (0, sample) >= buffer.getSample (0, sample - (sample > 0 ? 1 : 0)) - 1.0e-7f,
                    "gain ramp rises monotonically");

    // 20 ms at 48 kHz is 960 samples; by 1400 the stage must be settled.
    const auto settled = buffer.getSample (0, numSamples - 1);
    CHECK_TRUE (std::abs (settled - 1.0f) < 0.01f, "+60 dB ramp reaches full gain in 20 ms");

    // Bypass must also cross-fade rather than cut.
    setParameter (processor, legain::ParamID::active, 0.0f);

    juce::AudioBuffer<float> fade (2, 600);
    fillConstant (fade, input, input);
    processor.processBlock (fade, midi);

    CHECK_TRUE (fade.getSample (0, 0) > 0.95f, "bypass fade starts near the active level");
    CHECK_TRUE (std::abs (fade.getSample (0, fade.getNumSamples() - 1) - input) < 1.0e-7f,
                "bypass fade settles on the exact dry level");

    for (int sample = 1; sample < fade.getNumSamples(); ++sample)
        CHECK_TRUE (fade.getSample (0, sample) <= fade.getSample (0, sample - 1) + 1.0e-7f,
                    "bypass cross-fade falls monotonically");

    // Changing gain while bypassed must not leak an audible ramp later.
    setParameter (processor, legain::ParamID::gainDb, -60.0f);
    juce::AudioBuffer<float> silent (2, 128);
    silent.clear();
    processor.processBlock (silent, midi);

    setParameter (processor, legain::ParamID::active, 1.0f);
    juce::AudioBuffer<float> reactivate (2, 600);
    fillConstant (reactivate, 1.0f, 1.0f);
    processor.processBlock (reactivate, midi);

    // Fade-in is 6 ms (288 samples), then -60 dB (0.001x) is already current.
    CHECK_TRUE (std::abs (reactivate.getSample (0, 599) - 0.001f) < 1.0e-4f,
                "gain changed during bypass is applied when reactivated");
}

void testExtremeSettingsStayStable()
{
    legain::LeGainAudioProcessor processor;
    prepare (processor, 192000.0, 1024);

    juce::MidiBuffer midi;
    bool finite = true;
    auto peak = 0.0f;

    const float gains[] = { 60.0f, -60.0f, 0.0f, 48.0f, -48.0f };

    for (const auto gain : gains)
    {
        setParameter (processor, legain::ParamID::gainDb, gain);
        setParameter (processor, legain::ParamID::active, 1.0f);

        for (int block = 0; block < 12; ++block)
        {
            juce::AudioBuffer<float> buffer (2, 1024);
            fillSine (buffer, 192000.0, 997.0f, 0.0008f);
            processor.processBlock (buffer, midi);

            for (int channel = 0; channel < 2; ++channel)
                for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
                {
                    const auto value = buffer.getSample (channel, sample);
                    finite = finite && std::isfinite (value);
                    peak = juce::jmax (peak, std::abs (value));
                }
        }
    }

    CHECK_TRUE (finite, "extreme gain changes produce only finite output");
    CHECK_TRUE (peak < 2.0f, "extreme gain changes remain bounded for small inputs");
}

void testStateRoundTrip()
{
    legain::LeGainAudioProcessor first;
    setParameter (first, legain::ParamID::gainDb, -14.3f);
    setParameter (first, legain::ParamID::active, 0.0f);

    juce::MemoryBlock state;
    first.getStateInformation (state);

    legain::LeGainAudioProcessor second;
    second.setStateInformation (state.getData(), static_cast<int> (state.getSize()));

    CHECK_TRUE (std::abs (getParameter (second, legain::ParamID::gainDb) - (-14.3f)) < 0.06f,
                "gain state restored");
    CHECK_TRUE (getParameter (second, legain::ParamID::active) < 0.5f,
                "bypass state restored");

    // Invalid state must be ignored safely.
    const auto byte = 0x7f;
    second.setStateInformation (&byte, 1);
    CHECK_TRUE (std::abs (getParameter (second, legain::ParamID::gainDb) - (-14.3f)) < 0.06f,
                "invalid state does not corrupt gain");
    CHECK_TRUE (getParameter (second, legain::ParamID::active) < 0.5f,
                "invalid state does not corrupt bypass flag");
}

void testEditorGeometryAndAssets()
{
    legain::LeGainAudioProcessor processor;
    prepare (processor);
    auto editor = createEditor (processor);
    CHECK_TRUE (editor != nullptr, "editor is created");

    if (editor == nullptr)
        return;

    CHECK_TRUE (editor->getWidth() == legain::ui::layout::preferredWidth,
                "editor opens at the reduced 512 px width");
    CHECK_TRUE (editor->getHeight() == legain::ui::layout::preferredHeight,
                "editor opens at the reduced 512 px height");

    auto& panel = editor->getMainPanel();
    CHECK_TRUE (panel.getWidth() == legain::ui::layout::designWidth,
                "panel uses the 1024 px design canvas width");
    CHECK_TRUE (panel.getHeight() == legain::ui::layout::designHeight,
                "panel uses the 1024 px design canvas height");

    auto& knob = panel.getKnob();
    const auto knobCentre = knob.getBounds().getCentre();
    CHECK_TRUE (std::abs (static_cast<float> (knobCentre.x)
                          - legain::ui::layout::knobCentre.x) <= 1.0f,
                "knob is centred on the photographed knob horizontally");
    CHECK_TRUE (std::abs (static_cast<float> (knobCentre.y)
                          - legain::ui::layout::knobCentre.y) <= 1.0f,
                "knob is centred on the photographed knob vertically");
    CHECK_TRUE (knob.getBounds().getWidth() == knob.getBounds().getHeight(),
                "knob component is square");

    auto& led = panel.getLed();
    CHECK_TRUE (std::abs (static_cast<float> (led.getBounds().getCentreX())
                          - legain::ui::layout::ledCentre.x) <= 1.0f,
                "lamp is centred in the photographed bezel horizontally");
    CHECK_TRUE (std::abs (static_cast<float> (led.getBounds().getCentreY())
                          - legain::ui::layout::ledCentre.y) <= 1.0f,
                "lamp is centred in the photographed bezel vertically");

    CHECK_TRUE (legain::ui::skinImage().isValid(), "embedded panel artwork decodes");
    CHECK_TRUE (legain::ui::brandLockupImage().isValid(), "embedded oncTom lock-up decodes");
    CHECK_TRUE (legain::ui::skinImage().getWidth() == 1024
                    && legain::ui::skinImage().getHeight() == 1024,
                "embedded panel artwork is 1024 x 1024");
    CHECK_TRUE (legain::ui::brandLockupImage().getWidth() > 0,
                "brand lock-up has pixels");

    // Constrainer enforces the square aspect ratio and size limits.
    if (auto* constrainer = editor->getConstrainer())
    {
        constrainer->setBoundsForComponent (editor.get(),
                                            juce::Rectangle<int> (0, 0, 700, 500),
                                            false, false, false, false);

        CHECK_TRUE (editor->getWidth() == editor->getHeight(),
                    "aspect constrainer keeps the editor square");
        CHECK_TRUE (editor->getWidth() >= legain::ui::layout::minimumWidth
                        && editor->getWidth() <= legain::ui::layout::maximumWidth,
                    "aspect constrainer respects the size limits");
    }

    // Resizing the host window scales the design canvas uniformly.
    editor->setSize (768, 768);
    CHECK_TRUE (editor->getWidth() == 768 && editor->getHeight() == 768,
                "editor accepts larger square sizes");
    auto mappedX = 100.0f;
    auto mappedY = 0.0f;
    panel.getTransform().transformPoint (mappedX, mappedY);
    auto mappedX2 = 0.0f;
    auto mappedY2 = 100.0f;
    panel.getTransform().transformPoint (mappedX2, mappedY2);
    CHECK_TRUE (std::abs (mappedX - 75.0f) < 0.01f
                    && std::abs (mappedY2 - 75.0f) < 0.01f,
                "design canvas scales uniformly with the editor");
}

void testKnobClickAndDragGestures()
{
    legain::LeGainAudioProcessor processor;
    prepare (processor);
    setParameter (processor, legain::ParamID::gainDb, 6.0f);
    setParameter (processor, legain::ParamID::active, 1.0f);

    auto editor = createEditor (processor);
    CHECK_TRUE (editor != nullptr, "editor created for gesture tests");

    if (editor == nullptr)
        return;

    auto& panel = editor->getMainPanel();
    auto& knob = panel.getKnob();
    panel.snapIndicatorsToState();

    CHECK_TRUE (knob.isEngaged(), "knob starts engaged");
    CHECK_TRUE (panel.getLed().isVisible(), "lamp is visible");
    CHECK_TRUE (panel.isEngaged(), "panel starts engaged");
    CHECK_TRUE (std::abs (knob.getPointerAngleDegrees() - 9.0f) < 0.01f,
                "+6 dB points 9 degrees right of top");

    // A plain click bypasses without changing gain.
    clickKnob (knob);
    CHECK_TRUE (! knob.isEngaged(), "click toggles the knob to bypassed");
    CHECK_TRUE (! panel.isEngaged(), "panel sees the bypassed state");
    CHECK_TRUE (getParameter (processor, legain::ParamID::active) < 0.5f,
                "active parameter is bypassed after click");
    CHECK_TRUE (std::abs (knob.getGainDb() - 6.0f) < 0.01f,
                "click does not change the gain");
    CHECK_TRUE (! knob.wasLastGestureADrag(), "click is not classified as a drag");

    panel.snapIndicatorsToState();
    CHECK_TRUE (panel.getLed().getBrightness() < 0.01f, "lamp dims in bypass");

    // A second click re-activates.
    clickKnob (knob);
    CHECK_TRUE (knob.isEngaged(), "second click re-activates");
    CHECK_TRUE (getParameter (processor, legain::ParamID::active) > 0.5f,
                "active parameter is active after second click");
    panel.snapIndicatorsToState();
    CHECK_TRUE (panel.getLed().getBrightness() > 0.99f, "lamp glows when active");

    // Dragging changes gain and must not toggle bypass.
    const auto beforeDrag = knob.getGainDb();
    dragKnob (knob, -40.0f);

    CHECK_TRUE (std::abs (knob.getGainDb() - beforeDrag) > 0.5f,
                "vertical drag changes the gain");
    CHECK_TRUE (knob.wasLastGestureADrag(), "drag is classified as a drag");
    CHECK_TRUE (knob.isEngaged(), "drag does not toggle bypass");
    CHECK_TRUE (getParameter (processor, legain::ParamID::active) > 0.5f,
                "active parameter stays engaged after drag");
    CHECK_TRUE (std::abs (getParameter (processor, legain::ParamID::gainDb)
                          - knob.getGainDb()) < 0.01f,
                "drag updates the host parameter");
}

void testKeyboardAndPointerMapping()
{
    CHECK_TRUE (std::abs (legain::ui::KnobComponent::gainDbToPointerAngle (-60.0f) + 90.0f)
                    < 1.0e-4f,
                "-60 dB points fully left");
    CHECK_TRUE (std::abs (legain::ui::KnobComponent::gainDbToPointerAngle (0.0f)) < 1.0e-4f,
                "0 dB points straight up");
    CHECK_TRUE (std::abs (legain::ui::KnobComponent::gainDbToPointerAngle (60.0f) - 90.0f)
                    < 1.0e-4f,
                "+60 dB points fully right");

    legain::LeGainAudioProcessor processor;
    prepare (processor);
    setParameter (processor, legain::ParamID::gainDb, 30.0f);

    auto editor = createEditor (processor);
    CHECK_TRUE (editor != nullptr, "editor created for keyboard test");

    if (editor == nullptr)
        return;

    auto& panel = editor->getMainPanel();
    auto& knob = panel.getKnob();

    CHECK_TRUE (knob.keyPressed (juce::KeyPress (juce::KeyPress::homeKey)),
                "Home is handled");
    CHECK_TRUE (std::abs (knob.getGainDb()) < 0.01f, "Home resets gain to 0 dB");

    CHECK_TRUE (knob.keyPressed (juce::KeyPress (juce::KeyPress::upKey)),
                "Up arrow is handled");
    CHECK_TRUE (std::abs (knob.getGainDb() - 1.0f) < 0.05f,
                "Up arrow raises gain by 1 dB");

    CHECK_TRUE (knob.keyPressed (juce::KeyPress (juce::KeyPress::spaceKey)),
                "Space is handled");
    CHECK_TRUE (! knob.isEngaged(), "Space toggles bypass");

    CHECK_TRUE (knob.keyPressed (juce::KeyPress (juce::KeyPress::returnKey)),
                "Return is handled");
    CHECK_TRUE (knob.isEngaged(), "Return toggles bypass back");
}
} // namespace

//==============================================================================
int main()
{
    juce::ScopedJuceInitialiser_GUI juceInitialiser;

    testParameterMetadata();
    testDefaults();
    testBypassIsExactDry();
    testGainAccuracy();
    testStereoLinking();
    testGainSmoothingIsClickFree();
    testExtremeSettingsStayStable();
    testStateRoundTrip();
    testEditorGeometryAndAssets();
    testKnobClickAndDragGestures();
    testKeyboardAndPointerMapping();

    if (failures == 0)
    {
        std::cout << "All LeGain tests passed.\n";
        return 0;
    }

    std::cerr << failures << " LeGain test(s) failed.\n";
    return 1;
}
