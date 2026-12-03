// OneiroTest: engine checks, renders (--wav dir), window screenshots (--shot file.png [preset]),
// and figures for the manual (--figs dir).
#include "../Source/PluginEditor.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>

using namespace oneiro;

namespace
{
int fails = 0;
void check (bool ok, const juce::String& what) { std::printf ("%s  %s\n", ok ? "ok  " : "FAIL", what.toRawUTF8()); if (! ok) ++fails; }

float toneLevel (const juce::AudioBuffer<float>& b, int ch, int from, int to, double sr, float hz)
{
    double re = 0, im = 0;
    for (int i = from; i < to; ++i)
    {
        const double ph = juce::MathConstants<double>::twoPi * hz * i / sr;
        re += b.getSample (ch, i) * std::cos (ph); im += b.getSample (ch, i) * std::sin (ph);
    }
    return (float) (2.0 * std::sqrt (re * re + im * im) / (to - from));
}

bool finite (const juce::AudioBuffer<float>& b)
{
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = 0; i < b.getNumSamples(); ++i) if (! std::isfinite (b.getSample (c, i)) || std::abs (b.getSample (c, i)) > 1.0f) return false;
    return true;
}

void set (OneiroProcessor& p, const char* id, float v) { auto* r = p.apvts.getParameter (id); r->setValueNotifyingHost (r->convertTo0to1 (v)); }

// render seconds of audio; optional note held from the start
juce::AudioBuffer<float> run (OneiroProcessor& p, double sr, double seconds, int note = -1, double noteOffAt = -1)
{
    const int block = 256, n = (int) (sr * seconds);
    juce::AudioBuffer<float> out (2, n);
    bool on = false, off = false;
    for (int pos = 0; pos < n; pos += block)
    {
        const int m = juce::jmin (block, n - pos);
        juce::AudioBuffer<float> b (2, m);
        juce::MidiBuffer midi;
        if (note >= 0 && ! on) { midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 100), 0); on = true; }
        if (note >= 0 && noteOffAt >= 0 && ! off && pos >= noteOffAt * sr) { midi.addEvent (juce::MidiMessage::noteOff (1, note), 0); off = true; }
        p.processBlock (b, midi);
        for (int c = 0; c < 2; ++c) out.copyFrom (c, pos, b, c, 0, m);
    }
    return out;
}

void writeWav (const juce::File& f, const juce::AudioBuffer<float>& b, double sr)
{
    f.deleteFile();
    juce::WavAudioFormat w;
    if (auto os = std::unique_ptr<juce::OutputStream> (f.createOutputStream()))
        if (auto wr = std::unique_ptr<juce::AudioFormatWriter> (w.createWriterFor (os.get(), sr, 2, 24, {}, 0)))
        { os.release(); wr->writeFromAudioSampleBuffer (b, 0, b.getNumSamples()); }
}

