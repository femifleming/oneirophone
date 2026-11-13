#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace oneiro;
using APVTS = juce::AudioProcessorValueTreeState;

namespace
{
juce::NormalisableRange<float> hzRange (float lo, float hi) { juce::NormalisableRange<float> r (lo, hi); r.setSkewForCentre (std::sqrt (lo * hi)); return r; }
juce::NormalisableRange<float> skewed (float lo, float hi, float centre) { juce::NormalisableRange<float> r (lo, hi); r.setSkewForCentre (centre); return r; }
float dbToGain (float db) { return db <= -59.9f ? 0.0f : std::pow (10.0f, db / 20.0f); }
}

APVTS::ParameterLayout OneiroProcessor::layout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> ps;
    auto fl = [&] (const char* id, const char* name, juce::NormalisableRange<float> r, float def, const char* unit = "")
    { ps.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, r, def, juce::AudioParameterFloatAttributes().withLabel (unit))); };
    auto ch = [&] (const char* id, const char* name, juce::StringArray items, int def)
    { ps.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, items, def)); };
    auto in = [&] (const char* id, const char* name, int lo, int hi, int def)
    { ps.push_back (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { id, 1 }, name, lo, hi, def)); };
    auto bo = [&] (const char* id, const char* name, bool def)
    { ps.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, name, def)); };

    juce::StringArray modes; for (int m = 0; m < numModes; ++m) modes.add (modeName (m));
    juce::StringArray keys;  for (int k = 0; k < numKeyTargets; ++k) keys.add (keyTargetName (k));
    ch ("mode", "Mode", modes, 0);
    ch ("key", "Key plays", keys, 1);
    in ("keyOct", "Key octave", -3, 3, 0);
    fl ("qdt", "QDT f2-f1", hzRange (20, 2000), 400, "Hz");
    fl ("cdt", "CDT 2f1-f2", hzRange (20, 3000), 1200, "Hz");
    fl ("c3", "CDT f1+f2-f3", hzRange (20, 2000), 300, "Hz");
    fl ("f1", "Primary f1", hzRange (100, 8000), 1600, "Hz");
    fl ("f2", "Primary f2", hzRange (100, 9000), 2000, "Hz");
    fl ("ratio", "Ratio f2/f1", juce::NormalisableRange<float> (1.02f, 1.98f), 1.22f);
    ch ("halfBy", "Half by", { "QDT", "CDT" }, 0);
    in ("partials", "Partials", 2, 12, 12);
    in ("scaleNote", "Scale note", 1, 33, 10);
    fl ("lvl1", "Level f1", juce::NormalisableRange<float> (-60, 0), 0, "dB");
    fl ("lvl2", "Level f2", juce::NormalisableRange<float> (-60, 0), 0, "dB");
    fl ("lvl3", "Level f3+", juce::NormalisableRange<float> (-60, 0), 0, "dB");
    fl ("phase2", "Phase f2", juce::NormalisableRange<float> (0, 180), 0, "deg");
    fl ("spread", "Spread", juce::NormalisableRange<float> (0, 1), 0.35f);
    in ("cluster", "Cluster", 1, 4, 1);
    fl ("clusterHz", "Beating", juce::NormalisableRange<float> (0, 12), 2, "Hz");
    fl ("drift", "Drift", juce::NormalisableRange<float> (0, 1), 0);
    fl ("tremRate", "Tremor rate", skewed (0.05f, 30, 3), 3, "Hz");
    fl ("tremDepth", "Tremor depth", juce::NormalisableRange<float> (0, 1), 0);
    bo ("tremAsync", "Tremor async", false);
    bo ("pulse", "Pulsation", false);
    fl ("pulseMs", "Pulse", skewed (20, 600, 100), 100, "ms");
    fl ("probe", "Probe", juce::NormalisableRange<float> (-60, 0), -30, "dB");
    ch ("probeTarget", "Probe at", { "f2-f1", "2f1-f2", "f1+f2-f3", "f3-f2" }, 0);
    fl ("guide", "Guide", juce::NormalisableRange<float> (-60, 0), -60, "dB");
    ch ("guideTarget", "Guide at", { "f2-f1", "2f1-f2", "f1+f2-f3", "all three" }, 0);
    fl ("phantom", "Phantom", juce::NormalisableRange<float> (-60, 0), -60, "dB");
    fl ("mask", "Mask noise", juce::NormalisableRange<float> (-60, 0), -60, "dB");
    fl ("maskLo", "Mask low", hzRange (40, 12000), 300, "Hz");
    fl ("maskHi", "Mask high", hzRange (80, 18000), 1500, "Hz");
    fl ("attack", "Attack", skewed (0.001f, 8, 0.4f), 0.3f, "s");
    fl ("decay", "Decay", skewed (0.001f, 8, 0.4f), 0.4f, "s");
    fl ("sustain", "Sustain", juce::NormalisableRange<float> (0, 1), 1);
    fl ("release", "Release", skewed (0.005f, 12, 1.0f), 1.2f, "s");
    fl ("glide", "Glide", skewed (0, 4, 0.3f), 0, "s");
    fl ("velSens", "Velocity", juce::NormalisableRange<float> (0, 1), 0.5f);
    ch ("voices", "Voices", { "poly", "mono" }, 0);
    bo ("hold", "Drone", false);
    fl ("dreamCycle", "Night length", skewed (10, 1800, 120), 120, "s");
    fl ("dreamDepth", "Dreaming", juce::NormalisableRange<float> (0, 1), 0);
    fl ("cavern", "Cavern", juce::NormalisableRange<float> (0, 1), 0.15f);
    fl ("cavernSize", "Cavern size", juce::NormalisableRange<float> (0, 1), 0.85f);
    fl ("blurMs", "Blur time", skewed (10, 2000, 300), 300, "ms");
    fl ("blurFb", "Blur feedback", juce::NormalisableRange<float> (0, 0.92f), 0.3f);
    fl ("blurMix", "Blur", juce::NormalisableRange<float> (0, 1), 0);
    fl ("level", "Level", juce::NormalisableRange<float> (-48, 6), -6, "dB");
    return { ps.begin(), ps.end() };
}

