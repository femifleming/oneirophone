// Oneirophone — audio engine. Polyphonic sine-primary synthesis for evoking difference tones in the ear.
#pragma once
#include "Model.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>

namespace oneiro
{
struct Params   // plain values, read once per block from the parameter tree
{
    Settings s;
    int keyTarget = kQDT, keyOct = 0;
    float lvl[3] { 1, 1, 1 };            // linear, primary 1, 2, 3+
    float phase2 = 0;                    // degrees, start phase of the middle/second primary
    float spread = 0.35f;
    int cluster = 1; float clusterHz = 2;
    float drift = 0, tremRate = 4, tremDepth = 0; bool tremAsync = false;
    bool pulse = false; float pulseMs = 100, probe = 0; int probeTarget = 0;
    float guide = 0; int guideTarget = 0; float phantom = 0;
    float mask = 0, maskLo = 300, maskHi = 1500;
    float attack = 0.3f, decay = 0.4f, sustain = 1, release = 1.2f, glide = 0, velSens = 0.5f;
    bool mono = false, hold = false;
    float dreamCycle = 90, dreamDepth = 0;
    float cavern = 0.15f, cavernSize = 0.85f, blurMs = 300, blurFb = 0.3f, blurMix = 0;
    float level = 0.5f;
};

// what the editor draws (written by the audio thread, read by the UI; tearing is harmless)
struct Display
{
    std::atomic<int> n { 0 };
    std::array<std::atomic<float>, 12> f {}, a {};
    std::atomic<float> keyHz { -1 };
    std::atomic<int> voices { 0 };
    std::atomic<float> dreamPhase { 0 }, wander { 0 }, gate { 1 }, env { 0 };
    std::array<std::atomic<float>, 4> bands {};
    std::atomic<int> stage { 0 };
    std::atomic<bool> valid { true };
};

class SineTable
{
public:
    static const SineTable& get() { static SineTable t; return t; }
    inline float at (double ph) const   // ph in cycles [0,1)
    {
        const double x = ph * N; const int i = (int) x; const float fr = (float) (x - i);
        return t[(size_t) i] + fr * (t[(size_t) i + 1] - t[(size_t) i]);
    }
private:
    static constexpr int N = 8192;
    std::array<float, N + 1> t {};
    SineTable() { for (int i = 0; i <= N; ++i) t[(size_t) i] = (float) std::sin (2.0 * juce::MathConstants<double>::pi * i / N); }
};

struct Osc
{
    double ph = 0;
    inline float tick (double inc) { const float v = SineTable::get().at (ph); ph += inc; ph -= std::floor (ph); return v; }
};

// one-pole smoothed random walk (for drift and dream wandering)
struct Wander
{
    float v = 0, target = 0; int count = 0;
    juce::Random rng;
    float tick (float rateHz, float sr)   // called at control rate
    {
        if (--count <= 0) { target = rng.nextFloat() * 2 - 1; count = juce::jmax (1, (int) (sr / juce::jmax (0.01f, rateHz))); }
        v += (target - v) * juce::jmin (1.0f, rateHz * 3.0f / sr);
        return v;
    }
};

class Engine
{
public:
    static constexpr int maxVoices = 8, ctl = 32, maxCluster = 4, maxPhantom = 12;

    Display display;

    void prepare (double sampleRate, int)
    {
        sr = sampleRate;
        for (auto& v : voices) v = Voice();
        delayBuf.setSize (2, (int) (sr * 2.1) + 8); delayBuf.clear(); dpos = 0;
        reverb.setSampleRate (sr); reverb.reset();
        hpL.reset(); hpR.reset(); lpL.reset(); lpR.reset();
        limGain = 1; activity = 0; gateSm = 1;
        for (int i = 0; i < maxVoices + 1; ++i) voices[(size_t) i].wander.rng.setSeed (1234 + i * 77);
    }

