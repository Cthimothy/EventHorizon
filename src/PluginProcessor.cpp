#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Parameters.h"
#include "Presets.h"

using namespace juce;

EventHorizonProcessor::EventHorizonProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "EventHorizon", createParameterLayout())
{
    pAlg   = state.getRawParameterValue (ID::algorithm);
    pIn    = state.getRawParameterValue (ID::input);
    pOut   = state.getRawParameterValue (ID::output);
    pMix   = state.getRawParameterValue (ID::mix);
    pFb    = state.getRawParameterValue (ID::feedback);
    pBlur  = state.getRawParameterValue (ID::blur);
    pDrift = state.getRawParameterValue (ID::drift);
    pDrive = state.getRawParameterValue (ID::drive);
    pSup   = state.getRawParameterValue (ID::supCom);
    pHpf   = state.getRawParameterValue (ID::hpf);
    pLpf   = state.getRawParameterValue (ID::lpf);
    pRec   = state.getRawParameterValue (ID::record);
    pRev   = state.getRawParameterValue (ID::reverse);
    pHalf  = state.getRawParameterValue (ID::halfSpeed);
}

bool EventHorizonProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != AudioChannelSet::stereo() && out != AudioChannelSet::mono()) return false;
    const auto in = layouts.getMainInputChannelSet();
    return in == AudioChannelSet::stereo() || in == AudioChannelSet::mono() || in.isDisabled();
}

void EventHorizonProcessor::prepareToPlay (double sr, int block)
{
    engine.prepare (sr);
    wet.setSize (2, jmax (16, block), false, true, true);
    for (auto* s : { &inGain, &outGain, &mixSm, &driveSm }) s->reset (sr, 0.03);
    inGain.setCurrentAndTargetValue (Decibels::decibelsToGain (pIn->load()));
    outGain.setCurrentAndTargetValue (Decibels::decibelsToGain (pOut->load()));
    mixSm.setCurrentAndTargetValue (pMix->load());
    driveSm.setCurrentAndTargetValue (pDrive->load());
    compEnv = 0.0f; compGain = 1.0f;
    dcL = dcR = 0.0f;
    dcG = (float) (1.0 - std::exp (-MathConstants<double>::twoPi * 10.0 / sr));
}

void EventHorizonProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer&)
{
    ScopedNoDenormals noDenormals;
    const int numIn  = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    const int n = buffer.getNumSamples();
    const double sr = getSampleRate() > 0 ? getSampleRate() : 48000.0;

    // Mono input -> both sides
    if (numIn == 1 && buffer.getNumChannels() > 1) buffer.copyFrom (1, 0, buffer, 0, 0, n);
    if (numIn == 0) buffer.clear();

    EngineParams ep;
    ep.algorithm = (int) pAlg->load();
    ep.feedback  = pFb->load();
    ep.blur      = pBlur->load();
    ep.drift     = pDrift->load();
    ep.supCom    = pSup->load();
    ep.hpf       = (int) pHpf->load();
    ep.lpf       = (int) pLpf->load();
    ep.record    = (int) pRec->load();
    ep.reverse   = pRev->load() > 0.5f;
    ep.half      = pHalf->load() > 0.5f;
    ep.eraseHeld = eraseHeld.load();

    inGain.setTargetValue (Decibels::decibelsToGain (pIn->load()));
    outGain.setTargetValue (Decibels::decibelsToGain (pOut->load()));
    mixSm.setTargetValue (pMix->load());
    driveSm.setTargetValue (pDrive->load());
    const float com = jmax (0.0f, ep.supCom);

    const float compAtt = 1.0f - (float) std::exp (-1.0 / (0.01 * sr));
    const float compRel = 1.0f - (float) std::exp (-1.0 / (0.3 * sr));
    const float compSm  = 1.0f - (float) std::exp (-1.0 / (0.05 * sr));

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (buffer.getNumChannels() > 1 ? 1 : 0);
    float inPk = 0.0f, outPk = 0.0f;
    bool lim = false, clip = false;

    for (int start = 0; start < n; start += wet.getNumSamples())
    {
        const int len = jmin (wet.getNumSamples(), n - start);
        float* wl = wet.getWritePointer (0);
        float* wr = wet.getWritePointer (1);

        // Input stage
        for (int i = 0; i < len; ++i)
        {
            const float g = inGain.getNextValue();
            const float l = L[start + i], r = R[start + i];
            clip = clip || std::abs (l) >= 0.999f || std::abs (r) >= 0.999f;
            wl[i] = l * g;
            wr[i] = r * g;
            inPk = jmax (inPk, std::abs (wl[i]), std::abs (wr[i]));
        }

        engine.process (wl, wr, wl, wr, len, ep);   // in-place: dry input -> wet memory

        for (int i = 0; i < len; ++i)
        {
            const float dryL = L[start + i], dryR = R[start + i];
            float xl = wl[i], xr = wr[i];

            // DRIVE: gentle, slightly asymmetric overdrive on the memory's output
            const float drive = driveSm.getNextValue();
            if (drive > 0.001f)
            {
                const float k = 1.0f + drive * 7.0f, b = 0.12f * drive;
                const float norm = 0.5f / std::tanh (k * 0.5f);
                const float amt = jmin (1.0f, drive * 3.0f);
                const float sl = (std::tanh (k * (xl + b)) - std::tanh (k * b)) * norm;
                const float sr2 = (std::tanh (k * (xr + b)) - std::tanh (k * b)) * norm;
                xl += (sl - xl) * amt;
                xr += (sr2 - xr) * amt;
            }
            dcL += (xl - dcL) * dcG;  xl -= dcL;
            dcR += (xr - dcR) * dcG;  xr -= dcR;

            // COMPRESSOR (right half of SUP|COM): keyed by incoming + recorded sound
            if (com > 0.001f)
            {
                const float det = 0.5f * (std::abs (dryL) + std::abs (dryR)) + 0.5f * (std::abs (xl) + std::abs (xr));
                compEnv += (det - compEnv) * (det > compEnv ? compAtt : compRel);
                const float target = jlimit (0.3f, 1.0f + 6.0f * com, std::pow (0.2f / (compEnv + 1.0e-4f), 0.75f * com));
                compGain += (target - compGain) * compSm;
                xl = xl * compGain + noise.bipolar() * 2.0e-5f * compGain * com;   // and the noise floor rises with it
                xr = xr * compGain + noise.bipolar() * 2.0e-5f * compGain * com;
            }

            const float m = mixSm.getNextValue();
            const float dryG = std::cos (m * MathConstants<float>::halfPi);
            const float wetG = std::sin (m * MathConstants<float>::halfPi);
            const float og = outGain.getNextValue();
            float ol = (dryL * dryG + xl * wetG) * og;
            float orr = (dryR * dryG + xr * wetG) * og;

            // Output limiter: clean below 0.9, soft tape-like ceiling above
            auto limit = [&lim] (float v)
            {
                const float a = std::abs (v);
                if (a <= 0.9f) return v;
                lim = true;
                return std::copysign (0.9f + 0.1f * std::tanh ((a - 0.9f) / 0.1f), v);
            };
            ol = limit (ol);
            orr = limit (orr);
            outPk = jmax (outPk, std::abs (ol), std::abs (orr));
            L[start + i] = ol;
            R[start + i] = orr;
        }
    }

    for (int ch = 2; ch < numOut; ++ch) buffer.clear (ch, 0, n);

    inPeak.store (jmax (inPk, inPeak.load()));
    outPeak.store (jmax (outPk, outPeak.load()));
    if (lim) limiting.store (true);
    if (clip) inputClip.store (true);
}

// ---------------------------------------------------------------------------
int EventHorizonProcessor::getNumPrograms() { return (int) getFactoryPresets().size(); }

void EventHorizonProcessor::setCurrentProgram (int index)
{
    if (! isPositiveAndBelow (index, getNumPrograms())) return;
    currentProgram = index;
    engine.requestStop();   // the old preset's memory fades out rather than bleeding into the new one
    applyFactoryPreset (state, index);
}

const String EventHorizonProcessor::getProgramName (int index)
{
    return isPositiveAndBelow (index, getNumPrograms()) ? getFactoryPresets()[(size_t) index].name : String();
}

void EventHorizonProcessor::getStateInformation (MemoryBlock& dest)
{
    auto s = state.copyState();
    s.setProperty ("program", currentProgram, nullptr);
    if (auto xml = s.createXml()) copyXmlToBinary (*xml, dest);
}

void EventHorizonProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (state.state.getType()))
        {
            auto s = ValueTree::fromXml (*xml);
            currentProgram = s.getProperty ("program", 0);
            engine.requestStop();   // a host preset / project load starts from a clean memory too
            state.replaceState (s);
        }
}

AudioProcessorEditor* EventHorizonProcessor::createEditor() { return new EventHorizonEditor (*this); }

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new EventHorizonProcessor(); }
