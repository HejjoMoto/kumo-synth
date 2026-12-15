// Unit tests for the chord vocabulary and the MIDI chord engine.
#include "ChordEngine.h"
#include <cstdio>
#include <map>

static int failures = 0, checks = 0;
#define CHECK(cond) do { ++checks; if (! (cond)) { ++failures; std::printf ("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } } while (0)

using Notes = std::vector<int>;

static Notes run (ChordEngine& e, const ChordEngine::Settings& s, std::initializer_list<juce::MidiMessage> msgs,
                  std::map<int, int>& sounding, int numSamples = 512)
{
    juce::MidiBuffer in, out;
    int pos = 0;
    for (auto& m : msgs) in.addEvent (m, pos++);
    e.process (in, out, numSamples, s, nullptr, 0);

    Notes ons;
    for (auto meta : out)
    {
        auto m = meta.getMessage();
        if (m.isNoteOn()) { ons.push_back (m.getNoteNumber()); ++sounding[m.getNoteNumber()]; }
        else if (m.isNoteOff()) sounding[m.getNoteNumber()] = 0;
    }
    return ons;
}

static int countSounding (const std::map<int, int>& m)
{
    int n = 0;
    for (auto& [k, v] : m) n += v > 0;
    return n;
}

int main()
{
    using namespace Chords;
    const auto& t = types();

    // Vocabulary sanity
    CHECK (t.size() == 20);
    for (auto& ty : t)
    {
        CHECK (! ty.intervals.empty());
        CHECK (ty.intervals.front() == 0);
        CHECK ((int) ty.intervals.size() <= ChordEngine::maxChordNotes);
    }
    for (auto& p : progressions())
    {
        CHECK (! p.steps.empty() && p.steps.size() <= 5);
        for (auto& st : p.steps)
            CHECK (st.type >= 0 && st.type < (int) t.size());
    }

    // Known chords
    CHECK ((buildChord (60, t[2].intervals, Voicing::close, 0, 0) == Notes { 60, 64, 67, 71 }));  // Cmaj7
    CHECK ((buildChord (57, t[6].intervals, Voicing::close, 0, 0) == Notes { 57, 60, 64, 67, 71 })); // Am9
    CHECK ((buildChord (60, t[15].intervals, Voicing::close, 0, 0) == Notes { 60, 64, 67, 70, 75 })); // C7#9
    CHECK ((buildChord (60, t[0].intervals, Voicing::close, 1, 0) == Notes { 64, 67, 72 }));     // first inversion
    CHECK ((buildChord (60, t[2].intervals, Voicing::drop2, 0, 0) == Notes { 55, 60, 64, 71 })); // drop 2
    CHECK ((buildChord (60, t[2].intervals, Voicing::wide, 0, 0) == Notes { 48, 64, 67, 83 }));  // wide
    CHECK ((buildChord (60, t[0].intervals, Voicing::close, 0, -1) == Notes { 48, 52, 55 }));
    CHECK ((buildChord (125, t[0].intervals, Voicing::close, 0, 0) == Notes { 125 }));          // out of range dropped
    CHECK (chordSymbol (5, 2) == "Fmaj7");
    CHECK (chordSymbol (9, 3) == "Am7");

    // Royal road in C: F, G, E, A roots on white keys C D E F
    {
        ChordEngine::Settings s;
        s.mode = Mode::progression; s.key = 0; s.progression = 0;
        CHECK ((ChordEngine::notesForInput (60, s) == Notes { 65, 69, 72, 76 })); // Fmaj7
        CHECK ((ChordEngine::notesForInput (62, s) == Notes { 67, 71, 74, 77 })); // G7
        CHECK ((ChordEngine::notesForInput (64, s) == Notes { 64, 67, 71, 74 })); // Em7
        CHECK ((ChordEngine::notesForInput (65, s) == Notes { 69, 72, 76, 79 })); // Am7
        CHECK ((ChordEngine::notesForInput (61, s) == Notes { 61 }));             // black key passes through
        CHECK ((ChordEngine::notesForInput (67, s) == Notes { 67 }));             // G: no 5th step
        s.key = 9; // A major: IV = D
        CHECK (ChordEngine::notesForInput (60, s).front() == 62);
    }

    // Off mode passes through
    {
        ChordEngine::Settings s;
        CHECK ((ChordEngine::notesForInput (60, s) == Notes { 60 }));
    }

    // Balance: every note-on gets a note-off, even when settings change while held
    {
        ChordEngine e; std::map<int, int> snd;
        ChordEngine::Settings s; s.mode = Mode::chord; s.chordType = 2;
        auto ons = run (e, s, { juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) }, snd);
        CHECK (ons.size() == 4);
        s.chordType = 6; s.inversion = 2; s.octaveShift = 1; // change everything while held
        run (e, s, { juce::MidiMessage::noteOff (1, 60) }, snd);
        CHECK (countSounding (snd) == 0);
        CHECK (e.numSoundingNotes() == 0);
    }

    // Overlapping chords share notes: releasing one keeps the shared notes alive
    {
        ChordEngine e; std::map<int, int> snd;
        ChordEngine::Settings s; s.mode = Mode::chord; s.chordType = 0; // major
        run (e, s, { juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100),   // C E G
                     juce::MidiMessage::noteOn (1, 64, (juce::uint8) 100) }, snd); // E G# B
        CHECK (e.numSoundingNotes() == 5);
        run (e, s, { juce::MidiMessage::noteOff (1, 60) }, snd);
        CHECK (e.numSoundingNotes() == 3);   // E (shared), G#, B
        CHECK (snd[64] > 0);
        CHECK (snd[60] == 0 && snd[67] == 0);
        run (e, s, { juce::MidiMessage::noteOff (1, 64) }, snd);
        CHECK (countSounding (snd) == 0);
    }

    // Strum: notes are spread out, and releasing early cancels the unplayed ones
    {
        ChordEngine e; std::map<int, int> snd;
        ChordEngine::Settings s; s.mode = Mode::chord; s.chordType = 5; s.strumSamples = 400; // maj9, 5 notes
        auto ons = run (e, s, { juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) }, snd, 512);
        CHECK (ons.size() == 2);  // at 0 and 400
        run (e, s, { juce::MidiMessage::noteOff (1, 60) }, snd, 512); // released before notes 3..5
        auto later = run (e, s, {}, snd, 4096);
        CHECK (later.empty());
        CHECK (countSounding (snd) == 0);
        CHECK (e.numSoundingNotes() == 0);
    }

    // Strum spanning blocks emits everything eventually, at increasing positions
    {
        ChordEngine e; std::map<int, int> snd;
        ChordEngine::Settings s; s.mode = Mode::chord; s.chordType = 5; s.strumSamples = 100;
        int total = 0;
        for (int b = 0; b < 20; ++b)
        {
            juce::MidiBuffer in, out;
            if (b == 0) in.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
            e.process (in, out, 64, s, nullptr, 0);
            int last = -1;
            for (auto meta : out)
            {
                CHECK (meta.samplePosition >= 0 && meta.samplePosition < 64);
                CHECK (meta.samplePosition >= last);
                last = meta.samplePosition;
                if (meta.getMessage().isNoteOn()) ++total;
            }
        }
        CHECK (total == 5);
    }

    // UI chord slots are independent of MIDI keys and are released cleanly
    {
        ChordEngine e;
        ChordEngine::Settings s;
        ChordEngine::UiCommand on; on.isNoteOn = true; on.slot = 3; on.numNotes = 3; on.notes = { 60, 64, 67 };
        juce::MidiBuffer in, out;
        e.process (in, out, 128, s, &on, 1);
        CHECK (e.numSoundingNotes() == 3);
        ChordEngine::UiCommand off; off.isNoteOn = false; off.slot = 3;
        out.clear();
        e.process (in, out, 128, s, &off, 1);
        CHECK (e.numSoundingNotes() == 0);
        int offs = 0;
        for (auto meta : out) offs += meta.getMessage().isNoteOff();
        CHECK (offs == 3);
    }

    // All-notes-off clears everything
    {
        ChordEngine e; std::map<int, int> snd;
        ChordEngine::Settings s; s.mode = Mode::chord; s.chordType = 12; s.strumSamples = 1000;
        run (e, s, { juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), juce::MidiMessage::noteOn (1, 72, (juce::uint8) 100) }, snd);
        run (e, s, { juce::MidiMessage::allNotesOff (1) }, snd);
        CHECK (countSounding (snd) == 0);
        CHECK (e.numSoundingNotes() == 0);
        CHECK (run (e, s, {}, snd, 8000).empty());
    }

    // Repeated note-on without note-off (some hosts do this) does not leak notes
    {
        ChordEngine e; std::map<int, int> snd;
        ChordEngine::Settings s; s.mode = Mode::chord; s.chordType = 3;
        run (e, s, { juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), juce::MidiMessage::noteOn (1, 60, (juce::uint8) 90) }, snd);
        CHECK (e.numSoundingNotes() == 4);
        run (e, s, { juce::MidiMessage::noteOff (1, 60) }, snd);
        CHECK (e.numSoundingNotes() == 0);
        CHECK (countSounding (snd) == 0);
    }

    std::printf ("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
