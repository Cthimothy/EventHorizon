#include "Parameters.h"

using namespace juce;

StringArray algorithmNames()
{
    return { "Binary Orbit I",  "Binary Orbit II",  "Binary Orbit III",
             "Quad Orbit I",    "Quad Orbit II",    "Quad Orbit III",
             "Huge Void",       "Vast Void",        "Infinite Void",
             "Dust Small",      "Dust Medium",      "Dust Nebula" };
}

StringArray familyNames() { return { "BINARY", "QUAD", "VOID", "DUST" }; }

AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using P = AudioParameterFloat;
    using A = AudioParameterFloatAttributes;
    std::vector<std::unique_ptr<RangedAudioParameter>> ps;

    auto pct = [] (float v, int) { return String (roundToInt (v * 100.0f)) + "%"; };
    auto db  = [] (float v, int) { return (v > 0 ? "+" : "") + String (v, 1) + " dB"; };

    ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { ID::algorithm, 1 }, "Algorithm", algorithmNames(), 0));
    ps.push_back (std::make_unique<P> (ParameterID { ID::input, 1 }, "Input", NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f,
                                       A().withStringFromValueFunction (db)));
    ps.push_back (std::make_unique<P> (ParameterID { ID::output, 1 }, "Output", NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f,
                                       A().withStringFromValueFunction (db)));
    ps.push_back (std::make_unique<P> (ParameterID { ID::mix, 1 }, "Mix", NormalisableRange<float> (0.0f, 1.0f), 0.5f,
                                       A().withStringFromValueFunction (pct)));
    ps.push_back (std::make_unique<P> (ParameterID { ID::feedback, 1 }, "Feedback", NormalisableRange<float> (0.0f, 1.2f), 0.92f,
                                       A().withStringFromValueFunction ([] (float v, int) { return String (v, 2); })));
    ps.push_back (std::make_unique<P> (ParameterID { ID::blur, 1 }, "Blur", NormalisableRange<float> (0.0f, 1.0f), 0.25f,
                                       A().withStringFromValueFunction (pct)));
    ps.push_back (std::make_unique<P> (ParameterID { ID::drift, 1 }, "Drift", NormalisableRange<float> (0.0f, 1.0f), 0.45f,
                                       A().withStringFromValueFunction (pct)));
    ps.push_back (std::make_unique<P> (ParameterID { ID::drive, 1 }, "Drive", NormalisableRange<float> (0.0f, 1.0f), 0.0f,
                                       A().withStringFromValueFunction (pct)));
    ps.push_back (std::make_unique<P> (ParameterID { ID::supCom, 1 }, "Suppress/Compress", NormalisableRange<float> (-1.0f, 1.0f), 0.0f,
                                       A().withStringFromValueFunction ([] (float v, int)
                                       {
                                           if (std::abs (v) < 0.02f) return String ("Off");
                                           return (v < 0 ? "SUP " : "COM ") + String (roundToInt (std::abs (v) * 100.0f)) + "%";
                                       })));
    ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { ID::hpf, 1 }, "High-pass",
                                                          StringArray { "Off", "Low", "Mid", "High" }, 0));
    ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { ID::lpf, 1 }, "Low-pass",
                                                          StringArray { "Off", "Soft", "Dark", "Darker" }, 0));
    ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { ID::record, 1 }, "Record",
                                                          StringArray { "Off", "Group A", "Group B", "All" }, 3));
    ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { ID::reverse, 1 }, "Reverse", false));
    ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { ID::halfSpeed, 1 }, "Half Speed", false));

    return { ps.begin(), ps.end() };
}
