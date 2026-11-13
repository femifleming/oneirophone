#include "PluginEditor.h"
#include "BinaryData.h"

using namespace oneiro;
using namespace ui;

juce::Font ui::mono (float size) { return juce::Font (juce::FontOptions ("Menlo", size, juce::Font::plain)); }

namespace
{
const std::map<juce::String, const char*>& helpTexts()
{
    static const std::map<juce::String, const char*> h {
        { "mode", "how the primaries are found: from ear tones (DiffTone), from f1 and a ratio, half-and-half, three tones, or a spectrum" },
        { "key", "what a MIDI key sets. QDT = f2-f1, CDT = 2f1-f2 (the two most audible ear tones)" },
        { "keyOct", "moves what the keys set by octaves" },
        { "qdt", "the quadratic difference tone f2-f1 you want to hear" },
        { "cdt", "the cubic difference tone 2f1-f2 you want to hear" },
        { "c3", "the three-tone cubic difference tone f1+f2-f3" },
        { "f1", "the lower acoustic primary" },
        { "f2", "the upper acoustic primary" },
        { "ratio", "f2/f1. near 1.22 the cubic tone 2f1-f2 is strongest; it fades above about 1.5" },
        { "halfBy", "which ear tone the half mode solves for: QDT or CDT" },
        { "partials", "number of primaries in the DP spectrum, spaced by f0" },
        { "scaleNote", "note of the Sensations of Tone VII scale (Table 5.1) when no key plays" },
        { "lvl1", "level of f1. equal levels evoke the most ear tones" },
        { "lvl2", "level of f2. lowering it changes which ear tones you hear (Etude 2)" },
        { "lvl3", "level of f3 and higher primaries" },
        { "phase2", "start phase of f2. same phases gave slightly stronger ear tones than 90 degrees (Oxenham et al.)" },
        { "spread", "sends primaries left and right. on headphones keep it low: tones split fully between ears make no ear tones" },
        { "cluster", "doubles each primary with slightly detuned copies that beat (Etude 6)" },
        { "clusterHz", "detuning of the cluster copies: 0, 0.5, 1.5, 2.5 x this" },
        { "drift", "slow random frequency jitter of every primary (Sensations IX)" },
        { "tremRate", "tremor (amplitude modulation) rate" },
        { "tremDepth", "tremor depth" },
        { "tremAsync", "tremor in unison, or each primary on its own" },
        { "pulse", "pulsation threshold: primaries pulse, a probe tone fills the gaps (Etude 5)" },
        { "pulseMs", "length of each pulse and each gap" },
        { "probe", "probe level. when it matches the ear tone the pulsing turns into a steady tone" },
        { "probeTarget", "which difference tone the probe sounds at" },
        { "guide", "real sine tones at the ear tone frequencies, for learning what to listen for. keep off to hear the effect" },
        { "guideTarget", "which ear tones the guide sounds" },
        { "phantom", "sounds every predicted ear tone acoustically, as a simulation (Etude 4)" },
        { "mask", "band of noise that masks the ear tones (Etude 6). remove it and they appear" },
        { "maskLo", "low edge of the masking noise" },
        { "maskHi", "high edge of the masking noise" },
        { "attack", "envelope attack" }, { "decay", "envelope decay" }, { "sustain", "envelope sustain" }, { "release", "envelope release" },
        { "glide", "primaries glide to new frequencies" },
        { "velSens", "how much key velocity changes the level" },
        { "voices", "poly: eight voices. mono: one voice, legato" },
        { "cavern", "long reverb, after the Longyou caves of Etude 3: overlapping tails make more ear tones" },
        { "cavernSize", "size of the cavern" },
        { "blurMix", "delay that smears primary pairings, as in the Prelude" },
        { "blurMs", "blur delay time" }, { "blurFb", "blur feedback (ping-pong)" },
        { "dreamDepth", "the night moves the sound: deep sleep fades primaries, REM wanders the ear tones, wake adds tremor" },
        { "dreamCycle", "how long one night lasts" },
        { "level", "output level. ear tones need moderately loud primaries; stop if it is uncomfortable" },
        { "hold", "drone: sound the knob settings without MIDI" },
    };
    return h;
}

juce::String fmtHz (float hz)
{
    if (hz >= 1000) return juce::String (hz / 1000.0f, 2) + "k";
    if (hz < 100) return juce::String (hz, 1);
    return juce::String (juce::roundToInt (hz));
}

// Lieberman-ish palette across the ear: amber (the room) -> coral -> magenta -> violet -> teal (the mind)
juce::Colour earColour (float u)
{
    static const juce::Colour stops[] { juce::Colour (0xffffb545), juce::Colour (0xffff6f61), juce::Colour (0xffe84ea0), juce::Colour (0xff8a6cff), juce::Colour (0xff72dec2) };
    static const float at[] { 0.0f, 0.28f, 0.52f, 0.76f, 1.0f };
    u = juce::jlimit (0.0f, 1.0f, u);
    for (int i = 0; i < 4; ++i)
        if (u <= at[i + 1]) return stops[i].interpolatedWith (stops[i + 1], (u - at[i]) / (at[i + 1] - at[i]));
    return stops[4];
}

// where a frequency lives in the ear: 0 = outer contour (base, high), 1 = innermost (apex, low)
float earDepth (float hz) { return juce::jlimit (0.0f, 1.0f, 1.0f - cochlearPlace (hz)); }

float specX (float hz)
{
    return layout::specX + 34 + (layout::specW - 44) * std::log (hz / layout::specLo) / std::log (layout::specHi / layout::specLo);
}
} // namespace

