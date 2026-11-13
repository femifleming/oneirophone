#include "PluginEditor.h"

using namespace oneiro;
using namespace ui;

// ================================================================================================ type, colour, rich text
juce::Font ui::times (float size, bool italic, bool bold)
{
    const int style = (italic ? juce::Font::italic : 0) | (bold ? juce::Font::bold : 0);
    return juce::Font (juce::FontOptions ("Times New Roman", size, style).withPointHeight (size));
}

juce::Colour ui::heat (float v)
{
    v = juce::jlimit (0.0f, 1.0f, v);
    return juce::Colour::fromFloatRGBA ((15 + 135 * v) / 255.0f, (15 + 17 * v) / 255.0f, (16 + 10 * v) / 255.0f, 1.0f);
}

namespace
{
struct Seg { juce::String t; bool sub; };
std::vector<Seg> segments (const juce::String& s)
{
    std::vector<Seg> out;
    int i = 0;
    juce::String cur;
    while (i < s.length())
    {
        if (s[i] == '_' && i + 1 < s.length() && s[i + 1] == '{')
        {
            const int end = s.indexOfChar (i, '}');
            if (end > i)
            {
                if (cur.isNotEmpty()) { out.push_back ({ cur, false }); cur.clear(); }
                out.push_back ({ s.substring (i + 2, end), true });
                i = end + 1; continue;
            }
        }
        cur += s[i]; ++i;
    }
    if (cur.isNotEmpty()) out.push_back ({ cur, false });
    return out;
}
float textW (const juce::String& t, const juce::Font& f) { return juce::GlyphArrangement::getStringWidth (f, t); }

const std::map<juce::String, juce::String>& helpTexts()
{
    static const std::map<juce::String, juce::String> h {
        { "mode", "how the primaries are solved: from ear tones (DiffTone), from f1 and a ratio, half-and-half, three tones, a spectrum, or the Sensations VII scale" },
        { "key", "what a MIDI key sets: nothing, the quadratic tone f2-f1, the cubic tone 2f1-f2, the three-tone cubic f1+f2-f3, or f1 itself" },
        { "voices", "poly: eight voices; mono: one voice, legato" },
        { "keyOct", "moves what the keys set by octaves" },
        { "qdt", "the quadratic difference tone f2-f1 you want to hear" },
        { "cdt", "the cubic difference tone 2f1-f2 you want to hear" },
        { "c3", "the three-tone cubic difference tone f1+f2-f3" },
        { "f1", "the lower acoustic primary" }, { "f2", "the upper acoustic primary" },
        { "ratio", "f2/f1. near 1.22 the cubic tone is strongest; it fades above about 1.5" },
        { "halfBy", "which ear tone the half modes solve for" },
        { "partials", "number of primaries in the DP spectrum" },
        { "scaleNote", "note of the Sensations of Tone VII scale (Table 5.1) when no key sets it" },
        { "lvl1", "level of f1. equal levels evoke the most ear tones" },
        { "lvl2", "level of f2. lowering it changes which ear tones you hear (Etude 2)" },
        { "lvl3", "level of f3 and higher primaries" },
        { "phase2", "start phase of f2. equal phases gave slightly stronger ear tones than 90 degrees (Oxenham et al.)" },
        { "spread", "sends primaries left and right. on headphones keep it low: fully split primaries make no ear tones" },
        { "cluster", "adds detuned copies to each primary that beat (Etude 6)" },
        { "clusterHz", "detuning of the cluster copies" },
        { "drift", "slow random frequency jitter of the primaries (Sensations IX)" },
        { "tremDepth", "amplitude modulation depth" }, { "tremRate", "amplitude modulation rate" },
        { "tremAsync", "tremor in unison, or each primary on its own" },
        { "glide", "the primaries slide to new frequencies, and the ear tones slide with them" },
        { "guide", "sounds real sine tones at the ear tones, to learn what to listen for. keep off for the effect itself" },
        { "guideTarget", "which ear tones the guide sounds" },
        { "phantom", "sounds every predicted ear tone acoustically, as a simulation (Etude 4)" },
        { "pulse", "pulsation threshold: primaries pulse and a probe fills the gaps (Etude 5)" },
        { "pulseMs", "length of each pulse and each gap" },
        { "probe", "probe level. when it matches your ear tone the pulsing turns steady" },
        { "probeTarget", "which difference tone the probe sounds at" },
        { "mask", "noise that masks the ear tones (Etude 6). remove it and they appear" },
        { "maskLo", "low edge of the masking noise" }, { "maskHi", "high edge of the masking noise" },
        { "attack", "envelope attack" }, { "decay", "envelope decay" }, { "sustain", "envelope sustain" }, { "release", "envelope release" },
        { "velSens", "how much key velocity changes the level" },
        { "cavern", "long reverb (Etude 3): overlapping tails make more ear tones" }, { "cavernSize", "reverb size" },
        { "blurMix", "delay that smears primary pairings (Prelude)" }, { "blurMs", "delay time" }, { "blurFb", "delay feedback" },
        { "dreamDepth", "how much the night moves the sound: deep sleep fades primaries, REM wanders the ear tones, waking adds tremor" },
        { "dreamCycle", "length of one compressed night" },
        { "level", "output level. ear tones need fairly loud primaries; stop if it is uncomfortable" },
        { "hold", "drone: sound the table settings without MIDI" },
    };
    return h;
}
juce::String helpFor (const juce::String& id) { auto it = helpTexts().find (id); return it != helpTexts().end() ? it->second : juce::String(); }

juce::String fmtHz (float hz) { return hz >= 1000 ? juce::String (hz, 0) : juce::String (hz, 1); }
} // namespace

float ui::richWidth (const juce::String& text, float size, bool italic)
{
    float w = 0;
    for (auto& s : segments (text)) w += textW (s.t, times (s.sub ? size * 0.72f : size, italic));
    return w;
}

float ui::drawRich (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> r, juce::Justification j, float size, bool italic, juce::Colour c)
{
    const float w = richWidth (text, size, italic);
    float x = j.testFlags (juce::Justification::right) ? r.getRight() - w : j.testFlags (juce::Justification::horizontallyCentred) ? r.getCentreX() - w * 0.5f : r.getX();
    const float base = r.getCentreY() + size * 0.34f;
    g.setColour (c);
    for (auto& s : segments (text))
    {
        const auto f = times (s.sub ? size * 0.72f : size, italic);
        g.setFont (f);
        g.drawSingleLineText (s.t, juce::roundToInt (x), juce::roundToInt (base + (s.sub ? size * 0.22f : 0.0f)));
        x += textW (s.t, f);
    }
    return w;
}

ValueFormat ui::format (const juce::RangedAudioParameter& p)
{
    ValueFormat f;
    f.heat = p.getValue();
    const float v = p.convertFrom0to1 (p.getValue());
    const auto unit = p.getLabel();
    const auto id = p.getParameterID();
    if (auto* c = dynamic_cast<const juce::AudioParameterChoice*> (&p)) { f.value = c->getCurrentChoiceName(); f.unit = "-"; return f; }
    if (dynamic_cast<const juce::AudioParameterBool*> (&p)) { f.value = v > 0.5f ? "on" : "off"; f.unit = "-"; return f; }
    if (unit == "Hz") { f.value = fmtHz (v); f.unit = "Hz"; return f; }
    if (unit == "dB") { f.value = v <= -59.9f ? "off" : juce::String (v, 1); f.unit = "dB"; if (v <= -59.9f) f.heat = 0; return f; }
    if (unit == "s") { f.value = juce::String (v, v < 10 ? 2 : 0); f.unit = "s"; return f; }
    if (unit == "ms" || unit == "deg") { f.value = juce::String (juce::roundToInt (v)); f.unit = unit; return f; }
    if (dynamic_cast<const juce::AudioParameterInt*> (&p))
    {
        f.value = (id == "keyOct" && v > 0 ? "+" : "") + juce::String (juce::roundToInt (v));
        f.unit = id == "keyOct" ? "oct" : id == "cluster" ? "x" : "-";
        return f;
    }
    f.value = juce::String (v, id == "ratio" ? 3 : 2); f.unit = "-";
    return f;
}

