#include "Presets.h"
#include "Params.h"

using namespace ParamID;

const std::vector<Preset>& factoryPresets()
{
    // fmRatio and delayTime are choice indices (see ParamChoices).
    static const std::vector<Preset> p {
        { "Init", {} },

        { "Sugar Pluck", {
            { uniVoices, 5 }, { detune, 0.3f }, { shape, 0.0f }, { oscALevel, 0.8f }, { subLevel, 0.15f },
            { cutoff, 700.0f }, { resonance, 0.25f }, { fltEnvAmt, 0.7f },
            { fltAttack, 0.001f }, { fltDecay, 0.28f }, { fltSustain, 0.05f }, { fltRelease, 0.25f },
            { attack, 0.002f }, { decay, 0.55f }, { sustain, 0.0f }, { release, 0.3f },
            { chorusMix, 0.35f }, { delayMix, 0.2f }, { delayTime, 2 }, { delayFb, 0.35f },
            { reverbMix, 0.3f }, { reverbSize, 0.7f } } },

        { "Bell Keys", {
            { uniVoices, 3 }, { detune, 0.12f }, { shape, 0.6f }, { oscALevel, 0.3f },
            { fmLevel, 0.8f }, { fmRatio, 4 }, { fmAmount, 0.45f }, { fmDecay, 0.7f },
            { cutoff, 7000.0f }, { resonance, 0.1f }, { fltEnvAmt, 0.2f },
            { attack, 0.002f }, { decay, 1.6f }, { sustain, 0.25f }, { release, 0.8f },
            { chorusMix, 0.4f }, { reverbMix, 0.35f }, { reverbSize, 0.75f } } },

        { "Cloud Pad", {
            { uniVoices, 7 }, { detune, 0.45f }, { shape, 0.3f }, { oscALevel, 0.75f }, { subLevel, 0.1f },
            { cutoff, 2200.0f }, { resonance, 0.15f }, { fltEnvAmt, 0.25f },
            { fltAttack, 0.8f }, { fltDecay, 1.5f }, { fltSustain, 0.5f }, { fltRelease, 1.5f },
            { attack, 0.6f }, { decay, 1.0f }, { sustain, 0.85f }, { release, 1.6f },
            { chorusMix, 0.6f }, { chorusDepth, 0.5f }, { reverbMix, 0.55f }, { reverbSize, 0.88f } } },

        { "Square Lead", {
            { uniVoices, 3 }, { detune, 0.15f }, { shape, 1.0f }, { oscALevel, 0.8f },
            { cutoff, 4500.0f }, { resonance, 0.2f }, { fltEnvAmt, 0.2f },
            { attack, 0.005f }, { decay, 0.3f }, { sustain, 0.8f }, { release, 0.2f },
            { chorusMix, 0.2f }, { delayMix, 0.25f }, { delayTime, 2 }, { delayFb, 0.4f },
            { reverbMix, 0.25f } } },

        { "Glass Chords", {
            { uniVoices, 5 }, { detune, 0.25f }, { shape, 0.15f }, { oscALevel, 0.6f },
            { fmLevel, 0.45f }, { fmRatio, 2 }, { fmAmount, 0.35f }, { fmDecay, 0.5f },
            { cutoff, 2500.0f }, { resonance, 0.2f }, { fltEnvAmt, 0.5f },
            { fltDecay, 0.6f }, { fltSustain, 0.3f },
            { attack, 0.003f }, { decay, 0.9f }, { sustain, 0.4f }, { release, 0.6f },
            { chorusMix, 0.5f }, { reverbMix, 0.4f }, { reverbSize, 0.8f } } },

        { "Toy Box", {
            { uniVoices, 1 }, { shape, 1.0f }, { oscALevel, 0.25f },
            { fmLevel, 0.9f }, { fmRatio, 8 }, { fmAmount, 0.25f }, { fmDecay, 0.25f },
            { cutoff, 9000.0f }, { fltEnvAmt, 0.0f },
            { attack, 0.001f }, { decay, 0.45f }, { sustain, 0.0f }, { release, 0.35f },
            { delayMix, 0.3f }, { delayTime, 1 }, { delayFb, 0.45f }, { reverbMix, 0.3f } } },

        { "Future Saw Stack", {
            { uniVoices, 7 }, { detune, 0.55f }, { shape, 0.0f }, { oscALevel, 0.85f }, { subLevel, 0.3f },
            { cutoff, 1800.0f }, { resonance, 0.2f }, { fltEnvAmt, 0.45f },
            { fltAttack, 0.01f }, { fltDecay, 0.5f }, { fltSustain, 0.4f },
            { attack, 0.005f }, { decay, 0.6f }, { sustain, 0.7f }, { release, 0.35f },
            { chorusMix, 0.3f }, { reverbMix, 0.3f }, { reverbSize, 0.65f } } },
    };
    return p;
}

void applyPreset (juce::AudioProcessorValueTreeState& state, int index)
{
    const auto& presets = factoryPresets();
    if (! juce::isPositiveAndBelow (index, (int) presets.size()))
        return;

    static const char* soundParams[] {
        uniVoices, detune, shape, oscALevel, subLevel, fmLevel, fmRatio, fmAmount, fmDecay,
        cutoff, resonance, fltEnvAmt, fltAttack, fltDecay, fltSustain, fltRelease,
        attack, decay, sustain, release, velSens,
        chorusMix, chorusRate, chorusDepth, delayMix, delayTime, delayFb,
        reverbMix, reverbSize, reverbDamp, master
    };

    auto set = [&state] (const char* id, float normalised)
    {
        if (auto* p = state.getParameter (id))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (normalised);
            p->endChangeGesture();
        }
    };

    for (auto* id : soundParams)
        if (auto* p = state.getParameter (id))
            set (id, p->getDefaultValue());

    for (auto& [id, value] : presets[(size_t) index].values)
        if (auto* p = state.getParameter (id))
            set (id, p->convertTo0to1 (value));
}
