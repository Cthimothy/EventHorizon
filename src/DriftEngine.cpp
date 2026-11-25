#include "DriftEngine.h"
#include "Parameters.h"
#include <cmath>

namespace
{
    constexpr double pi    = juce::MathConstants<double>::pi;
    constexpr double twoPi = juce::MathConstants<double>::twoPi;

    int nextPrime (int n)
    {
        if (n < 3) return 3;
        if (n % 2 == 0) ++n;
        for (;; n += 2)
        {
            bool prime = true;
            for (int d = 3; (long long) d * d <= n; d += 2)
                if (n % d == 0) { prime = false; break; }
            if (prime) return n;
        }
    }

    // Loop limiter: transparent at normal levels, a soft tape-like ceiling when feedback > 1
    inline float softClip (float x) { constexpr float t = 1.3f; return t * std::tanh (x / t); }

    inline void equalPower (float pan, float& gl, float& gr)
    {
        const float a = (juce::jlimit (-1.0f, 1.0f, pan) + 1.0f) * (float) (pi * 0.25);
        gl = std::cos (a);
        gr = std::sin (a);
    }

    constexpr double hpfHz[] { 0.0, 60.0, 180.0, 450.0 };
    constexpr double lpfHz[] { 0.0, 7000.0, 3200.0, 1300.0 };
}

// ---------------------------------------------------------------------------
void OnePole::setHz (double hz, double sr)
{
    const double w = std::tan (pi * std::min (hz, sr * 0.45) / sr);
    g = (float) (w / (1.0 + w));
}

void LoopFilter::configure (int hpm, int lpm, double sr, double dampHz)
{
    hpMode = juce::jlimit (0, 3, hpm);
    lpMode = juce::jlimit (0, 3, lpm);
    dc.setHz (8.0, sr);
    if (hpMode) hp.setHz (hpfHz[hpMode], sr);
    if (lpMode) lp.setHz (lpfHz[lpMode], sr);
    useDamp = dampHz > 0.0;
    if (useDamp) damp.setHz (dampHz, sr);
}

float Line::readAbs (double pos) const
{
    while (pos < 0.0)   pos += size;
    while (pos >= size) pos -= size;
    const int i1 = (int) pos;
    const float f = (float) (pos - i1);
    const int i0 = i1 == 0 ? size - 1 : i1 - 1;
    const int i2 = i1 + 1 >= size ? i1 + 1 - size : i1 + 1;
    const int i3 = i2 + 1 >= size ? i2 + 1 - size : i2 + 1;
    const float x0 = buf[(size_t) i0], x1 = buf[(size_t) i1], x2 = buf[(size_t) i2], x3 = buf[(size_t) i3];
    const float c1 = 0.5f * (x2 - x0);
    const float c2 = x0 - 2.5f * x1 + 2.0f * x2 - 0.5f * x3;
    const float c3 = 0.5f * (x3 - x0) + 1.5f * (x1 - x2);
    return ((c3 * f + c2) * f + c1) * f + x1;
}

void Line::eraseRange (double delayFrom, double length, double fade)
{
    if (size == 0 || length < 2) return;
    int idx = (int) std::floor ((double) w - delayFrom);
    while (idx < 0) idx += size;
    const int n = (int) std::min (length, (double) size - 1);
    for (int k = 0; k < n; ++k)
    {
        const double edge = std::min ((double) k, (double) (n - k));
        const float keep = 1.0f - (float) std::min (1.0, edge / std::max (1.0, fade));
        buf[(size_t) idx] *= keep;
        if (++idx >= size) idx = 0;
    }
}

float VariReader::dual (const Line& line, double len, double mod, double speed)
{
    vs += 1.0 - speed;
    while (vs >= len) vs -= len;
    while (vs < 0.0)  vs += len;
    double v2 = vs + len * 0.5;
    if (v2 >= len) v2 -= len;
    float w1 = (float) std::sin (pi * vs / len);
    w1 *= w1;
    const float a = line.read (std::max (2.0, vs + mod + 2.0));
    const float b = line.read (std::max (2.0, v2 + mod + 2.0));
    return w1 * a + (1.0f - w1) * b;
}

