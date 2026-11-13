#include "ofApp.h"

// ------------------------------------------------------------------------------------------------ shaders
static const char* vert = R"(#version 150
uniform mat4 modelViewProjectionMatrix;
in vec4 position;
out vec2 vPos;
void main() { vPos = position.xy; gl_Position = modelViewProjectionMatrix * position; }
)";

static const char* frag = R"(#version 150
in vec2 vPos;
out vec4 outColor;
uniform float time;
uniform int variant;
uniform int n;
uniform vec4 items[48];   // per variant: discs, rays, bars, haze points
uniform vec4 cols[48];

vec3 hsv (float h, float s, float v) { vec3 k = clamp (abs (mod (h * 6.0 + vec3 (0.0, 4.0, 2.0), 6.0) - 3.0) - 1.0, 0.0, 1.0); return v * mix (vec3 (1.0), k, s); }
float hash (vec2 p) { return fract (sin (dot (p, vec2 (12.9898, 78.233))) * 43758.5453); }
float sdBox (vec2 p, vec2 b) { vec2 d = abs (p) - b; return length (max (d, 0.0)) + min (max (d.x, d.y), 0.0); }

void main()
{
    vec2 p = vPos;
    vec3 c;
    float grain = (hash (p * 1.7 + fract (time)) - 0.5) * 0.03;

    if (variant == 0)          // LVMEN: pastel field, blurred conic discs (spheres of the monochord)
    {
        c = vec3 (0.985, 0.94, 0.90);
        vec2 bp[5] = vec2[5] (vec2 (150.0, 120.0), vec2 (1080.0, 160.0), vec2 (240.0, 700.0), vec2 (980.0, 660.0), vec2 (600.0, 380.0));
        vec3 bc[5] = vec3[5] (vec3 (0.98, 0.70, 0.78), vec3 (0.62, 0.86, 0.90), vec3 (0.99, 0.84, 0.62), vec3 (0.80, 0.74, 0.98), vec3 (1.0, 0.9, 0.85));
        for (int i = 0; i < 5; ++i)
        {
            vec2 q = bp[i] + 40.0 * vec2 (sin (time * 0.13 + float (i)), cos (time * 0.11 + float (i) * 2.0));
            float d = length (p - q);
            c = mix (c, bc[i], 0.55 * exp (-d * d / (330.0 * 330.0)));
        }
        for (int i = 0; i < n; ++i)
        {
            vec2 d = p - items[i].xy; float r = length (d), R = items[i].z;
            float ang = atan (d.y, d.x) / 6.28318 + 0.5;
            vec3 con = hsv (ang + items[i].w + time * 0.015, 0.72, 0.98);
            con *= 0.72 + 0.28 * sin (ang * 6.28318 * 2.0 + items[i].w * 9.0);
            con = mix (con, vec3 (1.0, 0.97, 0.92), exp (-r * r / (R * R * 0.012)) * 0.75);
            float edge = 1.0 - smoothstep (R * 0.62, R * 1.45, r);
            c = mix (c, con, edge * 0.92);
        }
    }
    else if (variant == 1)     // FASCIAE: paper white (ribbons are meshes)
    {
        c = mix (vec3 (1.0), vec3 (0.97, 0.955, 0.94), smoothstep (200.0, 900.0, length (p - vec2 (600.0, 390.0))));
    }
    else if (variant == 2)     // STELLA: sunset field, a blurred star of cones for the ear
    {
        float g = clamp (p.x / 1200.0 * 0.85 + p.y / 780.0 * 0.15, 0.0, 1.0);
        c = mix (vec3 (0.86, 0.55, 0.47), vec3 (0.07, 0.38, 0.52), smoothstep (0.15, 0.95, g));
        c = mix (c, vec3 (0.25, 0.62, 0.42), smoothstep (500.0, 780.0, p.y) * smoothstep (0.3, 0.8, g) * 0.6);
        vec2 ctr = items[0].xy;
        vec2 d = p - ctr; float r = length (d); float a = atan (d.y, d.x);
        for (int i = 1; i < n; ++i)
        {
            float ang = items[i].x, L = items[i].y, w = items[i].w;
            float da = abs (mod (a - ang + 3.14159, 6.28318) - 3.14159);
            float width = w * pow (max (1.0 - r / L, 0.0), 0.8) + 0.01;
            float cone = exp (-pow (da / width, 2.0));
            float along = smoothstep (0.0, L, r);
            float inside = 1.0 - smoothstep (L * 0.92, L * 1.06, r);
            float inten = cone * inside * (0.15 + 0.85 * pow (along, 1.6));
            vec3 col = cols[i].rgb;
            c = mix (c, col, clamp (inten, 0.0, 1.0) * 0.9);
            c += col * 0.35 * exp (-length (p - (ctr + L * vec2 (cos (ang), sin (ang)))) / 9.0);
        }
        c = mix (c, vec3 (0.96, 0.95, 0.93), exp (-r * r / (95.0 * 95.0)) * 0.55);
    }
    else if (variant == 3)     // SCINTILLAE: peach blur and glowing bars
    {
        float r = length ((p - vec2 (600.0, 400.0)) * vec2 (1.0, 1.25));
        c = mix (vec3 (0.83, 0.58, 0.44), vec3 (0.95, 0.86, 0.80), smoothstep (150.0, 700.0, r));
        c = mix (c, vec3 (0.93, 0.45, 0.40), 0.35 * exp (-pow (length (p - vec2 (980.0, 300.0)) / 300.0, 2.0)));
        for (int i = 0; i < n; ++i)
        {
            float sd = sdBox (p - items[i].xy, items[i].zw);
            vec3 col = cols[i].rgb;
            float glow = exp (-max (sd, 0.0) / 13.0);
            c = mix (c, col, glow * 0.45 * cols[i].a);
            c = mix (c, min (col * 1.15, vec3 (1.0)), (1.0 - smoothstep (-0.8, 0.8, sd)) * cols[i].a);
        }
    }
    else                       // NOX IRIDIS: night, iridescent haze along the string
    {
        c = vec3 (0.018, 0.014, 0.03);
        for (int i = 0; i < n; ++i)
        {
            float d = length (p - items[i].xy);
            c += cols[i].rgb * exp (-d * d / (items[i].z * items[i].z)) * items[i].w;
        }
    }
    outColor = vec4 (c + grain, 1.0);
}
)";

