#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

struct Preset
{
    juce::String name;
    std::vector<std::pair<juce::String, float>> values;   // parameter id -> real value
};

const std::vector<Preset>& getFactoryPresets();
void applyFactoryPreset (juce::AudioProcessorValueTreeState&, int index);