void Modulator::step (double dtSec, std::array<float, 4>& outA, std::array<float, 4>& outB)
{
    // Lorenz attractor slowed down so one orbit takes ~15 s: "a slowly changing chaotic signal"
    const double h = dtSec * 0.05;
    const double dx = 10.0 * (y - x), dy = x * (28.0 - z) - y, dz = x * y - (8.0 / 3.0) * z;
    x += h * dx; y += h * dy; z += h * dz;

    const double cx = x / 20.0, cy = y / 27.0, cz = (z - 25.0) / 25.0;
    const double chaos[4] { cx, cy, cz, 0.5 * (cy - cx) };

    static constexpr double rateA[4] { 0.043, 0.061, 0.029, 0.077 };   // asynchronous, never-aligning rates
    static constexpr double rateB[4] { 0.017, 0.023, 0.031, 0.013 };
    for (int i = 0; i < 4; ++i)
    {
        phaseA[(size_t) i] += rateA[i] * (1.0 + 0.7 * chaos[i]) * dtSec;
        phaseB[(size_t) i] += rateB[i] * (1.0 + 0.5 * chaos[(i + 2) % 4]) * dtSec;
        phaseA[(size_t) i] -= std::floor (phaseA[(size_t) i]);
        phaseB[(size_t) i] -= std::floor (phaseB[(size_t) i]);
        outA[(size_t) i] = (float) juce::jlimit (-1.0, 1.0, 0.75 * std::sin (twoPi * phaseA[(size_t) i]) + 0.25 * chaos[(i + 1) % 4]);
        outB[(size_t) i] = (float) juce::jlimit (-1.0, 1.0, 0.8 * std::sin (twoPi * phaseB[(size_t) i]) + 0.2 * chaos[(i + 3) % 4]);
    }
}

// ===========================================================================
// ORBIT: prime-length delay lines drifting against each other
void OrbitEngine::prepare (double s)
{
    sr = s;
    lines[0].allocate ((int) (22.1 * sr));
    lines[1].allocate ((int) (22.1 * sr));
    lines[2].allocate ((int) (9.0 * sr));
    lines[3].allocate ((int) (9.0 * sr));
    for (auto& r : readers) r.reset();
    for (auto& f : filters) f.reset();
    level.fill (0.0f);
    blend = 0.0f;
    setAlgorithm (true, 0);   // gives lines 2/3 valid lengths
    setAlgorithm (false, 0);
}

void OrbitEngine::setAlgorithm (bool fourLines, int variant)
{
    static constexpr double twoT[3]  { 2.5, 9.5, 22.0 };
    static constexpr double fourT[3] { 2.5, 8.5, 11.5 };
    static constexpr double twoR[2]  { 1.0, 0.8213 };
    static constexpr double fourR[4] { 1.0, 0.8711, 0.7393, 0.6419 };

    four = fourLines;
    const int v = juce::jlimit (0, 2, variant);
    for (int i = 0; i < 4; ++i)
    {
        if (four)
            len[(size_t) i] = nextPrime ((int) std::round (fourT[v] * fourR[i] * sr));
        else if (i < 2)
            len[(size_t) i] = nextPrime ((int) std::round (twoT[v] * twoR[i] * sr));
        active[(size_t) i] = four || i < 2;
    }
}

void OrbitEngine::setFilters (int hp, int lp)
{
    for (auto& f : filters) f.configure (hp, lp, sr);
}

