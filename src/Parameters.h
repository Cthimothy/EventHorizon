#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace ID
{
    inline const juce::String algorithm { "algorithm" };
    inline const juce::String input     { "input" };
    inline const juce::String output    { "output" };
    inline const juce::String mix       { "mix" };
    inline const juce::String feedback  { "feedback" };
    inline const juce::String blur      { "blur" };
    inline const juce::String drift     { "drift" };
    inline const juce::String drive     { "drive" };
    inline const juce::String supCom    { "supCom" };
    inline const juce::String hpf       { "hpf" };
    inline const juce::String lpf       { "lpf" };
    inline const juce::String record    { "record" };
    inline const juce::String reverse   { "reverse" };
    inline const juce::String halfSpeed { "halfSpeed" };
}

// 12 algorithms: 4 families x 3 sizes
enum class Family { twoLines = 0, fourLines = 1, reverb = 2, granular = 3 };

inline Family familyOf (int alg)  { return (Family) juce::jlimit (0, 3, alg / 3); }
inline int    variantOf (int alg) { return juce::jlimit (0, 2, alg % 3); }

juce::StringArray algorithmNames();
juce::StringArray familyNames();       // short ring labels
juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