// ================================================================================================ ParamTable
ParamTable::ParamTable (juce::AudioProcessorValueTreeState& s, bool m, std::function<void (const juce::String&)> h)
    : apvts (s), mirrored (m), onHover (std::move (h)) {}

juce::Rectangle<float> ParamTable::col (int c) const
{
    const float w = (float) getWidth();
    const float ws[4] { w - 45 - 82 - 40, 45, 82, 40 };
    const int order[4] { 0, 1, 2, 3 }, morder[4] { 3, 2, 1, 0 };
    float x = 0;
    for (int k = 0; k < 4; ++k)
    {
        const int cc = mirrored ? morder[k] : order[k];
        if (cc == c) return { x, 0, ws[cc], (float) getHeight() };
        x += ws[cc];
    }
    return {};
}

int ParamTable::rowAt (juce::Point<float> p) const
{
    if (p.y < headerH) return -1;
    const int r = (int) ((p.y - headerH) / rowH);
    return juce::isPositiveAndBelow (r, (int) rows.size()) ? r : -1;
}

juce::RangedAudioParameter* ParamTable::paramFor (int row) const
{
    if (! juce::isPositiveAndBelow (row, (int) rows.size()) || rows[(size_t) row].id.isEmpty()) return nullptr;
    return apvts.getParameter (rows[(size_t) row].id);
}

void ParamTable::paint (juce::Graphics& g)
{
    const float w = (float) getWidth();
    const auto just = mirrored ? juce::Justification::centredRight : juce::Justification::centredLeft;
    const auto vjust = mirrored ? juce::Justification::centredLeft : juce::Justification::centredRight;
    // header
    static const char* head[] { "Parameter", "Sym.", "Value", "Unit" };
    for (int c = 0; c < 4; ++c)
    {
        auto r = col (c).withHeight ((float) headerH);
        g.setColour (ink); g.setFont (times (11.0f, false, true));
        g.drawText (head[c], r, juce::Justification::centred);
    }
    for (int i = 0; i < (int) rows.size(); ++i)
    {
        const auto& row = rows[(size_t) i];
        const float y = (float) (headerH + i * rowH);
        auto cell = [&] (int c) { return col (c).withY (y).withHeight ((float) rowH); };
        auto* p = paramFor (i);
        const bool solved = p == nullptr;
        const auto txt = solved ? faint : ink;
        drawRich (g, row.label, cell (0).reduced (5, 0), just, 11.0f, solved, txt);
        drawRich (g, row.sym, cell (1), juce::Justification::centred, 11.0f, true, txt);
        juce::String value, unit;
        if (p)
        {
            const auto f = format (*p);
            g.setColour (heat (f.heat));
            g.fillRect (cell (2).reduced (0.5f));
            value = f.value; unit = f.unit;
            if (i == hotRow || i == dragRow)
            {
                g.setColour (ink);
                g.drawRect (cell (2).reduced (1.5f), i == dragRow ? 1.4f : 0.8f);
            }
        }
        else if (row.solved) { value = row.solved(); unit = row.solvedUnit; }
        g.setColour (txt); g.setFont (times (11.0f, solved));
        g.drawText (value, cell (2).reduced (5, 0), vjust);
        g.drawText (unit, cell (3).reduced (4, 0), just);
    }
    // rules
    g.setColour (ink);
    const float h = (float) preferredHeight() - 1;
    g.drawRect (juce::Rectangle<float> (0.5f, 0.5f, w - 1, h), 0.7f);
    for (int i = 0; i <= (int) rows.size(); ++i) g.drawHorizontalLine (headerH + i * rowH, 0.5f, w - 0.5f);
    for (int c = 0; c < 4; ++c) { const float x = col (c).getX(); if (x > 1) g.drawVerticalLine ((int) x, 0.5f, h); }
}

void ParamTable::setNorm (juce::RangedAudioParameter& p, float n) { p.setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, n)); }

void ParamTable::mouseMove (const juce::MouseEvent& e)
{
    const int r = rowAt (e.position);
    if (r != hotRow)
    {
        hotRow = paramFor (r) ? r : -1; repaint();
        if (onHover) onHover (hotRow >= 0 ? helpFor (rows[(size_t) r].id) : juce::String());
        setMouseCursor (hotRow >= 0 ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::NormalCursor);
    }
}

void ParamTable::mouseExit (const juce::MouseEvent&) { hotRow = -1; repaint(); if (onHover) onHover ({}); }

void ParamTable::mouseDown (const juce::MouseEvent& e)
{
    dragRow = rowAt (e.position);
    auto* p = paramFor (dragRow);
    if (! p) { dragRow = -1; return; }
    moved = false; startNorm = p->getValue();
    if (e.mods.isAltDown()) { p->beginChangeGesture(); setNorm (*p, p->getDefaultValue()); p->endChangeGesture(); dragRow = -1; repaint(); return; }
    p->beginChangeGesture();
    repaint();
}

void ParamTable::mouseDrag (const juce::MouseEvent& e)
{
    auto* p = paramFor (dragRow);
    if (! p) return;
    const float dy = (float) -e.getDistanceFromDragStartY();
    if (std::abs (dy) > 2) moved = true;
    if (! moved) return;
    const bool discrete = dynamic_cast<juce::AudioParameterChoice*> (p) || dynamic_cast<juce::AudioParameterBool*> (p);
    if (discrete) return;
    setNorm (*p, startNorm + dy / (e.mods.isShiftDown() ? 900.0f : 180.0f));
}

void ParamTable::mouseUp (const juce::MouseEvent& e)
{
    auto* p = paramFor (dragRow);
    if (p)
    {
        if (! moved)
        {
            if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (p))
            {
                const int n = c->choices.size(), cur = c->getIndex();
                const int nx = (cur + (e.mods.isPopupMenu() ? n - 1 : 1)) % n;
                setNorm (*p, c->convertTo0to1 ((float) nx));
            }
            else if (dynamic_cast<juce::AudioParameterBool*> (p)) setNorm (*p, p->getValue() > 0.5f ? 0.0f : 1.0f);
        }
        p->endChangeGesture();
    }
    dragRow = -1; repaint();
}

void ParamTable::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int r = rowAt (e.position);
    auto* p = paramFor (r);
    if (p && ! dynamic_cast<juce::AudioParameterChoice*> (p) && ! dynamic_cast<juce::AudioParameterBool*> (p)) openEditor (r);
}

void ParamTable::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    auto* p = paramFor (rowAt (e.position));
    if (! p || dynamic_cast<juce::AudioParameterChoice*> (p) || dynamic_cast<juce::AudioParameterBool*> (p)) return;
    p->beginChangeGesture(); setNorm (*p, p->getValue() + w.deltaY * 0.04f); p->endChangeGesture();
}