OneiroProcessor::OneiroProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ONEIRO", layout())
{
    // the stand-alone app starts with the drone sounding so there is something to hear without MIDI
    if (juce::PluginHostType::getPluginLoadedAs() == juce::AudioProcessor::wrapperType_Standalone)
        apvts.getParameter ("hold")->setValueNotifyingHost (1.0f);
}

bool OneiroProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() || l.getMainOutputChannelSet() == juce::AudioChannelSet::mono();
}

void OneiroProcessor::prepareToPlay (double sr, int block)
{
    engine.prepare (sr, block);
    engine.setParams (readParams());
    keyboard.reset();
}

Params OneiroProcessor::readParams() const
{
    Params p;
    p.s.mode = (int) v ("mode"); p.s.qdt = v ("qdt"); p.s.cdt = v ("cdt"); p.s.c3 = v ("c3");
    p.s.f1 = v ("f1"); p.s.f2 = v ("f2"); p.s.ratio = v ("ratio"); p.s.halfBy = (int) v ("halfBy");
    p.s.partials = (int) v ("partials"); p.s.scaleNote = (int) v ("scaleNote");
    p.keyTarget = (int) v ("key"); p.keyOct = (int) v ("keyOct");
    p.lvl[0] = dbToGain (v ("lvl1")); p.lvl[1] = dbToGain (v ("lvl2")); p.lvl[2] = dbToGain (v ("lvl3"));
    p.phase2 = v ("phase2"); p.spread = v ("spread");
    p.cluster = (int) v ("cluster"); p.clusterHz = v ("clusterHz");
    p.drift = v ("drift"); p.tremRate = v ("tremRate"); p.tremDepth = v ("tremDepth"); p.tremAsync = v ("tremAsync") > 0.5f;
    p.pulse = v ("pulse") > 0.5f; p.pulseMs = v ("pulseMs"); p.probe = dbToGain (v ("probe")); p.probeTarget = (int) v ("probeTarget");
    p.guide = dbToGain (v ("guide")); p.guideTarget = (int) v ("guideTarget"); p.phantom = dbToGain (v ("phantom"));
    p.mask = dbToGain (v ("mask")); p.maskLo = v ("maskLo"); p.maskHi = v ("maskHi");
    p.attack = v ("attack"); p.decay = v ("decay"); p.sustain = v ("sustain"); p.release = v ("release");
    p.glide = v ("glide"); p.velSens = v ("velSens"); p.mono = v ("voices") > 0.5f; p.hold = v ("hold") > 0.5f;
    p.dreamCycle = v ("dreamCycle"); p.dreamDepth = v ("dreamDepth");
    p.cavern = v ("cavern"); p.cavernSize = v ("cavernSize");
    p.blurMs = v ("blurMs"); p.blurFb = v ("blurFb"); p.blurMix = v ("blurMix");
    p.level = std::pow (10.0f, v ("level") / 20.0f);
    return p;
}

void OneiroProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    keyboard.processNextMidiBuffer (midi, 0, n, true);
    engine.setParams (readParams());
    buffer.clear();

    auto* L = buffer.getWritePointer (0);
    juce::HeapBlock<float> tmpR;
    float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    if (! R) { tmpR.allocate ((size_t) n, true); R = tmpR.get(); }

    int pos = 0;
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        const int at = juce::jlimit (0, n, meta.samplePosition);
        if (at > pos) { engine.render (L + pos, R + pos, at - pos); pos = at; }
        if (m.isNoteOn()) engine.noteOn (m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff()) engine.noteOff (m.getNoteNumber());
        else if (m.isSustainPedalOn()) engine.setSustain (true);
        else if (m.isSustainPedalOff()) engine.setSustain (false);
        else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allOff();
        else if (m.isPitchWheel()) engine.setPitchBend ((m.getPitchWheelValue() - 8192) / 8192.0f * 2.0f);
    }
    if (pos < n) engine.render (L + pos, R + pos, n - pos);
    if (buffer.getNumChannels() == 1) for (int i = 0; i < n; ++i) L[i] = 0.5f * (L[i] + R[i]);
}

// ---------------------------------------------------------------------------------------------------
// Presets: each one is a case study from the dissertation.
const std::vector<OneiroProcessor::Preset>& OneiroProcessor::presets()
{
    static const std::vector<Preset> p {
        { "Init: DiffTone 400 / 1200", "Two sines at 1600 and 2000 Hz. Listen for 400 Hz (f2-f1) and 1200 Hz (2f1-f2) inside your head.",
          { {"mode",0},{"qdt",400},{"cdt",1200},{"key",1} } },
        { "DPOAE ratio 1.22", "f1 · ratio at the ratio used in otoacoustic emission testing, where 2f1-f2 is strongest. Keys play f2-f1.",
          { {"mode",1},{"f1",2000},{"ratio",1.22f},{"key",1} } },
        { "Sensations VII: scale", "The 33-note ear-tone scale of On the Sensations of Tone VII (Table 5.1): constant 1200 Hz CDT, QDT melody. Middle C = note 1.",
          { {"mode",6},{"key",1},{"spread",0.8f},{"cavern",0.2f},{"attack",0.05f},{"release",1.5f} } },
        { "Three-tone chord", "DiffTone_3t: f2-f1, 2f1-f2 and f1+f2-f3 set together. Keys play the three-tone CDT.",
          { {"mode",4},{"qdt",300},{"cdt",900},{"c3",450},{"key",3} } },
        { "DP spectrum 100 Hz", "DPSpec: twelve primaries 100 Hz apart from 1000 Hz evoke a harmonic ear-tone spectrum on 100 Hz (Pressnitzer & Patterson). Keys play the fundamental.",
          { {"mode",5},{"f1",1000},{"qdt",100},{"partials",12},{"key",1},{"keyOct",-1},{"spread",1} } },
        { "Etude 2: fading primaries", "Three equal primaries; the dreaming slowly lowers f3 then f2 so the ear tones shift (Ear Tone Etude 2).",
          { {"mode",4},{"qdt",250},{"cdt",800},{"c3",500},{"dreamDepth",0.9f},{"dreamCycle",60},{"key",1} } },
        { "Etude 5: pulsation", "Primaries pulse every 100 ms and a probe at f2-f1 fills the gaps. When the probe matches the ear tone, the pulse turns into a steady tone.",
          { {"mode",3},{"f2",698},{"qdt",179},{"halfBy",0},{"key",0},{"pulse",1},{"pulseMs",100},{"probe",-30},{"probeTarget",0},{"hold",1} } },
        { "Etude 6: masking", "698 / 803 / 921 Hz clusters beating at 1, 3, 5 Hz. Turn the mask noise down and the ear tones appear at once.",
          { {"mode",4},{"qdt",105},{"cdt",593},{"c3",580},{"key",0},{"cluster",4},{"clusterHz",2},{"mask",-14},{"maskLo",500},{"maskHi",1300},{"hold",1} } },
        { "Sensations IX: descent", "DPSpec with drift and asynchronous tremor, as in the catacomb piece: an uneven jitter between acoustic tones and ear tones.",
          { {"mode",5},{"f1",1400},{"qdt",130},{"partials",12},{"drift",0.5f},{"tremDepth",0.6f},{"tremRate",0.6f},{"tremAsync",1},{"cavern",0.35f},{"key",1},{"keyOct",-1},{"spread",1} } },
        { "Etude 3: cavern", "Three-tone blocks with a very long reverb so decaying chords overlap and fuse into an ear-tone timbre.",
          { {"mode",4},{"qdt",220},{"cdt",700},{"c3",400},{"cavern",0.7f},{"cavernSize",0.98f},{"attack",0.02f},{"release",3},{"key",1} } },
        { "Prelude: blur", "A delay smears the primary pairings so more than two primaries meet in the ear.",
          { {"mode",0},{"qdt",350},{"cdt",1100},{"blurMix",0.6f},{"blurMs",420},{"blurFb",0.55f},{"key",1} } },
        { "Hypnagogia", "A full night compressed into two minutes: wake, N1, N2, deep N3 and REM move the primaries, the ear tones and the tremor.",
          { {"mode",4},{"qdt",280},{"cdt",860},{"c3",380},{"dreamDepth",1},{"dreamCycle",120},{"cavern",0.4f},{"tremRate",9},{"drift",0.15f},{"key",1} } },
        { "Ear training: guides on", "Guide tones at all three difference tones so you know what to listen for. Turn the guide down slowly until only the ear makes them.",
          { {"mode",4},{"qdt",300},{"cdt",900},{"c3",450},{"guide",-24},{"guideTarget",3},{"key",1} } },

        // ---- drones: always sounding, no keys needed
        { "Drone: 200 Hz in the head", "Two primaries at 1200 and 1400 Hz, steady. A low 200 Hz quadratic tone and a 1000 Hz cubic tone sit inside the head.",
          { {"mode",0},{"qdt",200},{"cdt",1000},{"key",1},{"hold",1},{"cavern",0.2f},{"attack",2} } },
        { "Drone: three-tone ear chord", "Three primaries chosen so the ear makes a chord of 250, 600, 650, 900 and 1000 Hz.",
          { {"mode",4},{"qdt",250},{"cdt",1000},{"c3",600},{"key",0},{"hold",1},{"cavern",0.25f},{"attack",3} } },
        { "Drone: beating cluster", "f1 1800 Hz at ratio 1.2, each primary doubled by slightly detuned copies. Primaries and ear tones shimmer and move in space.",
          { {"mode",1},{"f1",1800},{"ratio",1.2f},{"cluster",3},{"clusterHz",1.5f},{"spread",0.6f},{"key",0},{"hold",1},{"attack",3} } },
        { "Drone: a slow night", "A three-tone drone that changes over a ten-minute night: deep sleep thins it, REM lets the ear tones wander.",
          { {"mode",4},{"qdt",280},{"cdt",840},{"c3",520},{"key",0},{"hold",1},{"dreamDepth",0.85f},{"dreamCycle",600},{"cavern",0.3f},{"attack",4} } },
        { "Drone: spectrum on 55 Hz", "Twelve primaries 55 Hz apart from 1100 Hz. The ear builds a low harmonic tone on 55 Hz that is not in the room.",
          { {"mode",5},{"f1",1100},{"qdt",55},{"partials",12},{"spread",1},{"key",0},{"hold",1},{"attack",3},{"level",-9} } },

        // ---- melodies: keys play ear tones
        { "Melody: ear tones over 1500", "Keys set the quadratic tone; the cubic tone stays at 1500 Hz as a common pitch, as in Sensations VII. Play from A2 to A4.",
          { {"mode",0},{"cdt",1500},{"key",1},{"keyOct",0},{"attack",0.04f},{"release",0.6f},{"cavern",0.15f} } },
        { "Melody: ratio 1.2 lead", "Mono lead at the ratio where the cubic tone is strongest. Keys set the quadratic tone; notes glide.",
          { {"mode",1},{"ratio",1.2f},{"key",1},{"voices",1},{"glide",0.15f},{"attack",0.03f},{"release",0.4f} } },
        { "Melody: cubic keys", "Keys set the cubic tone 2f1-f2 with the quadratic tone held at 300 Hz.",
          { {"mode",0},{"qdt",300},{"key",2},{"keyOct",0},{"attack",0.03f},{"release",0.5f} } },
        { "Bass in the head", "f1 fixed at 2000 Hz; keys set f2 so the quadratic tone plays bass notes two octaves down.",
          { {"mode",2},{"f1",2000},{"halfBy",0},{"key",1},{"keyOct",-2},{"attack",0.05f},{"release",0.8f} } },
        { "Glide: portamento ear tones", "Mono with a long glide: the primaries slide, and the ear tones slide with them.",
          { {"mode",0},{"cdt",1200},{"key",1},{"voices",1},{"glide",0.8f},{"attack",0.2f},{"release",1.5f},{"cavern",0.2f} } },

        // ---- chords
        { "Chords: ear-tone pad", "Poly pad. Each key sets a quadratic tone over a 1200 Hz cubic tone; chords also make tones between the notes.",
          { {"mode",0},{"cdt",1200},{"key",1},{"attack",1.2f},{"release",3},{"cavern",0.4f},{"cavernSize",0.9f},{"level",-9} } },
        { "Chords: three-tone keys", "Keys set the three-tone cubic tone f1+f2-f3 with 300 and 900 Hz held. Short notes, dry.",
          { {"mode",4},{"qdt",300},{"cdt",900},{"key",3},{"attack",0.01f},{"decay",0.3f},{"sustain",0.6f},{"release",0.4f},{"cavern",0} } },

        // ---- spectra
        { "Spectrum: hollow organ", "Six primaries; keys set the spacing, so each key is heard as a low organ-like ear tone.",
          { {"mode",5},{"f1",1500},{"partials",6},{"key",1},{"keyOct",-1},{"spread",1},{"attack",0.3f},{"release",1} } },
        { "Spectrum: dense and drifting", "Twelve primaries 80 Hz apart from 2000 Hz, drifting slightly so the ear spectrum breathes.",
          { {"mode",5},{"f1",2000},{"qdt",80},{"partials",12},{"drift",0.25f},{"key",0},{"hold",1},{"spread",1},{"level",-9} } },

        // ---- studies
        { "Study: tremor field", "Each primary trembles at its own rate; the ear tones flicker between them.",
          { {"mode",4},{"qdt",320},{"cdt",960},{"c3",480},{"tremDepth",0.55f},{"tremRate",7},{"tremAsync",1},{"key",0},{"hold",1} } },
        { "Study: probe on f3-f2", "Pulsation game with three primaries; the probe sits on f3-f2, the most audible three-tone class.",
          { {"mode",4},{"qdt",250},{"cdt",800},{"c3",500},{"pulse",1},{"pulseMs",120},{"probe",-36},{"probeTarget",3},{"key",0},{"hold",1} } },
        { "Study: phantom vs real", "The phantom plays the predicted ear tones acoustically. Turn it off and compare with what your ear makes.",
          { {"mode",0},{"qdt",400},{"cdt",1200},{"phantom",-20},{"key",0},{"hold",1} } },
        { "Study: headphones", "Settings for headphones: primaries centred (spread 0) and a moderate level.",
          { {"mode",0},{"qdt",350},{"cdt",1050},{"spread",0},{"level",-15},{"key",1} } },
        { "Study: REM wander", "Keys set the quadratic tone; a short night with full dreaming lets each note drift.",
          { {"mode",0},{"cdt",1200},{"key",1},{"dreamDepth",1},{"dreamCycle",30},{"release",1.5f},{"cavern",0.3f} } },
    };
    return p;
}