    void noteOn (int note, float vel)
    {
        const double hz = 440.0 * std::pow (2.0, (note - 69) / 12.0);
        lastNote = note;
        if (p.mono)
        {
            stack.removeAllInstancesOf (note); stack.add (note);
            auto& v = voices[0];
            const bool legato = v.active && v.stage != Release;
            v.note = note; v.keyHz = (float) hz; v.vel = vel; v.age = ++ageCounter;
            if (! legato) start (v, false); else v.stage = v.stage == Attack ? Attack : Decay;
            return;
        }
        Voice* pick = nullptr;
        for (int i = 0; i < maxVoices; ++i) if (voices[(size_t) i].active && voices[(size_t) i].note == note) pick = &voices[(size_t) i];
        if (! pick) for (int i = 0; i < maxVoices; ++i) if (! voices[(size_t) i].active) { pick = &voices[(size_t) i]; break; }
        if (! pick)   // steal: oldest released, else oldest
        {
            for (int pass = 0; pass < 2 && ! pick; ++pass)
            {
                uint64_t best = UINT64_MAX;
                for (int i = 0; i < maxVoices; ++i)
                {
                    auto& v = voices[(size_t) i];
                    if ((pass == 0 && v.stage != Release)) continue;
                    if (v.age < best) { best = v.age; pick = &v; }
                }
            }
        }
        const bool fresh = ! pick->active;
        pick->note = note; pick->keyHz = (float) hz; pick->vel = vel; pick->age = ++ageCounter;
        start (*pick, ! fresh);
    }

    void noteOff (int note)
    {
        if (p.mono)
        {
            stack.removeAllInstancesOf (note);
            auto& v = voices[0];
            if (v.note != note) return;
            if (! stack.isEmpty()) { v.note = stack.getLast(); v.keyHz = 440.0f * std::pow (2.0f, (v.note - 69) / 12.0f); return; }
            if (sustainPedal) v.sustained = true; else v.stage = Release;
            return;
        }
        for (int i = 0; i < maxVoices; ++i)
        {
            auto& v = voices[(size_t) i];
            if (v.active && v.note == note && v.stage != Release)
            { if (sustainPedal) v.sustained = true; else v.stage = Release; }
        }
    }

    void setSustain (bool on)
    {
        sustainPedal = on;
        if (! on) for (auto& v : voices) if (v.sustained) { v.sustained = false; if (v.active) v.stage = Release; }
    }
    void allOff() { for (auto& v : voices) if (v.active) v.stage = Release; stack.clear(); }
    void setPitchBend (float semis) { bend = semis; }

    void setParams (const Params& np)
    {
        if (np.mono != p.mono) { allOff(); }
        p = np;
        auto& h = voices[maxVoices];
        if (p.hold && (! h.active || h.stage == Release)) { h.note = -1; h.keyHz = -1; h.vel = 0.8f; h.age = ++ageCounter; start (h, h.active); }
        if (! p.hold && h.active && h.stage != Release) h.stage = Release;
    }

    // adds into out (stereo)
    void render (float* L, float* R, int n)
    {
        int pos = 0;
        while (pos < n)
        {
            if (ctlCount <= 0) { control(); ctlCount = ctl; }
            const int m = juce::jmin (n - pos, ctlCount);
            renderChunk (L + pos, R + pos, m);
            pos += m; ctlCount -= m;
        }
        effects (L, R, n);
    }

private:
    enum Stage { Attack, Decay, Sustain, Release };
    struct Voice
    {
        bool active = false, sustained = false;
        int note = -1; float keyHz = -1, vel = 0.8f; uint64_t age = 0;
        Stage stage = Attack; float env = 0;
        int n = 0;
        std::array<float, 12> hz {}, hzTarget {}, amp {}, ampTarget {}, pan {};
        std::array<std::array<Osc, maxCluster>, 12> osc {};
        std::array<std::array<float, maxCluster>, 12> jit {};
        std::array<Osc, 4> guide {}; std::array<float, 4> guideHz {};
        std::array<Osc, maxPhantom> ph {}; std::array<float, maxPhantom> phHz {}, phAmp {}, phAmpSm {};
        int nPh = 0;
        Osc probe; float probeHz = 0;
        std::array<float, 12> tremPh {}, tremRateMul {};
        bool firstSolve = true;
        Wander wander;
        float validGain = 1, validTarget = 1;
    };