static float parseTyped (const juce::RangedAudioParameter& p, juce::String t)
{
    t = t.trim().toLowerCase();
    if (t == "off" || t == "-inf") return p.getNormalisableRange().start;
    float mul = 1;
    if (t.endsWithChar ('k')) { mul = 1000; t = t.dropLastCharacters (1); }
    t = t.retainCharacters ("0123456789.-+");
    return t.getFloatValue() * mul;
}

static std::unique_ptr<juce::TextEditor> makeEditor (juce::Component& parent, juce::Rectangle<int> r, const juce::String& text, std::function<void (const juce::String&)> done)
{
    auto ed = std::make_unique<juce::TextEditor>();
    ed->setFont (times (11.5f));
    ed->setColour (juce::TextEditor::backgroundColourId, ink);
    ed->setColour (juce::TextEditor::textColourId, paper);
    ed->setColour (juce::TextEditor::outlineColourId, ink);
    ed->setColour (juce::TextEditor::focusedOutlineColourId, red);
    ed->setColour (juce::TextEditor::highlightColourId, red.withAlpha (0.4f));
    ed->setJustification (juce::Justification::centredRight);
    ed->setBorder ({ 1, 4, 1, 4 });
    ed->setBounds (r);
    ed->setText (text, false);
    ed->selectAll();
    auto* raw = ed.get();
    ed->onReturnKey = [raw, done] { done (raw->getText()); };
    ed->onEscapeKey = [done] { done ({}); };
    ed->onFocusLost = [done] { done ({}); };
    parent.addAndMakeVisible (*ed);
    ed->grabKeyboardFocus();
    return ed;
}

void ParamTable::openEditor (int row)
{
    auto* p = paramFor (row);
    if (! p) return;
    const auto r = col (2).withY ((float) (headerH + row * rowH)).withHeight ((float) rowH).toNearestInt();
    editor = makeEditor (*this, r, format (*p).value, [this, p] (const juce::String& t)
    {
        if (t.isNotEmpty())
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 (p->getNormalisableRange().getRange().clipValue (parseTyped (*p, t))));
            p->endChangeGesture();
        }
        juce::MessageManager::callAsync ([sp = juce::Component::SafePointer<ParamTable> (this)] { if (sp) { sp->editor.reset(); sp->repaint(); } });
    });
}

// ================================================================================================ InlineValue
InlineValue::InlineValue (juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& l, std::function<void (const juce::String&)> h, juce::String hp)
    : p (*s.getParameter (id)), label (l), help (std::move (hp)), onHover (std::move (h))
{ setMouseCursor (juce::MouseCursor::UpDownResizeCursor); }

int InlineValue::preferredWidth() const
{
    const auto f = format (p);
    return (int) (textW (label, times (11.0f, true)) + 8 + textW (f.value, times (11.0f)) + 14 + textW (f.unit == "-" ? juce::String() : f.unit, times (11.0f)) + 4);
}

void InlineValue::paint (juce::Graphics& g)
{
    const auto f = format (p);
    const float lw = textW (label, times (11.0f, true));
    const float vw = textW (f.value, times (11.0f)) + 12;
    g.setColour (faint); g.setFont (times (11.0f, true));
    g.drawText (label, juce::Rectangle<float> (0, 0, lw, (float) getHeight()), juce::Justification::centredLeft);
    auto box = juce::Rectangle<float> (lw + 6, 1, vw, (float) getHeight() - 2);
    g.setColour (heat (f.heat)); g.fillRect (box);
    g.setColour (ink); g.drawRect (box, 0.6f);
    g.setFont (times (11.0f)); g.drawText (f.value, box, juce::Justification::centred);
    if (f.unit != "-") g.drawText (f.unit, juce::Rectangle<float> (box.getRight() + 4, 0, 40, (float) getHeight()), juce::Justification::centredLeft);
}

void InlineValue::mouseDown (const juce::MouseEvent& e)
{
    moved = false; startNorm = p.getValue();
    if (e.mods.isAltDown()) { p.beginChangeGesture(); p.setValueNotifyingHost (p.getDefaultValue()); p.endChangeGesture(); return; }
    p.beginChangeGesture();
}
void InlineValue::mouseDrag (const juce::MouseEvent& e)
{
    const float dy = (float) -e.getDistanceFromDragStartY();
    if (std::abs (dy) > 2) moved = true;
    if (moved) p.setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, startNorm + dy / (e.mods.isShiftDown() ? 900.0f : 180.0f)));
    repaint();
}
void InlineValue::mouseUp (const juce::MouseEvent&) { p.endChangeGesture(); repaint(); }
void InlineValue::mouseDoubleClick (const juce::MouseEvent&)
{
    const float lw = textW (label, times (11.0f, true));
    editor = makeEditor (*this, juce::Rectangle<int> ((int) lw + 6, 0, getWidth() - (int) lw - 6, getHeight()), format (p).value, [this] (const juce::String& t)
    {
        if (t.isNotEmpty()) { p.beginChangeGesture(); p.setValueNotifyingHost (p.convertTo0to1 (p.getNormalisableRange().getRange().clipValue (parseTyped (p, t)))); p.endChangeGesture(); }
        juce::MessageManager::callAsync ([sp = juce::Component::SafePointer<InlineValue> (this)] { if (sp) { sp->editor.reset(); sp->repaint(); } });
    });
}

// ================================================================================================ RadioList, TextLink
RadioList::RadioList (juce::AudioProcessorValueTreeState& s, std::vector<Item> it, bool m, std::function<void (const juce::String&)> h)
    : apvts (s), items (std::move (it)), mirrored (m), onHover (std::move (h)) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }

juce::Rectangle<float> RadioList::cell (int i) const
{
    const int c = i % 2, r = i / 2;
    const float w = getWidth() * 0.5f;
    const float x = mirrored ? (c == 0 ? w : 0.0f) : c * w;
    return { x, (float) (r * lineH), w, (float) lineH };
}

void RadioList::paint (juce::Graphics& g)
{
    for (int i = 0; i < (int) items.size(); ++i)
    {
        auto* p = apvts.getParameter (items[(size_t) i].id);
        const bool on = p && juce::roundToInt (p->convertFrom0to1 (p->getValue())) == items[(size_t) i].index;
        auto r = cell (i);
        const juce::String mark = juce::String::fromUTF8 (on ? "\xe2\x97\x89" : "\xe2\x97\x8b");
        const auto col = on || i == hot ? ink : ink.withAlpha (0.78f);
        g.setFont (times (11.5f)); g.setColour (col);
        const float mw = textW (mark, times (11.5f)) + 5;
        if (mirrored)
        {
            g.drawText (mark, r.removeFromRight (mw), juce::Justification::centredRight);
            drawRich (g, items[(size_t) i].text, r, juce::Justification::centredRight, 11.5f, false, col);
        }
        else
        {
            g.drawText (mark, r.removeFromLeft (mw), juce::Justification::centredLeft);
            drawRich (g, items[(size_t) i].text, r, juce::Justification::centredLeft, 11.5f, false, col);
        }
    }
}

void RadioList::mouseDown (const juce::MouseEvent& e)
{
    for (int i = 0; i < (int) items.size(); ++i)
        if (cell (i).contains (e.position))
            if (auto* p = apvts.getParameter (items[(size_t) i].id))
            { p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 ((float) items[(size_t) i].index)); p->endChangeGesture(); repaint(); }
}

