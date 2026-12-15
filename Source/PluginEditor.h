#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

class KumoLookAndFeel : public juce::LookAndFeel_V4
{
public:
    KumoLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour& background,
                               bool highlighted, bool down) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
};

// Knob with a caption underneath, bound to one parameter.
class Knob : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState&, const char* paramId, const juce::String& caption, juce::Colour accent);
    void resized() override;

private:
    juce::Slider slider;
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

// Drop-down with a caption above it, bound to one choice parameter.
class Choice : public juce::Component
{
public:
    Choice (juce::AudioProcessorValueTreeState&, const char* paramId, const juce::String& caption);
    void resized() override;
    juce::ComboBox box;

private:
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
};

// A button that reports press and release separately (it plays while held).
class HoldButton : public juce::TextButton
{
public:
    std::function<void()> onPress, onRelease;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
private:
    bool held = false;
};

class KumoSynthEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit KumoSynthEditor (KumoSynthProcessor&);
    ~KumoSynthEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void refreshChordUi();
    void playChordButton (int typeIndex);
    void playStepButton (int stepIndex);
    void releaseSlot (int slot);
    int previewRoot (int pitchClass) const;

    struct Section { juce::String title; juce::Rectangle<int> area; juce::Colour colour; };

    KumoSynthProcessor& kumo;
    KumoLookAndFeel lnf;

    juce::Label title, subtitle;
    juce::ComboBox presetBox;

    std::vector<std::unique_ptr<Knob>> oscKnobs, fmKnobs, filterKnobs, ampKnobs, fxKnobs;
    std::unique_ptr<Choice> fmRatio, delayTime, chordMode, keyChoice, voicingChoice, progressionChoice;
    std::vector<std::unique_ptr<Knob>> chordKnobs;

    std::vector<std::unique_ptr<HoldButton>> chordButtons;
    std::vector<std::unique_ptr<HoldButton>> stepButtons;
    juce::Label chordHint, progressionLabel;

    juce::MidiKeyboardComponent keyboard;

    std::vector<Section> sections;
    std::array<bool, ChordEngine::numUiSlots> slotHeld {};

    int lastChordType = -1, lastKey = -1, lastProgression = -1, lastMode = -1, lastProgram = -1;

    static constexpr int stepSlotOffset = 20;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KumoSynthEditor)
};
