#pragma once
#include <juce_core/juce_core.h>
#include <array>
#include <atomic>
#include <vector>

// ---------------------------------------------------------------------------
// Settings the processor hands to the engine each block
struct EngineParams
{
    int   algorithm = 1;        // 0..11
    float feedback  = 0.92f;    // 0..1.2 (1.0 = endless)
    float blur      = 0.25f;
    float drift     = 0.45f;
    float supCom    = 0.0f;     // -1 suppressor .. 0 off .. +1 compressor (compressor is done by the processor)
    int   hpf = 0, lpf = 0;     // 0 = off, 1..3 fixed cutoffs
    int   record    = 3;        // 0 off, 1 group A, 2 group B, 3 all
    bool  reverse   = false;
    bool  half      = false;
    bool  eraseHeld = false;
};

// Read by the UI (written once per control block by the audio thread)
struct VizState
{
    static constexpr int maxGrains = 48;
    std::atomic<int> algorithm { 1 };
    std::atomic<int> numLines  { 2 };
    std::array<std::atomic<float>, 4> lineLevel {}, linePhase {}, linePan {};
    std::array<std::atomic<float>, 8> voidLevel {};
    std::array<std::atomic<float>, maxGrains> grainPos {}, grainPan {}, grainAmp {};
    std::atomic<float> transfer { 0.0f };
    std::atomic<bool> stopping { false };
};

// ---------------------------------------------------------------------------
struct Rng
{
    uint32_t s = 0x9E3779B9u;
    float next01() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (s >> 8) * (1.0f / 16777216.0f); }
    float bipolar() { return next01() * 2.0f - 1.0f; }
};

struct OnePole   // TPT one-pole
{
    float g = 0.5f, s = 0.0f;
    void setHz (double hz, double sr);
    float lp (float x) { const float v = (x - s) * g; const float y = v + s; s = y + v; return y; }
    float hp (float x) { return x - lp (x); }
    void reset() { s = 0.0f; }
};

// Filters inside every feedback path: DC blocker + the HPF/LPF buttons (+ optional fixed damping)
struct LoopFilter
{
    OnePole dc, hp, lp, damp;
    int hpMode = 0, lpMode = 0;
    bool useDamp = false;
    void configure (int hpm, int lpm, double sr, double dampHz = 0.0);
    float process (float x)
    {
        x = dc.hp (x);
        if (hpMode) x = hp.hp (x);
        if (lpMode) x = lp.lp (x);
        if (useDamp) x = damp.lp (x);
        return x;
    }
    void reset() { dc.reset(); hp.reset(); lp.reset(); damp.reset(); }
};

struct Line   // circular buffer with interpolated reads by delay (samples)
{
    std::vector<float> buf;
    int size = 0, w = 0;

    void allocate (int n) { buf.assign ((size_t) n + 8, 0.0f); size = (int) buf.size(); w = 0; }
    void clear() { std::fill (buf.begin(), buf.end(), 0.0f); }
    void write (float x) { buf[(size_t) w] = x; if (++w >= size) w = 0; }
    float read (double delay) const { return readAbs ((double) w - delay); }
    float readAbs (double pos) const;
    void eraseRange (double delayFrom, double length, double fade);   // zero a region (with fades)
};

// Two cross-faded read taps that move through the buffer at any speed (reverse, half speed)
struct VariReader
{
    double vs = 0.0;
    float dual (const Line& line, double len, double mod, double speed);
    void reset() { vs = 0.0; }
};

// Slowly changing chaos (Lorenz) driving asynchronous LFOs
struct Modulator
{
    double x = 0.1, y = 0.0, z = 20.0;
    std::array<double, 4> phaseA { 0.0, 0.25, 0.5, 0.75 }, phaseB { 0.1, 0.6, 0.35, 0.85 };
    void step (double dtSec, std::array<float, 4>& outA, std::array<float, 4>& outB);
};

struct Ctl
{
    float fb = 0.9f, blur = 0, drift = 0, eraseGate = 1, recA = 1, recB = 1;
    double speed = 1.0;
    const std::array<float, 4>* lfoA = nullptr;   // stereo position / grain position
    const std::array<float, 4>* lfoB = nullptr;   // delay-time shift
};

