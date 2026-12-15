#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <array>

// Parameter snapshot shared by all voices; refreshed by the processor once per block.
struct VoiceParams
{
    int   uniVoices  = 5;
    float detune     = 0.3f;   // 0..1, maps to 0..50 cents spread
    float shape      = 0.0f;   // 0 = saw, 1 = square
    float oscALevel  = 0.8f;
    float subLevel   = 0.0f;

    float fmLevel    = 0.0f;
    float fmRatio    = 1.0f;
    float fmAmount   = 0.3f;
    float fmDecay    = 0.5f;   // seconds

    float cutoff     = 8000.0f;
    float resonance  = 0.2f;
    float fltEnvAmt  = 0.3f;   // 0..1, maps to 0..+7 octaves
    juce::ADSR::Parameters fltEnv { 0.001f, 0.3f, 0.2f, 0.3f };

    juce::ADSR::Parameters ampEnv { 0.002f, 0.4f, 0.6f, 0.3f };
    float velSens    = 0.6f;
};

class KumoVoice : public juce::SynthesiserVoice
{
public:
    explicit KumoVoice (const VoiceParams& sharedParams);

    bool canPlaySound (juce::SynthesiserSound*) override;
    void startNote (int midiNoteNumber, float velocity, juce::SynthesiserSound*, int currentPitchWheelPosition) override;
    void stopNote (float velocity, bool allowTailOff) override;
    void pitchWheelMoved (int newPitchWheelValue) override;
    void controllerMoved (int, int) override {}
    void setCurrentPlaybackSampleRate (double newRate) override;
    void renderNextBlock (juce::AudioBuffer<float>&, int startSample, int numSamples) override;
    using juce::SynthesiserVoice::renderNextBlock;

    static constexpr int maxUnison = 7;

private:
    void updateFrequencies();
    void updateFilterCoefficients (float envValue);

    const VoiceParams& params;

    int note = 60;
    float velocityGain = 1.0f;
    double pitchBendSemis = 0.0;
    double baseFreq = 261.6;

    std::array<double, maxUnison> phases {};
    std::array<double, maxUnison> incs {};
    std::array<float, maxUnison> panL {}, panR {};
    int activeUnison = 1;

    double subPhase = 0.0, subInc = 0.0;
    double carPhase = 0.0, carInc = 0.0, modPhase = 0.0, modInc = 0.0;
    float fmEnv = 0.0f, fmEnvMul = 1.0f;

    juce::ADSR ampEnv, fltEnv;

    // TPT state-variable low-pass, one per channel.
    struct Svf { float ic1 = 0.0f, ic2 = 0.0f; };
    Svf svfL, svfR;
    float g = 0.5f, k = 1.4f, a1 = 0.0f, a2 = 0.0f, a3 = 0.0f;
    int coeffCounter = 0;

    juce::Random random;
};

class KumoSound : public juce::SynthesiserSound
{
public:
    bool appliesToNote (int) override { return true; }
    bool appliesToChannel (int) override { return true; }
};
