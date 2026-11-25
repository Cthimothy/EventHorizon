#include "PluginEditor.h"
#include "Parameters.h"
#include "Presets.h"

using namespace juce;

namespace
{
    constexpr float pi = MathConstants<float>::pi;
    Colour panColour (float pan) { return EH::violet.interpolatedWith (EH::ice, jlimit (0.0f, 1.0f, (pan + 1.0f) * 0.5f)); }
}

Font EH::font (float height, bool bold, float kerning)
{
    return Font (FontOptions (height, bold ? Font::bold : Font::plain)).withExtraKerningFactor (kerning);
}

// ===========================================================================
HorizonLookAndFeel::HorizonLookAndFeel()
{
    setColour (ComboBox::backgroundColourId, Colour (0xff0b0a13));
    setColour (ComboBox::textColourId, EH::ink);
    setColour (ComboBox::outlineColourId, Colour (0xff35305a));
    setColour (ComboBox::arrowColourId, EH::ice);
    setColour (PopupMenu::backgroundColourId, Colour (0xf00b0a13));
    setColour (PopupMenu::textColourId, EH::ink);
    setColour (PopupMenu::highlightedBackgroundColourId, Colour (0xff2c2360));
    setColour (PopupMenu::highlightedTextColourId, Colours::white);
    setColour (TextButton::textColourOffId, EH::ink);
    setColour (TextButton::textColourOnId, EH::ice);
    setColour (TooltipWindow::backgroundColourId, Colour (0xf00b0a13));
    setColour (TooltipWindow::textColourId, EH::ink);
    setColour (TooltipWindow::outlineColourId, Colour (0xff35305a));
    setColour (BubbleComponent::backgroundColourId, Colour (0xf00b0a13));
    setColour (BubbleComponent::outlineColourId, Colour (0xff4a3f8a));
    setColour (Slider::textBoxTextColourId, EH::ice);
}

void HorizonLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                           float startAngle, float endAngle, Slider& slider)
{
    const auto c = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).getCentre();
    const float r = jmin (w, h) * 0.5f - 7.0f;
    const bool bipolar = slider.getProperties()["bipolar"];

    // Faint halo
    g.setGradientFill (ColourGradient (EH::violet.withAlpha (0.13f), c, Colours::transparentBlack, c.translated (r * 1.3f, 0), true));
    g.fillEllipse (Rectangle<float> (r * 2.6f, r * 2.6f).withCentre (c));

    // Track
    Path track;
    track.addCentredArc (c.x, c.y, r, r, 0.0f, startAngle, endAngle, true);
    g.setColour (Colour (0xff1c1a2c));
    g.strokePath (track, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));

    // Value arc: starlight from violet to ice
    const float angle = startAngle + pos * (endAngle - startAngle);
    const float from = bipolar ? (startAngle + endAngle) * 0.5f : startAngle;
    if (std::abs (angle - from) > 0.01f)
    {
        Path val;
        val.addCentredArc (c.x, c.y, r, r, 0.0f, jmin (from, angle), jmax (from, angle), true);
        g.setColour (EH::violet.withAlpha (0.18f));
        g.strokePath (val, PathStrokeType (9.0f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setGradientFill (ColourGradient (EH::violet, c.getPointOnCircumference (r, startAngle),
                                           EH::ice, c.getPointOnCircumference (r, endAngle), false));
        g.strokePath (val, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));
    }

    // Body: smoked obsidian
    const float br = r * 0.76f;
    g.setColour (Colours::black.withAlpha (0.6f));
    g.fillEllipse (Rectangle<float> (br * 2.0f, br * 2.0f).withCentre (c.translated (0, br * 0.08f)));
    g.setGradientFill (ColourGradient (Colour (0xff2b2840), c.x - br * 0.35f, c.y - br * 0.6f,
                                       Colour (0xff06060b), c.x + br * 0.4f, c.y + br * 0.8f, false));
    g.fillEllipse (Rectangle<float> (br * 2.0f, br * 2.0f).withCentre (c));
    g.setColour (Colour (0x28ffffff));
    g.drawEllipse (Rectangle<float> (br * 2.0f, br * 2.0f).withCentre (c), 1.0f);
    g.setColour (Colour (0x12ffffff));
    g.drawEllipse (Rectangle<float> (br * 1.3f, br * 1.3f).withCentre (c), 1.0f);

    // Pointer: a small star
    const auto p = c.getPointOnCircumference (br * 0.72f, angle);
    g.setColour (EH::ice.withAlpha (0.25f));
    g.fillEllipse (Rectangle<float> (9.0f, 9.0f).withCentre (p));
    g.setColour (Colour (0xfff4f8ff));
    g.fillEllipse (Rectangle<float> (3.6f, 3.6f).withCentre (p));
}

void HorizonLookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& box)
{
    const auto r = Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (box.findColour (ComboBox::backgroundColourId));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (box.findColour (ComboBox::outlineColourId));
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
    Path arrow;
    const float ax = (float) w - 16.0f, ay = h * 0.5f;
    arrow.addTriangle (ax - 5, ay - 2.5f, ax + 5, ay - 2.5f, ax, ay + 3.5f);
    g.setColour (EH::ice.withAlpha (0.8f));
    g.fillPath (arrow);
}

void HorizonLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool highlighted, bool down)
{
    const auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (Colour (down ? 0xff1c1838 : 0xff0b0a13));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (highlighted ? EH::violet : Colour (0xff35305a));
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
}

// ===========================================================================
HorizonDisplay::HorizonDisplay (EventHorizonProcessor& p) : proc (p)
{
    Random r (4242);
    for (int i = 0; i < 220; ++i)
        motes.push_back ({ r.nextFloat() * MathConstants<float>::twoPi, 0.47f + 0.53f * std::sqrt (r.nextFloat()),
                           0.02f + 0.08f * r.nextFloat(), 0.6f + 1.6f * r.nextFloat(), r.nextFloat() * 6.28f });
    setRepaintsOnMouseActivity (false);
}

Point<float> HorizonDisplay::markerPos (int alg) const
{
    static constexpr float famAngle[4] { -0.25f * pi, 0.25f * pi, 0.75f * pi, 1.25f * pi };
    const float a = famAngle[(int) familyOf (alg)] + (variantOf (alg) - 1) * 0.19f;
    return centre().getPointOnCircumference (radius() * 1.15f, a);
}

int HorizonDisplay::markerAt (Point<float> p) const
{
    int best = -1;
    float bestD = 16.0f;
    for (int a = 0; a < 12; ++a)
    {
        const float d = markerPos (a).getDistanceFrom (p);
        if (d < bestD) { bestD = d; best = a; }
    }
    return best;
}

void HorizonDisplay::setAlgorithm (int alg)
{
    if (auto* prm = proc.state.getParameter (ID::algorithm))
    {
        prm->beginChangeGesture();
        prm->setValueNotifyingHost (prm->convertTo0to1 ((float) ((alg + 12) % 12)));
        prm->endChangeGesture();
    }
}

void HorizonDisplay::mouseDown (const MouseEvent& e)
{
    const int m = markerAt (e.position);
    if (m >= 0) setAlgorithm (m);
}

void HorizonDisplay::mouseMove (const MouseEvent& e)
{
    const int m = markerAt (e.position);
    if (m != hover)
    {
        hover = m;
        setMouseCursor (m >= 0 ? MouseCursor::PointingHandCursor : MouseCursor::NormalCursor);
        repaint();
    }
}

void HorizonDisplay::mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w)
{
    if (std::abs (w.deltaY) < 0.01f) return;
    const int alg = (int) proc.state.getRawParameterValue (ID::algorithm)->load();
    setAlgorithm (alg + (w.deltaY > 0 ? 1 : -1));
}

void HorizonDisplay::tick()
{
    time += 1.0 / 30.0;
    const auto& v = proc.viz();
    for (int i = 0; i < 4; ++i)
        smoothLevel[(size_t) i] += (jmin (1.0f, std::sqrt (v.lineLevel[(size_t) i].load() * 4.0f)) - smoothLevel[(size_t) i]) * 0.25f;
    for (int i = 0; i < 8; ++i)
        smoothVoid[(size_t) i] += (jmin (1.0f, v.voidLevel[(size_t) i].load() * 4.0f) - smoothVoid[(size_t) i]) * 0.2f;
    repaint();
}