void OrbitEngine::process (float inL, float inR, const Ctl& c, float& outL, float& outR)
{
    const auto& A = *c.lfoA;
    const auto& B = *c.lfoB;
    const double modScale = (0.004 + 0.022 * c.drift) * sr;   // slow relative shift of the read heads
    const bool vari = c.speed != 1.0;
    const float step = (float) (1.0 / (0.03 * sr));
    blend = vari ? std::min (1.0f, blend + step) : std::max (0.0f, blend - step);

    float o[4];
    for (int i = 0; i < 4; ++i)
    {
        const double mod = modScale * B[(size_t) i];
        const float normal = blend < 1.0f ? lines[(size_t) i].read (len[(size_t) i] + mod) : 0.0f;
        float dual = 0.0f;
        if (blend > 0.0f) dual = readers[(size_t) i].dual (lines[(size_t) i], len[(size_t) i], mod, c.speed);
        else              readers[(size_t) i].reset();
        o[i] = normal * (1.0f - blend) + dual * blend;
    }

    // Data exchange between the lines; BLUR turns it into full cross-feedback
    const float e = 0.04f + 0.96f * c.blur;
    float x[4];
    if (four)
    {
        const float h0 = 0.5f * (o[0] + o[1] + o[2] + o[3]);
        const float h1 = 0.5f * (o[0] - o[1] + o[2] - o[3]);
        const float h2 = 0.5f * (o[0] + o[1] - o[2] - o[3]);
        const float h3 = 0.5f * (o[0] - o[1] - o[2] + o[3]);
        x[0] = (1 - e) * o[0] + e * h0;  x[1] = (1 - e) * o[1] + e * h1;
        x[2] = (1 - e) * o[2] + e * h2;  x[3] = (1 - e) * o[3] + e * h3;
    }
    else
    {
        constexpr float s = 0.70710678f;
        x[0] = (1 - e) * o[0] + e * s * (o[0] + o[1]);
        x[1] = (1 - e) * o[1] + e * s * (o[0] - o[1]);
        x[2] = x[3] = 0.0f;
    }

    const float inScale = four ? 0.7f : 1.0f;
    const float in[4] { inL * inScale, inR * inScale, inL * inScale, inR * inScale };
    const float fb = c.fb * c.eraseGate;

    static constexpr float basePan[4] { -0.55f, 0.55f, -0.25f, 0.25f };
    float l = 0.0f, r = 0.0f;
    for (int i = 0; i < 4; ++i)
    {
        if (active[(size_t) i])
            lines[(size_t) i].write (softClip (filters[(size_t) i].process (in[i] + fb * x[i])));
        else
            lines[(size_t) i].write (0.0f);   // retired lines play out once, then fall silent

        const float pan = juce::jlimit (-1.0f, 1.0f, basePan[i] + c.drift * 1.1f * A[(size_t) i]);
        float gl, gr;
        equalPower (pan, gl, gr);
        const float out = o[i] * c.eraseGate;
        l += out * gl;
        r += out * gr;
        panNow[(size_t) i] = pan;
        level[(size_t) i] = std::max (std::abs (out), level[(size_t) i] * 0.9997f);
    }

    const float norm = four ? 0.62f : 0.85f;
    outL = l * norm;
    outR = r * norm;
    counter += 1.0;
}

void OrbitEngine::clear()
{
    for (auto& ln : lines) ln.clear();
    for (auto& f : filters) f.reset();
    level.fill (0.0f);
}

void OrbitEngine::publish (VizState& v) const
{
    v.numLines.store (four ? 4 : 2);
    for (int i = 0; i < 4; ++i)
    {
        v.lineLevel[(size_t) i].store (level[(size_t) i]);
        v.linePhase[(size_t) i].store ((float) (std::fmod (counter, len[(size_t) i]) / len[(size_t) i]));
        v.linePan[(size_t) i].store (panNow[(size_t) i]);
    }
}

// ===========================================================================
// VOID: giant reverb
namespace
{
    constexpr double fdnBase[8] { 0.0797, 0.1013, 0.1291, 0.1543, 0.1871, 0.2179, 0.2531, 0.2903 };
    constexpr double voidSize[3] { 1.0, 2.3, 4.8 };
    constexpr double voidRt[3]   { 1.0, 1.7, 2.8 };
    constexpr double voidDamp[3] { 9000.0, 7000.0, 5200.0 };
    constexpr double earlyTaps[7] { 0.083, 0.157, 0.241, 0.353, 0.467, 0.613, 0.787 };
}