void RadioList::mouseMove (const juce::MouseEvent& e)
{
    int h = -1;
    for (int i = 0; i < (int) items.size(); ++i) if (cell (i).contains (e.position)) h = i;
    if (h != hot) { hot = h; repaint(); if (onHover) onHover (h >= 0 ? helpFor (items[(size_t) h].id) : juce::String()); }
}

void TextLink::paint (juce::Graphics& g)
{
    g.setFont (times (11.5f, false));
    g.setColour (lit || hover ? ink : ink.withAlpha (0.75f));
    g.drawText (text, getLocalBounds(), juce::Justification::centred);
    if (hover) g.drawHorizontalLine (getHeight() - 2, 2.0f, (float) getWidth() - 2);
}

// ================================================================================================ canvas
namespace
{
constexpr float colL = 40, colR = 810, colW = 350, cx0 = 430, cw = 340;
constexpr float f1Y = 100, f1H = 170, f2Y = 344, f2H = 110, f3Y = 534, f3H = 66;

struct Prod { float hz; juce::String label; int order; };
std::vector<Prod> allProducts (const Primaries& pr)
{
    std::vector<Prod> out;
    const int n = pr.n;
    if (n < 1) return out;
    std::vector<int> c ((size_t) n, 0);
    // enumerate coefficient vectors with sum |c| in 1..3
    std::function<void (int, int)> rec = [&] (int i, int budget)
    {
        if (i == n)
        {
            int order = 0; float hz = 0;
            for (int k = 0; k < n; ++k) { order += std::abs (c[(size_t) k]); hz += (float) c[(size_t) k] * pr.f[(size_t) k]; }
            if (order == 0 || hz <= 1.0f) return;
            juce::String pos, neg;
            for (int k = 0; k < n; ++k)
            {
                const int v = c[(size_t) k];
                if (v == 0) continue;
                const juce::String t = (std::abs (v) > 1 ? juce::String (std::abs (v)) : juce::String()) + "f" + juce::String (k + 1);
                if (v > 0) pos << (pos.isEmpty() ? "" : "+") << t; else neg << "-" << t;
            }
            for (auto& p : out) if (std::abs (p.hz - hz) < 0.5f) { if (order < p.order) p = { hz, pos + neg, order }; return; }
            out.push_back ({ hz, pos + neg, order });
            return;
        }
        for (int v = -budget; v <= budget; ++v) { c[(size_t) i] = v; rec (i + 1, budget - std::abs (v)); }
        c[(size_t) i] = 0;
    };
    rec (0, 3);
    return out;
}

const char* modeCaption (int m)
{
    static const char* c[] {
        "Table 1. DiffTone: f_{1} = f_{Q} + f_{C},  f_{2} = 2f_{Q} + f_{C}. Italic rows are solved.",
        "Table 1. f_{1} ratio: f_{2} = r f_{1}. Italic rows are solved.",
        "Table 1. f_{1} half: f_{2} = f_{1} + f_{Q}  or  2f_{1} - f_{C}. Italic rows are solved.",
        "Table 1. f_{2} half: f_{1} = f_{2} - f_{Q}  or  (f_{C} + f_{2}) / 2. Italic rows are solved.",
        "Table 1. Three-tone: f_{1} = f_{Q} + f_{C},  f_{2} = f_{1} + f_{Q},  f_{3} = f_{1} + f_{2} - f_{C2}.",
        "Table 1. DP spectrum: f_{n} = (n - 1) f_{0} + f_{1}. Italic rows are solved.",
        "Table 1. Scale VII (Table 5.1), cubic tone fixed at 1200 Hz. Italic rows are solved." };
    return c[juce::jlimit (0, 6, m)];
}
} // namespace