void HorizonDisplay::paint (Graphics& g)
{
    const auto c = centre();
    const float R = radius();
    const auto& v = proc.viz();
    const int alg = jlimit (0, 11, (int) proc.state.getRawParameterValue (ID::algorithm)->load());
    const Family fam = familyOf (alg);
    const float t = (float) time;
    auto circle = [c] (float rad) { return Rectangle<float> (rad * 2.0f, rad * 2.0f).withCentre (c); };

    // Gravitational glow
    g.setGradientFill (ColourGradient (Colour (0x46301f70), c, Colour (0x00000000), c.translated (R * 1.45f, 0), true));
    g.fillEllipse (circle (R * 1.45f));

    // Accretion disk: differential rotation, Doppler-brightened on the approaching side
    float energy = 0.0f;
    for (auto l : smoothLevel) energy = jmax (energy, l);
    for (auto l : smoothVoid)  energy = jmax (energy, l);
    for (int k = 0; k < 64; ++k)
    {
        const float f = k / 63.0f;
        const float rr = R * (0.46f + 0.54f * f);
        const float alpha = std::pow (1.0f - f, 1.7f) * (0.38f + 0.25f * energy) + 0.02f;
        const float rot = t * (0.32f - 0.22f * f) + f * 2.2f;
        const auto col = Colour (0xfff3e9ff).interpolatedWith (EH::ice, jmin (1.0f, f * 2.5f)).interpolatedWith (EH::violet, f);
        const Point<float> a (c.x + std::cos (rot) * rr, c.y + std::sin (rot) * rr);
        const Point<float> b (c.x - std::cos (rot) * rr, c.y - std::sin (rot) * rr);
        g.setGradientFill (ColourGradient (col.withAlpha (jmin (1.0f, alpha * 1.7f)), a, col.withAlpha (alpha * 0.25f), b, false));
        g.drawEllipse (circle (rr), R * 0.011f + 0.6f);
    }

    // Photon ring and the horizon itself
    g.setColour (Colour (0xfff5f0ff).withAlpha (0.18f));
    g.drawEllipse (circle (R * 0.445f), 6.0f);
    g.setColour (Colour (0xfff5f0ff).withAlpha (0.9f));
    g.drawEllipse (circle (R * 0.445f), 1.4f);
    g.setGradientFill (ColourGradient (Colours::black, c, Colour (0xff020205), c.translated (R * 0.43f, 0), true));
    g.fillEllipse (circle (R * 0.432f));

    // ---- The memory
    if (fam == Family::twoLines || fam == Family::fourLines)
    {
        const int n = jlimit (1, 4, v.numLines.load());
        for (int i = 0; i < n; ++i)
        {
            const float ro = R * (n == 2 ? (i == 0 ? 0.62f : 0.88f) : 0.56f + 0.13f * i);
            const float lvl = smoothLevel[(size_t) i];
            const float pan = v.linePan[(size_t) i].load();
            const auto col = panColour (pan);
            const float a = v.linePhase[(size_t) i].load() * MathConstants<float>::twoPi;

            g.setColour (col.withAlpha (0.07f + 0.08f * lvl));
            g.drawEllipse (circle (ro), 1.0f);

            for (int s = 0; s < 14; ++s)   // comet trail
            {
                const float a1 = a - s * 0.09f, a0 = a - (s + 1) * 0.09f;
                Path seg;
                seg.addCentredArc (c.x, c.y, ro, ro, 0.0f, a0, a1, true);
                g.setColour (col.withAlpha ((0.55f * lvl + 0.08f) * (1.0f - s / 14.0f)));
                g.strokePath (seg, PathStrokeType (2.2f, PathStrokeType::curved, PathStrokeType::rounded));
            }
            const auto head = c.getPointOnCircumference (ro, a);
            const float gs = 12.0f + 30.0f * lvl;
            g.setGradientFill (ColourGradient (col.withAlpha (0.7f), head, col.withAlpha (0.0f), head.translated (gs * 0.5f, 0), true));
            g.fillEllipse (Rectangle<float> (gs, gs).withCentre (head));
            g.setColour (Colour (0xfff8fbff).withAlpha (0.5f + 0.5f * lvl));
            g.fillEllipse (Rectangle<float> (3.5f, 3.5f).withCentre (head));
        }
    }
    else if (fam == Family::reverb)
    {
        for (int i = 0; i < 8; ++i)
        {
            const float lvl = smoothVoid[(size_t) i];
            const float ro = R * (0.5f + 0.06f * i) + std::sin (t * 0.7f + i) * 2.0f;
            g.setColour ((i & 1 ? EH::ice : EH::violet).withAlpha (0.05f + 0.45f * lvl));
            g.drawEllipse (circle (ro), 1.0f + 2.0f * lvl);
        }
        float e = 0.0f;
        for (auto l : smoothVoid) e += l;
        e = jmin (1.0f, e / 3.0f);
        for (auto& m : motes)
        {
            const float a = m.angle + t * m.speed * (1.2f - m.radius);
            const auto p = c.getPointOnCircumference (R * m.radius, a);
            const float tw = 0.5f + 0.5f * std::sin (t * 1.3f + m.phase);
            g.setColour (Colour (0xffe6e0ff).withAlpha ((0.08f + 0.55f * e) * tw));
            g.fillEllipse (Rectangle<float> (m.size, m.size).withCentre (p));
        }
    }
    else
    {
        for (auto& m : motes)   // dim background dust
        {
            const auto p = c.getPointOnCircumference (R * m.radius, m.angle + t * m.speed * 0.3f);
            g.setColour (Colour (0xffe6e0ff).withAlpha (0.06f));
            g.fillEllipse (Rectangle<float> (m.size, m.size).withCentre (p));
        }
        for (int k = 0; k < VizState::maxGrains; ++k)
        {
            const float amp = v.grainAmp[(size_t) k].load();
            if (amp <= 0.01f) continue;
            const float pan = v.grainPan[(size_t) k].load();
            const float pos = v.grainPos[(size_t) k].load();
            const float a = pan * pi * 0.85f + std::sin (k * 12.9898f) * 0.35f;
            const auto p = c.getPointOnCircumference (R * (0.5f + 0.48f * pos), a);
            const auto col = panColour (pan);
            const float s = 4.0f + 12.0f * amp;
            g.setGradientFill (ColourGradient (col.withAlpha (0.8f * amp), p, col.withAlpha (0.0f), p.translated (s, 0), true));
            g.fillEllipse (Rectangle<float> (s * 2.0f, s * 2.0f).withCentre (p));
            g.setColour (Colours::white.withAlpha (amp));
            g.fillEllipse (Rectangle<float> (2.4f, 2.4f).withCentre (p));
        }
    }

    // Name, written faintly inside the horizon
    g.setColour (EH::dimInk.withAlpha (0.85f));
    g.setFont (EH::font (11.5f, true, 0.35f));
    g.drawFittedText (algorithmNames()[alg].toUpperCase(), circle (R * 0.4f).toNearestInt().withSizeKeepingCentre ((int) (R * 0.78f), 30),
                      Justification::centred, 2);
    if (v.transfer.load() > 0.02f)
    {
        g.setColour (EH::ice.withAlpha (0.6f * v.transfer.load()));
        g.setFont (EH::font (9.5f, true, 0.35f));
        g.drawText ("TRANSFERRING", circle (R * 0.4f).withTrimmedTop (R * 0.5f).toNearestInt(), Justification::centredTop);
    }

    // ---- The 12 positions: 4 families x 3 sizes (bigger dot = longer memory)
    static constexpr float famAngle[4] { -0.25f * pi, 0.25f * pi, 0.75f * pi, 1.25f * pi };
    g.setFont (EH::font (12.0f, true, 0.45f));
    for (int f = 0; f < 4; ++f)
    {
        const auto lp = c.getPointOnCircumference (R * 1.32f, famAngle[f]);
        g.setColour ((int) fam == f ? EH::ink : EH::dimInk);
        g.drawText (familyNames()[f], Rectangle<float> (90, 18).withCentre (lp), Justification::centred);
    }
    for (int a = 0; a < 12; ++a)
    {
        const auto p = markerPos (a);
        const float s = 5.0f + 2.6f * variantOf (a);
        if (a == alg)
        {
            g.setGradientFill (ColourGradient (EH::ice.withAlpha (0.65f), p, EH::ice.withAlpha (0.0f), p.translated (s * 1.8f, 0), true));
            g.fillEllipse (Rectangle<float> (s * 3.6f, s * 3.6f).withCentre (p));
            g.setColour (Colour (0xfff6fbff));
            g.fillEllipse (Rectangle<float> (s, s).withCentre (p));
        }
        else
        {
            g.setColour (Colour (0xff2c2944));
            g.fillEllipse (Rectangle<float> (s, s).withCentre (p));
            g.setColour (a == hover ? EH::ice : Colour (0xff5a5480));
            g.drawEllipse (Rectangle<float> (s, s).withCentre (p), 1.0f);
        }
    }
}

