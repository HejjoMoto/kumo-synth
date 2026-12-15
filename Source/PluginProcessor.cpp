#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

using APVTS = juce::AudioProcessorValueTreeState;

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using namespace juce;
    using namespace ParamID;
    APVTS::ParameterLayout layout;

    auto pid = [] (const char* id) { return ParameterID { id, 1 }; };

    auto time = [] (float minS, float maxS, float centreS)
    {
        NormalisableRange<float> r (minS, maxS);
        r.setSkewForCentre (centreS);
        return r;
    };

    auto secs = AudioParameterFloatAttributes().withLabel ("s")
                    .withStringFromValueFunction ([] (float v, int)
                    {
                        return v < 1.0f ? String (roundToInt (v * 1000.0f)) + " ms" : String (v, 2) + " s";
                    });
    auto pct = AudioParameterFloatAttributes()
                    .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100.0f)) + "%"; });

    auto addPct = [&] (const char* id, const char* name, float def)
    {
        layout.add (std::make_unique<AudioParameterFloat> (pid (id), name, NormalisableRange<float> (0.0f, 1.0f), def, pct));
    };
    auto addTime = [&] (const char* id, const char* name, float minS, float maxS, float centre, float def)
    {
        layout.add (std::make_unique<AudioParameterFloat> (pid (id), name, time (minS, maxS, centre), def, secs));
    };

    // Oscillators
    layout.add (std::make_unique<AudioParameterInt> (pid (uniVoices), "Unison Voices", 1, 7, 5));
    addPct (detune, "Detune", 0.3f);
    addPct (shape, "Saw > Square", 0.0f);
    addPct (oscALevel, "Osc A Level", 0.8f);
    addPct (subLevel, "Sub Level", 0.0f);
    addPct (fmLevel, "FM Bell Level", 0.0f);
    layout.add (std::make_unique<AudioParameterChoice> (pid (fmRatio), "FM Ratio", ParamChoices::fmRatios, 4));
    addPct (fmAmount, "FM Amount", 0.4f);
    addTime (fmDecay, "FM Decay", 0.01f, 4.0f, 0.5f, 0.6f);

    // Filter
    {
        NormalisableRange<float> r (20.0f, 20000.0f);
        r.setSkewForCentre (1000.0f);
        layout.add (std::make_unique<AudioParameterFloat> (pid (cutoff), "Cutoff", r, 8000.0f,
            AudioParameterFloatAttributes().withLabel ("Hz")
                .withStringFromValueFunction ([] (float v, int)
                {
                    return v >= 1000.0f ? String (v / 1000.0f, 1) + " kHz" : String (roundToInt (v)) + " Hz";
                })));
    }
    addPct (resonance, "Resonance", 0.2f);
    addPct (fltEnvAmt, "Filter Env Amount", 0.3f);
    addTime (fltAttack, "Filter Attack", 0.001f, 5.0f, 0.3f, 0.001f);
    addTime (fltDecay, "Filter Decay", 0.005f, 5.0f, 0.5f, 0.3f);
    addPct (fltSustain, "Filter Sustain", 0.2f);
    addTime (fltRelease, "Filter Release", 0.005f, 5.0f, 0.5f, 0.3f);

    // Amp
    addTime (attack, "Attack", 0.001f, 5.0f, 0.3f, 0.002f);
    addTime (decay, "Decay", 0.005f, 5.0f, 0.5f, 0.4f);
    addPct (sustain, "Sustain", 0.6f);
    addTime (release, "Release", 0.005f, 5.0f, 0.5f, 0.3f);
    addPct (velSens, "Velocity Sensitivity", 0.6f);

    // Effects
    addPct (chorusMix, "Chorus Mix", 0.3f);
    layout.add (std::make_unique<AudioParameterFloat> (pid (chorusRate), "Chorus Rate",
        NormalisableRange<float> (0.05f, 5.0f, 0.0f, 0.5f), 0.6f, AudioParameterFloatAttributes().withLabel ("Hz")
            .withStringFromValueFunction ([] (float v, int) { return String (v, 2) + " Hz"; })));
    addPct (chorusDepth, "Chorus Depth", 0.35f);
    addPct (delayMix, "Delay Mix", 0.0f);
    layout.add (std::make_unique<AudioParameterChoice> (pid (delayTime), "Delay Time", ParamChoices::delayTimes, 2));
    addPct (delayFb, "Delay Feedback", 0.35f);
    addPct (reverbMix, "Reverb Mix", 0.25f);
    addPct (reverbSize, "Reverb Size", 0.7f);
    addPct (reverbDamp, "Reverb Damping", 0.5f);
    layout.add (std::make_unique<AudioParameterFloat> (pid (master), "Master",
        NormalisableRange<float> (-24.0f, 6.0f), -3.0f, AudioParameterFloatAttributes().withLabel ("dB")
            .withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " dB"; })));

    // Chords
    layout.add (std::make_unique<AudioParameterChoice> (pid (chordMode), "Chord Mode", ParamChoices::chordModes, 0));
    layout.add (std::make_unique<AudioParameterChoice> (pid (chordType), "Chord Type", Chords::typeNames(), 2));
    layout.add (std::make_unique<AudioParameterChoice> (pid (key), "Key", ParamChoices::keys, 0));
    layout.add (std::make_unique<AudioParameterChoice> (pid (progression), "Progression", Chords::progressionNames(), 0));
    layout.add (std::make_unique<AudioParameterChoice> (pid (voicing), "Voicing", ParamChoices::voicings, 0));
    layout.add (std::make_unique<AudioParameterInt> (pid (inversion), "Inversion", 0, 3, 0));
    layout.add (std::make_unique<AudioParameterInt> (pid (chordOctave), "Chord Octave", -2, 2, 0));
    layout.add (std::make_unique<AudioParameterFloat> (pid (strum), "Strum",
        NormalisableRange<float> (0.0f, 150.0f), 0.0f, AudioParameterFloatAttributes().withLabel ("ms")
            .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + " ms"; })));

    return layout;
}