// ---------------------------------------------------------------------------
// Families 1+2: two or four prime-length delay lines shifting against each other
class OrbitEngine
{
public:
    void prepare (double sr);
    void setAlgorithm (bool four, int variant);
    void setFilters (int hp, int lp);
    void process (float inL, float inR, const Ctl&, float& outL, float& outR);
    void clear();
    void publish (VizState&) const;

private:
    double sr = 48000.0;
    std::array<Line, 4> lines;
    std::array<VariReader, 4> readers;
    std::array<LoopFilter, 4> filters;
    std::array<double, 4> len {};
    std::array<bool, 4> active { true, true, false, false };
    std::array<float, 4> level {}, panNow {};
    float blend = 0.0f;
    bool four = false;
    double counter = 0.0;
};

// Family 3: giant reverb (8-line feedback delay network with discrete early echoes)
class VoidEngine
{
public:
    void prepare (double sr);
    void setVariant (int v);
    void setFilters (int hp, int lp);
    void process (float inL, float inR, const Ctl&, float& outL, float& outR);
    void eraseRandom (Rng&);
    void clear();
    void publish (VizState&) const;

private:
    struct Allpass
    {
        std::vector<float> b; int i = 0; float g = 0.6f;
        float process (float x) { const float d = b[(size_t) i]; const float y = d - g * x; b[(size_t) i] = x + g * y; if (++i >= (int) b.size()) i = 0; return y; }
    };

    double sr = 48000.0;
    int variant = 0;
    std::array<Line, 8> lines;
    std::array<LoopFilter, 8> filters;
    std::array<double, 8> len {};
    std::array<float, 8> level {};
    std::array<double, 8> modPhase {};
    std::array<Allpass, 4> diffL, diffR;
    Line preL, preR;
    std::array<double, 7> tapTime {};
    Line postL, postR;              // for reverse / half-speed playback of the reverb
    VariReader postRdL, postRdR;
    float postBlend = 0.0f;
    double lastFb = -1.0;
    std::array<float, 8> gain {};
    void updateDecay (float fb);
};

// Family 4: asynchronous granular stereo delay
class DustEngine
{
public:
    void prepare (double sr);
    void setVariant (int v);
    void setFilters (int hp, int lp);
    void process (float inL, float inR, const Ctl&, float& outL, float& outR);
    void eraseRandom (Rng&);
    void clear();
    void publish (VizState&) const;

private:
    struct Grain { bool on = false; double pos = 0, inc = 1; int age = 0, len = 1; float pan = 0, amp = 1; int src = 0; float win = 0; double delay = 0; };

    double sr = 48000.0;
    int variant = 0, clouds = 2;
    double grainSec = 0.1, delaySec = 1.0, density = 10.0;
    Line bufL, bufR;
    LoopFilter filtL, filtR;
    std::array<Grain, VizState::maxGrains> grains;
    std::array<double, 3> countdown {};
    Rng rng;
    void spawn (int cloud, const Ctl&);
};

// ---------------------------------------------------------------------------
class DriftEngine
{
public:
    void prepare (double sampleRate);
    // Processes one block. in = dry input (after input gain), out = wet signal.
    void process (const float* inL, const float* inR, float* outL, float* outR, int n, const EngineParams&);
    void requestEraseAll() { eraseAllRequest.store (true); }
    void requestStop()     { stopRequest.store (true); }   // fade the memory out, then wipe it

    VizState viz;

private:
    enum EngineId { orbit = 0, voidE = 1, dust = 2 };
    static EngineId engineFor (int alg);
    void applyAlgorithm (int alg);
    void renderEngine (EngineId, float inL, float inR, const Ctl&, float& outL, float& outR);
    void controlUpdate (const EngineParams&, int samples);
    void clearAll();

    double sr = 48000.0;
    OrbitEngine orbitEngine;
    VoidEngine voidEngine;
    DustEngine dustEngine;
    Modulator modulator;
    Rng rng;

    int currentAlg = -1;
    enum class Gap { none, fadingOut, fadingIn } gap = Gap::none;
    float gapGain = 1.0f;
    bool clearAtGap = false;
    std::atomic<bool> eraseAllRequest { false }, stopRequest { false };
    float gapOutSeconds = 0.025f;

    EngineId oldEngine = orbit;
    float transferGain = 0.0f;

    std::array<float, 4> lfoA {}, lfoB {}, lfoAInc {}, lfoBInc {}, lfoATarget {}, lfoBTarget {};
    float recA = 1, recB = 1, eraseGate = 1, supEnv = 0;
    float fbSmooth = 0.9f, blurSmooth = 0.25f, driftSmooth = 0.45f;
    int ctlCounter = 0, eraseTimer = 0, lastHp = -1, lastLp = -1;
};