// ------------------------------------------------------------------------------------------- ParamRow
ParamRow::ParamRow (juce::RangedAudioParameter& p, juce::String l, juce::Colour a, std::function<void (const juce::String&)> h, juce::String hp)
    : param (p), att (p, [this] (float) { repaint(); }), label (std::move (l)), help (std::move (hp)), accent (a), onHover (std::move (h))
{
    if (dynamic_cast<juce::AudioParameterChoice*> (&p)) { kind = Choice; numChoices = ((juce::AudioParameterChoice&) p).choices.size(); }
    else if (dynamic_cast<juce::AudioParameterBool*> (&p)) kind = Toggle;
    else kind = Continuous;
    att.sendInitialUpdate();
    setMouseCursor (kind == Continuous ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::PointingHandCursor);
}

juce::Rectangle<float> ParamRow::track() const { return { (float) labelW, 0.0f, (float) (getWidth() - labelW - valueW), (float) getHeight() }; }

juce::String ParamRow::valueText() const
{
    const float v = param.convertFrom0to1 (param.getValue());
    const auto unit = param.getLabel();
    if (kind == Choice) return param.getCurrentValueAsText();
    if (kind == Toggle) return v > 0.5f ? "on" : "off";
    if (unit == "Hz") return fmtHz (v) + " Hz";
    if (unit == "dB") return v <= -59.9f ? "off" : juce::String (v, 1) + " dB";
    if (unit == "s") return v < 1 ? juce::String (juce::roundToInt (v * 1000)) + " ms" : juce::String (v, 2) + " s";
    if (unit == "ms") return juce::String (juce::roundToInt (v)) + " ms";
    if (unit == "deg") return juce::String (juce::roundToInt (v)) + " deg";
    if (dynamic_cast<const juce::AudioParameterInt*> (&param)) return juce::String (juce::roundToInt (v));
    if (param.getParameterID() == "ratio") return juce::String (v, 3);
    return juce::String (juce::roundToInt (v * 100)) + "%";
}

void ParamRow::paint (juce::Graphics& g)
{
    const float h = (float) getHeight(), cy = h * 0.5f;
    g.setFont (mono (10.0f));
    g.setColour (med);
    g.drawText (label, 0, 0, labelW - 2, getHeight(), juce::Justification::centredLeft);
    g.setColour (high);
    g.drawText (valueText(), getWidth() - valueW + 2, 0, valueW - 2, getHeight(), juce::Justification::centredRight);
    auto t = track();
    const float norm = param.getValue();
    if (kind == Continuous)
    {
        g.setColour (low);
        g.drawLine (t.getX(), cy, t.getRight(), cy, 1.0f);
        for (int i = 0; i <= 8; ++i) g.fillEllipse (t.getX() + t.getWidth() * i / 8.0f - 1, cy - 1, 2, 2);
        const float x = t.getX() + t.getWidth() * norm;
        g.setColour (accent.withAlpha (0.9f));
        g.drawLine (t.getX(), cy, x, cy, 1.4f);
        g.setColour (dragging ? accent : high);
        g.drawEllipse (x - 3.5f, cy - 3.5f, 7, 7, 1.2f);
        g.setColour (bg);
        g.fillEllipse (x - 2.5f, cy - 2.5f, 5, 5);
    }
    else if (kind == Choice)
    {
        const int sel = juce::roundToInt (norm * (float) (numChoices - 1));
        const float step = juce::jmin (12.0f, t.getWidth() / (float) juce::jmax (1, numChoices));
        for (int i = 0; i < numChoices; ++i)
        {
            const float x = t.getX() + 4 + step * (float) i;
            g.setColour (i == sel ? accent : low);
            if (i == sel) g.fillEllipse (x - 3, cy - 3, 6, 6); else g.drawEllipse (x - 2.5f, cy - 2.5f, 5, 5, 1.0f);
        }
    }
    else
    {
        g.setColour (norm > 0.5f ? accent : low);
        if (norm > 0.5f) g.fillEllipse (t.getX() + 1, cy - 4, 8, 8); else g.drawEllipse (t.getX() + 1, cy - 4, 8, 8, 1.2f);
    }
}

void ParamRow::set (float norm) { att.setValueAsPartOfGesture (param.convertFrom0to1 (juce::jlimit (0.0f, 1.0f, norm))); }