//==============================================================================
KumoSynthProcessor::KumoSynthProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "KumoSynth", createParameterLayout())
{
    auto bind = [this] (Raw& r, const char* id)
    {
        r.p = state.getRawParameterValue (id);
        jassert (r.p != nullptr);
    };

    using namespace ParamID;
    bind (pUni, uniVoices);    bind (pDetune, detune);    bind (pShape, shape);       bind (pOscA, oscALevel);
    bind (pSub, subLevel);     bind (pFmLevel, fmLevel);  bind (pFmRatio, fmRatio);   bind (pFmAmount, fmAmount);
    bind (pFmDecay, fmDecay);  bind (pCutoff, cutoff);    bind (pReso, resonance);    bind (pFltEnv, fltEnvAmt);
    bind (pFltA, fltAttack);   bind (pFltD, fltDecay);    bind (pFltS, fltSustain);   bind (pFltR, fltRelease);
    bind (pA, attack);         bind (pD, decay);          bind (pS, sustain);         bind (pR, release);
    bind (pVel, velSens);      bind (pChMix, chorusMix);  bind (pChRate, chorusRate); bind (pChDepth, chorusDepth);
    bind (pDlMix, delayMix);   bind (pDlTime, delayTime); bind (pDlFb, delayFb);      bind (pRvMix, reverbMix);
    bind (pRvSize, reverbSize); bind (pRvDamp, reverbDamp); bind (pMaster, master);
    bind (pChordMode, chordMode); bind (pChordType, chordType); bind (pKey, key);     bind (pProg, progression);
    bind (pVoicing, voicing);  bind (pInv, inversion);    bind (pOct, chordOctave);   bind (pStrum, strum);

    constexpr int numVoices = 24;
    for (int i = 0; i < numVoices; ++i)
        synth.addVoice (new KumoVoice (voiceParams));
    synth.addSound (new KumoSound());
    synth.setNoteStealingEnabled (true);

    updateVoiceParams();
}

//==============================================================================
void KumoSynthProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sampleRateHz = sampleRate;
    synth.setCurrentPlaybackSampleRate (sampleRate);

    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) juce::jmax (1, samplesPerBlock), 2 };
    chorus.prepare (spec);
    chorus.setCentreDelay (8.0f);
    chorus.setFeedback (0.0f);
    reverb.prepare (spec);

    delayBuffer.setSize (2, (int) (sampleRate * 4.0) + 4);
    delayBuffer.clear();
    delayWritePos = 0;
    delaySamplesSmoothed.reset (sampleRate, 0.08);
    masterGain.reset (sampleRate, 0.02);
    masterGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pMaster.get()));

    chordMidi.ensureSize (4096);
    reset();
}

void KumoSynthProcessor::releaseResources() {}