// ===========================================================================
FootPad::FootPad (const String& name, Kind k, Colour c) : Button (name), kind (k), glow (c) {}

void FootPad::paintButton (Graphics& g, bool highlighted, bool down)
{
    const auto b = getLocalBounds().toFloat();

    if (kind == Kind::small)
    {
        const auto r = b.reduced (1.0f);
        if (down)
        {
            g.setColour (glow.withAlpha (0.3f));
            g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
        }
        g.setColour (highlighted || down ? glow : Colour (0xff4a4466));
        g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.2f);
        g.setColour (down ? EH::ink : EH::dimInk);
        g.setFont (EH::font (11.0f, true, 0.3f));
        g.drawText (getName(), r, Justification::centred);
        return;
    }

    const float dia = jmin (b.getWidth() - 14.0f, b.getHeight() - 42.0f);
    const Point<float> c (b.getCentreX(), 18.0f + dia * 0.5f);
    const bool active = lit || (kind == Kind::momentary && down) || (kind == Kind::toggle && getToggleState());

    if (active)
    {
        g.setGradientFill (ColourGradient (glow.withAlpha (0.42f), c, glow.withAlpha (0.0f), c.translated (dia * 0.85f, 0), true));
        g.fillEllipse (Rectangle<float> (dia * 1.7f, dia * 1.7f).withCentre (c));
    }

    // Bezel and face
    g.setGradientFill (ColourGradient (Colour (0xff302e3e), c.x, c.y - dia * 0.5f, Colour (0xff09090f), c.x, c.y + dia * 0.5f, false));
    g.fillEllipse (Rectangle<float> (dia, dia).withCentre (c));
    const float fr = dia * (down ? 0.70f : 0.74f);
    g.setGradientFill (ColourGradient (Colour (down ? 0xff0b0a12 : 0xff1a1925), c.x, c.y - fr * 0.5f,
                                       Colour (0xff040407), c.x, c.y + fr * 0.5f, false));
    g.fillEllipse (Rectangle<float> (fr, fr).withCentre (c));

    // Light ring
    const float lr = dia * 0.86f;
    if (active)
    {
        g.setColour (glow.withAlpha (0.3f));
        g.drawEllipse (Rectangle<float> (lr, lr).withCentre (c), 6.0f);
    }
    g.setColour (active ? glow : (highlighted ? Colour (0xff4a4466) : Colour (0xff27243a)));
    g.drawEllipse (Rectangle<float> (lr, lr).withCentre (c), 2.0f);

    // Status dots above the pad
    auto dot = [&g] (Point<float> p, bool on, Colour col)
    {
        if (on)
        {
            g.setColour (col.withAlpha (0.35f));
            g.fillEllipse (Rectangle<float> (10.0f, 10.0f).withCentre (p));
        }
        g.setColour (on ? col.brighter (0.4f) : Colour (0xff25223a));
        g.fillEllipse (Rectangle<float> (5.0f, 5.0f).withCentre (p));
    };
    if (kind == Kind::cycle3)
        for (int i = 0; i < 3; ++i) dot ({ c.x + (i - 1) * 13.0f, 6.0f }, i < state, glow);
    else if (kind == Kind::record)
    {
        dot ({ c.x - 9.0f, 6.0f }, state == 1 || state == 3, glow);
        dot ({ c.x + 9.0f, 6.0f }, state == 2 || state == 3, glow);
    }

    g.setColour (active ? EH::ink : EH::dimInk);
    g.setFont (EH::font (12.0f, true, 0.32f));
    g.drawText (getName(), b.withTop (b.getBottom() - 20.0f), Justification::centred);
}