void ParamRow::mouseDown (const juce::MouseEvent& e)
{
    if (kind == Continuous) { startValue = param.getValue(); dragging = true; att.beginGesture(); repaint(); return; }
    att.beginGesture();
    if (kind == Toggle) set (param.getValue() > 0.5f ? 0.0f : 1.0f);
    else
    {
        const auto t = track();
        const float step = juce::jmin (12.0f, t.getWidth() / (float) juce::jmax (1, numChoices));
        const int clicked = (int) std::floor ((e.position.x - t.getX()) / step);
        int sel = juce::roundToInt (param.getValue() * (float) (numChoices - 1));
        if (juce::isPositiveAndBelow (clicked, numChoices) && e.position.x >= t.getX()) sel = clicked;
        else sel = (sel + (e.mods.isPopupMenu() ? numChoices - 1 : 1)) % numChoices;
        set ((float) sel / (float) juce::jmax (1, numChoices - 1));
    }
    att.endGesture();
}

void ParamRow::mouseDrag (const juce::MouseEvent& e)
{
    if (kind != Continuous) return;
    const float sens = e.mods.isShiftDown() ? 0.15f : 1.0f;
    set (startValue + (float) e.getDistanceFromDragStartX() / track().getWidth() * sens);
}

void ParamRow::mouseUp (const juce::MouseEvent&) { if (kind == Continuous) { att.endGesture(); dragging = false; repaint(); } }

void ParamRow::mouseDoubleClick (const juce::MouseEvent&)
{
    if (kind != Continuous) return;
    att.beginGesture(); set (param.getDefaultValue()); att.endGesture();
}

void ParamRow::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    if (kind != Continuous) return;
    att.beginGesture(); set (param.getValue() + w.deltaY * 0.05f); att.endGesture();
}

// ------------------------------------------------------------------------------------------- ModeList
ModeList::ModeList (juce::RangedAudioParameter& p, std::function<void (const juce::String&)> h)
    : param (p), att (p, [this] (float) { repaint(); }), onHover (std::move (h))
{ att.sendInitialUpdate(); setMouseCursor (juce::MouseCursor::PointingHandCursor); }

juce::Rectangle<int> ModeList::cell (int i) const { return { (i % 2) * getWidth() / 2, (i / 2) * 17, getWidth() / 2, 17 }; }

void ModeList::paint (juce::Graphics& g)
{
    const int sel = juce::roundToInt (param.convertFrom0to1 (param.getValue()));
    g.setFont (mono (10.5f));
    for (int i = 0; i < numModes; ++i)
    {
        auto c = cell (i);
        const bool on = i == sel;
        g.setColour (on ? amber : (i == hot ? high : low));
        if (on) g.fillEllipse ((float) c.getX() + 2, (float) c.getCentreY() - 3, 6, 6);
        else g.drawEllipse ((float) c.getX() + 2.5f, (float) c.getCentreY() - 2.5f, 5, 5, 1);
        g.setColour (on ? high : (i == hot ? high : med));
        g.drawText (juce::String (i + 1) + "  " + modeName (i), c.withTrimmedLeft (14), juce::Justification::centredLeft);
    }
}

void ModeList::mouseDown (const juce::MouseEvent& e)
{
    for (int i = 0; i < numModes; ++i)
        if (cell (i).contains (e.getPosition())) { att.setValueAsCompleteGesture ((float) i); return; }
}

void ModeList::mouseMove (const juce::MouseEvent& e)
{
    static const char* desc[] = {
        "DiffTone: set the two ear tones f2-f1 and 2f1-f2; f1 = fQ+fC, f2 = 2fQ+fC",
        "f1 ratio: set f1 and the ratio f2/f1 directly",
        "f1 half: set f1 and one ear tone; f2 = f1+fQ or 2f1-fC",
        "f2 half: set f2 and one ear tone; f1 = f2-fQ or (fC+f2)/2",
        "Three-tone: set f2-f1, 2f1-f2 and f1+f2-f3 together (DiffTone_3t)",
        "DP spectrum: up to 12 primaries spaced by f0 evoke a harmonic ear-tone spectrum (DPSpec)",
        "Scale VII: the 33-note ear-tone scale of On the Sensations of Tone VII, CDT fixed at 1200 Hz" };
    int h = -1;
    for (int i = 0; i < numModes; ++i) if (cell (i).contains (e.getPosition())) h = i;
    if (h != hot) { hot = h; repaint(); if (onHover) onHover (h >= 0 ? desc[h] : ""); }
}

void ui::TextButton::paint (juce::Graphics& g)
{
    g.setFont (mono (11.0f));
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (lit ? accent : (hover ? high : low));
    g.drawRect (r, 1.0f);
    if (lit) { g.setColour (accent.withAlpha (0.15f)); g.fillRect (r); }
    g.setColour (lit || hover ? high : med);
    g.drawText (text, getLocalBounds(), juce::Justification::centred);
}