// ------------------------------------------------------------------------------------------------ helpers
static float pitchClass (float hz) { float x = std::log2 (hz / 261.63f); return x - std::floor (x); }

static std::string roman (int v)
{
    if (v <= 0) return "N";
    std::string out;
    const int vals[] { 1000, 900, 500, 400, 100, 90, 50, 40, 10, 9, 5, 4, 1 };
    const char* syms[] { "M", "CM", "D", "CD", "C", "XC", "L", "XL", "X", "IX", "V", "IV", "I" };
    for (int i = 0; i < 13; ++i) while (v >= vals[i]) { out += syms[i]; v -= vals[i]; }
    return out;
}

ofFloatColor ofApp::hueOf (float hz, float sat, float bri, float a)
{
    return ofFloatColor::fromHsb (pitchClass (hz), sat, bri, a);
}

void ofApp::setup()
{
    ofSetFrameRate (60);
    ofSetVerticalSync (true);
    shader.setupShaderFromSource (GL_VERTEX_SHADER, vert);
    shader.setupShaderFromSource (GL_FRAGMENT_SHADER, frag);
    shader.bindDefaults();
    shader.linkProgram();
    const std::string serif = "/System/Library/Fonts/Supplemental/Hoefler Text.ttc";
    serifL.load (serif, 30, true, true); serifL.setLetterSpacing (1.08f);
    serifM.load (serif, 13, true, true);
    serifS.load (serif, 9, true, true);
    mono.load ("/System/Library/Fonts/Menlo.ttc", 8, true, true);
}

void ofApp::update() {}

