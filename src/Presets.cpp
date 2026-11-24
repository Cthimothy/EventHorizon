#include "Presets.h"
#include "Parameters.h"

using namespace juce;

const std::vector<Preset>& getFactoryPresets()
{
    static const std::vector<Preset> presets
    {
        { "First Light",         { { ID::algorithm, 0 },  { ID::feedback, 0.90f }, { ID::blur, 0.20f }, { ID::drift, 0.40f } } },
        { "Binary Star",         { { ID::algorithm, 1 },  { ID::feedback, 0.95f }, { ID::blur, 0.30f }, { ID::drift, 0.55f } } },
        { "Event Horizon",       { { ID::algorithm, 2 },  { ID::feedback, 0.98f }, { ID::blur, 0.45f }, { ID::drift, 0.60f },
                                   { ID::lpf, 1 } } },
        { "Quad Pulsar",         { { ID::algorithm, 3 },  { ID::feedback, 0.85f }, { ID::blur, 0.15f }, { ID::drift, 0.80f },
                                   { ID::hpf, 1 } } },
        { "Accretion Disk",      { { ID::algorithm, 4 },  { ID::feedback, 0.96f }, { ID::blur, 0.55f }, { ID::drift, 0.70f },
                                   { ID::drive, 0.20f } } },
        { "Red Shift",           { { ID::algorithm, 5 },  { ID::feedback, 0.97f }, { ID::blur, 0.60f }, { ID::drift, 0.50f },
                                   { ID::lpf, 2 }, { ID::halfSpeed, 1 } } },
        { "Huge Void",           { { ID::algorithm, 6 },  { ID::feedback, 0.70f }, { ID::mix, 0.45f } } },
        { "Vast Void",           { { ID::algorithm, 7 },  { ID::feedback, 0.85f }, { ID::lpf, 1 } } },
        { "Heat Death",          { { ID::algorithm, 8 },  { ID::feedback, 1.00f }, { ID::mix, 0.60f }, { ID::lpf, 2 }, { ID::hpf, 1 } } },
        { "Stellar Dust",        { { ID::algorithm, 9 },  { ID::feedback, 0.78f }, { ID::blur, 0.40f }, { ID::drift, 0.50f } } },
        { "Oort Cloud",          { { ID::algorithm, 10 }, { ID::feedback, 0.80f }, { ID::blur, 0.60f }, { ID::drift, 0.70f } } },
        { "Nebula",              { { ID::algorithm, 11 }, { ID::feedback, 0.90f }, { ID::blur, 0.50f }, { ID::drift, 0.60f },
                                   { ID::lpf, 1 } } },
        { "Dark Matter",         { { ID::algorithm, 2 },  { ID::feedback, 0.99f }, { ID::blur, 0.80f }, { ID::drift, 0.30f },
                                   { ID::drive, 0.35f }, { ID::lpf, 3 }, { ID::supCom, 0.40f } } },
        { "Singularity Reverse", { { ID::algorithm, 4 },  { ID::feedback, 0.93f }, { ID::blur, 0.40f }, { ID::drift, 0.60f },
                                   { ID::reverse, 1 } } },
    };
    return presets;
}

void applyFactoryPreset (AudioProcessorValueTreeState& state, int index)
{
    const auto& presets = getFactoryPresets();
    if (! isPositiveAndBelow (index, (int) presets.size())) return;

    // Everything back to default first (levels are left alone), then the preset's values
    for (auto* p : state.processor.getParameters())
        if (auto* rp = dynamic_cast<RangedAudioParameter*> (p))
            if (rp->getParameterID() != ID::input && rp->getParameterID() != ID::output)
                rp->setValueNotifyingHost (rp->getDefaultValue());

    for (const auto& [id, v] : presets[(size_t) index].values)
        if (auto* rp = state.getParameter (id))
            rp->setValueNotifyingHost (rp->convertTo0to1 (v));
}