// ===========================================================================
HorizonPanel::HorizonPanel (EventHorizonProcessor& p) : proc (p), display (p)
{
    setLookAndFeel (&lnf);
    buildBackground();

    addAndMakeVisible (display);
    display.setTooltip ("Click a dot (or scroll) to choose an algorithm. BINARY / QUAD: two or four prime-length delay lines "
                        "drifting against each other. VOID: a reverb several kilometres wide. DUST: asynchronous granular delay. "
                        "Bigger dot = longer memory.");

    knob (ID::input,    "IN",       false, "Input level. The LED turns red if the input is clipping.");
    knob (ID::drive,    "DRIVE",    false, "Gentle overdrive on the memory's output.");
    knob (ID::blur,     "BLUR",     true,  "BINARY/QUAD: cross-feedback between the delay lines - their contents slowly smear into each other "
                                           "(this changes what's recorded). DUST: noise on grain position. No effect on VOID.");
    knob (ID::drift,    "DRIFT",    true,  "Moves the delay lines (or grains) through the stereo field with an asynchronous LFO "
                                           "that a slow chaotic signal keeps pushing around. No effect on VOID.");
    knob (ID::supCom,   "SUP | COM", false, "Left: SUPPRESSOR - new sound pushes the old memory out. Right: COMPRESSOR - quiet memories "
                                           "rise (and so does the noise). Centre: off.");
    knob (ID::output,   "OUT",      false, "Output level. The LED turns red when the soft output limiter is working.");
    knob (ID::feedback, "FEEDBACK", true,  "How much memory survives each pass. Below 1.0 it fades, at 1.0 it lasts forever, above 1.0 "
                                           "it swells into the soft limiter. Just under 1.0 is the sweet spot.");
    knob (ID::mix,      "MIX",      true,  "Balance between your sound and the memory.");
    knobs[ID::supCom]->slider.getProperties().set ("bipolar", true);

    for (auto* pad : { &hpfPad, &lpfPad, &erasePad, &reversePad, &recordPad, &halfPad, &stopPad, &clearPad })
        addAndMakeVisible (pad);
    stopPad.onClick = [this] { proc.stopAll(); };
    stopPad.setTooltip ("Fades the memory out over half a second, then wipes it, so the next sound starts clean. "
                        "Changing preset does this automatically.");

    hpfPad.onClick    = [this] { cycleParam (ID::hpf, 4); };
    lpfPad.onClick    = [this] { cycleParam (ID::lpf, 4); };
    recordPad.onClick = [this] { cycleParam (ID::record, 4); };
    erasePad.onStateChange = [this] { proc.setEraseHeld (erasePad.isDown()); };
    clearPad.onClick  = [this] { proc.eraseAll(); };
    reversePad.setClickingTogglesState (true);
    halfPad.setClickingTogglesState (true);
    reverseAtt = std::make_unique<APVTS::ButtonAttachment> (proc.state, ID::reverse, reversePad);
    halfAtt    = std::make_unique<APVTS::ButtonAttachment> (proc.state, ID::halfSpeed, halfPad);

    hpfPad.setTooltip ("High-pass in the feedback loop: each repeat gets thinner. Click to step Off / Low / Mid / High.");
    lpfPad.setTooltip ("Low-pass in the feedback loop: each repeat gets darker. Click to step Off / Soft / Dark / Darker.");
    erasePad.setTooltip ("Hold to erase. BINARY/QUAD: erases what's playing right now. VOID/DUST: erases deep inside the memory, "
                         "so you hear it later.");
    reversePad.setTooltip ("Plays the memory backwards, like reversing a tape.");
    recordPad.setTooltip ("Click to step: Off (memory keeps playing - solo over it) / Group A (left input) / Group B (right input) / All.");
    halfPad.setTooltip ("Half speed: the memory plays an octave lower.");
    clearPad.setTooltip ("Wipes the whole memory.");

    const auto& presets = getFactoryPresets();
    for (int i = 0; i < (int) presets.size(); ++i) presetBox.addItem (presets[(size_t) i].name, i + 1);
    presetBox.onChange = [this] { if (presetBox.getSelectedId() > 0) proc.setCurrentProgram (presetBox.getSelectedId() - 1); };
    prevButton.onClick = [this] { proc.setCurrentProgram ((proc.getCurrentProgram() + proc.getNumPrograms() - 1) % proc.getNumPrograms()); };
    nextButton.onClick = [this] { proc.setCurrentProgram ((proc.getCurrentProgram() + 1) % proc.getNumPrograms()); };
    for (auto* c : std::initializer_list<Component*> { &presetBox, &prevButton, &nextButton }) addAndMakeVisible (c);

    setSize (W, H);   // after all children exist
    refresh();
}

