#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "Version.h"

#include <juce_gui_extra/juce_gui_extra.h>

#include <iostream>

//==============================================================================
/** Renders the complete LeGain editor to a PNG without opening a window.

    Usage:
        LeGainPreview [output.png] [scale] [--compact] [--bypassed]
                      [--gain DB] [--hover]

    --compact renders the editor at its initial 512 x 512 reduced size.
    --hover shows the knob's hover halo (keyboard focus) for documentation.
*/
int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI juceInitialiser;

    auto outputPath = juce::String ("legain-preview.png");
    auto scale = 1.0f;
    auto compact = false;
    auto bypassed = false;
    auto hover = false;
    auto gainDb = legain::Params::gainDefaultDb;
    auto positionalCount = 0;

    for (int i = 1; i < argc; ++i)
    {
        const juce::String argument (argv[i]);

        if (argument == "--bypassed") bypassed = true;
        else if (argument == "--compact") compact = true;
        else if (argument == "--hover") hover = true;
        else if (argument == "--gain" && i + 1 < argc) gainDb = juce::String (argv[++i]).getFloatValue();
        else if (argument.startsWith ("--gain="))
            gainDb = argument.fromFirstOccurrenceOf ("=", false, false).getFloatValue();
        else if (positionalCount == 0) { outputPath = argument; ++positionalCount; }
        else if (positionalCount == 1) { scale = argument.getFloatValue(); ++positionalCount; }
    }

    const auto workingDirectory = juce::File::getCurrentWorkingDirectory();
    const auto output = workingDirectory.getChildFile (outputPath);
    scale = juce::jlimit (0.5f, 2.0f, scale);

    legain::LeGainAudioProcessor processor;
    processor.setPlayConfigDetails (2, 2, 48000.0, 512);
    processor.prepareToPlay (48000.0, 512);

    auto& state = processor.getValueTreeState();

    auto setParameter = [&state] (const char* id, float plainValue)
    {
        if (auto* parameter = state.getParameter (id))
            parameter->setValueNotifyingHost (parameter->convertTo0to1 (plainValue));
    };

    setParameter (legain::ParamID::gainDb, gainDb);
    setParameter (legain::ParamID::active, bypassed ? 0.0f : 1.0f);

    std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());

    if (editor == nullptr)
    {
        std::cerr << "Could not create the editor\n";
        return 1;
    }

    editor->setSize (compact ? legain::ui::layout::preferredWidth
                             : legain::ui::layout::designWidth,
                     compact ? legain::ui::layout::preferredHeight
                             : legain::ui::layout::designHeight);

    if (auto* fullEditor = dynamic_cast<legain::LeGainAudioProcessorEditor*> (editor.get()))
    {
        auto& panel = fullEditor->getMainPanel();
        panel.snapIndicatorsToState();
        panel.getLed().snapToTarget();

        if (hover)
            panel.getKnob().grabKeyboardFocus();
    }

    if (auto* messageManager = juce::MessageManager::getInstanceWithoutCreating())
        messageManager->runDispatchLoopUntil (220);

    const auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, scale);

    output.getParentDirectory().createDirectory();
    output.deleteFile();

    juce::FileOutputStream stream (output);

    if (! stream.openedOk())
    {
        std::cerr << "Could not open " << output.getFullPathName() << " for writing\n";
        return 1;
    }

    juce::PNGImageFormat png;

    if (! png.writeImageToStream (image, stream))
    {
        std::cerr << "Could not encode the PNG\n";
        return 1;
    }

    std::cout << "Wrote " << output.getFullPathName()
              << " (" << image.getWidth() << " x " << image.getHeight() << ")\n";

    return 0;
}