OneiroCanvas::OneiroCanvas (OneiroProcessor& p)
    : proc (p), keyboard (p.keyboard, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    auto hover = [this] (const juce::String& s) { setHelp (s); };
    auto& s = proc.apvts;
    modes = std::make_unique<RadioList> (s, std::vector<RadioList::Item> {
        { "1. DiffTone", "mode", 0 }, { "2. f_{1} ratio", "mode", 1 }, { "3. f_{1} half", "mode", 2 }, { "4. f_{2} half", "mode", 3 },
        { "5. Three-tone", "mode", 4 }, { "6. DP spectrum", "mode", 5 }, { "7. Scale VII", "mode", 6 } }, false, hover);
    keys = std::make_unique<RadioList> (s, std::vector<RadioList::Item> {
        { "Key sets nothing", "key", 0 }, { "Key sets f_{Q}", "key", 1 }, { "Key sets f_{C}", "key", 2 }, { "Key sets f_{C2}", "key", 3 },
        { "Key sets f_{1}", "key", 4 }, { "Poly voices", "voices", 0 }, { "Mono voices", "voices", 1 } }, true, hover);
    t1 = std::make_unique<ParamTable> (s, false, hover);
    t2 = std::make_unique<ParamTable> (s, false, hover);
    t3 = std::make_unique<ParamTable> (s, true, hover);
    t4 = std::make_unique<ParamTable> (s, true, hover);
    using R = ParamTable::Row;
    t2->setRows ({ R { "Level f_{1}", "L_{1}", "lvl1" }, R { "Level f_{2}", "L_{2}", "lvl2" }, R { "Level f_{3} and above", "L_{3}", "lvl3" },
                   R { "Phase of f_{2}", juce::String::fromUTF8 ("\xcf\x86_{2}"), "phase2" }, R { "Stereo spread", "s", "spread" },
                   R { "Cluster copies", "n", "cluster" }, R { "Beating", juce::String::fromUTF8 ("\xce\x94"), "clusterHz" }, R { "Drift", "d", "drift" },
                   R { "Tremor depth", "m", "tremDepth" }, R { "Tremor rate", "f_{m}", "tremRate" }, R { "Tremor per primary", "-", "tremAsync" },
                   R { "Glide", "t_{g}", "glide" } });
    t3->setRows ({ R { "Guide tone", "G", "guide" }, R { "Guide at", "-", "guideTarget" }, R { "Phantom (simulation)", "Ph", "phantom" },
                   R { "Pulsation", "P", "pulse" }, R { "Pulse period", "T_{p}", "pulseMs" }, R { "Probe level", "L_{p}", "probe" },
                   R { "Probe at", "-", "probeTarget" }, R { "Masking noise", "N", "mask" } });
    t4->setRows ({ R { "Noise band, low", "f_{lo}", "maskLo" }, R { "Noise band, high", "f_{hi}", "maskHi" }, R { "Attack", "A", "attack" },
                   R { "Decay", "D", "decay" }, R { "Sustain", "S", "sustain" }, R { "Release", "R", "release" }, R { "Velocity", "v", "velSens" },
                   R { "Reverb", juce::String::fromUTF8 ("\xcf\x81"), "cavern" }, R { "Reverb size", "-", "cavernSize" },
                   R { "Delay", juce::String::fromUTF8 ("\xcf\x84"), "blurMix" }, R { "Delay time", "t_{d}", "blurMs" }, R { "Delay feedback", "g", "blurFb" } });
    for (juce::Component* c : std::initializer_list<juce::Component*> { modes.get(), keys.get(), t1.get(), t2.get(), t3.get(), t4.get() }) addAndMakeVisible (c);

    output = std::make_unique<InlineValue> (s, "level", "output", hover, helpFor ("level"));
    addAndMakeVisible (*output);
    sleepDepth = std::make_unique<InlineValue> (s, "dreamDepth", "dreaming", hover, helpFor ("dreamDepth"));
    sleepNight = std::make_unique<InlineValue> (s, "dreamCycle", "night", hover, helpFor ("dreamCycle"));
    addAndMakeVisible (*sleepDepth); addAndMakeVisible (*sleepNight);

    auto preset = [this] (int d)
    {
        const int n = proc.getNumPrograms();
        const int i = ((proc.getCurrentProgram() + d) % n + n) % n;
        proc.setCurrentProgram (i);
        setHelp (OneiroProcessor::presets()[(size_t) i].text);
    };
    prev.text = juce::String::fromUTF8 ("\xe2\x80\xb9"); prev.onClick = [preset] { preset (-1); }; prev.help = "previous preset";
    next.text = juce::String::fromUTF8 ("\xe2\x80\xba"); next.onClick = [preset] { preset (1); }; next.help = "next preset";
    presetName.help = "presets: drones, melodies, chords, spectra, studies and the dissertation's case studies; your own presets below. click for the list";
    presetName.onClick = [this]
    {
        juce::PopupMenu m;
        struct G { int from, to; const char* name; };
        static const G groups[] { { 0, 13, "Case studies from the dissertation" }, { 13, 18, "Drones" }, { 18, 23, "Melodies" },
                                  { 23, 25, "Chords" }, { 25, 27, "Spectra" }, { 27, 32, "Studies" } };
        for (auto& gr : groups)
        {
            m.addSectionHeader (gr.name);
            for (int i = gr.from; i < juce::jmin (gr.to, proc.getNumPrograms()); ++i)
                m.addItem (i + 1, juce::String (i + 1) + ". " + proc.getProgramName (i), true, i == proc.getCurrentProgram() && proc.userPresetName.isEmpty());
        }
        const auto user = OneiroProcessor::userPresets();
        m.addSectionHeader ("Your presets");
        for (int i = 0; i < user.size(); ++i) m.addItem (1000 + i, user[i].getFileNameWithoutExtension(), true, user[i].getFileNameWithoutExtension() == proc.userPresetName);
        if (user.isEmpty()) m.addItem (-1, "(none yet: use save)", false, false);
        m.addSeparator();
        m.addItem (2000, "Save current settings...");
        m.addItem (2001, "Show preset folder");
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (presetName), [this, user] (int r)
        {
            if (r > 0 && r <= proc.getNumPrograms()) { proc.setCurrentProgram (r - 1); setHelp (OneiroProcessor::presets()[(size_t) r - 1].text); }
            else if (r >= 1000 && r < 1000 + user.size()) { proc.loadUserPreset (user[r - 1000]); setHelp ("loaded your preset " + proc.userPresetName); }
            else if (r == 2000) savePreset();
            else if (r == 2001) { OneiroProcessor::userPresetFolder().createDirectory(); OneiroProcessor::userPresetFolder().revealToUser(); }
            rebuildTable1(); layout(); repaint();
        });
    };
    save.text = "save"; save.help = "save the current settings as your own preset (~/Music/Oneirophone/Presets)";
    save.onClick = [this] { savePreset(); };
    drone.help = helpFor ("hold");
    drone.onClick = [this] { auto* h = proc.apvts.getParameter ("hold"); h->beginChangeGesture(); h->setValueNotifyingHost (h->getValue() > 0.5f ? 0.0f : 1.0f); h->endChangeGesture(); };
    for (auto* b : { &prev, &next, &presetName, &drone, &save }) { b->onHover = hover; addAndMakeVisible (*b); }

    keyboard.setAvailableRange (36, 96);
    keyboard.setScrollButtonsVisible (false);
    keyboard.setOctaveForMiddleC (4);
    keyboard.setKeyPressBaseOctave (5);
    keyboard.setColour (juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour (0xffd9d6cf));
    keyboard.setColour (juce::MidiKeyboardComponent::blackNoteColourId, paper);
    keyboard.setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, paper);
    keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, red.withAlpha (0.85f));
    keyboard.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, red.withAlpha (0.25f));
    keyboard.setColour (juce::MidiKeyboardComponent::textLabelColourId, faint);
    keyboard.setColour (juce::MidiKeyboardComponent::shadowColourId, juce::Colours::transparentBlack);
    keyboard.setColour (juce::MidiKeyboardComponent::upDownButtonBackgroundColourId, paper);
    keyboard.setWantsKeyboardFocus (true);
    addAndMakeVisible (keyboard);

    for (auto* id : { "mode", "halfBy" }) s.addParameterListener (id, this);
    setSize (W, H);
    rebuildTable1();
    layout();
    startTimerHz (30);
}

OneiroCanvas::~OneiroCanvas() { for (auto* id : { "mode", "halfBy" }) proc.apvts.removeParameterListener (id, this); }

OneiroCanvas::Snapshot OneiroCanvas::snapshot() const
{
    Snapshot s;
    auto& d = proc.engine.display;
    s.sounding = d.voices.load() > 0 && d.env.load() > 0.001f;
    if (s.sounding)
    {
        s.pr.n = juce::jlimit (0, 12, d.n.load());
        for (int i = 0; i < s.pr.n; ++i) { s.pr.f[(size_t) i] = d.f[(size_t) i].load(); s.amps[(size_t) i] = d.a[(size_t) i].load(); }
        s.pr.valid = d.valid.load();
    }
    else
    {
        const auto p = proc.readParams();
        s.pr = solvePrimaries (p.s, kFixed, -1);
        for (int i = 0; i < s.pr.n; ++i) s.amps[(size_t) i] = p.lvl[juce::jmin (i, 2)];
    }
    return s;
}

void OneiroCanvas::rebuildTable1()
{
    const int mode = (int) proc.apvts.getRawParameterValue ("mode")->load();
    const bool byCdt = proc.apvts.getRawParameterValue ("halfBy")->load() > 0.5f;
    using R = ParamTable::Row;
    std::vector<R> rows;
    const R qdt { "Quadratic difference tone", "f_{Q}", "qdt" }, cdt { "Cubic difference tone", "f_{C}", "cdt" }, c3 { "Three-tone cubic tone", "f_{C2}", "c3" };
    const R f1 { "Primary 1", "f_{1}", "f1" }, f2 { "Primary 2", "f_{2}", "f2" }, ratio { "Ratio f_{2} / f_{1}", "r", "ratio" };
    switch (mode)
    {
        case mDiffTone:  rows = { qdt, cdt }; break;
        case mF1Ratio:   rows = { f1, ratio }; break;
        case mF1Half:    rows = { f1, R { "Solve by", "-", "halfBy" }, byCdt ? cdt : qdt }; break;
        case mF2Half:    rows = { f2, R { "Solve by", "-", "halfBy" }, byCdt ? cdt : qdt }; break;
        case mThreeTone: rows = { qdt, cdt, c3 }; break;
        case mSpectrum:  rows = { f1, R { "Spacing (fundamental)", "f_{0}", "qdt" }, R { "Number of primaries", "n", "partials" } }; break;
        default:         rows = { R { "Scale VII note", "N", "scaleNote" } }; break;
    }
    // solved rows, from whatever is sounding (or what the table would make)
    auto solvedF = [this] (int k) { return [this, k] { auto s = snapshot(); return k < s.pr.n ? fmtHz (s.pr.f[(size_t) k]) : juce::String ("-"); }; };
    std::vector<R> solved;
    auto has = [&] (const juce::String& id) { for (auto& r : rows) if (r.id == id) return true; return false; };
    if (! has ("f1")) solved.push_back ({ "Primary 1", "f_{1}", {}, solvedF (0), "Hz" });
    if (! has ("f2")) solved.push_back ({ "Primary 2", "f_{2}", {}, solvedF (1), "Hz" });
    if (mode == mThreeTone) solved.push_back ({ "Primary 3", "f_{3}", {}, solvedF (2), "Hz" });
    if (mode == mSpectrum) solved.push_back ({ "Highest primary", "f_{n}", {}, [this] { auto s = snapshot(); return s.pr.n ? fmtHz (s.pr.f[(size_t) s.pr.n - 1]) : juce::String ("-"); }, "Hz" });
    if (! has ("qdt")) solved.push_back ({ "Quadratic f_{2} - f_{1}", "f_{Q}", {}, [this] { auto s = snapshot(); return s.pr.n >= 2 ? fmtHz (s.pr.f[1] - s.pr.f[0]) : juce::String ("-"); }, "Hz" });
    if (! has ("cdt")) solved.push_back ({ "Cubic 2f_{1} - f_{2}", "f_{C}", {}, [this] { auto s = snapshot(); return s.pr.n >= 2 ? fmtHz (2 * s.pr.f[0] - s.pr.f[1]) : juce::String ("-"); }, "Hz" });
    if (! has ("ratio")) solved.push_back ({ "Ratio f_{2} / f_{1}", "r", {}, [this] { auto s = snapshot(); return s.pr.n >= 2 ? juce::String (s.pr.f[1] / juce::jmax (1.0f, s.pr.f[0]), 3) : juce::String ("-"); }, "-" });
    for (auto& r : solved) if ((int) rows.size() < 7) rows.push_back (r);
    while ((int) rows.size() < 7) rows.push_back ({ "", "", {}, [] { return juce::String(); }, "" });
    rows.push_back ({ "Key octave", "k", "keyOct" });
    t1->setRows (rows);
    t1Caption = modeCaption (mode);
}

