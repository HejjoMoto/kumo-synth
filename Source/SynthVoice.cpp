#include "SynthVoice.h"
#include <cmath>

namespace
{
    constexpr double twoPi = juce::MathConstants<double>::twoPi;

    // PolyBLEP residual for band-limited discontinuities.
    inline float polyBlep (double t, double dt) noexcept
    {
        if (t < dt)
        {
            t /= dt;
            return (float) (t + t - t * t - 1.0);
        }
        if (t > 1.0 - dt)
        {
            t = (t - 1.0) / dt;
            return (float) (t * t + t + t + 1.0);
        }
        return 0.0f;
    }

    // Per-voice output trim so a five-note chord of a bright unison saw stays well below 0 dBFS.
    constexpr float voiceGain = 0.22f;
}

KumoVoice::KumoVoice (const VoiceParams& p) : params (p) {}

bool KumoVoice::canPlaySound (juce::SynthesiserSound* s)
{
    return dynamic_cast<KumoSound*> (s) != nullptr;
}

void KumoVoice::setCurrentPlaybackSampleRate (double newRate)
{
    juce::SynthesiserVoice::setCurrentPlaybackSampleRate (newRate);
    if (newRate > 0.0)
    {
        ampEnv.setSampleRate (newRate);
        fltEnv.setSampleRate (newRate);
    }
}

void KumoVoice::updateFrequencies()
{
    const double sr = getSampleRate();
    if (sr <= 0.0)
        return;

    const double freq = baseFreq * std::pow (2.0, pitchBendSemis / 12.0);
    const double spreadCents = (double) params.detune * 50.0;

    for (int i = 0; i < activeUnison; ++i)
    {
        const double pos = activeUnison > 1 ? (2.0 * i / (activeUnison - 1) - 1.0) : 0.0; // -1..1
        const double f = freq * std::pow (2.0, pos * spreadCents / 1200.0);
        incs[(size_t) i] = juce::jmin (f / sr, 0.45);
    }

    subInc = juce::jmin (freq * 0.5 / sr, 0.45);
    carInc = juce::jmin (freq / sr, 0.45);
    modInc = juce::jmin (freq * params.fmRatio / sr, 0.45);
}

void KumoVoice::startNote (int midiNoteNumber, float velocity, juce::SynthesiserSound*, int pitchWheel)
{
    note = midiNoteNumber;
    baseFreq = juce::MidiMessage::getMidiNoteInHertz (note);
    velocityGain = 1.0f - params.velSens * (1.0f - juce::jlimit (0.0f, 1.0f, velocity));
    pitchWheelMoved (pitchWheel);

    activeUnison = juce::jlimit (1, maxUnison, params.uniVoices);
    const float norm = 1.0f / std::sqrt ((float) activeUnison);

    for (int i = 0; i < activeUnison; ++i)
    {
        // Random start phases keep the unison from phasing identically on every note.
        phases[(size_t) i] = activeUnison > 1 ? random.nextDouble() : 0.0;
        const float pos = activeUnison > 1 ? (2.0f * (float) i / (float) (activeUnison - 1) - 1.0f) : 0.0f;
        const float pan = 0.5f + 0.4f * pos; // 0.1 .. 0.9
        panL[(size_t) i] = std::sqrt (1.0f - pan) * norm * juce::MathConstants<float>::sqrt2;
        panR[(size_t) i] = std::sqrt (pan) * norm * juce::MathConstants<float>::sqrt2;
    }

    subPhase = carPhase = modPhase = 0.0;
    updateFrequencies();

    const double sr = getSampleRate();
    fmEnv = 1.0f;
    fmEnvMul = (float) std::exp (-1.0 / (juce::jmax (0.005, (double) params.fmDecay) * sr));

    svfL = {};
    svfR = {};
    coeffCounter = 0;

    ampEnv.setParameters (params.ampEnv);
    fltEnv.setParameters (params.fltEnv);
    ampEnv.reset();
    fltEnv.reset();
    ampEnv.noteOn();
    fltEnv.noteOn();
}

void KumoVoice::stopNote (float, bool allowTailOff)
{
    if (allowTailOff)
    {
        ampEnv.noteOff();
        fltEnv.noteOff();
    }
    else
    {
        ampEnv.reset();
        fltEnv.reset();
        clearCurrentNote();
    }
}

void KumoVoice::pitchWheelMoved (int value)
{
    pitchBendSemis = 2.0 * ((double) value - 8192.0) / 8192.0;
    if (isVoiceActive())
        updateFrequencies();
}