// ------------------------------------------------------------------------------------------- canvas
OneiroCanvas::OneiroCanvas (OneiroProcessor& p) : proc (p)
{
    background = juce::ImageCache::getFromMemory (BinaryData::background_png, BinaryData::background_pngSize);
    auto hover = [this] (const juce::String& s) { setHelp (s); };
    auto& ap = proc.apvts;
    const auto& H = helpTexts();
    auto add = [&] (const char* id, const char* label, juce::Colour accent)
    {
        auto it = H.find (id);
        auto r = std::make_unique<ParamRow> (*ap.getParameter (id), label, accent, hover, it != H.end() ? it->second : "");
        addChildComponent (*r);
        rows[id] = std::move (r);
    };
    // i. the room
    add ("key", "key plays", amber);  add ("keyOct", "key octave", amber);
    add ("qdt", "QDT f2-f1", teal);   add ("cdt", "CDT 2f1-f2", teal);   add ("c3", "f1+f2-f3", teal);
    add ("f1", "f1", amber); add ("f2", "f2", amber); add ("ratio", "f2 / f1", amber);
    add ("halfBy", "solve by", amber); add ("partials", "partials", amber); add ("scaleNote", "scale note", amber);
    add ("lvl1", "level f1", amber); add ("lvl2", "level f2", amber); add ("lvl3", "level f3+", amber);
    add ("phase2", "phase f2", amber); add ("spread", "spread", amber);
    add ("cluster", "cluster", amber); add ("clusterHz", "beating", amber); add ("drift", "drift", amber);
    add ("tremRate", "tremor rate", amber); add ("tremDepth", "tremor", amber); add ("tremAsync", "async", amber);
    // iii. the mind
    add ("guide", "guide", teal); add ("guideTarget", "guide at", teal); add ("phantom", "phantom", teal);
    add ("pulse", "pulsation", high); add ("pulseMs", "pulse", high); add ("probe", "probe", high); add ("probeTarget", "probe at", high);
    add ("mask", "noise", high); add ("maskLo", "low edge", high); add ("maskHi", "high edge", high);
    add ("attack", "attack", high); add ("decay", "decay", high); add ("sustain", "sustain", high); add ("release", "release", high);
    add ("glide", "glide", high); add ("velSens", "velocity", high); add ("voices", "voices", high);
    add ("cavern", "cavern", teal); add ("cavernSize", "size", teal); add ("blurMix", "blur", teal); add ("blurMs", "blur time", teal); add ("blurFb", "feedback", teal);
    // iv/v. dreaming
    add ("dreamDepth", "dreaming", teal); add ("dreamCycle", "night", teal);
    add ("level", "level", high);

    modes = std::make_unique<ModeList> (*ap.getParameter ("mode"), hover);
    addAndMakeVisible (*modes);

    auto preset = [this] (int d)
    {
        const int n = proc.getNumPrograms();
        const int i = ((proc.getCurrentProgram() + d) % n + n) % n;
        proc.setCurrentProgram (i);
        presetName.text = proc.getProgramName (i);
        setHelp (OneiroProcessor::presets()[(size_t) i].text);
        repaint();
    };
    prevPreset.text = "<"; prevPreset.onClick = [preset] { preset (-1); }; prevPreset.help = "previous preset";
    nextPreset.text = ">"; nextPreset.onClick = [preset] { preset (1); }; nextPreset.help = "next preset";
    presetName.text = proc.getProgramName (proc.getCurrentProgram());
    presetName.onClick = [this]
    {
        juce::PopupMenu m;
        for (int i = 0; i < proc.getNumPrograms(); ++i) m.addItem (i + 1, proc.getProgramName (i), true, i == proc.getCurrentProgram());
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (presetName), [this] (int r)
        {
            if (r <= 0) return;
            proc.setCurrentProgram (r - 1);
            presetName.text = proc.getProgramName (r - 1);
            setHelp (OneiroProcessor::presets()[(size_t) r - 1].text);
            repaint();
        });
    };
    presetName.help = "presets: case studies from the dissertation";
    drone.text = "drone"; drone.accent = teal; drone.help = helpTexts().at ("hold");
    drone.onClick = [this] { auto* h = proc.apvts.getParameter ("hold"); h->setValueNotifyingHost (h->getValue() > 0.5f ? 0.0f : 1.0f); };
    for (auto* b : { &prevPreset, &nextPreset, &presetName, &drone }) { b->onHover = hover; addAndMakeVisible (*b); }

    for (auto* id : { "mode", "halfBy", "hold" }) ap.addParameterListener (id, this);
    setSize (layout::width, layout::height);
    layoutRows();
    startTimerHz (30);
}

OneiroCanvas::~OneiroCanvas()
{
    for (auto* id : { "mode", "halfBy", "hold" }) proc.apvts.removeParameterListener (id, this);
}

void OneiroCanvas::resized() { layoutRows(); }

