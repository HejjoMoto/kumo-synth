#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <vector>

// Chord vocabulary and the MIDI chord generator.
//
// The engine turns incoming notes into chords (or progression steps) and keeps
// exact bookkeeping of which output notes each input note started, so a
// note-off always releases what its note-on produced, even if the chord settings
// changed while the key was held. Overlapping chords are reference-counted so a
// shared note is only released when the last chord using it is released.
namespace Chords
{
    struct ChordType
    {
        const char* name;          // full name for buttons / tooltips
        const char* suffix;        // short suffix for chord symbols, e.g. "maj7"
        std::vector<int> intervals; // semitones above the root
    };

    const std::vector<ChordType>& types();
    juce::StringArray typeNames();

    struct Step
    {
        const char* roman;  // e.g. "IVmaj7"
        int degree;         // semitones above the key's tonic
        int type;           // index into types()
    };

    struct Progression
    {
        const char* name;
        std::vector<Step> steps; // at most 7, played from the white keys C D E F G A B
    };

    const std::vector<Progression>& progressions();
    juce::StringArray progressionNames();

    enum class Mode { off = 0, chord = 1, progression = 2 };
    enum class Voicing { close = 0, drop2 = 1, wide = 2 };

    // Applies inversion, voicing and octave shift to a root + interval set.
    // Returns notes sorted ascending and clamped to 0..127 (out-of-range notes dropped).
    std::vector<int> buildChord (int root, const std::vector<int>& intervals,
                                 Voicing voicing, int inversion, int octaveShift);

    juce::String chordSymbol (int rootPitchClass, int type);

    // White-key index of a pitch class: C=0, D=1, E=2, F=3, G=4, A=5, B=6, black keys = -1.
    int whiteKeyIndex (int pitchClass);
}

class ChordEngine
{
public:
    struct Settings
    {
        Chords::Mode mode = Chords::Mode::off;
        int chordType = 0;
        int key = 0;              // pitch class of the progression's tonic
        int progression = 0;
        Chords::Voicing voicing = Chords::Voicing::close;
        int inversion = 0;
        int octaveShift = 0;
        int strumSamples = 0;     // delay between successive chord notes
    };

    // A chord started directly from the editor (button press), not from a MIDI key.
    static constexpr int numUiSlots = 32;
    static constexpr int maxChordNotes = 8;

    struct UiCommand
    {
        bool isNoteOn = true;
        int slot = 0;              // 0 .. numUiSlots-1
        int numNotes = 0;
        std::array<int, maxChordNotes> notes {};
        float velocity = 0.8f;
    };

    ChordEngine();

    void reset();

    // Processes one block. `in` is the incoming MIDI, `out` receives the expanded MIDI.
    // UI commands are applied at sample 0 of the block, before the MIDI input.
    void process (const juce::MidiBuffer& in, juce::MidiBuffer& out, int numSamples,
                  const Settings& settings, const UiCommand* uiCommands, int numUiCommands);

    // The notes a given input note would currently produce (used by the engine and the tests).
    static std::vector<int> notesForInput (int inputNote, const Settings& settings);

    int numSoundingNotes() const noexcept;

private:
    static constexpr int numSlots = 128 + numUiSlots;

    struct Slot
    {
        bool active = false;
        int channel = 1;
        int numEmitted = 0;
        std::array<int, maxChordNotes> emitted {};
    };

    struct Pending
    {
        juce::int64 time = 0; // absolute sample time
        int slot = 0;
        int note = 0;
        juce::uint8 velocity = 100;
        int channel = 1;
    };

    void startSlot (int slot, int channel, const std::vector<int>& notes, juce::uint8 velocity,
                    int strumSamples, int samplePos, juce::MidiBuffer& out);
    void releaseSlot (int slot, int samplePos, juce::MidiBuffer& out);
    void emitNoteOn (int slot, int note, juce::uint8 velocity, int channel, int samplePos, juce::MidiBuffer& out);
    void flushPending (juce::int64 upToAbsolute, juce::MidiBuffer& out);
    void releaseEverything (int samplePos, juce::MidiBuffer& out);

    std::array<Slot, numSlots> slots;
    std::array<int, 128> refCount {};
    std::array<int, 128> refChannel {};
    std::vector<Pending> pending;
    juce::int64 blockStart = 0;
};