void VoidEngine::prepare (double s)
{
    sr = s;
    for (auto& ln : lines) ln.allocate ((int) ((fdnBase[7] * voidSize[2] + 0.02) * sr));
    preL.allocate ((int) (3.0 * sr));
    preR.allocate ((int) (3.0 * sr));
    postL.allocate ((int) (3.0 * sr));
    postR.allocate ((int) (3.0 * sr));

    static constexpr int apL[4] { 142, 107, 379, 277 }, apR[4] { 151, 113, 397, 263 };
    for (int k = 0; k < 4; ++k)
    {
        diffL[(size_t) k].b.assign ((size_t) std::max (2, (int) (apL[k] * sr / 48000.0)), 0.0f);
        diffR[(size_t) k].b.assign ((size_t) std::max (2, (int) (apR[k] * sr / 48000.0)), 0.0f);
        diffL[(size_t) k].i = diffR[(size_t) k].i = 0;
    }
    for (int i = 0; i < 8; ++i) modPhase[(size_t) i] = i * 0.137;
    setVariant (0);
}

void VoidEngine::setVariant (int v)
{
    variant = juce::jlimit (0, 2, v);
    for (int i = 0; i < 8; ++i)
        len[(size_t) i] = nextPrime ((int) std::round (fdnBase[i] * voidSize[variant] * sr));
    const double tapScale = std::pow (voidSize[variant], 0.75);
    for (int k = 0; k < 7; ++k)
        tapTime[(size_t) k] = std::min (2.9, earlyTaps[k] * tapScale) * sr;
    lastFb = -1.0;
}

void VoidEngine::setFilters (int hp, int lp)
{
    for (auto& f : filters) f.configure (hp, lp, sr, voidDamp[variant]);
}

void VoidEngine::updateDecay (float fb)
{
    lastFb = fb;
    if (fb >= 0.995f)
    {
        gain.fill (1.0f + (fb - 1.0f) * 0.04f);   // endless, and swelling into the limiter above 1.0
        return;
    }
    const double rt = voidRt[variant] * (0.5 + 24.0 * fb * fb * fb);
    for (int i = 0; i < 8; ++i)
        gain[(size_t) i] = (float) std::pow (10.0, -3.0 * len[(size_t) i] / (sr * rt));
}

void VoidEngine::process (float inL, float inR, const Ctl& c, float& outL, float& outR)
{
    if (std::abs (c.fb - lastFb) > 1.0e-4) updateDecay (c.fb);

    // Discrete early echoes from kilometre-distant walls
    float eL = 0.0f, eR = 0.0f;
    float g = 0.55f;
    for (int k = 0; k < 7; ++k, g *= 0.82f)
    {
        const bool odd = (k & 1) != 0;
        const float s = (odd ? preR : preL).read (tapTime[(size_t) k]);
        eL += g * s * (odd ? 0.3f : 0.9f);
        eR += g * s * (odd ? 0.9f : 0.3f);
    }
    preL.write (inL);
    preR.write (inR);

    float dL = inL, dR = inR;
    for (int k = 0; k < 4; ++k) { dL = diffL[(size_t) k].process (dL); dR = diffR[(size_t) k].process (dR); }

    float o[8], sum = 0.0f, sumL = 0.0f, sumR = 0.0f;
    for (int i = 0; i < 8; ++i)
    {
        auto& ph = modPhase[(size_t) i];
        ph += (0.07 + 0.013 * i) / sr;
        if (ph >= 1.0) ph -= 1.0;
        const double m = (8.0 + 4.0 * (i % 3)) * sr / 48000.0 * std::sin (twoPi * ph);
        o[i] = filters[(size_t) i].process (lines[(size_t) i].read (len[(size_t) i] + m + 16.0));
        sum += o[i];
        ((i & 1) ? sumR : sumL) += o[i];
    }

    const float hh = sum * 0.25f;   // Householder reflection, 2/N
    for (int i = 0; i < 8; ++i)
    {
        const bool odd = (i & 1) != 0;
        const float in = (odd ? dR : dL) * 0.5f + (odd ? eR : eL) * 0.25f;
        lines[(size_t) i].write (softClip (in + gain[(size_t) i] * (o[i] - hh) * c.eraseGate));
        level[(size_t) i] = std::max (std::abs (o[i]), level[(size_t) i] * 0.9995f);
    }

    float l = sumL * 0.3f + eL;
    float r = sumR * 0.3f + eR;

    // Reverse / half speed: replay the reverb's own output through moving read heads
    const bool vari = c.speed != 1.0;
    const float step = (float) (1.0 / (0.03 * sr));
    postBlend = vari ? std::min (1.0f, postBlend + step) : std::max (0.0f, postBlend - step);
    if (postBlend > 0.0f)
    {
        const double plen = (0.8 + 0.5 * variant) * sr;
        const float rl = postRdL.dual (postL, plen, 0.0, c.speed);
        const float rr = postRdR.dual (postR, plen, 0.0, c.speed);
        postL.write (l);
        postR.write (r);
        l = l * (1.0f - postBlend) + rl * postBlend;
        r = r * (1.0f - postBlend) + rr * postBlend;
    }
    else
    {
        postRdL.reset(); postRdR.reset();
        postL.write (l);
        postR.write (r);
    }

    outL = l;
    outR = r;
}