void OneiroCanvas::layoutRows()
{
    for (auto& [id, r] : rows) r->setVisible (false);
    const int mode = (int) proc.apvts.getRawParameterValue ("mode")->load();
    const bool byCdt = proc.apvts.getRawParameterValue ("halfBy")->load() > 0.5f;
    drone.lit = proc.apvts.getRawParameterValue ("hold")->load() > 0.5f;

    // title
    prevPreset.setBounds (736, 18, 22, 22);
    presetName.setBounds (762, 18, 190, 22);
    nextPreset.setBounds (956, 18, 22, 22);
    drone.setBounds (990, 18, 58, 22);
    rows["level"]->labelW = 40; rows["level"]->valueW = 58;
    rows["level"]->setBounds (1060, 20, 124, 18); rows["level"]->setVisible (true);

    // i. the room
    const int lx = layout::roomX + 12, lw = layout::roomW - 24;
    modes->setBounds (lx, layout::roomY + 40, lw, 17 * 4);
    int y = layout::roomY + 40 + 17 * 4 + 10;
    int rh = 19;
    leftHeaders.clear(); rightHeaders.clear();
    auto place = [&] (const char* id, int x, int w)
    {
        auto& r = rows[id];
        r->setBounds (x, y, w, rh - 2); r->setVisible (true); y += rh;
    };
    auto head = [&] (std::vector<Header>& v, const char* t) { v.push_back ({ t, y + 4 }); y += 16; };

    head (leftHeaders, "playing");
    place ("key", lx, lw);
    place ("keyOct", lx, lw);
    head (leftHeaders, mode == mScaleVII ? "scale" : "solve");
    rows["qdt"]->setLabel (mode == mSpectrum ? "f0 spacing" : "QDT f2-f1");
    switch (mode)
    {
        case mDiffTone:   place ("qdt", lx, lw); place ("cdt", lx, lw); break;
        case mF1Ratio:    place ("f1", lx, lw); place ("ratio", lx, lw); break;
        case mF1Half:     place ("f1", lx, lw); place ("halfBy", lx, lw); place (byCdt ? "cdt" : "qdt", lx, lw); break;
        case mF2Half:     place ("f2", lx, lw); place ("halfBy", lx, lw); place (byCdt ? "cdt" : "qdt", lx, lw); break;
        case mThreeTone:  place ("qdt", lx, lw); place ("cdt", lx, lw); place ("c3", lx, lw); break;
        case mSpectrum:   place ("f1", lx, lw); place ("qdt", lx, lw); place ("partials", lx, lw); break;
        default:          place ("scaleNote", lx, lw); break;
    }
    head (leftHeaders, "balance");
    place ("lvl1", lx, lw); place ("lvl2", lx, lw);
    if (mode == mThreeTone || mode == mSpectrum) place ("lvl3", lx, lw);
    place ("phase2", lx, lw); place ("spread", lx, lw);
    head (leftHeaders, "motion");
    place ("cluster", lx, lw); place ("clusterHz", lx, lw); place ("drift", lx, lw);
    place ("tremDepth", lx, lw); place ("tremRate", lx, lw); place ("tremAsync", lx, lw);

    // iii. the mind
    const int rx = layout::mindX + 12, rw = layout::mindW - 24;
    y = layout::mindY + 36;
    rh = 18;
    head (rightHeaders, "guides");
    place ("guide", rx, rw); place ("guideTarget", rx, rw); place ("phantom", rx, rw);
    head (rightHeaders, "pulsation threshold");
    place ("pulse", rx, rw); place ("pulseMs", rx, rw); place ("probe", rx, rw); place ("probeTarget", rx, rw);
    head (rightHeaders, "masking");
    place ("mask", rx, rw); place ("maskLo", rx, rw); place ("maskHi", rx, rw);
    head (rightHeaders, "voice");
    place ("attack", rx, rw); place ("decay", rx, rw); place ("sustain", rx, rw); place ("release", rx, rw);
    place ("glide", rx, rw); place ("velSens", rx, rw); place ("voices", rx, rw);
    head (rightHeaders, "space");
    place ("cavern", rx, rw); place ("cavernSize", rx, rw); place ("blurMix", rx, rw); place ("blurMs", rx, rw); place ("blurFb", rx, rw);

    // v. eeg
    y = layout::eegY + layout::eegH - 40;
    place ("dreamDepth", layout::eegX + 12, layout::eegW - 24);
    place ("dreamCycle", layout::eegX + 12, layout::eegW - 24);
}

OneiroCanvas::Snapshot OneiroCanvas::snapshot() const
{
    Snapshot s;
    auto& d = proc.engine.display;
    s.env = d.env.load();
    s.sounding = d.voices.load() > 0 && s.env > 0.001f;
    if (s.sounding)
    {
        s.pr.n = juce::jlimit (0, 12, d.n.load());
        for (int i = 0; i < s.pr.n; ++i) { s.pr.f[(size_t) i] = d.f[(size_t) i].load(); s.amps[(size_t) i] = d.a[(size_t) i].load(); }
        s.pr.valid = d.valid.load();
    }
    else   // nothing playing: show what the knobs would make
    {
        const auto p = proc.readParams();
        s.pr = solvePrimaries (p.s, kFixed, -1);
        for (int i = 0; i < s.pr.n; ++i) s.amps[(size_t) i] = p.lvl[juce::jmin (i, 2)];
    }
    return s;
}

void OneiroCanvas::timerCallback()
{
    anim = (float) (juce::Time::getMillisecondCounterHiRes() * 0.001 - t0);
    drone.lit = proc.apvts.getRawParameterValue ("hold")->load() > 0.5f;
    if (presetName.text != proc.getProgramName (proc.getCurrentProgram())) { presetName.text = proc.getProgramName (proc.getCurrentProgram()); presetName.repaint(); }
    drone.repaint();
    repaint (layout::plateX, layout::plateY + 32, layout::plateW, layout::plateH - 50);
    repaint (layout::hypnoX, layout::hypnoY, layout::hypnoW + layout::eegW + 40, layout::hypnoH);
    repaint (layout::roomX, layout::roomY + layout::roomH - 44, layout::roomW, 44);
}