void KumoSynthProcessor::reset()
{
    synth.allNotesOff (0, false);
    chordEngine.reset();
    chorus.reset();
    reverb.reset();
    delayBuffer.clear();
    delayLpL = delayLpR = 0.0f;
    delaySamplesSmoothed.setCurrentAndTargetValue (0.0f);
    delaySamplesSmoothed.reset (sampleRateHz, 0.08);
}

bool KumoSynthProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

//==============================================================================
ChordEngine::Settings KumoSynthProcessor::currentChordSettings() const
{
    ChordEngine::Settings s;
    s.mode = (Chords::Mode) juce::jlimit (0, 2, (int) pChordMode.get());
    s.chordType = (int) pChordType.get();
    s.key = (int) pKey.get();
    s.progression = (int) pProg.get();
    s.voicing = (Chords::Voicing) juce::jlimit (0, 2, (int) pVoicing.get());
    s.inversion = (int) pInv.get();
    s.octaveShift = (int) pOct.get();
    s.strumSamples = juce::roundToInt (pStrum.get() * 0.001 * sampleRateHz);
    return s;
}

void KumoSynthProcessor::updateVoiceParams()
{
    auto& v = voiceParams;
    v.uniVoices = juce::roundToInt (pUni.get());
    v.detune = pDetune.get();
    v.shape = pShape.get();
    v.oscALevel = pOscA.get();
    v.subLevel = pSub.get();
    v.fmLevel = pFmLevel.get();
    v.fmRatio = ParamChoices::fmRatioValues[juce::jlimit (0, 8, (int) pFmRatio.get())];
    v.fmAmount = pFmAmount.get();
    v.fmDecay = pFmDecay.get();
    v.cutoff = pCutoff.get();
    v.resonance = pReso.get();
    v.fltEnvAmt = pFltEnv.get();
    v.fltEnv = { pFltA.get(), pFltD.get(), pFltS.get(), pFltR.get() };
    v.ampEnv = { pA.get(), pD.get(), pS.get(), pR.get() };
    v.velSens = pVel.get();
}

void KumoSynthProcessor::updateEffects (int)
{
    chorus.setMix (pChMix.get());
    chorus.setRate (pChRate.get());
    chorus.setDepth (pChDepth.get());

    juce::dsp::Reverb::Parameters rp;
    const float mix = pRvMix.get();
    rp.roomSize = pRvSize.get();
    rp.damping = pRvDamp.get();
    rp.width = 1.0f;
    rp.wetLevel = mix * 0.33f;          // JUCE scales wet by 3x internally
    rp.dryLevel = 0.5f * (1.0f - 0.4f * mix); // and dry by 2x
    reverb.setParameters (rp);

    masterGain.setTargetValue (juce::Decibels::decibelsToGain (pMaster.get()));
}

void KumoSynthProcessor::processDelay (juce::AudioBuffer<float>& buffer, int numSamples)
{
    const float mix = pDlMix.get();
    double bpm = 120.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto b = pos->getBpm())
                if (*b > 1.0)
                    bpm = *b;

    const double beats = ParamChoices::delayBeats[juce::jlimit (0, 5, (int) pDlTime.get())];
    const int bufLen = delayBuffer.getNumSamples();
    const float target = (float) juce::jlimit (1.0, (double) bufLen - 4.0, beats * 60.0 / bpm * sampleRateHz);

    if (delaySamplesSmoothed.getCurrentValue() <= 0.0f)
        delaySamplesSmoothed.setCurrentAndTargetValue (target);
    else
        delaySamplesSmoothed.setTargetValue (target);

    const float fb = juce::jlimit (0.0f, 0.9f, pDlFb.get());
    const float lpCoeff = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * 5000.0f / (float) sampleRateHz);

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    float* dl = delayBuffer.getWritePointer (0);
    float* dr = delayBuffer.getWritePointer (1);

    for (int i = 0; i < numSamples; ++i)
    {
        const float d = delaySamplesSmoothed.getNextValue();
        float readPos = (float) delayWritePos - d;
        if (readPos < 0.0f) readPos += (float) bufLen;
        const int i0 = (int) readPos;
        const int i1 = (i0 + 1) % bufLen;
        const float frac = readPos - (float) i0;
        const float outL = dl[i0] + frac * (dl[i1] - dl[i0]);
        const float outR = dr[i0] + frac * (dr[i1] - dr[i0]);

        const float inMono = 0.5f * (L[i] + (R != nullptr ? R[i] : L[i]));

        // Ping-pong: the input enters on the left, each repeat crosses sides; repeats get darker.
        delayLpL += lpCoeff * (outR * fb - delayLpL);
        delayLpR += lpCoeff * (outL * fb - delayLpR);
        dl[delayWritePos] = inMono + delayLpL;
        dr[delayWritePos] = delayLpR;

        L[i] += mix * outL;
        if (R != nullptr)
            R[i] += mix * outR;

        if (++delayWritePos >= bufLen)
            delayWritePos = 0;
    }
}