void KumoVoice::updateFilterCoefficients (float envValue)
{
    const double sr = getSampleRate();
    double fc = (double) params.cutoff * std::pow (2.0, (double) params.fltEnvAmt * 7.0 * (double) envValue);
    fc = juce::jlimit (20.0, sr * 0.45, fc);

    g = (float) std::tan (juce::MathConstants<double>::pi * fc / sr);
    k = 2.0f * (1.0f - 0.96f * juce::jlimit (0.0f, 1.0f, params.resonance));
    a1 = 1.0f / (1.0f + g * (g + k));
    a2 = g * a1;
    a3 = g * a2;
}

void KumoVoice::renderNextBlock (juce::AudioBuffer<float>& out, int startSample, int numSamples)
{
    if (! isVoiceActive())
        return;

    // Pick up envelope edits while a note is held (e.g. turning a knob during a pad).
    ampEnv.setParameters (params.ampEnv);
    fltEnv.setParameters (params.fltEnv);

    const float shape = juce::jlimit (0.0f, 1.0f, params.shape);
    const float oscA = params.oscALevel;
    const float sub = params.subLevel;
    const float fmLvl = params.fmLevel;
    const float fmIndex = params.fmAmount * 6.0f;
    const bool stereo = out.getNumChannels() > 1;
    float* left = out.getWritePointer (0);
    float* right = stereo ? out.getWritePointer (1) : nullptr;

    for (int s = 0; s < numSamples; ++s)
    {
        const float fEnv = fltEnv.getNextSample();
        if (coeffCounter-- <= 0)
        {
            updateFilterCoefficients (fEnv);
            coeffCounter = 8;
        }

        float l = 0.0f, r = 0.0f;

        if (oscA > 0.0f)
        {
            for (int i = 0; i < activeUnison; ++i)
            {
                double& ph = phases[(size_t) i];
                const double dt = incs[(size_t) i];

                float saw = (float) (2.0 * ph - 1.0) - polyBlep (ph, dt);
                float sq = (ph < 0.5 ? 1.0f : -1.0f) + polyBlep (ph, dt);
                double ph2 = ph + 0.5;
                if (ph2 >= 1.0) ph2 -= 1.0;
                sq -= polyBlep (ph2, dt);

                const float v = (saw + (sq - saw) * shape) * oscA;
                l += v * panL[(size_t) i];
                r += v * panR[(size_t) i];

                ph += dt;
                if (ph >= 1.0) ph -= 1.0;
            }
        }

        float mono = 0.0f;
        if (sub > 0.0f)
        {
            mono += sub * (float) std::sin (twoPi * subPhase);
            subPhase += subInc;
            if (subPhase >= 1.0) subPhase -= 1.0;
        }

        if (fmLvl > 0.0f)
        {
            const double mod = std::sin (twoPi * modPhase) * (double) (fmIndex * fmEnv);
            mono += fmLvl * (float) std::sin (twoPi * carPhase + mod);
            fmEnv *= fmEnvMul;
            carPhase += carInc;  if (carPhase >= 1.0) carPhase -= 1.0;
            modPhase += modInc;  if (modPhase >= 1.0) modPhase -= 1.0;
        }

        l += mono;
        r += mono;

        // Low-pass (Zavalishin TPT SVF)
        {
            float v3 = l - svfL.ic2;
            float v1 = a1 * svfL.ic1 + a2 * v3;
            float v2 = svfL.ic2 + a2 * svfL.ic1 + a3 * v3;
            svfL.ic1 = 2.0f * v1 - svfL.ic1;
            svfL.ic2 = 2.0f * v2 - svfL.ic2;
            l = v2;

            v3 = r - svfR.ic2;
            v1 = a1 * svfR.ic1 + a2 * v3;
            v2 = svfR.ic2 + a2 * svfR.ic1 + a3 * v3;
            svfR.ic1 = 2.0f * v1 - svfR.ic1;
            svfR.ic2 = 2.0f * v2 - svfR.ic2;
            r = v2;
        }

        const float amp = ampEnv.getNextSample() * velocityGain * voiceGain;

        if (stereo)
        {
            left[startSample + s] += l * amp;
            right[startSample + s] += r * amp;
        }
        else
        {
            left[startSample + s] += 0.5f * (l + r) * amp;
        }

        if (! ampEnv.isActive())
        {
            clearCurrentNote();
            break;
        }
    }
}