void OneiroCanvas::paint (juce::Graphics& g)
{
    g.fillAll (bg);
    g.drawImage (background, getLocalBounds().toFloat());
    g.setFont (mono (9.0f));
    for (auto* hv : { &leftHeaders, &rightHeaders })
        for (auto& h : *hv)
        {
            const int x = hv == &leftHeaders ? layout::roomX + 12 : layout::mindX + 12;
            const int w = hv == &leftHeaders ? layout::roomW - 24 : layout::mindW - 24;
            g.setColour (low);
            g.drawText (h.text, x, h.y, w, 12, juce::Justification::centredLeft);
            const int tw = juce::GlyphArrangement::getStringWidthInt (mono (9.0f), h.text) + 8;
            g.setColour (faint);
            g.drawHorizontalLine (h.y + 6, (float) (x + tw), (float) (x + w));
        }
    drawEar (g);
    drawSpectrum (g);
    drawHypnogram (g);
    drawEEG (g);
    drawReadout (g);
}

void OneiroCanvas::paintOverChildren (juce::Graphics& g)
{
    auto a = helpArea();
    g.setFont (mono (9.0f));
    g.setColour (help.isNotEmpty() ? high : low);
    g.drawFittedText (help.isNotEmpty() ? help : "fig. 1   amber sounds in the room; teal is made by the ear", a, juce::Justification::centredRight, 1, 0.9f);
}

