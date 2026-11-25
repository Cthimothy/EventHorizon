#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "DriftEngine.h"

class EventHorizonProcessor : public juce::AudioProcessor
{
public:
    EventHorizonProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Event Horizon"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 30.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // UI actions (footswitches)
    void setEraseHeld (bool held) { eraseHeld.store (held); }
    void eraseAll() { engine.requestEraseAll(); }
    void stopAll()  { engine.requestStop(); }   // fade the memory out, then wipe it
    bool isStopping() const { return engine.viz.stopping.load(); }

    juce::AudioProcessorValueTreeState state;
    const VizState& viz() const { return engine.viz; }
    std::atomic<float> inPeak { 0 }, outPeak { 0 };
    std::atomic<bool> limiting { false }, inputClip { false };

private:
    DriftEngine engine;
    std::atomic<bool> eraseHeld { false };
    int currentProgram = 0;

    juce::AudioBuffer<float> wet;
    juce::SmoothedValue<float> inGain, outGain, mixSm, driveSm;
    float compEnv = 0.0f, compGain = 1.0f;
    float dcL = 0.0f, dcR = 0.0f, dcG = 0.0f;
    Rng noise;

    std::atomic<float>* pAlg; std::atomic<float>* pIn; std::atomic<float>* pOut; std::atomic<float>* pMix;
    std::atomic<float>* pFb; std::atomic<float>* pBlur; std::atomic<float>* pDrift; std::atomic<float>* pDrive;
    std::atomic<float>* pSup; std::atomic<float>* pHpf; std::atomic<float>* pLpf; std::atomic<float>* pRec;
    std::atomic<float>* pRev; std::atomic<float>* pHalf;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EventHorizonProcessor)
};