bool KumoSynthProcessor::sendUiChord (int slot, bool isNoteOn, const std::vector<int>& notes, float velocity)
{
    const juce::SpinLock::ScopedLockType lock (uiWriteLock);

    ChordEngine::UiCommand c;
    c.isNoteOn = isNoteOn;
    c.slot = slot;
    c.velocity = velocity;
    c.numNotes = juce::jmin ((int) notes.size(), ChordEngine::maxChordNotes);
    for (int i = 0; i < c.numNotes; ++i)
        c.notes[(size_t) i] = notes[(size_t) i];

    const auto scope = uiFifo.write (1);
    if (scope.blockSize1 + scope.blockSize2 < 1)
        return false;

    uiQueue[(size_t) (scope.blockSize1 > 0 ? scope.startIndex1 : scope.startIndex2)] = c;
    return true;
}

void KumoSynthProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();

    buffer.clear();

    // On-screen keyboard notes join the host's MIDI, so they are chorded too.
    keyboardState.processNextMidiBuffer (midi, 0, numSamples, true);

    int numUi = 0;
    {
        const auto scope = uiFifo.read (uiFifo.getNumReady());
        for (int i = 0; i < scope.blockSize1; ++i) uiScratch[(size_t) numUi++] = uiQueue[(size_t) (scope.startIndex1 + i)];
        for (int i = 0; i < scope.blockSize2; ++i) uiScratch[(size_t) numUi++] = uiQueue[(size_t) (scope.startIndex2 + i)];
    }

    updateVoiceParams();
    updateEffects (numSamples);

    chordMidi.clear();
    chordEngine.process (midi, chordMidi, numSamples, currentChordSettings(), uiScratch.data(), numUi);

    synth.renderNextBlock (buffer, chordMidi, 0, numSamples);

    if (buffer.getNumChannels() >= 2)
    {
        juce::dsp::AudioBlock<float> block (buffer);
        juce::dsp::ProcessContextReplacing<float> ctx (block);
        chorus.process (ctx);
        processDelay (buffer, numSamples);
        reverb.process (ctx);
    }
    else
    {
        processDelay (buffer, numSamples);
    }

    // Master gain, then a soft safety limiter: transparent below -1.9 dBFS,
    // smoothly saturating above it so the output can never exceed 0 dBFS.
    for (int i = 0; i < numSamples; ++i)
    {
        const float gain = masterGain.getNextValue();
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            float& x = buffer.getWritePointer (ch)[i];
            float y = x * gain;
            constexpr float knee = 0.8f;
            const float a = std::abs (y);
            if (a > knee)
                y = std::copysign (knee + 0.18f * std::tanh ((a - knee) / 0.18f), y);
            if (! std::isfinite (y))
                y = 0.0f;
            x = y;
        }
    }

    midi.clear();
}

//==============================================================================
int KumoSynthProcessor::getNumPrograms() { return (int) factoryPresets().size(); }

void KumoSynthProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, getNumPrograms()))
        return;
    currentProgram = index;
    applyPreset (state, index);
}

const juce::String KumoSynthProcessor::getProgramName (int index)
{
    return juce::isPositiveAndBelow (index, getNumPrograms()) ? factoryPresets()[(size_t) index].name : "";
}

void KumoSynthProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto s = state.copyState();
    s.setProperty ("program", currentProgram, nullptr);
    if (auto xml = s.createXml())
        copyXmlToBinary (*xml, destData);
}

void KumoSynthProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (xml->hasTagName (state.state.getType()))
        {
            auto s = juce::ValueTree::fromXml (*xml);
            currentProgram = juce::jlimit (0, getNumPrograms() - 1, (int) s.getProperty ("program", 0));
            state.replaceState (s);
        }
    }
}

juce::AudioProcessorEditor* KumoSynthProcessor::createEditor()
{
    return new KumoSynthEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new KumoSynthProcessor();
}