void ofApp::text (const std::string& s, float x, float y, ofTrueTypeFont& f, ofFloatColor c, int align)
{
    const float w = f.stringWidth (s);
    const float xx = align == 1 ? x - w * 0.5f : align == 2 ? x - w : x;
    if (shadowText) { ofSetColor (ofFloatColor (0.12f, 0.06f, 0.10f, 0.45f * c.a)); f.drawString (s, xx + 0.8f, y + 1.0f); }
    ofSetColor (c);
    f.drawString (s, xx, y);
}

void ofApp::thickLine (const std::vector<glm::vec2>& pts, const std::vector<ofFloatColor>& cols, float width)
{
    if (pts.size() < 2) return;
    ofMesh m; m.setMode (OF_PRIMITIVE_TRIANGLE_STRIP);
    for (size_t i = 0; i < pts.size(); ++i)
    {
        const glm::vec2 a = pts[i > 0 ? i - 1 : i], b = pts[i + 1 < pts.size() ? i + 1 : i];
        glm::vec2 d = b - a; float l = glm::length (d); if (l < 1e-4f) d = { 1, 0 }; else d /= l;
        const glm::vec2 nrm { -d.y, d.x };
        const auto c = cols.size() == pts.size() ? cols[i] : cols.front();
        m.addVertex ({ pts[i] + nrm * width * 0.5f, 0 }); m.addColor (c);
        m.addVertex ({ pts[i] - nrm * width * 0.5f, 0 }); m.addColor (c);
    }
    m.draw();
}

// ------------------------------------------------------------------------------------------------ scene
void ofApp::background (int v, float t, float w, float h)
{
    std::vector<glm::vec4> it; std::vector<glm::vec4> co;
    const float sx = 600;
    if (v == 0)
    {
        it.push_back ({ sx, 222, 104, pitchClass (primaries[1] / primaries[0] * 261.63f) });
        it.push_back ({ sx, 334, 82, pitchClass (tones[0].hz) });
        it.push_back ({ sx, 446, 70, pitchClass (tones[1].hz) });
        it.push_back ({ sx, 552, 58, pitchClass (tones[2].hz) });
        it.push_back ({ sx, 676, 46, pitchClass (tones[3].hz) });
    }
    else if (v == 2)
    {
        it.push_back ({ sx, 600, 0, 0 }); co.push_back ({ 1, 1, 1, 1 });
        int k = 0;
        auto ray = [&] (float hz, float sal, float lenMul)
        {
            const float ang = -1.5708f + (float) k * 6.28318f / 14.0f + 0.12f * std::sin (t * 0.3f + (float) k);
            const float L = (70.0f + sal * 260.0f) * lenMul * (1.0f + 0.05f * std::sin (t * 0.8f + (float) k * 1.7f));
            it.push_back ({ ang, L, 0, 0.20f + sal * 0.30f });
            const auto c = hueOf (hz, 0.7f, 1.0f);
            co.push_back ({ c.r, c.g, c.b, 1 });
            ++k;
        };
        for (auto& tn : tones) { ray (tn.hz, tn.sal, 1.0f); ray (tn.hz * 2, tn.sal * 0.6f, 0.8f); }
        for (float f : primaries) ray (f, 0.25f, 0.6f);
    }
    else if (v == 3)
    {
        // ear tones as glowing bars along the string: height = log frequency
        auto yOf = [] (float hz) { return 690.0f - 520.0f * std::log2 (hz / 100.0f) / std::log2 (30.0f); };
        int k = 0;
        for (auto& tn : tones)
        {
            const float x = sx + (k % 2 ? 1 : -1) * (26.0f + 34.0f * (float) (k / 2)) + 8.0f * std::sin (t * 0.5f + (float) k);
            it.push_back ({ x, yOf (tn.hz), 5.5f, 9.0f + tn.sal * 26.0f });
            const auto c = hueOf (tn.hz, 0.85f, 1.0f);
            co.push_back ({ c.r, c.g, c.b, 1 });
            ++k;
        }
        for (size_t i = 0; i < primaries.size(); ++i)
        {
            it.push_back ({ sx + (float) i * 22.0f - 22.0f, yOf (primaries[i]), 4.0f, 22.0f });
            co.push_back ({ 1.0f, 0.97f, 0.88f, 1 });
        }
        // the ruler pointers glow too
        for (int side = 0; side < 2; ++side)
            for (int r = 0; r < 12; ++r)
            {
                const float val = 0.15f + 0.7f * (0.5f + 0.5f * std::sin ((float) r * 1.9f + (float) side * 3.0f));
                const float x = (side == 0 ? 50.0f : 850.0f) + 110 + val * 160;
                it.push_back ({ x, 168.0f + (float) r * 40.0f - 4.0f, 2.5f, 7.0f });
                const auto c = ofFloatColor::fromHsb ((float) (r + side * 12) / 24.0f, 0.8f, 1.0f);
                co.push_back ({ c.r, c.g, c.b, 0.95f });
            }
    }
    else if (v == 4)
    {
        for (int i = 0; i < 9; ++i)
        {
            const float y = 150.0f + (float) i * 62.0f;
            const auto c = ofFloatColor::fromHsb (std::fmod ((float) i / 9.0f + t * 0.01f, 1.0f), 0.8f, 1.0f);
            it.push_back ({ 600.0f + 30.0f * std::sin (t * 0.2f + (float) i), y, 140.0f, 0.10f });
            co.push_back ({ c.r, c.g, c.b, 1 });
        }
        for (auto& tn : tones)
        {
            const auto c = hueOf (tn.hz, 0.8f, 1.0f);
            it.push_back ({ 600.0f + 60.0f * std::cos (pitchClass (tn.hz) * 6.28f), 676.0f + 30.0f * std::sin (pitchClass (tn.hz) * 6.28f), 40.0f + tn.sal * 50.0f, 0.22f });
            co.push_back ({ c.r, c.g, c.b, 1 });
        }
    }
    if (co.size() < it.size()) co.resize (it.size(), { 1, 1, 1, 1 });
    shader.begin();
    shader.setUniform1f ("time", t);
    shader.setUniform1i ("variant", v);
    shader.setUniform1i ("n", (int) it.size());
    if (! it.empty())
    {
        shader.setUniform4fv ("items", &it[0].x, (int) it.size());
        shader.setUniform4fv ("cols", &co[0].x, (int) co.size());
    }
    ofDrawRectangle (0, 0, w, h);
    shader.end();
}