void VoidEngine::eraseRandom (Rng& rng)
{
    const int i = juce::jlimit (0, 7, (int) (rng.next01() * 8.0f));
    lines[(size_t) i].eraseRange (rng.next01() * len[(size_t) i], len[(size_t) i] * 0.4, 0.005 * sr);
}

void VoidEngine::clear()
{
    for (auto& ln : lines) ln.clear();
    for (auto& f : filters) f.reset();
    for (auto* ln : { &preL, &preR, &postL, &postR }) ln->clear();
    for (auto& a : diffL) std::fill (a.b.begin(), a.b.end(), 0.0f);
    for (auto& a : diffR) std::fill (a.b.begin(), a.b.end(), 0.0f);
    level.fill (0.0f);
}

void VoidEngine::publish (VizState& v) const
{
    v.numLines.store (8);
    for (int i = 0; i < 8; ++i) v.voidLevel[(size_t) i].store (level[(size_t) i]);
}

// ===========================================================================
// DUST: asynchronous granular stereo delay
void DustEngine::prepare (double s)
{
    sr = s;
    bufL.allocate ((int) (12.0 * sr));
    bufR.allocate ((int) (12.0 * sr));
    filtL.reset(); filtR.reset();
    for (auto& g : grains) g.on = false;
    countdown = { 0.0, sr * 0.05, sr * 0.11 };
    setVariant (0);
}

void DustEngine::setVariant (int v)
{
    static constexpr double gs[3] { 0.07, 0.19, 0.48 };
    static constexpr double ds[3] { 0.35, 1.4, 4.2 };
    static constexpr double dn[3] { 22.0, 9.0, 4.5 };
    variant  = juce::jlimit (0, 2, v);
    grainSec = gs[variant];
    delaySec = ds[variant];
    density  = dn[variant];
    clouds   = variant == 2 ? 3 : 2;   // the large setting adds a central granular delay
}

void DustEngine::setFilters (int hp, int lp)
{
    filtL.configure (hp, lp, sr);
    filtR.configure (hp, lp, sr);
}