    void start (Voice& v, bool retrigger)
    {
        if (! retrigger || ! v.active)
        {
            v.env = 0; v.firstSolve = true;
            juce::Random r ((juce::int64) v.age * 31 + 7);
            for (int i = 0; i < 12; ++i)
            {
                for (int c = 0; c < maxCluster; ++c) v.osc[(size_t) i][(size_t) c].ph = 0;
                v.tremPh[(size_t) i] = r.nextFloat(); v.tremRateMul[(size_t) i] = 0.8f + 0.4f * r.nextFloat();
                for (int c = 0; c < maxCluster; ++c) v.jit[(size_t) i][(size_t) c] = 0;
            }
            // start phase of the second primary (phase relationship, Ch. 3 discussion)
            for (int c = 0; c < maxCluster; ++c) v.osc[1][(size_t) c].ph = p.phase2 / 360.0;
            for (auto& o : v.ph) o.ph = 0;
            for (auto& a : v.phAmpSm) a = 0;
        }
        v.active = true; v.sustained = false; v.stage = Attack;
    }

    float targetHz (const Voice& v) const
    {
        if (v.keyHz <= 0) return -1;
        return v.keyHz * std::pow (2.0f, (float) p.keyOct + bend / 12.0f);
    }

    void control()
    {
        const float csr = (float) sr / ctl;
        // ---- dream / hypnogram
        if (p.dreamDepth > 0.0001f || true)
        {
            dreamPhase += 1.0 / (p.dreamCycle * csr);
            dreamPhase -= std::floor (dreamPhase);
            const int st = stageAt ((float) dreamPhase);
            const auto target = stageBands (st);
            const float k = juce::jmin (1.0f, 1.0f / (1.2f * csr));
            for (int b = 0; b < 4; ++b) bands[(size_t) b] += (target[(size_t) b] - bands[(size_t) b]) * k;
            ebbPhase += 0.045 / csr; ebbPhase -= std::floor (ebbPhase);
            display.stage = st;
            display.dreamPhase = (float) dreamPhase;
            for (int b = 0; b < 4; ++b) display.bands[(size_t) b] = bands[(size_t) b];
        }
        const float d = p.dreamDepth;
        const float ebb = 0.5f - 0.5f * std::cos ((float) ebbPhase * juce::MathConstants<float>::twoPi);
        const float driftAmt = juce::jlimit (0.0f, 1.5f, p.drift + d * bands[3] * 0.6f);
        const float tremAmt = juce::jlimit (0.0f, 1.0f, p.tremDepth + d * bands[2] * 0.5f);

        // ---- pulsation clock (Etude 5): primaries on for pulseMs, probe in the gaps
        if (p.pulse)
        {
            pulsePhase += (double) ctl / (sr * 2.0 * p.pulseMs / 1000.0);
            pulsePhase -= std::floor (pulsePhase);
            gateTarget = pulsePhase < 0.5 ? 1.0f : 0.0f;
        }
        else gateTarget = 1;

        int nAct = 0; float maxEnv = 0; int showIdx = -1; uint64_t newest = 0;
        for (int vi = 0; vi <= maxVoices; ++vi)
        {
            auto& v = voices[(size_t) vi];
            if (! v.active) continue;
            ++nAct; maxEnv = juce::jmax (maxEnv, v.env);
            if (v.age >= newest && v.stage != Release) { newest = v.age; showIdx = vi; }

            // dream wandering of the wanted ear tone (theta)
            const float w = v.wander.tick (0.25f, csr);
            const float wMul = std::pow (2.0f, d * bands[1] * w * 2.0f / 12.0f);
            if (vi == showIdx || showIdx < 0) display.wander = wMul;

            Settings s = p.s;
            s.qdt *= wMul; s.c3 *= wMul;
            float kh = targetHz (v);
            if (kh > 0) kh *= wMul;
            Primaries pr = solvePrimaries (s, p.keyTarget, kh, v.note >= 0 ? v.note + 12 * p.keyOct : -1);
            v.validTarget = pr.valid ? 1.0f : 0.0f;
            const float nyq = (float) sr * 0.45f;

            v.n = pr.n;
            const float base = 0.36f / std::sqrt ((float) juce::jmax (2, pr.n) * 0.5f) / std::sqrt ((float) p.cluster);
            for (int i = 0; i < pr.n; ++i)
            {
                float f = pr.f[(size_t) i];
                float a = base * p.lvl[juce::jmin (i, 2)];
                // delta: Etude 2 style ebbing of the upper primaries
                if (i == pr.n - 1) a *= 1.0f - d * bands[0] * 0.9f * ebb;
                else if (i == pr.n - 2 && pr.n >= 3) a *= 1.0f - d * bands[0] * 0.6f * (1.0f - ebb);
                if (! (f > 5.0f) || f > nyq) { a = 0; f = juce::jlimit (5.0f, nyq, std::isfinite (f) ? f : 100.0f); }
                v.hzTarget[(size_t) i] = f;
                v.ampTarget[(size_t) i] = a;
                // stereo: alternate primaries left/right (DPSpecS), centre the 3rd of three
                float pan = (i % 2 == 0 ? -1.0f : 1.0f) * p.spread;
                if (pr.n == 3 && i == 2) pan = 0;
                v.pan[(size_t) i] = pan;
                // drift (Sensations IX: slight frequency randomisation)
                for (int c = 0; c < p.cluster; ++c)
                {
                    auto& j = v.jit[(size_t) i][(size_t) c];
                    j += ((driftJit.nextFloat() * 2 - 1) * 0.004f * driftAmt - j * 0.02f);
                }
                if (v.firstSolve) v.hz[(size_t) i] = f;
            }
            for (int i = pr.n; i < 12; ++i) v.ampTarget[(size_t) i] = 0;
            v.firstSolve = false;

            // guides & probe targets from the primaries as sounding
            std::array<float, 12> fs {};
            for (int i = 0; i < pr.n; ++i) fs[(size_t) i] = pr.f[(size_t) i];
            std::sort (fs.begin(), fs.begin() + pr.n);
            const float q = fs[1] - fs[0], c = 2 * fs[0] - fs[1];
            const float c3 = pr.n >= 3 ? fs[0] + fs[1] - fs[2] : -1;
            const float q32 = pr.n >= 3 ? fs[2] - fs[1] : -1;
            const float tg[4] { q, c, c3, q32 };
            for (int g = 0; g < 4; ++g) v.guideHz[(size_t) g] = tg[g];
            v.probeHz = tg[juce::jlimit (0, 3, p.probeTarget)];

            // phantom ear tones (Etude 4: sounding the distortion products acoustically)
            if (p.phantom > 0.0001f)
            {
                DP dps[maxPhantom];
                std::array<float, 12> amps {};
                for (int i = 0; i < pr.n; ++i) amps[(size_t) i] = v.ampTarget[(size_t) i] / juce::jmax (1e-6f, base);
                const int m = predictCore (pr, amps.data(), dps, maxPhantom);
                for (int k = 0; k < maxPhantom; ++k)
                {
                    if (k < m) { v.phHz[(size_t) k] = dps[k].hz; v.phAmp[(size_t) k] = 0.3f * dps[k].salience / 0.5f; }
                    else v.phAmp[(size_t) k] = 0;
                }
                v.nPh = maxPhantom;
            }
            else { for (auto& a : v.phAmp) a = 0; }

            if (vi == showIdx)
            {
                display.n = pr.n;
                for (int i = 0; i < pr.n; ++i) { display.f[(size_t) i] = pr.f[(size_t) i]; display.a[(size_t) i] = v.ampTarget[(size_t) i] / juce::jmax (1e-6f, base); }
                display.keyHz = kh;
                display.valid = pr.valid;
            }
        }
        display.voices = nAct;
        display.env = maxEnv;
        display.gate = gateSm;
        activityTarget = maxEnv;
        tremAmtNow = tremAmt;
        if (showIdx < 0) display.env = 0;
    }

