#pragma once
#include "PluginProcessor.h"
#include "Layout.h"

namespace ui
{
const juce::Colour bg (0xff000000), high (0xffffffff), med (0xff8a8a8a), low (0xff4a4a4a), faint (0xff1e1e1e),
                   teal (0xff72dec2), amber (0xffffb545);
juce::Font mono (float size);

// a parameter row in the Ronin style: label, thin line, dot handle, value
class ParamRow : public juce::Component
{
public:
    ParamRow (juce::RangedAudioParameter& p, juce::String label, juce::Colour accent, std::function<void (const juce::String&)> hover, juce::String help);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseEnter (const juce::MouseEvent&) override { if (onHover) onHover (help); }
    void mouseExit (const juce::MouseEvent&) override { if (onHover) onHover ({}); }
    juce::String valueText() const;
    void setLabel (const juce::String& s) { label = s; repaint(); }

    juce::RangedAudioParameter& param;
    int labelW = 92, valueW = 86;
private:
    juce::ParameterAttachment att;
    juce::String label, help;
    juce::Colour accent;
    std::function<void (const juce::String&)> onHover;
    float startValue = 0; bool dragging = false;
    enum Kind { Continuous, Choice, Toggle } kind;
    int numChoices = 0;
    juce::Rectangle<float> track() const;
    void set (float norm);
};

class ModeList : public juce::Component
{
public:
    ModeList (juce::RangedAudioParameter& p, std::function<void (const juce::String&)> hover);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { hot = -1; repaint(); if (onHover) onHover ({}); }
private:
    juce::RangedAudioParameter& param;
    juce::ParameterAttachment att;
    std::function<void (const juce::String&)> onHover;
    int hot = -1;
    juce::Rectangle<int> cell (int i) const;
};

class TextButton : public juce::Component
{
public:
    std::function<void()> onClick;
    std::function<void (const juce::String&)> onHover;
    juce::String text, help;
    bool lit = false;
    juce::Colour accent = high;
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent& e) override { if (contains (e.getPosition()) && onClick) onClick(); }
    void mouseEnter (const juce::MouseEvent&) override { hover = true; repaint(); if (onHover) onHover (help); }
    void mouseExit (const juce::MouseEvent&) override { hover = false; repaint(); if (onHover) onHover ({}); }
private:
    bool hover = false;
};
} // namespace ui

class OneiroCanvas : public juce::Component, private juce::Timer, private juce::AudioProcessorValueTreeState::Listener, private juce::AsyncUpdater
{
public:
    explicit OneiroCanvas (OneiroProcessor&);
    ~OneiroCanvas() override;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;
    void setHelp (const juce::String& s) { help = s; repaint (helpArea()); }

private:
    void timerCallback() override;
    void parameterChanged (const juce::String&, float) override { triggerAsyncUpdate(); }
    void handleAsyncUpdate() override { layoutRows(); repaint(); }
    void layoutRows();
    juce::Rectangle<int> helpArea() const { return { layout::plateX + 8, layout::plateY + layout::plateH - 16, layout::plateW - 16, 14 }; }

    void drawEar (juce::Graphics&);
    void drawSpectrum (juce::Graphics&);
    void drawHypnogram (juce::Graphics&);
    void drawEEG (juce::Graphics&);
    void drawReadout (juce::Graphics&);

    struct Snapshot { oneiro::Primaries pr; std::array<float, 12> amps {}; bool sounding = false; float env = 0; };
    Snapshot snapshot() const;

    OneiroProcessor& proc;
    juce::Image background;
    std::map<juce::String, std::unique_ptr<ui::ParamRow>> rows;
    std::unique_ptr<ui::ModeList> modes;
    ui::TextButton prevPreset, nextPreset, presetName, drone;
    struct Header { juce::String text; int y; };
    std::vector<Header> leftHeaders, rightHeaders;
    juce::String help;
    double t0 = juce::Time::getMillisecondCounterHiRes() * 0.001;
    float anim = 0;
};

class OneiroEditor : public juce::AudioProcessorEditor
{
public:
    explicit OneiroEditor (OneiroProcessor&);
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colours::black); }
private:
    OneiroCanvas canvas;
    juce::ComponentBoundsConstrainer constrainer;
};
