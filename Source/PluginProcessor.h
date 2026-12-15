#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "ChordEngine.h"
#include "SynthVoice.h"
#include "Params.h"

class KumoSynthProcessor : public juce::AudioProcessor
{
public:
    KumoSynthProcessor();
    ~KumoSynthProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Called from the editor (message thread). Lock-free hand-off to the audio thread.
    // Returns false if the queue was full (the press is ignored rather than blocking).
    bool sendUiChord (int slot, bool isNoteOn, const std::vector<int>& notes, float velocity = 0.8f);

    // Current settings of the chord section, built from the parameters.
    ChordEngine::Settings currentChordSettings() const;

    juce::AudioProcessorValueTreeState state;
    juce::MidiKeyboardState keyboardState; // on-screen keyboard, goes through the chord engine

private:
    void updateVoiceParams();
    void updateEffects (int numSamples);
    void processDelay (juce::AudioBuffer<float>&, int numSamples);

    juce::Synthesiser synth;
    VoiceParams voiceParams;
    ChordEngine chordEngine;
    juce::MidiBuffer chordMidi;

    // UI -> audio command queue
    static constexpr int uiQueueSize = 256;
    juce::AbstractFifo uiFifo { uiQueueSize };
    std::array<ChordEngine::UiCommand, uiQueueSize> uiQueue;
    std::array<ChordEngine::UiCommand, uiQueueSize> uiScratch;
    juce::SpinLock uiWriteLock; // editor may send from more than one place, keep writers serialised

    // Effects
    juce::dsp::Chorus<float> chorus;
    juce::dsp::Reverb reverb;
    juce::AudioBuffer<float> delayBuffer;
    int delayWritePos = 0;
    juce::SmoothedValue<float> delaySamplesSmoothed;
    float delayLpL = 0.0f, delayLpR = 0.0f;
    juce::SmoothedValue<float> masterGain;
    double sampleRateHz = 44100.0;

    int currentProgram = 0;

    struct Raw
    {
        std::atomic<float>* p = nullptr;
        float get() const noexcept { return p->load (std::memory_order_relaxed); }
    };
    Raw pUni, pDetune, pShape, pOscA, pSub, pFmLevel, pFmRatio, pFmAmount, pFmDecay,
        pCutoff, pReso, pFltEnv, pFltA, pFltD, pFltS, pFltR, pA, pD, pS, pR, pVel,
        pChMix, pChRate, pChDepth, pDlMix, pDlTime, pDlFb, pRvMix, pRvSize, pRvDamp, pMaster,
        pChordMode, pChordType, pKey, pProg, pVoicing, pInv, pOct, pStrum;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KumoSynthProcessor)
};