    void renderChunk (float* L, float* R, int n)
    {
        const double isr = 1.0 / sr;
        const float att = 1.0f / juce::jmax (1.0f, p.attack * (float) sr);
        const float dec = 1.0f / juce::jmax (1.0f, p.decay * (float) sr);
        const float rel = 1.0f / juce::jmax (1.0f, p.release * (float) sr);
        const float glideK = p.glide > 0.0005f ? 1.0f - std::exp (-1.0f / (p.glide * (float) sr * 0.25f)) : 1.0f;
        const float ampK = 1.0f - std::exp (-1.0f / (0.004f * (float) sr));
        const float gateK = 1.0f - std::exp (-1.0f / (0.003f * (float) sr));
        static constexpr float clusterOff[maxCluster] { 0.0f, 1.0f, 3.0f, 5.0f };   // Etude 6: 698, 699, 701, 703 Hz
        const float tremInc = p.tremRate / (float) sr;
        const float clNorm = 1.0f;

        for (int vi = 0; vi <= maxVoices; ++vi)
        {
            auto& v = voices[(size_t) vi];
            if (! v.active) continue;
            const float velGain = (1.0f - p.velSens) + p.velSens * v.vel;
            float gs = gateSm;
            for (int s = 0; s < n; ++s)
            {
                // envelope
                switch (v.stage)
                {
                    case Attack:  v.env += att; if (v.env >= 1) { v.env = 1; v.stage = Decay; } break;
                    case Decay:   v.env -= dec * (1.0f - p.sustain + 0.001f); if (v.env <= p.sustain) { v.env = p.sustain; v.stage = Sustain; } break;
                    case Sustain: v.env = p.sustain; break;
                    case Release: v.env -= rel; if (v.env <= 0) { v.env = 0; v.active = false; } break;
                }
                if (! v.active) break;
                v.validGain += (v.validTarget - v.validGain) * ampK;
                gs += (gateTarget - gs) * gateK;
                const float e = v.env * velGain * v.validGain;
                float l = 0, r = 0;
                for (int i = 0; i < v.n; ++i)
                {
                    v.hz[(size_t) i] += (v.hzTarget[(size_t) i] - v.hz[(size_t) i]) * glideK;
                    v.amp[(size_t) i] += (v.ampTarget[(size_t) i] - v.amp[(size_t) i]) * ampK;
                    float am = 1;
                    if (tremAmtNow > 0.0005f)
                    {
                        auto& tp = v.tremPh[(size_t) i];
                        const float ph = p.tremAsync ? tp : globalTrem;
                        am = 1.0f - tremAmtNow * (0.5f - 0.5f * SineTable::get().at (ph));
                        if (p.tremAsync) { tp += tremInc * v.tremRateMul[(size_t) i]; tp -= std::floor (tp); }
                    }
                    const float a = v.amp[(size_t) i] * am * e * gs * clNorm;
                    float sum = 0;
                    for (int c = 0; c < p.cluster; ++c)
                    {
                        const float f = (v.hz[(size_t) i] + clusterOff[c] * p.clusterHz * 0.5f) * (1.0f + v.jit[(size_t) i][(size_t) c]);
                        sum += v.osc[(size_t) i][(size_t) c].tick (f * isr);
                    }
                    const float pan = v.pan[(size_t) i];
                    l += sum * a * std::sqrt (0.5f * (1.0f - pan));
                    r += sum * a * std::sqrt (0.5f * (1.0f + pan));
                }
                float mid = 0;
                // guide tones (for ear training; keep off in normal use, they mask the ear tones)
                if (p.guide > 0.0001f)
                {
                    const int g0 = p.guideTarget == 3 ? 0 : p.guideTarget, g1 = p.guideTarget == 3 ? 2 : p.guideTarget;
                    for (int g = g0; g <= g1; ++g)
                        if (v.guideHz[(size_t) g] > 15.0f)
                            mid += v.guide[(size_t) g].tick (v.guideHz[(size_t) g] * isr) * p.guide * 0.25f * e;
                }
                // pulsation-threshold probe in the gaps
                if (p.pulse && p.probe > 0.0001f && v.probeHz > 15.0f)
                    mid += v.probe.tick (v.probeHz * isr) * p.probe * 0.25f * e * (1.0f - gs);
                if (p.phantom > 0.0001f)
                    for (int k = 0; k < maxPhantom; ++k)
                    {
                        auto& as = v.phAmpSm[(size_t) k];
                        as += (v.phAmp[(size_t) k] - as) * ampK;
                        if (as > 0.0001f) mid += v.ph[(size_t) k].tick (v.phHz[(size_t) k] * isr) * as * p.phantom * 0.25f * e;
                    }
                L[s] += l + mid * 0.7071f; R[s] += r + mid * 0.7071f;
            }
        }
        // advance shared smoothers once per chunk
        for (int s = 0; s < n; ++s) gateSm += (gateTarget - gateSm) * gateK;
        globalTrem += tremInc * n; globalTrem -= std::floor (globalTrem);
    }

