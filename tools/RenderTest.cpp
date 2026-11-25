// Offline test: feeds a test phrase through every preset, then a stress run that switches
// algorithms and hits every footswitch. Writes WAVs, checks levels, snapshots the UI.
#include <juce_audio_formats/juce_audio_formats.h>
#include "../src/PluginProcessor.h"
#include "../src/PluginEditor.h"
#include "../src/Presets.h"
#include "../src/Parameters.h"

using namespace juce;

namespace
{
    constexpr double sr = 48000.0;
    constexpr int block = 256;

    // A soft minor chord swell plus a few plucks, for the first 3 seconds
    float testSignal (int i, int ch)
    {
        const double t = i / sr;
        if (t > 3.0) return 0.0f;
        double v = 0.0;
        for (double f : { 110.0, 130.81, 164.81, 196.0 })
            v += std::sin (MathConstants<double>::twoPi * f * (1.0 + ch * 0.002) * t) * 0.08;
        v *= std::min (1.0, t * 2.0) * std::min (1.0, (3.0 - t) * 4.0);
        for (double onset : { 0.5, 1.25, 2.1 })
            if (t >= onset)
                v += std::sin (MathConstants<double>::twoPi * 659.25 * t) * 0.25 * std::exp (-(t - onset) * 6.0);
        return (float) v;
    }

    void writeWav (const File& file, const AudioBuffer<float>& b)
    {
        file.deleteFile();
        if (auto stream = std::unique_ptr<OutputStream> (file.createOutputStream()))
            if (auto writer = WavAudioFormat().createWriterFor (stream, AudioFormatWriterOptions{}.withSampleRate (sr)
                                                                           .withNumChannels (2).withBitsPerSample (16)))
                writer->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
    }

    void setParam (EventHorizonProcessor& p, const String& id, float v)
    {
        if (auto* prm = p.state.getParameter (id)) prm->setValueNotifyingHost (prm->convertTo0to1 (v));
    }

    bool finiteBuffer (const AudioBuffer<float>& b)
    {
        for (int ch = 0; ch < b.getNumChannels(); ++ch)
            for (int i = 0; i < b.getNumSamples(); ++i)
                if (! std::isfinite (b.getSample (ch, i))) return false;
        return true;
    }

