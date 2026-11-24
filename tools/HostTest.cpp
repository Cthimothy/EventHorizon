// Loads a built plugin binary (VST3) the way a DAW does, feeds it a short burst, reports output level
// (including the echo tail after the input stops).
// Usage: EventHorizonHostTest <path to .vst3> [sampleRate] [blockSize]
#include <juce_audio_processors/juce_audio_processors.h>

using namespace juce;

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    if (argc < 2) { std::printf ("usage: EventHorizonHostTest <plugin.vst3> [sr] [block]\n"); return 2; }

    const String path = argv[1];
    const double sr   = argc > 2 ? String (argv[2]).getDoubleValue() : 48000.0;
    const int block   = argc > 3 ? String (argv[3]).getIntValue() : 256;

    AudioPluginFormatManager fm;
    addDefaultFormatsToManager (fm);

    OwnedArray<PluginDescription> descs;
    for (auto* f : fm.getFormats())
        if (f->fileMightContainThisPluginType (path))
            f->findAllTypesForFile (descs, path);

    if (descs.isEmpty()) { std::printf ("No plugin found in %s\n", path.toRawUTF8()); return 1; }
    std::printf ("Found: %s (%s), %d in / %d out\n", descs[0]->name.toRawUTF8(), descs[0]->pluginFormatName.toRawUTF8(),
                 descs[0]->numInputChannels, descs[0]->numOutputChannels);

    String err;
    auto plugin = fm.createPluginInstance (*descs[0], sr, block, err);
    if (! plugin) { std::printf ("Load failed: %s\n", err.toRawUTF8()); return 1; }

    plugin->setPlayConfigDetails (2, 2, sr, block);
    plugin->prepareToPlay (sr, block);

    const int total = (int) (sr * 6.0);
    const int burst = (int) (sr * 0.5);
    float peak = 0.0f, tailPeak = 0.0f;
    AudioBuffer<float> buf (2, block);
    MidiBuffer midi;

    for (int pos = 0; pos < total; pos += block)
    {
        for (int i = 0; i < block; ++i)
        {
            const float v = pos + i < burst ? 0.3f * (float) std::sin (MathConstants<double>::twoPi * 220.0 * (pos + i) / sr) : 0.0f;
            buf.setSample (0, i, v);
            buf.setSample (1, i, v);
        }
        plugin->processBlock (buf, midi);
        const float m = buf.getMagnitude (0, block);
        peak = jmax (peak, m);
        if (pos > burst + (int) sr) tailPeak = jmax (tailPeak, m);
    }

    const bool ok = peak > 0.01f && tailPeak > 0.001f;
    std::printf ("Peak output: %.4f, echo tail peak: %.4f  -> %s\n", peak, tailPeak, ok ? "SOUND + TAIL" : "PROBLEM");
    plugin->releaseResources();
    return ok ? 0 : 1;
}