void OneiroCanvas::layout()
{
    // header: centred row of preset, drone, output
    const int y2 = 40, h2 = 16;
    presetName.text = proc.userPresetName.isNotEmpty() ? juce::String ("your preset: ") + proc.userPresetName
                                                       : juce::String (proc.getCurrentProgram() + 1) + ". " + proc.getProgramName (proc.getCurrentProgram());
    drone.lit = proc.apvts.getRawParameterValue ("hold")->load() > 0.5f;
    drone.text = juce::String::fromUTF8 (drone.lit ? "\xe2\x97\x89 drone" : "\xe2\x97\x8b drone");
    const int pw = (int) textW (presetName.text, times (11.5f)) + 10, dw = (int) textW (drone.text, times (11.5f)) + 10, ow = output->preferredWidth();
    const int sw = (int) textW (save.text, times (11.5f)) + 10;
    const int sep = 22, total = 14 + pw + 14 + sep + sw + sep + dw + sep + ow;
    int x = W / 2 - total / 2;
    seps.clear();
    prev.setBounds (x, y2, 14, h2); x += 14;
    presetName.setBounds (x, y2, pw, h2); x += pw;
    next.setBounds (x, y2, 14, h2); x += 14; seps.push_back (x + sep / 2); x += sep;
    save.setBounds (x, y2, sw, h2); x += sw; seps.push_back (x + sep / 2); x += sep;
    drone.setBounds (x, y2, dw, h2); x += dw; seps.push_back (x + sep / 2); x += sep;
    output->setBounds (x, y2, ow, h2);

    // columns
    const int radioY = 92;
    modes->setBounds ((int) colL, radioY, (int) colW, 4 * RadioList::lineH);
    keys->setBounds ((int) colR, radioY, (int) colW, 4 * RadioList::lineH);
    const int t1y = radioY + 4 * RadioList::lineH + 8;
    t1->setBounds ((int) colL, t1y, (int) colW, t1->preferredHeight());
    t3->setBounds ((int) colR, t1y, (int) colW, t3->preferredHeight());
    const int t2y = t1y + t1->preferredHeight() + 24;
    t2->setBounds ((int) colL, t2y, (int) colW, t2->preferredHeight());
    t4->setBounds ((int) colR, t2y, (int) colW, t4->preferredHeight());

    captions.clear();
    captions.push_back ({ t1Caption, { colL, (float) (t1y + t1->preferredHeight() + 2), colW, 16 }, juce::Justification::centredLeft });
    captions.push_back ({ "Table 3. Guides, pulsation threshold, masking.", { colR, (float) (t1y + t3->preferredHeight() + 2), colW, 16 }, juce::Justification::centredRight });
    captions.push_back ({ "Table 2. Balance and motion of the primaries.", { colL, (float) (t2y + t2->preferredHeight() + 2), colW, 16 }, juce::Justification::centredLeft });
    captions.push_back ({ "Table 4. Noise band, envelope and space.", { colR, (float) (t2y + t4->preferredHeight() + 2), colW, 16 }, juce::Justification::centredRight });

    // sleep controls under figure 3
    const int sy = (int) (f3Y + f3H + 22);
    const int a = sleepDepth->preferredWidth(), b = sleepNight->preferredWidth();
    sleepDepth->setBounds (W / 2 - (a + b + 24) / 2, sy, a, 16);
    sleepNight->setBounds (W / 2 - (a + b + 24) / 2 + a + 24, sy, b, 16);

    keyboard.setBounds (40, 704, W - 80, 62);
    keyboard.setKeyWidth ((W - 80) / 36.0f);
}

void OneiroCanvas::resized() { layout(); }

void OneiroCanvas::savePreset()
{
    auto* w = new juce::AlertWindow ("Save preset", "Name for your preset (saved in ~/Music/Oneirophone/Presets):", juce::MessageBoxIconType::NoIcon, this);
    const auto suggestion = proc.userPresetName.isNotEmpty() ? proc.userPresetName : proc.getProgramName (proc.getCurrentProgram()) + " (mine)";
    w->addTextEditor ("name", suggestion);
    w->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    w->enterModalState (true, juce::ModalCallbackFunction::create ([this, w] (int r)
    {
        const auto name = w->getTextEditorContents ("name").trim();
        if (r == 1 && name.isNotEmpty())
        {
            if (proc.saveUserPreset (name)) { proc.userPresetName = juce::File::createLegalFileName (name); setHelp ("saved " + name + " to ~/Music/Oneirophone/Presets"); }
            else setHelp ("could not save the preset");
            layout(); repaint();
        }
    }), true);
}

void OneiroCanvas::timerCallback()
{
    static bool focused = false;
    if (! focused && isShowing()) { keyboard.grabKeyboardFocus(); focused = true; }
    layout();
    repaint();
}