    void snapshot (EventHorizonProcessor& proc, const File& file)
    {
        std::unique_ptr<AudioProcessorEditor> editor (proc.createEditor());
        editor->setSize (HorizonPanel::W, HorizonPanel::H);
        editor->setVisible (true);
        int refreshed = 0;
        for (int i = 0; i < 20; ++i)   // let the display's smoothing catch up
            for (auto* child : editor->getChildren())
                if (auto* panel = dynamic_cast<HorizonPanel*> (child)) { panel->refresh(); ++refreshed; }
        std::printf ("snapshot %s: line levels %.3f %.3f phase %.3f lines %d alg %d, refreshed %d\n", file.getFileName().toRawUTF8(),
                     proc.viz().lineLevel[0].load(), proc.viz().lineLevel[1].load(), proc.viz().linePhase[0].load(),
                     proc.viz().numLines.load(), proc.viz().algorithm.load(), refreshed);
        auto img = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f);
        file.deleteFile();
        if (auto os = file.createOutputStream()) PNGImageFormat().writeImageToStream (img, *os);
    }
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    std::setvbuf (stdout, nullptr, _IONBF, 0);
    const File outDir = File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "renders");
    outDir.createDirectory();

    EventHorizonProcessor proc;
    proc.setPlayConfigDetails (2, 2, sr, block);
    const auto& presets = getFactoryPresets();
    int failures = 0;

    const int total = (int) (sr * 26.0);   // long enough for the 22-second orbit to come round
    const int tailStart = (int) (sr * 5.0);

    for (int p = 0; p < (int) presets.size(); ++p)
    {
        proc.setCurrentProgram (p);
        proc.prepareToPlay (sr, block);
        AudioBuffer<float> out (2, total), buf (2, block);
        MidiBuffer midi;
        const auto t0 = Time::getHighResolutionTicks();

        for (int pos = 0; pos < total; pos += block)
        {
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < block; ++i) buf.setSample (ch, i, testSignal (pos + i, ch));
            proc.processBlock (buf, midi);
            for (int ch = 0; ch < 2; ++ch) out.copyFrom (ch, pos, buf, ch, 0, block);
        }

        const double secs = Time::highResolutionTicksToSeconds (Time::getHighResolutionTicks() - t0);
        const float peak = out.getMagnitude (0, total);
        float tail = 0.0f;   // loudest 1-second window after the input has stopped
        for (int w = tailStart; w + (int) sr <= total; w += (int) sr)
            tail = jmax (tail, 0.5f * (out.getRMSLevel (0, w, (int) sr) + out.getRMSLevel (1, w, (int) sr)));
        const float side = out.getRMSLevel (0, tailStart, total - tailStart) - out.getRMSLevel (1, tailStart, total - tailStart);
        const bool ok = finiteBuffer (out) && peak > 0.05f && peak <= 1.0f && tail > 1.0e-4f;
        failures += ok ? 0 : 1;
        std::printf ("%-2d %-20s peak %.3f  tail rms %.4f  L-R %+.4f  %5.1fx realtime  %s\n",
                     p, presets[(size_t) p].name.toRawUTF8(), peak, tail, side, 26.0 / secs, ok ? "OK" : "CHECK");
        writeWav (outDir.getChildFile (String (p).paddedLeft ('0', 2) + " " + presets[(size_t) p].name + ".wav"), out);
    }

    // Stress: every algorithm in turn, plus reverse, half speed, erase, erase-all, feedback > 1
    {
        proc.setCurrentProgram (0);
        proc.prepareToPlay (sr, block);
        const int stressLen = (int) (sr * 30.0);
        AudioBuffer<float> out (2, stressLen), buf (2, block);
        MidiBuffer midi;
        for (int pos = 0; pos < stressLen; pos += block)
        {
            const double t = pos / sr;
            const int alg = (int) (t / 2.2) % 12;
            setParam (proc, ID::algorithm, (float) alg);
            setParam (proc, ID::reverse, std::fmod (t, 5.0) > 3.5 ? 1.0f : 0.0f);
            setParam (proc, ID::halfSpeed, std::fmod (t, 7.0) > 5.0 ? 1.0f : 0.0f);
            setParam (proc, ID::feedback, t > 20.0 && t < 25.0 ? 1.2f : 0.95f);
            setParam (proc, ID::blur, 0.5f + 0.5f * (float) std::sin (t));
            setParam (proc, ID::supCom, (float) std::sin (t * 0.3));
            setParam (proc, ID::drive, 0.5f);
            setParam (proc, ID::hpf, (float) ((int) t % 4));
            setParam (proc, ID::lpf, (float) ((int) (t * 0.7) % 4));
            proc.setEraseHeld (std::fmod (t, 6.0) > 5.6);
            if (std::abs (t - 26.0) < block / sr) proc.eraseAll();

            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < block; ++i) buf.setSample (ch, i, testSignal ((pos + i) % (int) (sr * 4.0), ch));
            proc.processBlock (buf, midi);
            for (int ch = 0; ch < 2; ++ch) out.copyFrom (ch, pos, buf, ch, 0, block);
        }
        proc.setEraseHeld (false);
        const float peak = out.getMagnitude (0, stressLen);
        const bool ok = finiteBuffer (out) && peak <= 1.0f && peak > 0.05f;
        failures += ok ? 0 : 1;
        std::printf ("\nStress run (all algorithms, reverse, half, erase, feedback 1.2): peak %.3f  %s\n", peak, ok ? "OK" : "CHECK");
        writeWav (outDir.getChildFile ("stress.wav"), out);
    }

    // No bleed: after a preset change (or STOP) the old memory must fade out and stay gone
    for (int mode = 0; mode < 2; ++mode)
    {
        proc.setCurrentProgram (0);   // First Light: 2-second orbits, so echoes are sounding at the switch
        proc.prepareToPlay (sr, block);
        AudioBuffer<float> buf (2, block);
        MidiBuffer midi;
        const int switchAt = (int) (sr * 4.0), len = (int) (sr * 8.0);
        float before = 0.0f, after = 0.0f;
        for (int pos = 0; pos < len; pos += block)
        {
            if (pos == switchAt) { if (mode == 0) proc.setCurrentProgram (7); else proc.stopAll(); }
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < block; ++i) buf.setSample (ch, i, pos < switchAt ? testSignal (pos + i, ch) : 0.0f);
            proc.processBlock (buf, midi);
            const float m = buf.getMagnitude (0, block);
            if (pos >= switchAt - (int) sr && pos < switchAt) before = jmax (before, m);
            if (pos >= switchAt + (int) (0.7 * sr)) after = jmax (after, m);
        }
        const bool ok = before > 0.01f && after < 1.0e-4f;
        failures += ok ? 0 : 1;
        std::printf ("%s: echoes before %.3f, after %.6f  %s\n", mode == 0 ? "Preset change (no bleed)" : "STOP button",
                     before, after, ok ? "OK" : "CHECK");
    }

    // UI snapshots with live memory in the display
    auto runFor = [&] (int program, double seconds)
    {
        proc.setCurrentProgram (program);
        proc.prepareToPlay (sr, block);
        AudioBuffer<float> buf (2, block);
        MidiBuffer midi;
        for (int pos = 0; pos < (int) (sr * seconds); pos += block)
        {
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < block; ++i) buf.setSample (ch, i, testSignal ((pos + i) % (int) (sr * 3.0), ch));
            proc.processBlock (buf, midi);
        }
    };
    runFor (0, 4.0);  snapshot (proc, outDir.getChildFile ("ui_orbit.png"));
    runFor (7, 3.0);  snapshot (proc, outDir.getChildFile ("ui_void.png"));
    runFor (11, 3.0); snapshot (proc, outDir.getChildFile ("ui_dust.png"));

    std::printf ("\n%d check(s) failed. Output in %s\n", failures, outDir.getFullPathName().toRawUTF8());
    return failures == 0 ? 0 : 1;
}
