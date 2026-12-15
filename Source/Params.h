#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

// All parameter IDs in one place so the processor, voices, presets and editor agree.
namespace ParamID
{
    // Oscillator A: detuned unison saw/square
    inline constexpr const char* uniVoices  = "uniVoices";
    inline constexpr const char* detune     = "detune";
    inline constexpr const char* shape      = "shape";
    inline constexpr const char* oscALevel  = "oscALevel";
    inline constexpr const char* subLevel   = "subLevel";

    // Oscillator B: two-operator FM bell
    inline constexpr const char* fmLevel    = "fmLevel";
    inline constexpr const char* fmRatio    = "fmRatio";
    inline constexpr const char* fmAmount   = "fmAmount";
    inline constexpr const char* fmDecay    = "fmDecay";

    // Filter
    inline constexpr const char* cutoff     = "cutoff";
    inline constexpr const char* resonance  = "resonance";
    inline constexpr const char* fltEnvAmt  = "fltEnvAmt";
    inline constexpr const char* fltAttack  = "fltAttack";
    inline constexpr const char* fltDecay   = "fltDecay";
    inline constexpr const char* fltSustain = "fltSustain";
    inline constexpr const char* fltRelease = "fltRelease";

    // Amp
    inline constexpr const char* attack     = "attack";
    inline constexpr const char* decay      = "decay";
    inline constexpr const char* sustain    = "sustain";
    inline constexpr const char* release    = "release";
    inline constexpr const char* velSens    = "velSens";

    // Effects
    inline constexpr const char* chorusMix   = "chorusMix";
    inline constexpr const char* chorusRate  = "chorusRate";
    inline constexpr const char* chorusDepth = "chorusDepth";
    inline constexpr const char* delayMix    = "delayMix";
    inline constexpr const char* delayTime   = "delayTime";
    inline constexpr const char* delayFb     = "delayFb";
    inline constexpr const char* reverbMix   = "reverbMix";
    inline constexpr const char* reverbSize  = "reverbSize";
    inline constexpr const char* reverbDamp  = "reverbDamp";
    inline constexpr const char* master      = "master";

    // Chords
    inline constexpr const char* chordMode   = "chordMode";
    inline constexpr const char* chordType   = "chordType";
    inline constexpr const char* key         = "key";
    inline constexpr const char* progression = "progression";
    inline constexpr const char* voicing     = "voicing";
    inline constexpr const char* inversion   = "inversion";
    inline constexpr const char* chordOctave = "chordOctave";
    inline constexpr const char* strum       = "strum";
}

namespace ParamChoices
{
    inline const juce::StringArray fmRatios   { "0.5", "1", "2", "3", "3.5", "4", "5", "7", "14" };
    inline constexpr float fmRatioValues[]    { 0.5f, 1.0f, 2.0f, 3.0f, 3.5f, 4.0f, 5.0f, 7.0f, 14.0f };
    inline const juce::StringArray delayTimes { "1/16", "1/8", "1/8d", "1/4", "1/4d", "1/2" };
    inline constexpr double delayBeats[]      { 0.25, 0.5, 0.75, 1.0, 1.5, 2.0 };
    inline const juce::StringArray chordModes { "Off", "Chord", "Progression" };
    inline const juce::StringArray keys       { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    inline const juce::StringArray voicings   { "Close", "Drop 2", "Wide" };
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
