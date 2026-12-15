// Loads the built Kumo Synth VST3 the way a DAW does, renders notes and chords offline,
// and checks the audio: not silent, never clipping, no NaN/Inf, notes release to silence,
// state save/restore round-trips, and odd block sizes / sample rates behave.
//
// Usage: HostRenderTest <path to Kumo Synth.vst3> <output folder for WAVs> [--editor]
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <cmath>

static int failures = 0;
#define EXPECT(cond, ...) do { if (! (cond)) { ++failures; std::printf ("  FAIL: " __VA_ARGS__); std::printf ("\n"); } } while (0)

struct Stats { float peak = 0; double rms = 0; bool finite = true; };

static Stats measure (const juce::AudioBuffer<float>& b, int start = 0, int len = -1)
{
    if (len < 0) len = b.getNumSamples() - start;
    Stats s; double sum = 0;
    for (int ch = 0; ch < b.getNumChannels(); ++ch)
        for (int i = start; i < start + len; ++i)
        {
            const float v = b.getSample (ch, i);
            if (! std::isfinite (v)) s.finite = false;
            s.peak = std::max (s.peak, std::abs (v));
            sum += (double) v * v;
        }
    s.rms = std::sqrt (sum / std::max (1, len * b.getNumChannels()));
    return s;
}

struct NoteEvent { double timeSec; int note; int vel; bool on; };

// Renders `seconds` of audio feeding `events`, using the given block size.
static juce::AudioBuffer<float> render (juce::AudioPluginInstance& p, double sr, int block, double seconds,
                                        std::vector<NoteEvent> events)
{
    const int total = (int) (seconds * sr);
    juce::AudioBuffer<float> out (2, total);
    out.clear();
    juce::AudioBuffer<float> buf (2, block);
    juce::MidiBuffer midi;

    std::sort (events.begin(), events.end(), [] (auto& a, auto& b) { return a.timeSec < b.timeSec; });

    for (int pos = 0; pos < total; pos += block)
    {
        const int n = std::min (block, total - pos);
        buf.setSize (2, n, false, false, true);
        buf.clear();
        midi.clear();
        for (auto& e : events)
        {
            const int t = (int) (e.timeSec * sr);
            if (t >= pos && t < pos + n)
                midi.addEvent (e.on ? juce::MidiMessage::noteOn (1, e.note, (juce::uint8) e.vel)
                                    : juce::MidiMessage::noteOff (1, e.note), t - pos);
        }
        p.processBlock (buf, midi);
        for (int ch = 0; ch < 2; ++ch)
            out.copyFrom (ch, pos, buf, ch, 0, n);
    }
    return out;
}

static void writeWav (const juce::AudioBuffer<float>& b, double sr, const juce::File& f)
{
    f.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::OutputStream> os = std::make_unique<juce::FileOutputStream> (f);
    auto writer = wav.createWriterFor (os, juce::AudioFormatWriterOptions{}.withSampleRate (sr)
                                                                            .withNumChannels (2)
                                                                            .withBitsPerSample (24));
    if (writer != nullptr)
        writer->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
}

static juce::AudioProcessorParameter* findParam (juce::AudioPluginInstance& p, const juce::String& name)
{
    for (auto* prm : p.getParameters())
        if (prm->getName (64) == name)
            return prm;
    return nullptr;
}

static void setChoice (juce::AudioPluginInstance& p, const juce::String& name, int index, int numChoices)
{
    if (auto* prm = findParam (p, name))
        prm->setValueNotifyingHost ((float) index / (float) (numChoices - 1));
    else { ++failures; std::printf ("  FAIL: parameter '%s' not found\n", name.toRawUTF8()); }
}