void ofApp::ribbons (float t)
{
    // FASCIAE: walls extruded from wavy plan curves, shaded by their own turning (after Lieberman's ribbons)
    struct R { float y, amp, wav, hue, h, ph; };
    const std::vector<R> rs { { 236, 34, 0.9f, 0.62f, 96, 0.0f }, { 342, 30, 1.3f, 0.90f, 92, 1.3f }, { 448, 28, 1.8f, 0.10f, 90, 2.1f }, { 552, 26, 2.4f, 0.38f, 84, 3.4f } };
    for (const auto& r : rs)
    {
        ofMesh m; m.setMode (OF_PRIMITIVE_TRIANGLE_STRIP);
        std::vector<glm::vec2> edge; std::vector<ofFloatColor> ec;
        const int N = 220;
        for (int i = 0; i <= N; ++i)
        {
            const float u = (float) i / N;
            const float x = 388.0f + u * 424.0f;
            const float ph = u * 6.28318f * r.wav + t * 0.5f + r.ph;
            const float z = std::sin (ph) + 0.35f * std::sin (ph * 2.1f - t * 0.3f);
            const float dz = std::cos (ph) + 0.735f * std::cos (ph * 2.1f - t * 0.3f);
            const float y = r.y - r.amp * z;
            const float ang = std::atan (dz * 1.4f);
            const float light = 0.62f + 0.38f * std::cos (ang * 2.2f + 0.6f);
            const float hue = std::fmod (r.hue + 0.18f * std::sin (ang) + u * 0.32f + t * 0.008f + 1.0f, 1.0f);
            ofFloatColor top = ofFloatColor::fromHsb (hue, 0.62f, std::min (1.0f, light));
            ofFloatColor bot = ofFloatColor::fromHsb (std::fmod (hue + 0.12f, 1.0f), 0.5f, light * (dz > 0 ? 0.62f : 0.95f));
            bot.a = 0.92f;
            m.addVertex ({ x, y, 0 }); m.addColor (top);
            m.addVertex ({ x, y + r.h, 0 }); m.addColor (bot);
            edge.push_back ({ x, y }); ec.push_back (ofFloatColor::fromHsb (hue, 0.7f, 0.45f, 0.8f));
        }
        m.draw();
        thickLine (edge, ec, 1.0f);
    }
}