void DustEngine::spawn (int cloud, const Ctl& c)
{
    Grain* g = nullptr;
    for (auto& gr : grains) if (! gr.on) { g = &gr; break; }
    if (g == nullptr) return;

    const auto& A = *c.lfoA;
    const double D = delaySec * sr;
    double d = D * (1.0 + 0.15 * rng.bipolar())
             + c.blur * rng.bipolar() * D * 0.8                 // BLUR: noise on grain position
             + c.drift * A[(size_t) cloud] * D * 0.5;           // DRIFT: chaotic LFO on grain position
    const int len = std::max (16, (int) (grainSec * sr * (0.75 + 0.5 * rng.next01())));
    const double speed = c.speed;
    const double minD = 4.0 + std::max (0.0, speed - 1.0) * len;
    const double maxD = bufL.size - 16.0 - std::max (0.0, 1.0 - speed) * len;
    d = juce::jlimit (minD, maxD, d);

    static constexpr float basePan[3] { -0.7f, 0.7f, 0.0f };
    g->on    = true;
    g->pos   = bufL.w - d;
    g->inc   = speed;
    g->len   = len;
    g->age   = 0;
    g->src   = cloud;
    g->delay = d;
    g->pan   = juce::jlimit (-1.0f, 1.0f, basePan[cloud] + c.drift * 0.5f * A[(size_t) ((cloud + 2) % 4)]
                                          + 0.25f * c.drift * rng.bipolar());
    g->amp   = (float) (1.0 / std::sqrt (std::max (1.0, density * grainSec)));
}

void DustEngine::process (float inL, float inR, const Ctl& c, float& outL, float& outR)
{
    for (int k = 0; k < clouds; ++k)
    {
        auto& cd = countdown[(size_t) k];
        cd -= 1.0;
        if (cd <= 0.0)
        {
            spawn (k, c);
            const double u = std::max (1.0e-4, (double) rng.next01());
            cd = std::max (32.0, -std::log (u) * sr / density);   // asynchronous (Poisson) grain timing
        }
    }

    float sL = 0.0f, sR = 0.0f;
    for (auto& g : grains)
    {
        if (! g.on) continue;
        const float x = g.src == 0 ? bufL.readAbs (g.pos)
                      : g.src == 1 ? bufR.readAbs (g.pos)
                                   : 0.5f * (bufL.readAbs (g.pos) + bufR.readAbs (g.pos));
        float w = (float) std::sin (pi * (double) g.age / g.len);
        w *= w;
        g.win = w;
        float gl, gr;
        equalPower (g.pan, gl, gr);
        const float v = x * w * g.amp;
        sL += v * gl;
        sR += v * gr;
        g.pos += g.inc;
        g.delay += 1.0 - g.inc;
        if (++g.age >= g.len) g.on = false;
    }

    // Windowed, overlapping grains lose ~4 dB per pass; make up for it so FEEDBACK 1.0 means "endless" here too
    const float fb = c.fb * c.eraseGate * 1.6f;
    bufL.write (softClip (filtL.process (inL + fb * sL)));
    bufR.write (softClip (filtR.process (inR + fb * sR)));
    outL = sL;
    outR = sR;
}

void DustEngine::eraseRandom (Rng& r)
{
    const double from = 0.3 * sr + r.next01() * (bufL.size - 1.0 * sr);
    bufL.eraseRange (from, 0.5 * sr, 0.005 * sr);
    bufR.eraseRange (from, 0.5 * sr, 0.005 * sr);
}

void DustEngine::clear()
{
    bufL.clear(); bufR.clear();
    filtL.reset(); filtR.reset();
    for (auto& g : grains) g.on = false;
}

void DustEngine::publish (VizState& v) const
{
    const double maxD = delaySec * sr * 2.0;
    for (size_t k = 0; k < grains.size(); ++k)
    {
        const auto& g = grains[k];
        v.grainPos[k].store (g.on ? (float) juce::jlimit (0.0, 1.0, g.delay / maxD) : 0.0f);
        v.grainPan[k].store (g.pan);
        v.grainAmp[k].store (g.on ? g.win : 0.0f);
    }
}

// ===========================================================================
DriftEngine::EngineId DriftEngine::engineFor (int alg)
{
    switch (familyOf (alg))
    {
        case Family::reverb:   return voidE;
        case Family::granular: return dust;
        default:               return orbit;
    }
}

void DriftEngine::prepare (double sampleRate)
{
    sr = sampleRate;
    orbitEngine.prepare (sr);
    voidEngine.prepare (sr);
    dustEngine.prepare (sr);
    currentAlg = -1;
    gap = Gap::none;
    gapGain = 1.0f;
    transferGain = 0.0f;
    clearAtGap = false;
    lastHp = lastLp = -1;
    ctlCounter = 0;
    supEnv = 0.0f;
}