// ------------------------------------------------------------------------------------------------ figures
void OneiroCanvas::drawFigure1 (juce::Graphics& g, const Snapshot& s)
{
    auto prods = allProducts (s.pr);
    std::vector<Prod> bars;
    for (auto& p : prods) if (p.hz <= 4500) bars.push_back (p);
    std::sort (bars.begin(), bars.end(), [] (const Prod& a, const Prod& b) { return a.order != b.order ? a.order < b.order : a.hz < b.hz; });
    if (bars.size() > 60) { std::stable_sort (bars.begin(), bars.end(), [] (const Prod& a, const Prod& b) { return a.order < b.order; }); bars.resize (60);
                            std::sort (bars.begin(), bars.end(), [] (const Prod& a, const Prod& b) { return a.order != b.order ? a.order < b.order : a.hz < b.hz; }); }
    float maxHz = 1;
    for (auto& b : bars) maxHz = juce::jmax (maxHz, b.hz);
    const float ymax = maxHz * 1.75f;
    const juce::Rectangle<float> fr (cx0, f1Y, cw, f1H);
    g.setColour (grid);
    for (int k = 1; k < 6; ++k)
    {
        const float y = fr.getBottom() - k * fr.getHeight() / 6;
        const float dl[] { 2, 2 };
        g.drawDashedLine ({ fr.getX(), y, fr.getRight(), y }, dl, 2, 0.6f);
    }
    g.setFont (times (8.0f));
    g.setColour (ink);
    for (int k = 1; k < 6; ++k)
    {
        const float y = fr.getBottom() - k * fr.getHeight() / 6;
        const juce::String t (juce::roundToInt (ymax * k / 6));
        g.drawText (t, juce::Rectangle<float> (fr.getX() - 44, y - 6, 40, 12), juce::Justification::centredRight);
        g.drawText (t, juce::Rectangle<float> (fr.getRight() + 4, y - 6, 40, 12), juce::Justification::centredLeft);
    }
    const float bw = (cw - 8) / (float) juce::jmax<size_t> (1, bars.size());
    const juce::Colour cols[] { linear, linear, quadratic, cubic };
    for (size_t i = 0; i < bars.size(); ++i)
    {
        const auto& b = bars[i];
        const float bh = fr.getHeight() * b.hz / ymax, bx = fr.getX() + 4 + (float) i * bw;
        g.setColour (cols[juce::jlimit (0, 3, b.order)]);
        g.fillRect (bx + 0.6f, fr.getBottom() - bh, bw - 1.2f, bh);
        if (bw >= 5.5f)
        {
            const juce::String t = "{" + b.label + ", " + juce::String (juce::roundToInt (b.hz)) + "}";
            const float tw = textW (t, times (6.6f)) + 4;
            juce::Graphics::ScopedSaveState ss (g);
            g.addTransform (juce::AffineTransform::rotation (-juce::MathConstants<float>::halfPi, bx + bw * 0.5f + 3, fr.getBottom() - bh - 3));
            const juce::Rectangle<float> box (bx + bw * 0.5f + 3, fr.getBottom() - bh - 3 - 6.5f, tw, 8.5f);
            g.setColour (paper); g.fillRect (box);
            g.setColour (juce::Colour (0xff555555)); g.drawRect (box, 0.4f);
            g.setColour (ink); g.setFont (times (6.6f));
            g.drawText (t, box.translated (2, 0), juce::Justification::centredLeft);
        }
    }
    g.setColour (ink);
    g.drawRect (fr, 0.8f);
    // legend
    const float ly = fr.getBottom() + 12;
    float lx = 600 - 90;
    for (auto [c, t] : { std::pair<juce::Colour, const char*> { linear, "linear" }, { quadratic, "quadratic" }, { cubic, "cubic" } })
    {
        g.setColour (c); g.fillRect (lx, ly - 3, 6.0f, 6.0f);
        g.setFont (times (8.5f)); g.drawText (t, juce::Rectangle<float> (lx + 9, ly - 6, 60, 12), juce::Justification::centredLeft);
        lx += 9 + textW (t, times (8.5f)) + 14;
    }
}

void OneiroCanvas::drawFigure2 (juce::Graphics& g, const Snapshot& s)
{
    auto dps = predictEarTones (s.pr, s.amps.data(), 8);
    std::sort (dps.begin(), dps.end(), [] (const DP& a, const DP& b) { return a.hz < b.hz; });
    const juce::Rectangle<float> fr (cx0, f2Y, cw, f2H);
    const float dl[] { 2, 2 };
    for (int k = 1; k < 6; ++k)
    {
        const float y = fr.getBottom() - k * fr.getHeight() / 6;
        g.setColour (grid); g.drawDashedLine ({ fr.getX(), y, fr.getRight(), y }, dl, 2, 0.6f);
        g.setColour (ink); g.setFont (times (8.0f));
        const juce::String t (0.1f * k, 1);
        g.drawText (t, juce::Rectangle<float> (fr.getX() - 44, y - 6, 40, 12), juce::Justification::centredRight);
        g.drawText (t, juce::Rectangle<float> (fr.getRight() + 4, y - 6, 40, 12), juce::Justification::centredLeft);
    }
    const float ty = fr.getBottom() - salienceThreshold / 0.6f * fr.getHeight();
    const float dl2[] { 5, 3 };
    g.setColour (ink); g.drawDashedLine ({ fr.getX(), ty, fr.getRight(), ty }, dl2, 2, 0.8f);
    if (dps.empty())
    {
        g.setFont (times (10.0f, true)); g.setColour (faint);
        g.drawText ("no products below the lowest primary", fr, juce::Justification::centred);
    }
    const float bw = (cw - 10) / (float) juce::jmax<size_t> (1, dps.size());
    for (size_t i = 0; i < dps.size(); ++i)
    {
        const auto& d = dps[i];
        const float sal = juce::jmin (d.salience, 0.6f);
        const float bh = sal / 0.6f * fr.getHeight(), bx = fr.getX() + 5 + (float) i * bw;
        const juce::Rectangle<float> bar (bx + bw * 0.16f, fr.getBottom() - bh, bw * 0.68f, bh);
        g.setColour (sal >= salienceThreshold ? ink : paper); g.fillRect (bar);
        g.setColour (ink); g.drawRect (bar, 0.8f);
        g.setFont (times (7.5f));
        g.drawText (juce::String (d.salience, 3), juce::Rectangle<float> (bx, bar.getY() - 12, bw, 10), juce::Justification::centred);
        g.setFont (times (8.5f));
        g.drawText (dpLabel (d), juce::Rectangle<float> (bx - 4, fr.getBottom() + 3, bw + 8, 11), juce::Justification::centred);
        g.setColour (faint); g.setFont (times (7.5f));
        g.drawText (juce::String (juce::roundToInt (d.hz)) + " Hz", juce::Rectangle<float> (bx - 6, fr.getBottom() + 13, bw + 12, 10), juce::Justification::centred);
        g.drawText (juce::String (noteName (d.hz)), juce::Rectangle<float> (bx - 6, fr.getBottom() + 22, bw + 12, 10), juce::Justification::centred);
    }
    g.setColour (ink); g.drawRect (fr, 0.8f);
}

void OneiroCanvas::drawFigure3 (juce::Graphics& g)
{
    const juce::Rectangle<float> fr (cx0, f3Y - 4, cw, f3H + 8);
    const auto& h = hypnogram();
    juce::Path p;
    for (size_t i = 0; i < h.size(); ++i)
    {
        const float x = fr.getX() + h[i].t * cw, y = f3Y + (float) h[i].stage * f3H / 4;
        if (i == 0) p.startNewSubPath (x, y);
        else { p.lineTo (x, f3Y + (float) h[i - 1].stage * f3H / 4); p.lineTo (x, y); }
    }
    g.setColour (ink); g.strokePath (p, juce::PathStrokeType (0.9f));
    static const char* st[] { "Wake", "REM", "N1", "N2", "N3" };
    g.setFont (times (7.5f));
    for (int k = 0; k < 5; ++k)
    {
        const float y = f3Y + k * f3H / 4;
        g.drawText (st[k], juce::Rectangle<float> (fr.getX() - 44, y - 6, 40, 12), juce::Justification::centredRight);
        g.drawText (st[k], juce::Rectangle<float> (fr.getRight() + 4, y - 6, 40, 12), juce::Justification::centredLeft);
    }
    for (int k = 0; k <= 4; ++k)
        g.drawText (juce::String (k * 2) + "h", juce::Rectangle<float> (fr.getX() + k * cw / 4 - 15, fr.getBottom() + 2, 30, 11), juce::Justification::centred);
    const float ph = proc.engine.display.dreamPhase.load();
    const float x = fr.getX() + ph * cw;
    g.setColour (red); g.drawLine (x, fr.getY(), x, fr.getBottom(), 1.0f);
    g.setColour (ink); g.drawRect (fr, 0.8f);
}

