// Tests the plugin's own classes in-process: the editor's chord and progression
// buttons really play (and release) chords, and a screenshot of the editor is saved.
//
// Usage: InProcessTest <output folder>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cstdio>

static int failures = 0;
#define EXPECT(cond, ...) do { if (! (cond)) { ++failures; std::printf ("  FAIL: " __VA_ARGS__); std::printf ("\n"); } } while (0)

static float renderPeak (KumoSynthProcessor& p, int blocks, int blockSize = 512)
{
    juce::AudioBuffer<float> buf (2, blockSize);
    juce::MidiBuffer midi;
    float peak = 0.0f;
    for (int b = 0; b < blocks; ++b)
    {
        buf.clear();
        midi.clear();
        p.processBlock (buf, midi);
        peak = std::max (peak, buf.getMagnitude (0, blockSize));
    }
    return peak;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File outDir { juce::String (argc > 1 ? argv[1] : "/tmp") };
    outDir.createDirectory();

    KumoSynthProcessor proc;
    proc.setPlayConfigDetails (0, 2, 48000.0, 512);
    proc.prepareToPlay (48000.0, 512);

    std::unique_ptr<juce::AudioProcessorEditor> editor (proc.createEditor());
    EXPECT (editor != nullptr, "no editor");

    std::vector<HoldButton*> buttons;
    for (auto* c : editor->getChildren())
        if (auto* b = dynamic_cast<HoldButton*> (c))
            buttons.push_back (b);
    std::printf ("Found %d hold buttons\n", (int) buttons.size());
    EXPECT (buttons.size() == 27, "expected 20 chord + 7 step buttons");

    // Silence before anything is pressed
    EXPECT (renderPeak (proc, 10) < 1.0e-9f, "plugin makes sound with no input");

    // Every chord button: press -> sound, chord type parameter follows, release -> silence
    for (int i = 0; i < 20 && i < (int) buttons.size(); ++i)
    {
        buttons[(size_t) i]->onPress();
        const float on = renderPeak (proc, 20);
        const int typeNow = (int) proc.state.getRawParameterValue (ParamID::chordType)->load();
        buttons[(size_t) i]->onRelease();
        renderPeak (proc, 400); // let release + reverb ring out (~4 s)
        const float after = renderPeak (proc, 10);
        EXPECT (on > 0.01f, "chord button %d made no sound", i);
        EXPECT (typeNow == i, "chord button %d did not select its chord type (got %d)", i, typeNow);
        EXPECT (after < 1.0e-3f, "chord button %d left a note hanging (%.5f)", i, after);
    }

    // Progression step buttons (Royal Road has 4 steps; the rest stay hidden)
    int visibleSteps = 0;
    for (int i = 20; i < (int) buttons.size(); ++i)
    {
        if (! buttons[(size_t) i]->isVisible())
            continue;
        ++visibleSteps;
        buttons[(size_t) i]->onPress();
        const float on = renderPeak (proc, 20);
        buttons[(size_t) i]->onRelease();
        renderPeak (proc, 400);
        EXPECT (on > 0.01f, "step button %d made no sound", i - 20);
        EXPECT (renderPeak (proc, 10) < 1.0e-3f, "step button %d left a note hanging", i - 20);
        std::printf ("  step %d: '%s' ok\n", i - 20, buttons[(size_t) i]->getButtonText().toRawUTF8());
    }
    EXPECT (visibleSteps == 4, "Royal Road should show 4 steps, shows %d", visibleSteps);

    // Closing the editor while a button is held must not leave a note stuck
    buttons[2]->onPress();
    renderPeak (proc, 5);
    editor.reset();
    renderPeak (proc, 400);
    EXPECT (renderPeak (proc, 10) < 1.0e-3f, "closing the editor while holding a chord left it hanging");

    // Screenshot of the editor
    editor.reset (proc.createEditor());
    auto img = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f);
    juce::PNGImageFormat png;
    auto shot = outDir.getChildFile ("editor.png");
    shot.deleteFile();
    if (auto os = shot.createOutputStream())
        png.writeImageToStream (img, *os);
    std::printf ("Editor %d x %d, screenshot: %s\n", editor->getWidth(), editor->getHeight(), shot.getFullPathName().toRawUTF8());
    editor.reset();

    std::printf ("\n%s (%d failures)\n", failures == 0 ? "ALL TESTS PASSED" : "TESTS FAILED", failures);
    return failures == 0 ? 0 : 1;
}