void DriftEngine::applyAlgorithm (int alg)
{
    const auto fam = familyOf (alg);
    const int v = variantOf (alg);
    const EngineId e = engineFor (alg);

    if (currentAlg >= 0 && engineFor (currentAlg) != e)
    {
        oldEngine = engineFor (currentAlg);   // its memory is poured into the new algorithm
        transferGain = 1.0f;
    }

    switch (e)
    {
        case orbit: orbitEngine.setAlgorithm (fam == Family::fourLines, v); break;
        case voidE: voidEngine.setVariant (v); break;
        case dust:  dustEngine.setVariant (v); break;
    }
    lastHp = lastLp = -1;   // re-apply filters (reverb damping depends on size)
    currentAlg = alg;
    viz.algorithm.store (alg);
}

void DriftEngine::clearAll()
{
    orbitEngine.clear();
    voidEngine.clear();
    dustEngine.clear();
    transferGain = 0.0f;
}

void DriftEngine::renderEngine (EngineId e, float inL, float inR, const Ctl& c, float& outL, float& outR)
{
    switch (e)
    {
        case orbit: orbitEngine.process (inL, inR, c, outL, outR); break;
        case voidE: voidEngine.process (inL, inR, c, outL, outR); break;
        case dust:  dustEngine.process (inL, inR, c, outL, outR); break;
    }
}

void DriftEngine::controlUpdate (const EngineParams& p, int samples)
{
    modulator.step (samples / sr, lfoATarget, lfoBTarget);
    for (int i = 0; i < 4; ++i)
    {
        lfoAInc[(size_t) i] = (lfoATarget[(size_t) i] - lfoA[(size_t) i]) / (float) samples;
        lfoBInc[(size_t) i] = (lfoBTarget[(size_t) i] - lfoB[(size_t) i]) / (float) samples;
    }

    if (p.hpf != lastHp || p.lpf != lastLp)
    {
        lastHp = p.hpf; lastLp = p.lpf;
        orbitEngine.setFilters (p.hpf, p.lpf);
        voidEngine.setFilters (p.hpf, p.lpf);
        dustEngine.setFilters (p.hpf, p.lpf);
    }

    // ERASE on the reverb / granular algorithms works deep inside the buffers
    const EngineId e = engineFor (currentAlg);
    if (p.eraseHeld && e != orbit)
    {
        eraseTimer -= samples;
        if (eraseTimer <= 0)
        {
            if (e == voidE) voidEngine.eraseRandom (rng);
            else            dustEngine.eraseRandom (rng);
            eraseTimer = (int) (0.13 * sr);
        }
    }
    else
        eraseTimer = 0;

    switch (e)
    {
        case orbit: orbitEngine.publish (viz); break;
        case voidE: voidEngine.publish (viz); break;
        case dust:  dustEngine.publish (viz); break;
    }
    viz.transfer.store (transferGain);
}

