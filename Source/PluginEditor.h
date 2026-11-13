#pragma once
#include "PluginProcessor.h"
#include <juce_audio_utils/juce_audio_utils.h>

// Oneirophone editor: a dark, mirror-symmetric thesis page. Tables of parameters on both sides
// (the right side mirrored), live figures on the centre axis, a keyboard along the foot.
namespace ui
{
const juce::Colour paper (0xff0f0f10), ink (0xffe9e6df), faint (0xff8d8a84), grid (0xff3a3a3a), red (0xffff5a4e),
                   linear (0xffb783cc), quadratic (0xffff5a4e), cubic (0xff6c86ff);
juce::Font times (float size, bool italic = false, bool bold = false);
juce::Colour heat (float v);
// draws text with subscripts written as x_{sub}; returns its width
float drawRich (juce::Graphics&, const juce::String& text, juce::Rectangle<float> r, juce::Justification j, float size, bool italic, juce::Colour c);
float richWidth (const juce::String& text, float size, bool italic);

struct ValueFormat { juce::String value, unit; float heat = 0; };
ValueFormat format (const juce::RangedAudioParameter& p);

// a table of parameters (or solved values); mirrored tables read Unit | Value | Sym. | Parameter
class ParamTable : public juce::Component
{
public:
    struct Row { juce::String label, sym, id; std::function<juce::String()> solved; juce::String solvedUnit; };
    ParamTable (juce::AudioProcessorValueTreeState&, bool mirrored, std::function<void (const juce::String&)> hover);
    void setRows (std::vector<Row> r) { rows = std::move (r); repaint(); }
    int preferredHeight() const { return headerH + (int) rows.size() * rowH + 1; }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

    static constexpr int headerH = 20, rowH = 18;
private:
    juce::AudioProcessorValueTreeState& apvts;
    bool mirrored;
    std::function<void (const juce::String&)> onHover;
    std::vector<Row> rows;
    int dragRow = -1, hotRow = -1; float startNorm = 0; bool moved = false;
    std::unique_ptr<juce::TextEditor> editor;
    juce::Rectangle<float> col (int c) const;              // 0 parameter, 1 symbol, 2 value, 3 unit (logical)
    int rowAt (juce::Point<float>) const;
    juce::RangedAudioParameter* paramFor (int row) const;
    void setNorm (juce::RangedAudioParameter&, float);
    void openEditor (int row);
};

// inline value ("output -6.0 dB") with the same handling as a table cell
class InlineValue : public juce::Component
{
public:
    InlineValue (juce::AudioProcessorValueTreeState&, const juce::String& id, const juce::String& label, std::function<void (const juce::String&)> hover, juce::String help);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { if (onHover) onHover (help); }
    void mouseExit (const juce::MouseEvent&) override { if (onHover) onHover ({}); }
    int preferredWidth() const;
private:
    juce::RangedAudioParameter& p;
    juce::String label, help;
    std::function<void (const juce::String&)> onHover;
    float startNorm = 0; bool moved = false;
    std::unique_ptr<juce::TextEditor> editor;
};

// radio list in two columns; items map to (parameter, index)
class RadioList : public juce::Component
{
public:
    struct Item { juce::String text, id; int index; };
    RadioList (juce::AudioProcessorValueTreeState&, std::vector<Item>, bool mirrored, std::function<void (const juce::String&)> hover);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { hot = -1; repaint(); if (onHover) onHover ({}); }
    static constexpr int lineH = 19;
private:
    juce::AudioProcessorValueTreeState& apvts;
    std::vector<Item> items;
    bool mirrored;
    int hot = -1;
    std::function<void (const juce::String&)> onHover;
    juce::Rectangle<float> cell (int i) const;
};

class TextLink : public juce::Component
{
public:
    juce::String text, help; bool lit = false;
    std::function<void()> onClick;
    std::function<void (const juce::String&)> onHover;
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
    static constexpr int W = 1200, H = 840;
    explicit OneiroCanvas (OneiroProcessor&);
    ~OneiroCanvas() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void setHelp (const juce::String& s) { help = s; repaint (0, H - 30, W, 30); }
    juce::MidiKeyboardComponent& getKeyboard() { return keyboard; }

private:
    void timerCallback() override;
    void parameterChanged (const juce::String&, float) override { triggerAsyncUpdate(); }
    void handleAsyncUpdate() override { rebuildTable1(); layout(); repaint(); }
    void rebuildTable1();
    void layout();

    struct Snapshot { oneiro::Primaries pr; std::array<float, 12> amps {}; bool sounding = false; };
    Snapshot snapshot() const;
    void drawFigure1 (juce::Graphics&, const Snapshot&);
    void drawFigure2 (juce::Graphics&, const Snapshot&);
    void drawFigure3 (juce::Graphics&);
    void drawKeyMarkers (juce::Graphics&, const Snapshot&);

    OneiroProcessor& proc;
    std::unique_ptr<ui::RadioList> modes, keys;
    std::unique_ptr<ui::ParamTable> t1, t2, t3, t4;
    std::unique_ptr<ui::InlineValue> output, sleepDepth, sleepNight;
    ui::TextLink prev, next, presetName, drone, save;
    std::vector<int> seps;
    void savePreset();
    juce::MidiKeyboardComponent keyboard;
    juce::String help, t1Caption;
    struct Cap { juce::String text; juce::Rectangle<float> r; juce::Justification j; };
    std::vector<Cap> captions;
    int lastMode = -1, lastHalf = -1;
};

class OneiroEditor : public juce::AudioProcessorEditor
{
public:
    explicit OneiroEditor (OneiroProcessor&);
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (ui::paper); }
private:
    OneiroCanvas canvas;
    juce::ComponentBoundsConstrainer constrainer;
};
