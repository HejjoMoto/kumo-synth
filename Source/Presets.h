#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <utility>
#include <vector>

// Factory sounds. Presets only touch sound parameters; the chord settings are left
// as they are so switching sounds never changes what your keys play.
struct Preset
{
    const char* name;
    std::vector<std::pair<const char*, float>> values; // parameter ID -> real (unnormalised) value
};

const std::vector<Preset>& factoryPresets();

// Sets every sound parameter to its default and then applies the preset's values.
void applyPreset (juce::AudioProcessorValueTreeState& state, int index);