void DriftEngine::process (const float* inL, const float* inR, float* outL, float* outR, int n, const EngineParams& p)
{
    if (currentAlg < 0)
        applyAlgorithm (p.algorithm);

    if (stopRequest.exchange (false))
    {
        // STOP: a half-second fade from wherever we are, then a clean, empty memory
        clearAtGap = true;
        gapOutSeconds = 0.5f;
        gap = Gap::fadingOut;
        viz.stopping.store (true);
    }
    if (eraseAllRequest.exchange (false))
    {
        clearAtGap = true;
        if (gap == Gap::none) { gap = Gap::fadingOut; gapOutSeconds = 0.025f; }
    }
    if (p.algorithm != currentAlg && gap == Gap::none)
    {
        gap = Gap::fadingOut;
        gapOutSeconds = 0.025f;
    }

    const float kSlow  = 1.0f - (float) std::exp (-1.0 / (0.03 * sr));
    const float kFast  = 1.0f - (float) std::exp (-1.0 / (0.008 * sr));
    const float supAtt = 1.0f - (float) std::exp (-1.0 / (0.003 * sr));
    const float supRel = 1.0f - (float) std::exp (-1.0 / (0.25 * sr));
    const float gapOut = (float) (1.0 / (gapOutSeconds * sr));   // short fades mask the buffer splice...
    const float gapIn  = (float) (1.0 / (0.09 * sr));      // ...leaving a soft, tape-like gap
    const float transferStep = (float) (1.0 / (4.0 * sr));

    const float recATarget = (p.record == 1 || p.record == 3) ? 1.0f : 0.0f;
    const float recBTarget = (p.record == 2 || p.record == 3) ? 1.0f : 0.0f;
    const double speed = (p.reverse ? -1.0 : 1.0) * (p.half ? 0.5 : 1.0);
    const float supAmount = std::max (0.0f, -p.supCom);

    for (int s = 0; s < n; ++s)
    {
        if (ctlCounter <= 0) { controlUpdate (p, 16); ctlCounter = 16; }
        --ctlCounter;
        for (int i = 0; i < 4; ++i) { lfoA[(size_t) i] += lfoAInc[(size_t) i]; lfoB[(size_t) i] += lfoBInc[(size_t) i]; }

        fbSmooth    += (p.feedback - fbSmooth) * kSlow;
        blurSmooth  += (p.blur - blurSmooth) * kSlow;
        driftSmooth += (p.drift - driftSmooth) * kSlow;
        recA += (recATarget - recA) * kFast;
        recB += (recBTarget - recB) * kFast;
        const float eraseTarget = (p.eraseHeld && engineFor (currentAlg) == orbit) ? 0.0f : 1.0f;
        eraseGate += (eraseTarget - eraseGate) * kFast;

        // SUPPRESSOR: new sound pushes the old memory out
        const float inAbs = std::max (std::abs (inL[s]), std::abs (inR[s]));
        supEnv += (inAbs - supEnv) * (inAbs > supEnv ? supAtt : supRel);
        const float duck = 1.0f - supAmount * std::min (1.0f, supEnv * 5.0f) * 0.95f;

        // Algorithm change / erase-all: fade out, splice, fade in
        if (gap == Gap::fadingOut)
        {
            gapGain -= gapOut;
            if (gapGain <= 0.0f)
            {
                gapGain = 0.0f;
                const bool cleared = clearAtGap;
                if (clearAtGap) { clearAll(); clearAtGap = false; }
                if (p.algorithm != currentAlg) applyAlgorithm (p.algorithm);
                if (cleared) transferGain = 0.0f;   // nothing left to carry over
                gapOutSeconds = 0.025f;
                viz.stopping.store (false);
                gap = Gap::fadingIn;
            }
        }
        else if (gap == Gap::fadingIn)
        {
            gapGain += gapIn;
            if (gapGain >= 1.0f) { gapGain = 1.0f; gap = Gap::none; }
        }

        Ctl c;
        c.fb = fbSmooth * duck;
        c.blur = blurSmooth;
        c.drift = driftSmooth;
        c.speed = speed;
        c.eraseGate = eraseGate;
        c.lfoA = &lfoA;
        c.lfoB = &lfoB;

        float gL = inL[s] * recA, gR = inR[s] * recB;
        float directL = 0.0f, directR = 0.0f;

        if (transferGain > 0.0f)
        {
            float xL, xR;
            renderEngine (oldEngine, 0.0f, 0.0f, c, xL, xR);
            gL += xL * transferGain * 0.8f;
            gR += xR * transferGain * 0.8f;
            directL = xL * transferGain * 0.5f;
            directR = xR * transferGain * 0.5f;
            transferGain = std::max (0.0f, transferGain - transferStep);
        }

        float aL, aR;
        renderEngine (engineFor (currentAlg), gL, gR, c, aL, aR);
        outL[s] = (aL + directL) * gapGain;
        outR[s] = (aR + directR) * gapGain;
    }
}