void OneiroCanvas::drawEar (juce::Graphics& g)
{
    // The ear as a field of contour lines (after Zach Lieberman's line studies): open C-shaped rims
    // twisting inward into a cochlear spiral. Every sounding tone ripples the contours at its own depth,
    // with a ripple count proportional to its frequency, so two primaries beat into (f2-f1) lobes on the
    // page as they do in the ear. Ear tones add their own slow ripples on the inner contours.
    const auto s = snapshot();
    const float alive = s.sounding ? juce::jlimit (0.2f, 1.0f, s.env) : 0.22f;
    const float gate = s.sounding ? proc.engine.display.gate.load() : 1.0f;
    const float wander = proc.engine.display.wander.load();
    const float cx = layout::earCx, cy = layout::earCy, R = layout::earR;
    constexpr float twoPi = juce::MathConstants<float>::twoPi, pi = juce::MathConstants<float>::pi;

    struct Wave { float depth, n, amp, speed, phase; bool ear; };
    std::vector<Wave> waves;
    for (int i = 0; i < s.pr.n; ++i)
    {
        const float f = s.pr.f[(size_t) i];
        waves.push_back ({ earDepth (f), juce::jlimit (2.0f, 44.0f, std::round (f / 100.0f)), 0.030f * juce::jlimit (0.0f, 1.0f, s.amps[(size_t) i]) * gate,
                           0.7f + f / 2500.0f, (float) i * 1.3f, false });
    }
    auto dps = s.pr.n >= 2 ? predictEarTones (s.pr, s.amps.data(), 24) : std::vector<DP>();
    for (size_t j = 0; j < dps.size() && j < 8; ++j)
        waves.push_back ({ earDepth (dps[j].hz), juce::jlimit (1.0f, 44.0f, std::round (dps[j].hz / 100.0f)), 0.055f * dps[j].salience / 0.5f,
                           -0.25f - 0.05f * (float) j, (float) j * 2.1f, true });

    // incoming threads: each primary arrives from the room as a moving sine thread
    {
        const float x0 = (float) layout::plateX + 128, x1 = cx - R * 0.6f;
        for (int i = 0; i < juce::jmin (s.pr.n, 6); ++i)
        {
            const float f = s.pr.f[(size_t) i];
            const float yb = cy - 46 + (float) i * (92.0f / (float) juce::jmax (1, juce::jmin (s.pr.n, 6) - 1));
            const float wl = juce::jlimit (5.0f, 40.0f, 24000.0f / f);
            juce::Path p;
            for (float x = x0; x <= x1; x += 1.5f)
            {
                const float y = yb + 3.0f * std::sin ((x - anim * 60.0f) / wl * twoPi);
                if (x == x0) p.startNewSubPath (x, y); else p.lineTo (x, y);
            }
            g.setGradientFill (juce::ColourGradient (amber.withAlpha (0.0f), x0, yb, amber.withAlpha (0.7f * alive * gate), x1, yb, false));
            g.strokePath (p, juce::PathStrokeType (1.0f));
        }
    }

    constexpr int K = 40, N = 220;
    const float spin = anim * 0.025f + (wander - 1.0f) * 6.0f;
    for (int k = 0; k < K; ++k)
    {
        const float u = (float) k / (float) (K - 1);
        const float sc = 1.0f - 0.92f * u;
        const float twist = u * pi * 1.7f + spin;
        const float gapHalf = 0.95f * std::pow (1.0f - u, 1.6f) + 0.06f;
        const float gap = pi + 0.35f + twist;
        float bandEnergy = 0;
        for (auto& w : waves) bandEnergy += w.amp * std::exp (-(u - w.depth) * (u - w.depth) / (2 * 0.1f * 0.1f));

        juce::Path p;
        for (int i = 0; i <= N; ++i)
        {
            const float th = gap + gapHalf + (twoPi - 2 * gapHalf) * (float) i / (float) N;
            float rip = 0.012f * std::sin (3.0f * th + anim * 0.4f + u * 4.0f) * (0.6f + alive);
            for (auto& w : waves)
            {
                const float env = std::exp (-(u - w.depth) * (u - w.depth) / (2 * 0.12f * 0.12f));
                rip += w.amp * env * alive * std::sin (w.n * th + anim * w.speed * twoPi * 0.25f + w.phase + u * 3.0f);
            }
            const float sn = std::sin (th), cs = std::cos (th);
            const float narrow = 1.0f - 0.22f * juce::jmax (0.0f, sn);          // the lobe is narrower than the helix
            float x = R * 0.74f * sc * cs * narrow * (1 + rip);
            float y = R * sc * sn * (1 + rip);
            const float tilt = -0.22f;                                          // ears lean back
            const float xr = x * std::cos (tilt) - y * std::sin (tilt), yr = x * std::sin (tilt) + y * std::cos (tilt);
            if (i == 0) p.startNewSubPath (cx + xr, cy + yr); else p.lineTo (cx + xr, cy + yr);
        }
        const auto col = earColour (u);
        const float glow = juce::jlimit (0.0f, 1.0f, bandEnergy * 14.0f) * alive;
        if (glow > 0.02f)
        {
            g.setColour (col.withAlpha (0.10f * glow));
            g.strokePath (p, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        g.setColour (col.withAlpha (juce::jlimit (0.08f, 1.0f, 0.18f + 0.45f * alive + 0.4f * glow)));
        g.strokePath (p, juce::PathStrokeType (0.9f + 0.5f * glow, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // the apex: a small bright point where the lowest tones live
    g.setColour (teal.withAlpha (0.25f + 0.5f * alive));
    g.fillEllipse (cx - 2.5f, cy - 2.5f, 5, 5);

    // legend of what the ear makes
    const int lx = layout::plateX + 14;
    int ly = layout::plateY + 140;
    g.setFont (mono (8.5f));
    g.setColour (low);
    g.drawText ("the ear makes", lx, ly - 16, 120, 10, juce::Justification::centredLeft);
    for (size_t j = 0; j < dps.size() && j < 6; ++j)
    {
        const auto& d = dps[j];
        const bool above = d.salience >= salienceThreshold;
        const auto col = earColour (0.55f + 0.45f * earDepth (d.hz));
        const float r = 2.0f + d.salience * 5.0f;
        g.setColour (col.withAlpha (above ? 0.95f : 0.5f));
        if (above) g.fillEllipse ((float) lx + 4 - r, (float) ly + 6 - r, 2 * r, 2 * r);
        else g.drawEllipse ((float) lx + 4 - r, (float) ly + 6 - r, 2 * r, 2 * r, 1.0f);
        g.setColour (high.withAlpha (0.4f + 0.55f * alive));
        g.drawText (juce::String (dpLabel (d)), lx + 14, ly, 80, 10, juce::Justification::centredLeft);
        g.setColour (col.withAlpha (0.45f + 0.55f * alive));
        g.drawText (fmtHz (d.hz) + " " + juce::String (noteName (d.hz)), lx + 14, ly + 10, 100, 10, juce::Justification::centredLeft);
        ly += 28;
    }
    if (! s.pr.valid)
    {
        g.setFont (mono (10.0f)); g.setColour (amber);
        g.drawText ("these ear tones cannot be made: the primaries would be out of order", layout::plateX + 12, (int) layout::specY - 18, layout::plateW - 24, 12, juce::Justification::centred);
    }
}

void OneiroCanvas::drawSpectrum (juce::Graphics& g)
{
    const auto s = snapshot();
    const float alive = s.sounding ? juce::jlimit (0.2f, 1.0f, s.env) : 0.4f;
    const float mid = layout::specY + layout::specH * 0.5f, half = layout::specH * 0.5f - 8;
    for (int i = 0; i < s.pr.n; ++i)
    {
        const float f = s.pr.f[(size_t) i];
        if (f < layout::specLo || f > layout::specHi) continue;
        const float x = specX (f), hgt = half * juce::jlimit (0.1f, 1.0f, s.amps[(size_t) i]);
        g.setColour (amber.withAlpha (alive));
        g.drawLine (x, mid - 2, x, mid - 2 - hgt, 1.5f);
        g.fillEllipse (x - 2, mid - 4 - hgt, 4, 4);
    }
    for (auto& d : predictEarTones (s.pr, s.amps.data(), 24))
    {
        if (d.hz < layout::specLo) continue;
        const float x = specX (d.hz), hgt = half * juce::jlimit (0.06f, 1.0f, d.salience / 0.55f);
        g.setColour (teal.withAlpha (alive * (d.salience >= salienceThreshold ? 1.0f : 0.45f)));
        g.drawLine (x, mid + 2, x, mid + 2 + hgt, 1.2f);
        g.fillEllipse (x - 1.5f, mid + 1 + hgt, 3, 3);
    }
}

void OneiroCanvas::drawHypnogram (juce::Graphics& g)
{
    auto& d = proc.engine.display;
    const float ph = d.dreamPhase.load();
    const int st = d.stage.load();
    const float depth = proc.apvts.getRawParameterValue ("dreamDepth")->load();
    const float x = layout::hypX + ph * layout::hypW;
    g.setColour (teal.withAlpha (depth > 0.001f ? 0.9f : 0.35f));
    g.drawLine (x, layout::hypY - 2, x, layout::hypY + layout::hypH, 1.0f);
    const float y = layout::hypY + 8 + (float) st * (layout::hypH - 16) / 4;
    g.fillEllipse (x - 4, y - 4, 8, 8);
    g.setFont (mono (10.0f));
    g.setColour (depth > 0.001f ? high : med);
    const juce::String txt = depth > 0.001f ? juce::String ("now: ") + stageName (st) + (st == 1 ? ", dreaming" : "") : juce::String ("asleep, but not dreaming: raise dreaming");
    g.drawText (txt, layout::hypnoX + 200, layout::hypnoY + 10, 360, 14, juce::Justification::centredLeft);
}

void OneiroCanvas::drawEEG (juce::Graphics& g)
{
    auto& d = proc.engine.display;
    static const float fr[4] { 1.6f, 5.5f, 10.0f, 21.0f };   // visual band rates
    const float rowH = layout::waveH / 4.0f;
    for (int b = 0; b < 4; ++b)
    {
        const float e = d.bands[(size_t) b].load();
        const float yc = layout::waveY + 10 + b * rowH;
        juce::Path p;
        const int n = (int) layout::waveW;
        for (int i = 0; i <= n; i += 1)
        {
            const float t = anim - (float) (n - i) / (float) n * 2.5f;
            const float w = std::sin (t * fr[b] * 6.2832f * 0.5f) + 0.6f * std::sin (t * fr[b] * 1.37f * 6.2832f * 0.5f + 1.3f)
                            + 0.35f * std::sin (t * fr[b] * 2.71f * 3.1416f + (float) b);
            const float v = yc - w * e * rowH * 0.32f;
            if (i == 0) p.startNewSubPath (layout::waveX + (float) i, v); else p.lineTo (layout::waveX + (float) i, v);
        }
        g.setColour ((b % 2 == 0 ? high : teal).withAlpha (0.35f + 0.6f * e));
        g.strokePath (p, juce::PathStrokeType (1.0f));
    }
}

void OneiroCanvas::drawReadout (juce::Graphics& g)
{
    const auto s = snapshot();
    juce::String txt;
    for (int i = 0; i < juce::jmin (s.pr.n, 4); ++i) txt << "f" << (i + 1) << " " << fmtHz (s.pr.f[(size_t) i]) << "  ";
    if (s.pr.n > 4) txt << "... f" << s.pr.n << " " << fmtHz (s.pr.f[(size_t) s.pr.n - 1]);
    if (s.pr.n >= 2) txt << "  r " << juce::String (s.pr.f[1] / juce::jmax (1.0f, s.pr.f[0]), 3);
    g.setFont (mono (9.5f));
    const int y = layout::roomY + layout::roomH - 34;
    g.setColour (faint);
    g.drawHorizontalLine (y - 4, (float) layout::roomX + 10, (float) (layout::roomX + layout::roomW - 10));
    g.setColour (amber.withAlpha (s.sounding ? 1.0f : 0.6f));
    g.drawFittedText (txt, layout::roomX + 12, y, layout::roomW - 24, 14, juce::Justification::centredLeft, 1, 0.8f);
    g.setColour (med);
    const juce::String st = s.sounding ? juce::String (proc.engine.display.voices.load()) + " voice" + (proc.engine.display.voices.load() == 1 ? "" : "s") + " sounding"
                                       : "silent: play a key or press drone";
    g.drawText (st, layout::roomX + 12, y + 14, layout::roomW - 24, 14, juce::Justification::centredLeft);
}

// ------------------------------------------------------------------------------------------- editor
OneiroEditor::OneiroEditor (OneiroProcessor& p) : AudioProcessorEditor (p), canvas (p)
{
    addAndMakeVisible (canvas);
    constrainer.setFixedAspectRatio ((double) layout::width / layout::height);
    constrainer.setSizeLimits (layout::width / 2, layout::height / 2, layout::width * 2, layout::height * 2);
    setConstrainer (&constrainer);
    setResizable (true, true);
    setSize (layout::width, layout::height);
}

void OneiroEditor::resized()
{
    const float sc = (float) getWidth() / (float) layout::width;
    canvas.setTransform (juce::AffineTransform::scale (sc));
    canvas.setBounds (0, 0, layout::width, layout::height);
}