void tests()
{
    // model
    {
        Settings s; s.mode = mDiffTone; s.qdt = 500; s.cdt = 1100;
        auto p = solvePrimaries (s, kFixed, -1);
        check (p.n == 2 && std::abs (p.f[0] - 1600) < 0.01f && std::abs (p.f[1] - 2100) < 0.01f, "DiffTone: QDT 500 + CDT 1100 -> 1600 / 2100 Hz (Ch. 4 example)");
        s.mode = mF1Ratio; s.f1 = 1000; s.ratio = 1.22f;
        p = solvePrimaries (s, kQDT, 220);
        check (std::abs (p.f[1] - p.f[0] - 220) < 0.05f && std::abs (p.f[1] / p.f[0] - 1.22f) < 1e-4f, "f1ratio: key sets QDT at a fixed ratio");
        s.mode = mF1Half; s.f1 = 1600; s.halfBy = 1; s.cdt = 1100;
        p = solvePrimaries (s, kFixed, -1);
        check (std::abs (p.f[1] - 2100) < 0.01f, "f1half by CDT: f2 = 2f1 - fC");
        s.mode = mF2Half; s.f2 = 2100; s.halfBy = 1;
        p = solvePrimaries (s, kFixed, -1);
        check (std::abs (p.f[0] - 1600) < 0.01f, "f2half by CDT: f1 = (fC + f2) / 2");
        s.mode = mThreeTone; s.qdt = 300; s.cdt = 900; s.c3 = 450;
        p = solvePrimaries (s, kFixed, -1);
        check (p.n == 3 && std::abs ((p.f[0] + p.f[1] - p.f[2]) - 450) < 0.01f && std::abs (p.f[1] - p.f[0] - 300) < 0.01f
               && std::abs (2 * p.f[0] - p.f[1] - 900) < 0.01f, "DiffTone_3t: all three ear tones land where asked");
        s.mode = mSpectrum; s.f1 = 1000; s.qdt = 100; s.partials = 12;
        p = solvePrimaries (s, kFixed, -1);
        check (p.n == 12 && std::abs (p.f[11] - 2100) < 0.01f, "DPSpec: fn = (n-1) f0 + f1");
        s.mode = mScaleVII;
        p = solvePrimaries (s, kQDT, 261.6f, 60);
        check (std::abs (p.f[0] - 1289) < 0.5f && std::abs (2 * p.f[0] - p.f[1] - 1200) < 0.5f, "Scale VII note 1 (middle C): 1289 / 1378 Hz, CDT 1200");
        Primaries two; two.n = 2; two.f[0] = 1600; two.f[1] = 2000;
        auto e = predictEarTones (two);
        check (e.size() >= 2 && std::abs (e[0].hz - 400) < 0.1f && e[0].cls == dQDT2t, "prediction: f2-f1 is the most salient two-tone ear tone (Table 3.9)");
        bool hasCdt = false; for (auto& d : e) hasCdt |= std::abs (d.hz - 1200) < 0.1f;
        check (hasCdt, "prediction: 2f1-f2 at 1200 Hz");
    }

    const double sr = 48000;
    // engine: drone in DiffTone produces exactly f1 and f2 (nothing at the ear tone frequencies)
    {
        OneiroProcessor p; p.setPlayConfigDetails (0, 2, sr, 256); p.prepareToPlay (sr, 256);
        set (p, "cavern", 0); set (p, "hold", 1); set (p, "attack", 0.01f);
        auto b = run (p, sr, 1.0);
        const int a = (int) (0.5 * sr), z = (int) sr;
        const float l1 = toneLevel (b, 0, a, z, sr, 1600), l2 = toneLevel (b, 1, a, z, sr, 2000);
        const float dq = toneLevel (b, 0, a, z, sr, 400), dc = toneLevel (b, 0, a, z, sr, 1200);
        check (l1 > 0.05f && l2 > 0.05f, "drone sounds f1 1600 and f2 2000 Hz");
        check (dq < l1 * 0.001f && dc < l1 * 0.001f, "no acoustic energy at 400 / 1200 Hz: the ear tones are left to the ear");
        check (finite (b), "output finite and within +-1");
        // guide adds the 400 Hz tone
        set (p, "guide", -12);
        b = run (p, sr, 1.0);
        check (toneLevel (b, 0, a, z, sr, 400) > 0.005f, "guide tone appears at f2-f1");
    }
    // MIDI: key sets the QDT
    {
        OneiroProcessor p; p.setPlayConfigDetails (0, 2, sr, 256); p.prepareToPlay (sr, 256);
        set (p, "cavern", 0); set (p, "attack", 0.01f); set (p, "key", (float) kQDT);
        auto b = run (p, sr, 1.0, 69);   // A4 -> QDT 440, CDT 1200 -> f1 1640, f2 2080
        const int a = (int) (0.5 * sr), z = (int) sr;
        check (toneLevel (b, 0, a, z, sr, 1640) > 0.05f && toneLevel (b, 1, a, z, sr, 2080) > 0.05f, "A4 with key=QDT plays 1640 + 2080 Hz");
        auto rel = run (p, sr, 0.1, 69, 0.0);
        (void) rel;
    }
    // on-screen / computer keyboard notes reach the engine (MidiKeyboardState is merged in processBlock)
    {
        OneiroProcessor p; p.setPlayConfigDetails (0, 2, sr, 256); p.prepareToPlay (sr, 256);
        set (p, "cavern", 0); set (p, "attack", 0.01f); set (p, "key", (float) kQDT);
        p.keyboard.noteOn (1, 69, 1.0f);
        auto b = run (p, sr, 1.0);
        const int a = (int) (0.5 * sr), z = (int) sr;
        check (toneLevel (b, 0, a, z, sr, 1640) > 0.05f, "keyboard component note A4 plays 1640 Hz");
        p.keyboard.noteOff (1, 69, 0.0f);
        set (p, "release", 0.05f);
        b = run (p, sr, 0.5);
        check (b.getMagnitude (0, (int) (0.3 * sr), (int) (0.2 * sr)) < 1e-3f, "note off releases the voice");
    }
    // pitch bend and sustain pedal
    {
        OneiroProcessor p; p.setPlayConfigDetails (0, 2, sr, 256); p.prepareToPlay (sr, 256);
        set (p, "cavern", 0); set (p, "attack", 0.01f); set (p, "release", 0.05f); set (p, "key", (float) kQDT);
        juce::MidiBuffer m; juce::AudioBuffer<float> b (2, 256);
        m.addEvent (juce::MidiMessage::controllerEvent (1, 64, 127), 0);
        m.addEvent (juce::MidiMessage::noteOn (1, 69, (juce::uint8) 100), 1);
        m.addEvent (juce::MidiMessage::noteOff (1, 69), 2);
        p.processBlock (b, m);
        auto held = run (p, sr, 0.6);
        check (held.getMagnitude (0, (int) (0.4 * sr), (int) (0.2 * sr)) > 0.05f, "sustain pedal holds a released note");
        juce::MidiBuffer m2; m2.addEvent (juce::MidiMessage::pitchWheel (1, 16383), 0);
        p.processBlock (b, m2);
        auto bent = run (p, sr, 0.8);
        // +2 semitones on the QDT: 440 * 2^(2/12) = 493.9 -> f1 = 1693.9
        check (toneLevel (bent, 0, (int) (0.4 * sr), (int) (0.8 * sr), sr, 1693.9f) > 0.05f, "pitch bend +2 moves the ear tone a whole tone");
    }
    // every preset: valid primaries (alone and with a key), drones sound with no notes
    {
        for (int i = 0; i < (int) OneiroProcessor::presets().size(); ++i)
        {
            OneiroProcessor p; p.setPlayConfigDetails (0, 2, sr, 256); p.prepareToPlay (sr, 256);
            set (p, "hold", 0);
            p.setCurrentProgram (i);
            const auto prm = p.readParams();
            const auto alone = solvePrimaries (prm.s, kFixed, -1);
            const float keyHz = 440.0f * std::pow (2.0f, (float) prm.keyOct);
            const auto keyed = solvePrimaries (prm.s, prm.keyTarget, keyHz, 69 + 12 * prm.keyOct);
            bool inRange = true;
            for (int k = 0; k < keyed.n; ++k) inRange &= keyed.f[(size_t) k] > 100 && keyed.f[(size_t) k] < 12000;
            const juce::String nm = OneiroProcessor::presets()[(size_t) i].name;
            check (alone.valid && keyed.valid && inRange, "preset primaries valid alone and at A4: " + nm);
            if (prm.hold)
            {
                auto b = run (p, sr, 3.0);
                check (b.getMagnitude (0, (int) (2.0 * sr), (int) sr) > 0.01f, "drone preset sounds without notes: " + nm);
            }
        }
    }
    // user presets save and load back
    {
        OneiroProcessor a; a.setPlayConfigDetails (0, 2, sr, 256);
        set (a, "qdt", 333); set (a, "mode", 4);
        const juce::String name = "zz-oneirotest-temp";
        check (a.saveUserPreset (name), "user preset saved");
        OneiroProcessor b; b.setPlayConfigDetails (0, 2, sr, 256);
        const auto f = OneiroProcessor::userPresetFolder().getChildFile (name + ".oneiro");
        check (b.loadUserPreset (f) && std::abs (b.apvts.getRawParameterValue ("qdt")->load() - 333) < 0.5f && (int) b.apvts.getRawParameterValue ("mode")->load() == 4,
               "user preset loads back");
        f.deleteFile();
    }
    // every preset renders finite audio
    {
        for (int i = 0; i < (int) OneiroProcessor::presets().size(); ++i)
        {
            OneiroProcessor p; p.setPlayConfigDetails (0, 2, sr, 256); p.prepareToPlay (sr, 256);
            p.setCurrentProgram (i); set (p, "hold", 1);
            auto b = run (p, sr, 2.0, 60);
            check (finite (b) && b.getMagnitude (0, b.getNumSamples()) > 0.01f, juce::String ("preset renders: ") + OneiroProcessor::presets()[(size_t) i].name);
        }
    }
    // poly stress: 8 notes + drone with every effect on
    {
        OneiroProcessor p; p.setPlayConfigDetails (0, 2, sr, 256); p.prepareToPlay (sr, 256);
        for (auto [id, v] : std::initializer_list<std::pair<const char*, float>> { {"mode",5},{"cluster",4},{"drift",1},{"tremDepth",1},{"tremAsync",1},
              {"pulse",1},{"probe",0},{"guide",0},{"phantom",0},{"mask",0},{"blurMix",1},{"blurFb",0.9f},{"cavern",1},{"dreamDepth",1},{"dreamCycle",10},{"hold",1},{"level",6} })
            set (p, id, v);
        const int n = (int) (sr * 3);
        juce::AudioBuffer<float> out (2, n);
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        for (int pos = 0; pos < n; pos += 256)
        {
            const int len = juce::jmin (256, n - pos);   // the last block is shorter (3 s is not a multiple of 256)
            juce::AudioBuffer<float> b (2, len); juce::MidiBuffer m;
            if (pos == 0) for (int k = 0; k < 8; ++k) m.addEvent (juce::MidiMessage::noteOn (1, 48 + k * 3, (juce::uint8) 120), 0);
            p.processBlock (b, m);
            for (int c = 0; c < 2; ++c) out.copyFrom (c, pos, b, c, 0, len);
        }
        const double ms = juce::Time::getMillisecondCounterHiRes() - t0;
        check (finite (out), "stress: all effects, 9 voices x 12 primaries x 4 cluster, output finite and limited");
        std::printf ("      stress render: %.0f ms for 3 s of audio (%.1f%% of real time)\n", ms, ms / 30.0);
    }
}