HorizonPanel::~HorizonPanel() { setLookAndFeel (nullptr); }

HorizonPanel::Knob& HorizonPanel::knob (const String& id, const String& label, bool big, const String& tip)
{
    auto k = std::make_unique<Knob>();
    k->label = label;
    k->big = big;
    auto& s = k->slider;
    s.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    s.setRotaryParameters (pi * 1.22f, pi * 2.78f, true);
    s.setPopupDisplayEnabled (true, true, this);
    s.setTooltip (tip);
    s.setMouseDragSensitivity (big ? 260 : 200);
    addAndMakeVisible (s);
    k->att = std::make_unique<APVTS::SliderAttachment> (proc.state, id, s);
    if (auto* prm = proc.state.getParameter (id))
        s.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
    auto& ref = *k;
    knobs[id] = std::move (k);
    return ref;
}

void HorizonPanel::cycleParam (const String& id, int count)
{
    if (auto* prm = proc.state.getParameter (id))
    {
        const int cur = roundToInt (prm->convertFrom0to1 (prm->getValue()));
        prm->beginChangeGesture();
        prm->setValueNotifyingHost (prm->convertTo0to1 ((float) ((cur + 1) % count)));
        prm->endChangeGesture();
    }
}

void HorizonPanel::buildBackground()
{
    background = Image (Image::ARGB, W, H, true);
    Graphics g (background);
    const Point<float> mid (W * 0.5f, H * 0.49f);

    g.setGradientFill (ColourGradient (Colour (0xff0e0b1e), mid, EH::bg, mid.translated (W * 0.62f, 0), true));
    g.fillAll();

    Random r (1977);
    static const Colour nebula[] { Colour (0xff3b1f6e), Colour (0xff17305e), Colour (0xff4a1a3a), Colour (0xff0f2b42), Colour (0xff2a1450) };
    for (int k = 0; k < 11; ++k)   // nebulae
    {
        const Point<float> c (r.nextFloat() * W, r.nextFloat() * H);
        const float rad = 140.0f + r.nextFloat() * 320.0f;
        const auto col = nebula[r.nextInt (5)];
        g.setGradientFill (ColourGradient (col.withAlpha (0.10f + 0.12f * r.nextFloat()), c, col.withAlpha (0.0f), c.translated (rad, 0), true));
        g.fillEllipse (Rectangle<float> (rad * 2.0f, rad * 1.4f).withCentre (c));
    }
    for (int k = 0; k < 5; ++k)    // dark dust lanes
    {
        const Point<float> c (r.nextFloat() * W, r.nextFloat() * H);
        const float rad = 120.0f + r.nextFloat() * 200.0f;
        g.setGradientFill (ColourGradient (Colours::black.withAlpha (0.45f), c, Colours::transparentBlack, c.translated (rad, 0), true));
        g.fillEllipse (Rectangle<float> (rad * 2.4f, rad).withCentre (c));
    }
    for (int k = 0; k < 1100; ++k)   // stars
    {
        const float x = r.nextFloat() * W, y = r.nextFloat() * H;
        const float b = std::pow (r.nextFloat(), 3.5f);
        const float s = 0.5f + 1.3f * b;
        const auto col = Colour (0xffffffff).interpolatedWith (r.nextBool() ? EH::ice : Colour (0xffffd9b0), r.nextFloat() * 0.5f);
        g.setColour (col.withAlpha (0.15f + 0.8f * b));
        g.fillEllipse (x, y, s, s);
    }
    for (int k = 0; k < 14; ++k)   // a few bright stars with diffraction spikes
    {
        const Point<float> c (r.nextFloat() * W, r.nextFloat() * H);
        const float s = 2.0f + 3.0f * r.nextFloat();
        g.setGradientFill (ColourGradient (Colour (0x90e8f0ff), c, Colour (0x00e8f0ff), c.translated (s * 3.0f, 0), true));
        g.fillEllipse (Rectangle<float> (s * 6.0f, s * 6.0f).withCentre (c));
        g.setColour (Colour (0x30e8f0ff));
        g.drawLine (c.x - s * 5, c.y, c.x + s * 5, c.y, 0.7f);
        g.drawLine (c.x, c.y - s * 5, c.x, c.y + s * 5, 0.7f);
        g.setColour (Colours::white);
        g.fillEllipse (Rectangle<float> (1.6f, 1.6f).withCentre (c));
    }

    // Vignette
    g.setGradientFill (ColourGradient (Colours::transparentBlack, mid, Colours::black.withAlpha (0.75f), mid.translated (W * 0.72f, 0), true));
    g.fillAll();

    // Hairlines
    auto hair = [&g] (float y)
    {
        g.setGradientFill (ColourGradient (Colour (0x00837bb8), 40.0f, y, Colour (0x00837bb8), (float) W - 40.0f, y, false));
        ColourGradient grad (Colour (0x00837bb8), 40.0f, y, Colour (0x00837bb8), (float) W - 40.0f, y, false);
        grad.addColour (0.5, Colour (0x55837bb8));
        g.setGradientFill (grad);
        g.fillRect (40.0f, y, (float) W - 80.0f, 1.0f);
    };
    hair (92.0f);
    hair (660.0f);
}