int main (int argc, char** argv)
{
    if (argc < 3)
    {
        std::printf ("usage: HostRenderTest <plugin.vst3> <outdir> [--editor]\n");
        return 2;
    }

    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File pluginFile { juce::String (argv[1]) };
    const juce::File outDir { juce::String (argv[2]) };
    const bool testEditor = argc > 3 && juce::String (argv[3]) == "--editor";
    outDir.createDirectory();

    juce::AudioPluginFormatManager fm;
    fm.addFormat (new juce::VST3PluginFormat());

    juce::OwnedArray<juce::PluginDescription> descs;
    juce::VST3PluginFormat vst3;
    vst3.findAllTypesForFile (descs, pluginFile.getFullPathName());
    if (descs.isEmpty())
    {
        std::printf ("FAIL: could not load %s\n", pluginFile.getFullPathName().toRawUTF8());
        return 1;
    }

    const auto& d = *descs[0];
    std::printf ("Loaded: %s by %s, instrument=%d, ins=%d outs=%d\n", d.name.toRawUTF8(),
                 d.manufacturerName.toRawUTF8(), (int) d.isInstrument, d.numInputChannels, d.numOutputChannels);
    EXPECT (d.isInstrument, "plugin should report itself as an instrument");

    auto make = [&] (double sr, int block)
    {
        juce::String err;
        auto inst = fm.createPluginInstance (d, sr, block, err);
        if (inst == nullptr) { std::printf ("FAIL: create: %s\n", err.toRawUTF8()); std::exit (1); }
        inst->enableAllBuses();
        inst->setPlayConfigDetails (0, 2, sr, block);
        inst->prepareToPlay (sr, block);
        return inst;
    };

    // ---- 1. Every factory preset: single notes, a chord, then silence after release ----
    {
        const double sr = 48000.0;
        auto p = make (sr, 512);
        EXPECT (p->getTotalNumOutputChannels() == 2, "expected stereo output, got %d", p->getTotalNumOutputChannels());
        EXPECT (p->getTotalNumInputChannels() == 0, "an instrument should have no audio input");
        EXPECT (p->acceptsMidi(), "plugin must accept MIDI");
        std::printf ("\n[1] Presets (%d programs), 48 kHz / 512\n", p->getNumPrograms());
        EXPECT (p->getNumPrograms() >= 5, "expected factory presets");
        EXPECT (p->getParameters().size() >= 39, "expected all parameters to be exposed, got %d", p->getParameters().size());

        for (int prog = 0; prog < p->getNumPrograms(); ++prog)
        {
            p->setCurrentProgram (prog);
            p->reset();
            std::vector<NoteEvent> ev {
                { 0.0, 72, 110, true }, { 0.4, 72, 0, false },
                { 0.5, 76, 90, true },  { 0.9, 76, 0, false },
                // A loud, dense chord: worst case for clipping
                { 1.0, 53, 127, true }, { 1.0, 57, 127, true }, { 1.0, 60, 127, true }, { 1.0, 64, 127, true },
                { 1.0, 67, 127, true }, { 1.0, 71, 127, true }, { 1.0, 74, 127, true },
                { 3.0, 53, 0, false }, { 3.0, 57, 0, false }, { 3.0, 60, 0, false }, { 3.0, 64, 0, false },
                { 3.0, 67, 0, false }, { 3.0, 71, 0, false }, { 3.0, 74, 0, false },
            };
            auto out = render (*p, sr, 512, 14.0, ev);
            const auto all = measure (out);
            const auto played = measure (out, 0, (int) (3.5 * sr));
            const auto tail = measure (out, (int) (13.0 * sr), (int) (1.0 * sr));
            const auto name = p->getProgramName (prog);
            std::printf ("  %-18s peak %.3f (%.1f dBFS)  rms %.4f  tail-peak %.6f\n", name.toRawUTF8(), all.peak,
                         juce::Decibels::gainToDecibels (all.peak), played.rms, tail.peak);
            EXPECT (all.finite, "%s: NaN/Inf in output", name.toRawUTF8());
            EXPECT (all.peak < 1.0f, "%s: output reached 0 dBFS", name.toRawUTF8());
            EXPECT (played.rms > 0.005, "%s: too quiet / silent (rms %.5f)", name.toRawUTF8(), played.rms);
            EXPECT (tail.peak < 1.0e-3f, "%s: did not decay to silence after release (%.5f)", name.toRawUTF8(), tail.peak);
            writeWav (out, sr, outDir.getChildFile ("preset_" + juce::String (prog) + "_" + name.replaceCharacter (' ', '_') + ".wav"));
        }
        p->releaseResources();
    }

    // ---- 2. Chord mode: one key -> a chord; every chord type, all settings, at max velocity ----
    {
        const double sr = 44100.0;
        auto p = make (sr, 256);
        std::printf ("\n[2] Chord mode, all 20 chord types (44.1 kHz / 256)\n");
        p->setCurrentProgram (1); // Sugar Pluck
        setChoice (*p, "Chord Mode", 1, 3);

        auto single = [&] { p->reset(); return render (*p, sr, 256, 1.0, { { 0.0, 60, 127, true }, { 0.5, 60, 0, false } }); };

        setChoice (*p, "Chord Mode", 0, 3);
        const auto offRms = measure (single()).rms;
        setChoice (*p, "Chord Mode", 1, 3);

        juce::AudioBuffer<float> all (2, (int) (sr * 20 * 0.6));
        all.clear();
        for (int type = 0; type < 20; ++type)
        {
            setChoice (*p, "Chord Type", type, 20);
            auto out = single();
            const auto st = measure (out);
            EXPECT (st.finite && st.peak < 1.0f, "chord type %d: bad output (peak %.3f)", type, st.peak);
            EXPECT (st.rms > offRms * 1.2, "chord type %d: not louder/denser than a single note (%.4f vs %.4f)", type, st.rms, offRms);
            for (int ch = 0; ch < 2; ++ch)
                all.copyFrom (ch, (int) (type * 0.6 * sr), out, ch, 0, (int) (0.6 * sr));
        }
        std::printf ("  single-note rms %.4f; all chord types rendered\n", offRms);
        writeWav (all, sr, outDir.getChildFile ("chord_types_all20.wav"));

        // Settings stress: wide voicing, inversion 3, octave +2, strum 150 ms, high notes
        setChoice (*p, "Chord Type", 12, 20); // Min11, 6 notes
        setChoice (*p, "Voicing", 2, 3);
        if (auto* prm = findParam (*p, "Inversion")) prm->setValueNotifyingHost (1.0f);
        if (auto* prm = findParam (*p, "Chord Octave")) prm->setValueNotifyingHost (1.0f);
        if (auto* prm = findParam (*p, "Strum")) prm->setValueNotifyingHost (1.0f);
        p->reset();
        auto stress = render (*p, sr, 256, 6.0, { { 0.0, 100, 127, true }, { 0.05, 100, 0, false },
                                                    { 0.5, 30, 127, true }, { 0.6, 31, 127, true }, { 0.62, 30, 0, false }, { 1.0, 31, 0, false } });
        const auto ss = measure (stress);
        const auto stail = measure (stress, (int) (5.0 * sr), (int) sr);
        std::printf ("  stress peak %.3f, tail %.6f\n", ss.peak, stail.peak);
        EXPECT (ss.finite && ss.peak < 1.0f, "stress settings: bad output");
        EXPECT (stail.peak < 1.0e-3f, "stress settings: notes hung (%.5f)", stail.peak);
        p->releaseResources();
    }

    // ---- 3. Progression mode: royal road on white keys C D E F, key of C ----
    {
        const double sr = 48000.0;
        auto p = make (sr, 128);
        std::printf ("\n[3] Progression mode, Royal Road in C (48 kHz / 128)\n");
        p->setCurrentProgram (2); // Bell Keys
        setChoice (*p, "Chord Mode", 2, 3);
        setChoice (*p, "Key", 0, 12);
        setChoice (*p, "Progression", 0, 7);
        p->reset();
        std::vector<NoteEvent> ev;
        const int keys[] { 60, 62, 64, 65 };
        for (int bar = 0; bar < 2; ++bar)
            for (int i = 0; i < 4; ++i)
            {
                const double t = (bar * 4 + i) * 1.0;
                ev.push_back ({ t, keys[i], 100, true });
                ev.push_back ({ t + 0.9, keys[i], 0, false });
            }
        // Last note-off at 7.9 s; allow ~5 s for the release + reverb tail.
        auto out = render (*p, sr, 128, 14.0, ev);
        const auto st = measure (out);
        const auto tail = measure (out, (int) (13.0 * sr), (int) sr);
        std::printf ("  peak %.3f rms %.4f tail %.6f\n", st.peak, st.rms, tail.peak);
        EXPECT (st.finite && st.peak < 1.0f && st.rms > 0.005, "progression render bad");
        EXPECT (tail.peak < 1.0e-3f, "progression: notes hung");
        writeWav (out, sr, outDir.getChildFile ("royal_road_C.wav"));
        p->releaseResources();
    }

    // ---- 4. Block-size and sample-rate independence ----
    {
        std::printf ("\n[4] Block sizes and sample rates\n");
        for (double sr : { 44100.0, 48000.0, 88200.0, 96000.0 })
            for (int block : { 1, 17, 64, 333, 1024, 4096 })
            {
                if (block == 1 && sr > 48000.0) continue; // slow, adds nothing
                auto p = make (sr, block);
                p->setCurrentProgram (3); // Cloud Pad, the densest
                setChoice (*p, "Chord Mode", 1, 3);
                setChoice (*p, "Chord Type", 6, 20);
                p->reset();
                auto out = render (*p, sr, block, 2.0, { { 0.0, 57, 100, true }, { 1.0, 57, 0, false } });
                const auto st = measure (out);
                std::printf ("  %6.0f Hz block %4d  peak %.3f rms %.4f\n", sr, block, st.peak, st.rms);
                EXPECT (st.finite && st.peak < 1.0f && st.rms > 0.005, "sr %.0f block %d bad", sr, block);
                p->releaseResources();
            }
    }

    // ---- 5. State save / restore ----
    {
        std::printf ("\n[5] State save/restore\n");
        auto a = make (48000.0, 512);
        a->setCurrentProgram (4);
        setChoice (*a, "Chord Mode", 2, 3);
        setChoice (*a, "Key", 7, 12);
        if (auto* prm = findParam (*a, "Cutoff")) prm->setValueNotifyingHost (0.123f);
        juce::MemoryBlock mb;
        a->getStateInformation (mb);

        auto b = make (48000.0, 512);
        b->setStateInformation (mb.getData(), (int) mb.getSize());
        int mismatches = 0;
        auto& pa = a->getParameters();
        auto& pb = b->getParameters();
        for (int i = 0; i < std::min (pa.size(), pb.size()); ++i)
            if (std::abs (pa[i]->getValue() - pb[i]->getValue()) > 1.0e-4f)
            {
                ++mismatches;
                std::printf ("  mismatch: %s %.4f vs %.4f\n", pa[i]->getName (64).toRawUTF8(), pa[i]->getValue(), pb[i]->getValue());
            }
        std::printf ("  %d parameters compared, %d mismatches, state %d bytes\n", pa.size(), mismatches, (int) mb.getSize());
        EXPECT (mismatches == 0, "state did not round-trip");
        EXPECT (b->getCurrentProgram() == 4, "program index not restored");
    }

    // ---- 6. Editor opens and closes (needs a display) ----
    if (testEditor)
    {
        std::printf ("\n[6] Editor\n");
        auto p = make (48000.0, 512);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditorIfNeeded());
        EXPECT (ed != nullptr, "no editor");
        if (ed != nullptr)
        {
            std::printf ("  editor %d x %d\n", ed->getWidth(), ed->getHeight());
            EXPECT (ed->getWidth() > 400 && ed->getHeight() > 300, "editor size odd");
            ed.reset();
        }
    }

    std::printf ("\n%s (%d failures)\n", failures == 0 ? "ALL TESTS PASSED" : "TESTS FAILED", failures);
    return failures == 0 ? 0 : 1;
}