void ofApp::rulers (int v, float t, ofFloatColor ink, ofFloatColor faint)
{
    static const char* L[] { "MODVS", "CLAVIS", "QVADRATICA", "CVBICA", "TERTIA", "PRIMVS", "SECVNDVS", "LIBRA", "DISPERSIO", "TVRBA", "ERRANS", "TREMOR" };
    static const char* Rn[] { "DVX", "PHANTASMA", "PVLSVS", "SONDA", "VELVM", "ORTVS", "OCCASVS", "CAVERNA", "NEBVLA", "SOMNIVM", "NOX", "VOX" };
    static const int LV[] { 1, 2, 300, 900, 450, 1200, 1500, 0, 35, 1, 0, 0 };
    static const int RV[] { 0, 0, 100, 30, 0, 300, 1200, 15, 0, 60, 120, 6 };
    for (int side = 0; side < 2; ++side)
    {
        const float x0 = side == 0 ? 50.0f : 850.0f;
        text (side == 0 ? "MACROCOSMVS  \xC2\xB7  AER" : "MICROCOSMVS  \xC2\xB7  MENS", x0, 130, serifM, ink);
        ofSetColor (ink); ofDrawLine (x0, 138, x0 + 300, 138);
        for (int r = 0; r < 12; ++r)
        {
            const float y = 168.0f + (float) r * 40.0f;
            text (side == 0 ? L[r] : Rn[r], x0, y, serifM, ink);
            ofSetColor (faint);
            ofDrawLine (x0 + 110, y - 4, x0 + 270, y - 4);
            for (int k = 0; k <= 16; ++k) ofDrawLine (x0 + 110 + k * 10, y - 4, x0 + 110 + k * 10, y - (k % 4 == 0 ? 9 : 6));
            const float val = 0.15f + 0.7f * (0.5f + 0.5f * std::sin ((float) r * 1.9f + (float) side * 3.0f));
            const float xx = x0 + 110 + val * 160;
            const auto c = ofFloatColor::fromHsb ((float) (r + side * 12) / 24.0f, 0.8f, v == 0 ? 0.85f : 1.0f);
            if (v != 3)
            {
                ofSetColor (c);
                ofDrawTriangle (xx, y - 6, xx - 4.5f, y + 3, xx + 4.5f, y + 3);
            }
            const int val0 = side == 0 ? LV[r] : RV[r];
            text (r < 2 && side == 0 ? (r == 0 ? "I" : "QDT") : roman (val0), x0 + 300, y, serifS, faint, 2);
        }
    }
}