void HorizonPanel::resized()
{
    display.setBounds (Rectangle<int> (540, 540).withCentre ({ 600, 380 }));

    auto place = [this] (const String& id, int cx, int cy)
    {
        auto& k = *knobs[id];
        const int size = k.big ? 140 : 96;
        k.slider.setBounds (Rectangle<int> (size, size).withCentre ({ cx, cy }));
    };
    place (ID::input, 115, 180);   place (ID::drive, 255, 180);
    place (ID::blur, 185, 360);    place (ID::drift, 185, 540);
    place (ID::supCom, 945, 180);  place (ID::output, 1085, 180);
    place (ID::feedback, 1015, 360); place (ID::mix, 1015, 540);

    int x = 240;
    for (auto* pad : { &hpfPad, &lpfPad, &erasePad, &reversePad, &recordPad, &halfPad, &stopPad })
    {
        pad->setBounds (Rectangle<int> (104, 122).withCentre ({ x, 732 }));
        x += 120;
    }
    clearPad.setBounds (1050, 760, 110, 26);

    prevButton.setBounds (812, 36, 30, 30);
    presetBox.setBounds (848, 36, 270, 30);
    nextButton.setBounds (1124, 36, 30, 30);
}

void HorizonPanel::drawLed (Graphics& g, Point<float> p, Colour col, float brightness)
{
    brightness = jlimit (0.0f, 1.0f, brightness);
    if (brightness > 0.05f)
    {
        g.setGradientFill (ColourGradient (col.withAlpha (0.6f * brightness), p, col.withAlpha (0.0f), p.translated (9.0f, 0), true));
        g.fillEllipse (Rectangle<float> (18.0f, 18.0f).withCentre (p));
    }
    g.setColour (Colour (0xff15131f).interpolatedWith (col, 0.15f + 0.85f * brightness));
    g.fillEllipse (Rectangle<float> (6.0f, 6.0f).withCentre (p));
}