void OneiroCanvas::drawKeyMarkers (juce::Graphics& g, const Snapshot& s)
{
    auto xFor = [this] (float hz, bool& ok)
    {
        const float m = 69.0f + 12.0f * std::log2 (hz / 440.0f);
        const int n = juce::roundToInt (m);
        ok = n >= 36 && n <= 96;
        if (! ok) return 0.0f;
        const auto r = keyboard.getRectangleForKey (n);
        return (float) keyboard.getX() + r.getCentreX();
    };
    const float y = (float) keyboard.getY() - 4;
    for (int i = 0; i < s.pr.n; ++i)
    {
        bool ok; const float x = xFor (s.pr.f[(size_t) i], ok);
        if (! ok) continue;
        juce::Path t; t.addTriangle (x - 4, y - 7, x + 4, y - 7, x, y - 1);
        g.setColour (ink); g.fillPath (t);
    }
    for (auto& d : predictEarTones (s.pr, s.amps.data(), 8))
    {
        bool ok; const float x = xFor (d.hz, ok);
        if (! ok) continue;
        juce::Path t; t.addTriangle (x - 4, y - 1, x + 4, y - 1, x, y - 7);
        g.setColour (d.salience >= salienceThreshold ? red : red.withAlpha (0.45f)); g.fillPath (t);
    }
}

void OneiroCanvas::paint (juce::Graphics& g)
{
    g.fillAll (paper);
    // centre axis
    g.setColour (juce::Colour (0xff262626));
    const float dl[] { 3, 4 };
    g.drawDashedLine ({ 600, 66, 600, 690 }, dl, 2, 0.5f);

    // header
    g.setColour (ink);
    g.setFont (times (17.0f));
    juce::String title;
    for (auto c : juce::String ("ONEIROPHONE")) { title << juce::String::charToString (c) << juce::String::charToString (0x2009); }
    g.drawText (title.trimEnd(), juce::Rectangle<int> (0, 10, W, 26), juce::Justification::centred);
    g.setColour (faint); g.setFont (times (11.5f));
    for (int sx : seps) g.drawText (juce::String::fromUTF8 ("\xc2\xb7"), juce::Rectangle<int> (sx - 8, 40, 16, 16), juce::Justification::centred);
    g.setColour (ink);
    g.drawHorizontalLine (62, 40.0f, (float) W - 40);

    // headings
    g.setFont (times (12.5f, false, true));
    g.drawText ("1   PRIMARY TONES", juce::Rectangle<float> (colL, 68, colW, 18), juce::Justification::centredLeft);
    g.drawText ("LISTENING   3", juce::Rectangle<float> (colR, 68, colW, 18), juce::Justification::centredRight);
    g.drawText ("2   DISTORTION PRODUCTS", juce::Rectangle<float> (cx0, 68, cw, 18), juce::Justification::centred);

    for (auto& c : captions) drawRich (g, c.text, c.r, c.j, 10.0f, true, juce::Colour (0xffcfccc5));

    const auto s = snapshot();
    drawFigure1 (g, s);
    drawFigure2 (g, s);
    drawFigure3 (g);
    drawKeyMarkers (g, s);

    auto cap = [&] (float y, const juce::String& t1, const juce::String& t2)
    {
        drawRich (g, t1, { cx0 - 30, y, cw + 60, 13 }, juce::Justification::centred, 10.0f, true, juce::Colour (0xffcfccc5));
        if (t2.isNotEmpty()) drawRich (g, t2, { cx0 - 30, y + 13, cw + 60, 13 }, juce::Justification::centred, 10.0f, true, juce::Colour (0xffcfccc5));
    };
    juce::String prim;
    for (int i = 0; i < juce::jmin (s.pr.n, 3); ++i) prim << (i ? (i == juce::jmin (s.pr.n, 3) - 1 ? " and " : ", ") : "") << juce::roundToInt (s.pr.f[(size_t) i]);
    if (s.pr.n > 3) prim << " ... " << juce::roundToInt (s.pr.f[(size_t) s.pr.n - 1]);
    cap (f1Y + f1H + 22, "Figure 1. All distortion products of the primaries " + prim + " Hz", "from the power series (Ch. 2). Frequency in Hz at the top of each bar.");
    cap (f2Y + f2H + 38, "Figure 2. Products below the lowest primary, heard as ear tones, with the mean", "discrimination index of their class (Table 3.4). Filled bars lie above the threshold 0.229.");
    cap (f3Y + f3H + 42, "Figure 3. One compressed night. The red line is the present moment; stage " + juce::String (stageName (proc.engine.display.stage.load())) + ".", {});
    if (! s.pr.valid)
    {
        g.setColour (red); g.setFont (times (10.5f, true));
        g.drawText ("These ear tones cannot be made: the primaries would be out of order.", juce::Rectangle<float> (cx0 - 30, f2Y - 22, cw + 60, 14), juce::Justification::centred);
    }

    cap (770, juce::String::fromUTF8 ("Figure 4. Keyboard: MIDI, mouse, or computer keys A\xe2\x80\x93K.  \xe2\x96\xbc primaries   "), {});
    {
        const float w = richWidth (juce::String::fromUTF8 ("Figure 4. Keyboard: MIDI, mouse, or computer keys A\xe2\x80\x93K.  \xe2\x96\xbc primaries   "), 10.0f, true);
        g.setColour (red); g.setFont (times (10.0f, true));
        g.drawText (juce::String::fromUTF8 ("\xe2\x96\xb2 ear tones"), juce::Rectangle<float> (600 + w * 0.5f - 2, 770, 80, 13), juce::Justification::centredLeft);
    }

    // footer
    g.setColour (ink); g.drawHorizontalLine (H - 30, 40.0f, (float) W - 40);
    g.setColour (help.isNotEmpty() ? ink : faint); g.setFont (times (10.0f, help.isNotEmpty()));
    g.drawFittedText (help.isNotEmpty() ? help : juce::String::fromUTF8 ("Equations, classes and indices after A. Chechile (2020) \xc2\xb7 drag a value up or down, double-click to type, alt-click to reset"),
                      juce::Rectangle<int> (40, H - 26, W - 80, 18), juce::Justification::centred, 1, 0.85f);
}

// ================================================================================================ editor
OneiroEditor::OneiroEditor (OneiroProcessor& p) : AudioProcessorEditor (p), canvas (p)
{
    addAndMakeVisible (canvas);
    constrainer.setFixedAspectRatio ((double) OneiroCanvas::W / OneiroCanvas::H);
    constrainer.setSizeLimits (OneiroCanvas::W / 2, OneiroCanvas::H / 2, OneiroCanvas::W * 2, OneiroCanvas::H * 2);
    setConstrainer (&constrainer);
    setResizable (true, true);
    setWantsKeyboardFocus (false);
    setSize (OneiroCanvas::W, OneiroCanvas::H);
}

void OneiroEditor::resized()
{
    canvas.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) OneiroCanvas::W));
    canvas.setBounds (0, 0, OneiroCanvas::W, OneiroCanvas::H);
}