    void effects (float* L, float* R, int n)
    {
        // masking noise (Etude 6), band-limited, follows the playing activity
        if (p.mask > 0.0001f)
        {
            const float lo = juce::jlimit (20.0f, (float) sr * 0.45f, p.maskLo);
            const float hi = juce::jlimit (lo * 1.05f, (float) sr * 0.45f, p.maskHi);
            if (std::abs (lo - lastLo) > 0.5f || std::abs (hi - lastHi) > 0.5f)
            {
                auto ch = juce::IIRCoefficients::makeHighPass (sr, lo, 0.707);
                auto cl = juce::IIRCoefficients::makeLowPass (sr, hi, 0.707);
                hpL.setCoefficients (ch); hpR.setCoefficients (ch); lpL.setCoefficients (cl); lpR.setCoefficients (cl);
                lastLo = lo; lastHi = hi;
            }
            const float k = 1.0f - std::exp (-1.0f / (0.02f * (float) sr));
            for (int s = 0; s < n; ++s)
            {
                activity += (activityTarget - activity) * k;
                const float g = p.mask * activity * 0.25f;
                L[s] += lpL.processSingleSampleRaw (hpL.processSingleSampleRaw (noise.nextFloat() * 2 - 1)) * g;
                R[s] += lpR.processSingleSampleRaw (hpR.processSingleSampleRaw (noise.nextFloat() * 2 - 1)) * g;
            }
        }
        // blur: stereo delay (the prelude's delay that smears primary pairings)
        if (p.blurMix > 0.0001f)
        {
            const int len = delayBuf.getNumSamples();
            const int dl = juce::jlimit (1, len - 2, (int) (p.blurMs * 0.001 * sr));
            auto* dL = delayBuf.getWritePointer (0); auto* dR = delayBuf.getWritePointer (1);
            for (int s = 0; s < n; ++s)
            {
                int rp = dpos - dl; if (rp < 0) rp += len;
                const float yl = dL[rp], yr = dR[rp];
                dL[dpos] = L[s] + yr * p.blurFb;   // ping-pong
                dR[dpos] = R[s] + yl * p.blurFb;
                L[s] += yl * p.blurMix; R[s] += yr * p.blurMix;
                if (++dpos >= len) dpos = 0;
            }
        }
        // cavern: long reverb (Etude 3, Longyou caves)
        if (p.cavern > 0.0001f)
        {
            juce::Reverb::Parameters rp;
            rp.roomSize = juce::jlimit (0.0f, 1.0f, p.cavernSize); rp.damping = 0.25f; rp.width = 1.0f;
            rp.wetLevel = p.cavern * 0.6f; rp.dryLevel = 1.0f; rp.freezeMode = 0;
            reverb.setParameters (rp);
            reverb.processStereo (L, R, n);
        }
        // output level and a transparent peak limiter (no waveshaping: external distortion would add
        // its own combination tones, which is what the instrument is trying to avoid)
        const float relK = 1.0f - std::exp (-1.0f / (0.25f * (float) sr));
        for (int s = 0; s < n; ++s)
        {
            float l = L[s] * p.level, r = R[s] * p.level;
            const float pk = juce::jmax (std::abs (l), std::abs (r));
            const float need = pk * limGain > 0.97f ? 0.97f / pk : 1.0f;
            if (need < limGain) limGain = need; else limGain += (1.0f - limGain) * relK;
            L[s] = l * limGain; R[s] = r * limGain;
        }
    }

    double sr = 48000;
    Params p;
    std::array<Voice, maxVoices + 1> voices {};   // last one = the drone/hold voice
    juce::Array<int> stack;
    uint64_t ageCounter = 0;
    int lastNote = -1, ctlCount = 0;
    bool sustainPedal = false;
    float bend = 0;
    double dreamPhase = 0, ebbPhase = 0, pulsePhase = 0;
    std::array<float, 4> bands { 0.1f, 0.2f, 0.85f, 0.7f };
    float gateTarget = 1, gateSm = 1, globalTrem = 0, tremAmtNow = 0;
    float activity = 0, activityTarget = 0, limGain = 1;
    juce::Random noise { 99 }, driftJit { 5 };
    juce::IIRFilter hpL, hpR, lpL, lpR; float lastLo = -1, lastHi = -1;
    juce::AudioBuffer<float> delayBuf; int dpos = 0;
    juce::Reverb reverb;
};
} // namespace oneiro