int OneiroProcessor::getNumPrograms() { return (int) presets().size(); }
const juce::String OneiroProcessor::getProgramName (int i) { return juce::isPositiveAndBelow (i, (int) presets().size()) ? presets()[(size_t) i].name : ""; }

void OneiroProcessor::setCurrentProgram (int i)
{
    if (! juce::isPositiveAndBelow (i, (int) presets().size())) return;
    currentProgram = i;
    userPresetName.clear();
    const bool keepHold = apvts.getRawParameterValue ("hold")->load() > 0.5f;
    for (auto* prm : getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (prm))
            if (r->getParameterID() != "hold") r->setValueNotifyingHost (r->getDefaultValue());
    bool setsHold = false;
    for (auto& kv : presets()[(size_t) i].values)
        if (auto* r = apvts.getParameter (kv.first))
        {
            r->setValueNotifyingHost (r->convertTo0to1 (kv.second));
            if (juce::String (kv.first) == "hold") setsHold = true;
        }
    if (! setsHold) apvts.getParameter ("hold")->setValueNotifyingHost (keepHold ? 1.0f : 0.0f);
}

void OneiroProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto st = apvts.copyState();
    st.setProperty ("program", currentProgram, nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, dest);
}

void OneiroProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto t = juce::ValueTree::fromXml (*xml);
            currentProgram = t.getProperty ("program", 0);
            apvts.replaceState (t);
        }
}