void renders (const juce::File& dir)
{
    dir.createDirectory();
    const double sr = 48000;
    for (int i = 0; i < (int) OneiroProcessor::presets().size(); ++i)
    {
        OneiroProcessor p; p.setPlayConfigDetails (0, 2, sr, 256); p.prepareToPlay (sr, 256);
        p.setCurrentProgram (i); set (p, "hold", 1);
        auto b = run (p, sr, 8.0);
        writeWav (dir.getChildFile (juce::String (i + 1).paddedLeft ('0', 2) + " " + OneiroProcessor::presets()[(size_t) i].name + ".wav"), b, sr);
    }
    std::printf ("renders in %s\n", dir.getFullPathName().toRawUTF8());
}

void shot (const juce::File& file, int preset, int note, float scale)
{
    OneiroProcessor p; p.setPlayConfigDetails (0, 2, 48000, 256); p.prepareToPlay (48000, 256);
    if (preset >= 0) p.setCurrentProgram (preset);
    set (p, "hold", note < 0 ? 1.0f : 0.0f);
    set (p, "dreamDepth", juce::jmax (0.6f, p.apvts.getRawParameterValue ("dreamDepth")->load()));
    set (p, "dreamCycle", 10);
    run (p, 48000, 3.2, note);   // let envelopes, display and the night advance
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
    ed->setSize (OneiroCanvas::W, OneiroCanvas::H);

    auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, scale);
    file.deleteFile();
    juce::FileOutputStream os (file);
    juce::PNGImageFormat().writeImageToStream (img, os);
    std::printf ("shot %s\n", file.getFullPathName().toRawUTF8());
}
} // namespace

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    juce::StringArray args; for (int i = 1; i < argc; ++i) args.add (argv[i]);
    if (args.size() >= 2 && args[0] == "--wav") { renders (juce::File::getCurrentWorkingDirectory().getChildFile (args[1])); return 0; }
    if (args.size() >= 2 && args[0] == "--shot")
    {
        shot (juce::File::getCurrentWorkingDirectory().getChildFile (args[1]), args.size() > 2 ? args[2].getIntValue() : -1,
              args.size() > 3 ? args[3].getIntValue() : -1, args.size() > 4 ? (float) args[4].getDoubleValue() : 2.0f);
        return 0;
    }
    tests();
    std::printf ("%s\n", fails == 0 ? "all ok" : "FAILURES");
    return fails == 0 ? 0 : 1;
}