void ofApp::overlay (int v, float t)
{
    const bool dark = v == 2 || v == 4;
    ofFloatColor ink = v == 0 ? ofFloatColor (0.28f, 0.12f, 0.22f) : v == 1 ? ofFloatColor (0.16f, 0.15f, 0.17f) : v == 3 ? ofFloatColor (0.36f, 0.12f, 0.1f) : ofFloatColor (0.96f, 0.93f, 0.86f);
    ofFloatColor faint = ink; faint.a = dark ? 0.7f : 0.5f;
    shadowText = v == 2;
    const float sx = 600;

    text ("MONOCHORDVM   AVRIS   INTERNAE", sx, 66, serifL, ink, 1);
    text ("in quo toni differentiales, qui in aere non sunt, ab aure ipsa generantur", sx, 90, serifS, faint, 1);

    // the string
    if (v == 4)
    {
        std::vector<glm::vec2> p; std::vector<ofFloatColor> c;
        for (int i = 0; i <= 100; ++i) { const float y = 128 + i * 5.2f; p.push_back ({ sx + 1.2f * std::sin (y * 0.08f + t * 9.0f), y }); c.push_back (ofFloatColor::fromHsb (std::fmod (i / 100.0f + t * 0.05f, 1.0f), 0.7f, 1.0f)); }
        ofEnableBlendMode (OF_BLENDMODE_ADD);
        for (auto& cc : c) cc.a = 0.25f;
        thickLine (p, c, 6);
        for (auto& cc : c) cc.a = 1.0f;
        thickLine (p, c, 1.4f);
        ofEnableBlendMode (OF_BLENDMODE_ALPHA);
    }
    else if (v != 1)
    {
        ofSetColor (ink); ofDrawLine (sx, 128, sx, 650);
    }
    else { ofSetColor (ink); ofDrawLine (sx, 128, sx, 210); }

    // spheres and their legends
    struct Sp { float y, r; std::string a, b, c; float hz; };
    const std::vector<Sp> sps { { 222, 132, "f2 : f1", "5 : 4", "SESQVIQVARTA", 0 }, { 334, 114, "f2 - f1", "CCC", "DIFFERENTIA QVADRATICA", tones[0].hz },
                                { 446, 96, "2f1 - f2", "CM", "DIFFERENTIA CVBICA", tones[1].hz }, { 552, 78, "f1 + f2 - f3", "CDL", "TERTIA", tones[2].hz } };
    for (size_t i = 0; i < sps.size(); ++i)
    {
        const auto& s = sps[i];
        const auto hc = i == 0 ? ofFloatColor (ink) : hueOf (s.hz, 0.8f, dark ? 1.0f : 0.75f);
        if (v == 2 || v == 4)
        {
            std::vector<glm::vec2> p; std::vector<ofFloatColor> c;
            for (int k = 0; k <= 120; ++k)
            {
                const float a = 3.14159f * (0.08f + 0.84f * k / 120.0f);
                p.push_back ({ sx + s.r * std::cos (a), s.y + s.r * std::sin (a) });
                c.push_back (ofFloatColor::fromHsb (std::fmod (k / 120.0f + i * 0.21f + t * 0.02f, 1.0f), 0.65f, 1.0f, v == 2 ? 0.75f : 0.95f));
            }
            thickLine (p, c, 1.3f);
        }
        else if (v == 0 || v == 3)
        {
            ofNoFill(); ofSetColor (faint); ofSetCircleResolution (120);
            ofPolyline pl; pl.arc ({ sx, s.y, 0 }, s.r, s.r, 15, 165, 100); pl.draw();
            ofFill();
        }
        if (v != 1)
        {
            ofSetColor (hc); ofDrawCircle (sx, s.y, 3);
        }
        text (s.a, sx - s.r - 12, s.y + 5, serifM, ink, 2);
        text (s.b, sx + s.r + 12, s.y + 5, serifM, i == 0 ? ink : hc, 0);
        text (s.c, sx + s.r + 12, s.y + 19, serifS, faint, 0);
    }

    // the ear at the foot of the string
    if (v != 2 && v != 3)
    {
        std::vector<glm::vec2> p; std::vector<ofFloatColor> c;
        for (int i = 0; i < 600; ++i)
        {
            const float tt = i / 599.0f * 3.2f * 6.28318f;
            const float r = 70.0f * std::exp (-0.085f * tt);
            p.push_back ({ sx + r * std::cos (tt + t * 0.1f) * 1.15f, 690 + r * std::sin (tt + t * 0.1f) * 0.55f });
            c.push_back (ofFloatColor::fromHsb (std::fmod (i / 600.0f * 1.5f + t * 0.03f, 1.0f), v == 1 ? 0.55f : 0.7f, v == 1 ? 0.8f : 1.0f));
        }
        if (v == 4) { ofEnableBlendMode (OF_BLENDMODE_ADD); for (auto& cc : c) cc.a = 0.3f; thickLine (p, c, 5); ofEnableBlendMode (OF_BLENDMODE_ALPHA); for (auto& cc : c) cc.a = 1; }
        thickLine (p, c, v == 1 ? 3.0f : 1.4f);
    }
    text ("COCHLEA", sx - 100, 696, serifM, ink, 2);
    text ("AVRIS  INTERNA", sx + 100, 696, serifM, ink, 0);

    rulers (v, t, ink, faint);

    // somnium wheel
    const float wx = 1080, wy = 690;
    std::vector<glm::vec2> p; std::vector<ofFloatColor> c;
    for (int k = 0; k <= 120; ++k) { const float a = k / 120.0f * 6.28318f; p.push_back ({ wx + 46 * std::cos (a), wy + 46 * std::sin (a) }); c.push_back (ofFloatColor::fromHsb (k / 120.0f, 0.7f, dark ? 1.0f : 0.85f)); }
    thickLine (p, c, 2.0f);
    static const char* st[] { "VIGILIA", "SOMNIVM", "I", "II", "III" };
    for (int k = 0; k < 5; ++k)
    {
        const float a = -1.5708f + k * 6.28318f / 5.0f;
        text (st[k], wx + 66 * std::cos (a), wy + 66 * std::sin (a) + 4, serifS, k == 1 ? hueOf (900, 0.8f, dark ? 1.0f : 0.7f) : ink, 1);
    }
    const float ha = t * 0.25f;
    ofSetColor (ink); ofDrawLine (wx, wy, wx + 40 * std::cos (ha), wy + 40 * std::sin (ha));
    text ("Ex A. Chechile, MMXX", 120, 742, serifS, faint);
    static const char* names[] { "I  \xC2\xB7  LVMEN", "II  \xC2\xB7  FASCIAE", "III  \xC2\xB7  STELLA", "IV  \xC2\xB7  SCINTILLAE", "V  \xC2\xB7  NOX IRIDIS" };
    text (names[v], 600, 764, serifS, faint, 1);
}

