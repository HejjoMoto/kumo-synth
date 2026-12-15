#include "ChordEngine.h"
#include <algorithm>

namespace Chords
{
const std::vector<ChordType>& types()
{
    static const std::vector<ChordType> t {
        { "Major",    "",        { 0, 4, 7 } },
        { "Minor",    "m",       { 0, 3, 7 } },
        { "Maj7",     "maj7",    { 0, 4, 7, 11 } },
        { "Min7",     "m7",      { 0, 3, 7, 10 } },
        { "7",        "7",       { 0, 4, 7, 10 } },
        { "Maj9",     "maj9",    { 0, 4, 7, 11, 14 } },
        { "Min9",     "m9",      { 0, 3, 7, 10, 14 } },
        { "9",        "9",       { 0, 4, 7, 10, 14 } },
        { "Add9",     "add9",    { 0, 4, 7, 14 } },
        { "Sus2",     "sus2",    { 0, 2, 7 } },
        { "Sus4",     "sus4",    { 0, 5, 7 } },
        { "7sus4",    "7sus4",   { 0, 5, 7, 10 } },
        { "Min11",    "m11",     { 0, 3, 7, 10, 14, 17 } },
        { "6/9",      "6/9",     { 0, 4, 7, 9, 14 } },
        { "Maj7#11",  "maj7#11", { 0, 4, 7, 11, 18 } },
        { "7#9",      "7#9",     { 0, 4, 7, 10, 15 } },
        { "7b9",      "7b9",     { 0, 4, 7, 10, 13 } },
        { "m7b5",     "m7b5",    { 0, 3, 6, 10 } },
        { "Dim7",     "dim7",    { 0, 3, 6, 9 } },
        { "Aug",      "aug",     { 0, 4, 8 } },
    };
    return t;
}

juce::StringArray typeNames()
{
    juce::StringArray s;
    for (auto& t : types())
        s.add (t.name);
    return s;
}

// Indices into types(), kept readable below.
namespace T { enum { maj, min, maj7, min7, dom7, maj9, min9, dom9, add9, sus2, sus4, sus47, min11, six9, maj7s11, dom7s9, dom7b9, m7b5, dim7, aug }; }

const std::vector<Progression>& progressions()
{
    static const std::vector<Progression> p {
        { "Royal Road (IV-V-iii-vi)",
          { { "IVmaj7", 5, T::maj7 }, { "V7", 7, T::dom7 }, { "iii7", 4, T::min7 }, { "vi7", 9, T::min7 } } },
        { "Royal Road, lush (IV-V-iii-vi 9ths)",
          { { "IVmaj9", 5, T::maj9 }, { "V9", 7, T::dom9 }, { "iii9", 4, T::min9 }, { "vi9", 9, T::min9 } } },
        { "Two of Us (IV-III-vi-v-I)",
          { { "IVmaj7", 5, T::maj7 }, { "III7", 4, T::dom7 }, { "vi7", 9, T::min7 }, { "v7", 7, T::min7 }, { "I7", 0, T::dom7 } } },
        { "Sweet Pop (I-V-vi-IV)",
          { { "Imaj9", 0, T::maj9 }, { "V7sus4", 7, T::sus47 }, { "vi9", 9, T::min9 }, { "IVmaj9", 5, T::maj9 } } },
        { "Komuro (vi-IV-V-I)",
          { { "vi7", 9, T::min7 }, { "IVmaj7", 5, T::maj7 }, { "V7sus4", 7, T::sus47 }, { "Iadd9", 0, T::add9 } } },
        { "Jazzy (ii-V-I-vi)",
          { { "ii9", 2, T::min9 }, { "V7b9", 7, T::dom7b9 }, { "Imaj9", 0, T::maj9 }, { "VI7#9", 9, T::dom7s9 } } },
        { "Dreamy (Imaj7-IVmaj7#11)",
          { { "Imaj7", 0, T::maj7 }, { "IVmaj7#11", 5, T::maj7s11 }, { "Imaj7", 0, T::maj7 }, { "IVmaj7#11", 5, T::maj7s11 } } },
    };
    return p;
}

juce::StringArray progressionNames()
{
    juce::StringArray s;
    for (auto& p : progressions())
        s.add (p.name);
    return s;
}

std::vector<int> buildChord (int root, const std::vector<int>& intervals,
                             Voicing voicing, int inversion, int octaveShift)
{
    std::vector<int> n;
    for (auto i : intervals)
        n.push_back (root + i);

    std::sort (n.begin(), n.end());

    // Inversion: move the lowest note up an octave, `inversion` times.
    const int inv = juce::jlimit (0, (int) n.size() - 1, inversion);
    for (int k = 0; k < inv; ++k)
    {
        n.push_back (n.front() + 12);
        n.erase (n.begin());
    }

    if (voicing == Voicing::drop2 && n.size() >= 3)
    {
        // Drop the second-highest note an octave.
        n[n.size() - 2] -= 12;
    }
    else if (voicing == Voicing::wide && n.size() >= 2)
    {
        // Bass note an octave down, the top note an octave up: open and airy.
        n.front() -= 12;
        if (n.size() >= 4)
            n.back() += 12;
    }

    std::sort (n.begin(), n.end());
    n.erase (std::unique (n.begin(), n.end()), n.end());

    std::vector<int> out;
    for (auto note : n)
    {
        const int shifted = note + 12 * octaveShift;
        if (shifted >= 0 && shifted <= 127)
            out.push_back (shifted);
    }
    return out;
}

juce::String chordSymbol (int rootPitchClass, int type)
{
    static const char* names[] { "C", "Db", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" };
    const auto& t = types();
    return juce::String (names[((rootPitchClass % 12) + 12) % 12])
         + (juce::isPositiveAndBelow (type, (int) t.size()) ? t[(size_t) type].suffix : "");
}

int whiteKeyIndex (int pitchClass)
{
    switch (((pitchClass % 12) + 12) % 12)
    {
        case 0: return 0;  case 2: return 1;  case 4: return 2;  case 5: return 3;
        case 7: return 4;  case 9: return 5;  case 11: return 6;
        default: return -1;
    }
}
} // namespace Chords

//==============================================================================
ChordEngine::ChordEngine()
{
    pending.reserve (2048); // enough for every slot strumming a full chord, so the audio thread never allocates
    reset();
}

void ChordEngine::reset()
{
    for (auto& s : slots)
        s = Slot{};
    refCount.fill (0);
    refChannel.fill (1);
    pending.clear();
    blockStart = 0;
}

std::vector<int> ChordEngine::notesForInput (int inputNote, const Settings& s)
{
    using namespace Chords;

    if (s.mode == Mode::chord)
    {
        const auto& t = types();
        const int type = juce::jlimit (0, (int) t.size() - 1, s.chordType);
        return buildChord (inputNote, t[(size_t) type].intervals, s.voicing, s.inversion, s.octaveShift);
    }

    if (s.mode == Mode::progression)
    {
        const auto& progs = progressions();
        const auto& prog = progs[(size_t) juce::jlimit (0, (int) progs.size() - 1, s.progression)];
        const int step = whiteKeyIndex (inputNote % 12);

        if (step >= 0 && step < (int) prog.steps.size())
        {
            const auto& st = prog.steps[(size_t) step];
            const int octaveBase = (inputNote / 12) * 12;
            const int root = octaveBase + (s.key + st.degree) % 12;
            return buildChord (root, types()[(size_t) st.type].intervals, s.voicing, s.inversion, s.octaveShift);
        }
        // Keys that are not mapped to a step play as normal single notes.
    }

    return { inputNote };
}

int ChordEngine::numSoundingNotes() const noexcept
{
    int n = 0;
    for (auto c : refCount)
        n += c > 0 ? 1 : 0;
    return n;
}

void ChordEngine::emitNoteOn (int slotIndex, int note, juce::uint8 velocity, int channel,
                              int samplePos, juce::MidiBuffer& out)
{
    auto& slot = slots[(size_t) slotIndex];
    if (slot.numEmitted >= maxChordNotes)
        return;

    slot.emitted[(size_t) slot.numEmitted++] = note;

    // A note that is already sounding is re-struck (nice for repeated chords).
    // Its voice is released only when the last chord using it lets go.
    ++refCount[(size_t) note];
    refChannel[(size_t) note] = channel;
    out.addEvent (juce::MidiMessage::noteOn (channel, note, velocity), samplePos);
}

void ChordEngine::startSlot (int slotIndex, int channel, const std::vector<int>& notes,
                             juce::uint8 velocity, int strumSamples, int samplePos, juce::MidiBuffer& out)
{
    if (slots[(size_t) slotIndex].active)
        releaseSlot (slotIndex, samplePos, out);

    auto& slot = slots[(size_t) slotIndex];
    slot.active = true;
    slot.channel = channel;
    slot.numEmitted = 0;

    const int count = juce::jmin ((int) notes.size(), maxChordNotes);
    for (int i = 0; i < count; ++i)
    {
        const int delay = i * juce::jmax (0, strumSamples);
        if (delay == 0)
            emitNoteOn (slotIndex, notes[(size_t) i], velocity, channel, samplePos, out);
        else
            pending.push_back ({ blockStart + samplePos + delay, slotIndex, notes[(size_t) i], velocity, channel });
    }
}

void ChordEngine::releaseSlot (int slotIndex, int samplePos, juce::MidiBuffer& out)
{
    auto& slot = slots[(size_t) slotIndex];
    if (! slot.active)
        return;

    // Notes of a strummed chord that have not started yet are simply cancelled.
    pending.erase (std::remove_if (pending.begin(), pending.end(),
                                   [slotIndex] (const Pending& p) { return p.slot == slotIndex; }),
                   pending.end());

    for (int i = 0; i < slot.numEmitted; ++i)
    {
        const int note = slot.emitted[(size_t) i];
        if (refCount[(size_t) note] > 0 && --refCount[(size_t) note] == 0)
            out.addEvent (juce::MidiMessage::noteOff (refChannel[(size_t) note], note), samplePos);
    }

    slot = Slot{};
}

void ChordEngine::flushPending (juce::int64 upToAbsolute, juce::MidiBuffer& out)
{
    if (pending.empty())
        return;

    // Emit in time order so the buffer positions are consistent.
    std::stable_sort (pending.begin(), pending.end(),
                      [] (const Pending& a, const Pending& b) { return a.time < b.time; });

    size_t n = 0;
    while (n < pending.size() && pending[n].time <= upToAbsolute)
    {
        const auto& p = pending[n];
        if (slots[(size_t) p.slot].active)
            emitNoteOn (p.slot, p.note, p.velocity, p.channel, (int) (p.time - blockStart), out);
        ++n;
    }
    pending.erase (pending.begin(), pending.begin() + (std::ptrdiff_t) n);
}

void ChordEngine::releaseEverything (int samplePos, juce::MidiBuffer& out)
{
    for (int i = 0; i < numSlots; ++i)
        releaseSlot (i, samplePos, out);

    pending.clear();

    for (int n = 0; n < 128; ++n)
    {
        if (refCount[(size_t) n] > 0)
            out.addEvent (juce::MidiMessage::noteOff (refChannel[(size_t) n], n), samplePos);
        refCount[(size_t) n] = 0;
    }
}

void ChordEngine::process (const juce::MidiBuffer& in, juce::MidiBuffer& out, int numSamples,
                           const Settings& settings, const UiCommand* uiCommands, int numUiCommands)
{
    for (int i = 0; i < numUiCommands; ++i)
    {
        const auto& c = uiCommands[i];
        const int slot = 128 + juce::jlimit (0, numUiSlots - 1, c.slot);

        if (c.isNoteOn)
        {
            std::vector<int> notes;
            for (int k = 0; k < juce::jmin (c.numNotes, maxChordNotes); ++k)
                if (c.notes[(size_t) k] >= 0 && c.notes[(size_t) k] <= 127)
                    notes.push_back (c.notes[(size_t) k]);

            const auto vel = (juce::uint8) juce::jlimit (1, 127, juce::roundToInt (c.velocity * 127.0f));
            startSlot (slot, 1, notes, vel, settings.strumSamples, 0, out);
        }
        else
        {
            releaseSlot (slot, 0, out);
        }
    }

    for (const auto meta : in)
    {
        const int pos = juce::jlimit (0, juce::jmax (0, numSamples - 1), meta.samplePosition);
        flushPending (blockStart + pos, out);

        const auto msg = meta.getMessage();

        if (msg.isNoteOn())
        {
            const int note = msg.getNoteNumber();
            startSlot (note, msg.getChannel(), notesForInput (note, settings),
                       msg.getVelocity(), settings.strumSamples, pos, out);
        }
        else if (msg.isNoteOff())
        {
            releaseSlot (msg.getNoteNumber(), pos, out);
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            releaseEverything (pos, out);
            out.addEvent (msg, pos);
        }
        else
        {
            // Pitch bend, sustain pedal, mod wheel, etc. pass straight through.
            out.addEvent (msg, pos);
        }
    }

    flushPending (blockStart + numSamples - 1, out);
    blockStart += numSamples;
}