void HorizonPanel::paint (Graphics& g)
{
    g.drawImageAt (background, 0, 0);

    // Title with a faint glow
    const Rectangle<int> title (40, 22, 600, 44);
    g.setFont (EH::font (32.0f, false, 0.55f));
    g.setColour (EH::violet.withAlpha (0.25f));
    for (auto d : { Point<int> (-1, 0), Point<int> (1, 0), Point<int> (0, -1), Point<int> (0, 1) })
        g.drawText ("EVENT HORIZON", title.translated (d.x, d.y), Justification::centredLeft);
    g.setColour (EH::ink);
    g.drawText ("EVENT HORIZON", title, Justification::centredLeft);
    g.setFont (EH::font (11.0f, true, 0.6f));
    g.setColour (EH::dimInk);
    g.drawText ("DRIFTING MEMORY OBSERVATORY", 42, 64, 500, 16, Justification::centredLeft);

    // Knob labels
    for (auto& [id, k] : knobs)
    {
        const auto b = k->slider.getBounds();
        g.setFont (EH::font (k->big ? 14.0f : 12.0f, true, 0.35f));
        g.setColour (EH::ink.withAlpha (0.9f));
        g.drawText (k->label, b.getX() - 20, b.getBottom() - (k->big ? 8 : 6), b.getWidth() + 40, 18, Justification::centred);
    }

    // SUP / COM ends, and the 1.0 mark on FEEDBACK
    {
        const auto b = knobs[ID::supCom]->slider.getBounds().toFloat();
        g.setFont (EH::font (9.5f, true, 0.3f));
        g.setColour (EH::dimInk);
        g.drawText ("SUP", Rectangle<float> (30, 12).withCentre ({ b.getX() - 6.0f, b.getCentreY() + 24.0f }), Justification::centred);
        g.drawText ("COM", Rectangle<float> (30, 12).withCentre ({ b.getRight() + 6.0f, b.getCentreY() + 24.0f }), Justification::centred);
    }
    {
        const auto b = knobs[ID::feedback]->slider.getBounds().toFloat();
        const float r = b.getWidth() * 0.5f - 7.0f;
        const float a = pi * 1.22f + (1.0f / 1.2f) * (pi * 2.78f - pi * 1.22f);
        const auto p1 = b.getCentre().getPointOnCircumference (r + 6.0f, a);
        const auto p2 = b.getCentre().getPointOnCircumference (r + 11.0f, a);
        g.setColour (EH::ice.withAlpha (0.8f));
        g.drawLine ({ p1, p2 }, 1.5f);
        g.setFont (EH::font (9.5f, true, 0.2f));
        g.drawText ("1.0", Rectangle<float> (26, 12).withCentre (b.getCentre().getPointOnCircumference (r + 21.0f, a)), Justification::centred);
    }

    // Meters beside IN and OUT
    const auto inB = knobs[ID::input]->slider.getBounds();
    const auto outB = knobs[ID::output]->slider.getBounds();
    drawLed (g, { (float) inB.getX() + 4.0f, (float) inB.getBottom() + 2.0f }, clipHold > 0 ? EH::crimson : Colour (0xff3dff9a), clipHold > 0 ? 1.0f : inLed);
    drawLed (g, { (float) outB.getRight() - 4.0f, (float) outB.getBottom() + 2.0f },
             limitHold > 0 ? EH::crimson : (outLed > 0.75f ? Colour (0xffffc23d) : Colour (0xff3dff9a)), limitHold > 0 ? 1.0f : outLed);
}

void HorizonPanel::refresh()
{
    inLed  = jmax (inLed * 0.82f,  jmin (1.0f, proc.inPeak.exchange (0.0f) * 3.0f));
    outLed = jmax (outLed * 0.82f, jmin (1.0f, proc.outPeak.exchange (0.0f) * 1.1f));
    if (proc.limiting.exchange (false)) limitHold = 12; else if (limitHold > 0) --limitHold;
    if (proc.inputClip.exchange (false)) clipHold = 15;  else if (clipHold > 0) --clipHold;

    auto choice = [this] (const String& id) { return roundToInt (proc.state.getRawParameterValue (id)->load()); };
    hpfPad.state = choice (ID::hpf);    hpfPad.lit = hpfPad.state > 0;
    lpfPad.state = choice (ID::lpf);    lpfPad.lit = lpfPad.state > 0;
    recordPad.state = choice (ID::record); recordPad.lit = recordPad.state > 0;
    stopPad.lit = proc.isStopping();
    for (auto* pad : { &hpfPad, &lpfPad, &recordPad, &erasePad, &stopPad }) pad->repaint();

    if (proc.getCurrentProgram() != lastProgram)
    {
        lastProgram = proc.getCurrentProgram();
        presetBox.setSelectedId (lastProgram + 1, dontSendNotification);
    }

    display.tick();
    const auto inB = knobs[ID::input]->slider.getBounds();
    const auto outB = knobs[ID::output]->slider.getBounds();
    repaint (Rectangle<int> (20, 20).withCentre ({ inB.getX() + 4, inB.getBottom() + 2 }));
    repaint (Rectangle<int> (20, 20).withCentre ({ outB.getRight() - 4, outB.getBottom() + 2 }));
}

// ===========================================================================
EventHorizonEditor::EventHorizonEditor (EventHorizonProcessor& p)
    : AudioProcessorEditor (p), panel (p)
{
    addAndMakeVisible (panel);
    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio ((double) HorizonPanel::W / HorizonPanel::H);
    setResizeLimits (HorizonPanel::W / 2, HorizonPanel::H / 2, HorizonPanel::W * 3 / 2, HorizonPanel::H * 3 / 2);
    setSize ((int) (HorizonPanel::W * 0.85), (int) (HorizonPanel::H * 0.85));
    startTimerHz (30);
}

void EventHorizonEditor::resized()
{
    panel.setTransform (AffineTransform::scale ((float) getWidth() / (float) HorizonPanel::W));
}