void ofApp::drawScene (int v, float t, float w, float h)
{
    ofEnableAlphaBlending();
    background (v, t, w, h);
    if (v == 1) ribbons (t);
    overlay (v, t);
}

// ------------------------------------------------------------------------------------------------ app
void ofApp::saveStill (int v, float t, const std::string& path)
{
    ofFbo fbo; ofFboSettings s; s.width = 2400; s.height = 1560; s.internalformat = GL_RGBA; s.numSamples = 8;
    fbo.allocate (s);
    fbo.begin();
    ofClear (0, 0, 0, 255);
    ofPushMatrix(); ofScale (2.0f, 2.0f);
    drawScene (v, t, 1200, 780);
    ofPopMatrix();
    fbo.end();
    ofPixels px; fbo.readToPixels (px);
    ofSaveImage (px, path);
}

void ofApp::draw()
{
    if (! exportDir.empty())
    {
        for (int v = 0; v < 5; ++v) saveStill (v, 12.0f + v * 3.0f, exportDir + "/B" + ofToString (v + 1) + ".png");
        ofExit (0);
        return;
    }
    const float t = paused ? tPaused : ofGetElapsedTimef();
    ofPushMatrix();
    const float sc = std::min (ofGetWidth() / 1200.0f, ofGetHeight() / 780.0f);
    ofScale (sc, sc);
    drawScene (variant, t, 1200, 780);
    ofPopMatrix();
}

void ofApp::keyPressed (int key)
{
    if (key >= '1' && key <= '5') variant = key - '1';
    if (key == ' ') { paused = ! paused; tPaused = ofGetElapsedTimef(); }
    if (key == 's') saveStill (variant, ofGetElapsedTimef(), ofToDataPath ("B" + ofToString (variant + 1) + "-" + ofGetTimestampString() + ".png"));
}
