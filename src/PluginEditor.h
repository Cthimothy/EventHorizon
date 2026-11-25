#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

namespace EH
{
    const juce::Colour bg       { 0xff040409 };
    const juce::Colour ink      { 0xffd8d3f2 };   // pale starlight lettering
    const juce::Colour dimInk   { 0xff7d7799 };
    const juce::Colour violet   { 0xff8a5cff };
    const juce::Colour ice      { 0xff8fe3ff };
    const juce::Colour ember    { 0xffff6a3d };
    const juce::Colour crimson  { 0xffff2f55 };
    juce::Font font (float height, bool bold = false, float kerning = 0.18f);
}

class HorizonLookAndFeel : public juce::LookAndFeel_V4
{
public:
    HorizonLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return EH::font (15.0f); }
    juce::Font getPopupMenuFont() override { return EH::font (15.0f); }
    juce::Font getSliderPopupFont (juce::Slider&) override { return EH::font (14.0f, true); }
    juce::Font getLabelFont (juce::Label&) override { return EH::font (13.0f, true, 0.3f); }
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return EH::font (13.0f, true, 0.2f); }
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
};

// The black hole: algorithm ring + live view of the memory
class HorizonDisplay : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit HorizonDisplay (EventHorizonProcessor&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void tick();

private:
    juce::Point<float> markerPos (int alg) const;
    int markerAt (juce::Point<float>) const;
    void setAlgorithm (int alg);
    float radius() const { return getWidth() * 0.365f; }
    juce::Point<float> centre() const { return getLocalBounds().toFloat().getCentre(); }

    EventHorizonProcessor& proc;
    double time = 0.0;
    int hover = -1;
    std::array<float, 4> smoothLevel {};
    std::array<float, 8> smoothVoid {};
    struct Mote { float angle, radius, speed, size, phase; };
    std::vector<Mote> motes;
};

// Big round illuminated footswitch
class FootPad : public juce::Button
{
public:
    enum class Kind { cycle3, record, toggle, momentary, small };
    FootPad (const juce::String& name, Kind, juce::Colour glow);
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
    int  state = 0;        // cycle: 0..3, record: 0..3
    bool lit = false;
private:
    Kind kind;
    juce::Colour glow;
};

class HorizonPanel : public juce::Component
{
public:
    static constexpr int W = 1200, H = 800;
    explicit HorizonPanel (EventHorizonProcessor&);
    ~HorizonPanel() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();

private:
    using APVTS = juce::AudioProcessorValueTreeState;
    struct Knob { juce::Slider slider; juce::String label; bool big = false; std::unique_ptr<APVTS::SliderAttachment> att; };

    Knob& knob (const juce::String& id, const juce::String& label, bool big, const juce::String& tip);
    void cycleParam (const juce::String& id, int count);
    void buildBackground();
    void drawLed (juce::Graphics&, juce::Point<float>, juce::Colour, float brightness);

    EventHorizonProcessor& proc;
    HorizonLookAndFeel lnf;
    juce::TooltipWindow tooltips { this, 600 };
    HorizonDisplay display;
    std::map<juce::String, std::unique_ptr<Knob>> knobs;

    FootPad hpfPad { "HPF", FootPad::Kind::cycle3, EH::ice },
            lpfPad { "LPF", FootPad::Kind::cycle3, EH::violet },
            erasePad { "ERASE", FootPad::Kind::momentary, EH::ember },
            reversePad { "REVERSE", FootPad::Kind::toggle, EH::ice },
            recordPad { "RECORD", FootPad::Kind::record, EH::crimson },
            halfPad { "HALF", FootPad::Kind::toggle, EH::violet },
            stopPad { "STOP", FootPad::Kind::momentary, juce::Colour (0xffeef1ff) },
            clearPad { "CLEAR ALL", FootPad::Kind::small, EH::ember };
    std::unique_ptr<APVTS::ButtonAttachment> reverseAtt, halfAtt;

    juce::ComboBox presetBox;
    juce::TextButton prevButton { "<" }, nextButton { ">" };

    juce::Image background;
    float inLed = 0, outLed = 0;
    bool limitLed = false, clipLed = false;
    int limitHold = 0, clipHold = 0;
    int lastProgram = -1;
};

class EventHorizonEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit EventHorizonEditor (EventHorizonProcessor&);
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (EH::bg); }
private:
    void timerCallback() override { panel.refresh(); }
    HorizonPanel panel;
};