juce::File OneiroProcessor::userPresetFolder()
{
    return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Oneirophone").getChildFile ("Presets");
}

juce::Array<juce::File> OneiroProcessor::userPresets()
{
    auto files = userPresetFolder().findChildFiles (juce::File::findFiles, false, "*.oneiro");
    files.sort();
    return files;
}

bool OneiroProcessor::saveUserPreset (const juce::String& name)
{
    auto dir = userPresetFolder();
    if (! dir.createDirectory()) return false;
    auto st = apvts.copyState();
    st.setProperty ("presetName", name, nullptr);
    if (auto xml = st.createXml())
        return dir.getChildFile (juce::File::createLegalFileName (name) + ".oneiro").replaceWithText (xml->toString());
    return false;
}

bool OneiroProcessor::loadUserPreset (const juce::File& f)
{
    if (auto xml = juce::XmlDocument::parse (f))
        if (xml->hasTagName (apvts.state.getType()))
        {
            const bool keepHold = apvts.getRawParameterValue ("hold")->load() > 0.5f;
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            apvts.getParameter ("hold")->setValueNotifyingHost (keepHold ? 1.0f : 0.0f);
            userPresetName = f.getFileNameWithoutExtension();
            return true;
        }
    return false;
}

juce::AudioProcessorEditor* OneiroProcessor::createEditor() { return new OneiroEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new OneiroProcessor(); }
