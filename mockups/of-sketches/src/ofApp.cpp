#include "ofApp.h"

// ================================================================================================ shader
static const char* vert = R"(#version 150
uniform mat4 modelViewProjectionMatrix;
in vec4 position;
out vec2 vPos;
void main() { vPos = position.xy; gl_Position = modelViewProjectionMatrix * position; }
)";

// One pass draws all three worlds and mixes them by w: x = Lumen, y = Stella, z = Scintillae.
static const char* frag = R"(#version 150
in vec2 vPos;
out vec4 outColor;
uniform float time;
uniform vec3 w;
uniform float dark;
uniform int nDiscs; uniform vec4 discs[8]; uniform vec4 discsB[8];     // x y R hue | spin segments core soft
uniform vec2 starC; uniform int nRays; uniform vec4 rays[28]; uniform vec4 rayCols[28];   // ang L - width
uniform int nBars; uniform vec4 bars[64]; uniform vec4 barCols[64];    // x y halfW halfH | rgb alpha

vec3 hsv (float h, float s, float v) { vec3 k = clamp (abs (mod (h * 6.0 + vec3 (0.0, 4.0, 2.0), 6.0) - 3.0) - 1.0, 0.0, 1.0); return v * mix (vec3 (1.0), k, s); }
float hash (vec2 p) { return fract (sin (dot (p, vec2 (12.9898, 78.233))) * 43758.5453); }
float sdBox (vec2 p, vec2 b) { vec2 d = abs (p) - b; return length (max (d, 0.0)) + min (max (d.x, d.y), 0.0); }

vec3 lumenBg (vec2 p)
{
    vec3 c = mix (vec3 (0.985, 0.94, 0.90), vec3 (0.022, 0.018, 0.042), dark);
    vec2 bp[5] = vec2[5] (vec2 (150.0, 120.0), vec2 (1080.0, 160.0), vec2 (240.0, 700.0), vec2 (980.0, 660.0), vec2 (600.0, 380.0));
    vec3 bc[5] = vec3[5] (vec3 (0.98, 0.70, 0.78), vec3 (0.62, 0.86, 0.90), vec3 (0.99, 0.84, 0.62), vec3 (0.80, 0.74, 0.98), vec3 (1.0, 0.9, 0.85));
    vec3 bd[5] = vec3[5] (vec3 (0.30, 0.05, 0.22), vec3 (0.02, 0.18, 0.26), vec3 (0.22, 0.10, 0.02), vec3 (0.12, 0.06, 0.30), vec3 (0.10, 0.04, 0.12));
    for (int i = 0; i < 5; ++i)
    {
        vec2 q = bp[i] + 90.0 * vec2 (sin (time * 0.11 + float (i) * 1.3), cos (time * 0.09 + float (i) * 2.0));
        float d = length (p - q);
        c = mix (c, mix (bc[i], bd[i], dark), 0.6 * exp (-d * d / (340.0 * 340.0)));
    }
    return c;
}

vec3 stellaBg (vec2 p)
{
    float g = clamp (p.x / 1200.0 * 0.8 + p.y / 780.0 * 0.2 + 0.08 * sin (time * 0.07 + p.y * 0.004), 0.0, 1.0);
    vec3 c = mix (vec3 (0.86, 0.55, 0.47), vec3 (0.07, 0.38, 0.52), smoothstep (0.12, 0.95, g));
    return mix (c, vec3 (0.25, 0.62, 0.42), smoothstep (480.0, 780.0, p.y) * smoothstep (0.3, 0.8, g) * 0.6);
}

vec3 scintBg (vec2 p)
{
    vec2 o = vec2 (600.0 + 60.0 * sin (time * 0.05), 400.0 + 40.0 * cos (time * 0.07));
    float r = length ((p - o) * vec2 (1.0, 1.25));
    vec3 c = mix (vec3 (0.83, 0.58, 0.44), vec3 (0.95, 0.86, 0.80), smoothstep (150.0, 720.0, r));
    return mix (c, vec3 (0.93, 0.45, 0.40), 0.35 * exp (-pow (length (p - vec2 (980.0 - 120.0 * sin (time * 0.04), 300.0)) / 300.0, 2.0)));
}

void main()
{
    vec2 p = vPos;
    vec3 c = w.x * lumenBg (p) + w.y * stellaBg (p) + w.z * scintBg (p);

    // the circles along the centre (always)
    for (int i = 0; i < nDiscs; ++i)
    {
        vec2 d = p - discs[i].xy; float r = length (d), R = discs[i].z;
        float ang = atan (d.y, d.x) / 6.28318 + 0.5 + discsB[i].x;
        vec3 con = hsv (ang + discs[i].w, 0.72, 0.98);
        float sg = floor (discsB[i].y), sf = fract (discsB[i].y);
        float pat = mix (sin (ang * 6.28318 * sg + discs[i].w * 9.0), sin (ang * 6.28318 * (sg + 1.0) + discs[i].w * 9.0), sf);
        con *= 0.70 + 0.30 * pat;
        con = mix (con, vec3 (1.0, 0.97, 0.92), exp (-r * r / (R * R * discsB[i].z)) * 0.8);
        float edge = 1.0 - smoothstep (R * (1.0 - discsB[i].w), R * (1.0 + discsB[i].w), r);
        c = mix (c, con, edge * 0.9);
        c += con * 0.30 * dark * exp (-max (r - R * 0.85, 0.0) / (R * 0.45)) * (1.0 - edge);   // glow into the night
    }

    // the star of cones (Stella)
    if (w.y > 0.002)
    {
        vec2 d = p - starC; float r = length (d); float a = atan (d.y, d.x);
        for (int i = 0; i < nRays; ++i)
        {
            float ang = rays[i].x, L = rays[i].y, wd = rays[i].w;
            float da = abs (mod (a - ang + 3.14159, 6.28318) - 3.14159);
            float width = wd * pow (max (1.0 - r / L, 0.0), 0.8) + 0.01;
            float cone = exp (-pow (da / width, 2.0));
            float inside = 1.0 - smoothstep (L * 0.9, L * 1.08, r);
            float inten = cone * inside * (0.15 + 0.85 * pow (smoothstep (0.0, L, r), 1.6));
            c = mix (c, rayCols[i].rgb, clamp (inten, 0.0, 1.0) * 0.9 * w.y);
            c += rayCols[i].rgb * 0.3 * w.y * exp (-length (p - (starC + L * vec2 (cos (ang), sin (ang)))) / 10.0);
        }
        c = mix (c, vec3 (0.96, 0.95, 0.93), exp (-r * r / (95.0 * 95.0)) * 0.5 * w.y);
    }

    // glowing bars (Scintillae)
    for (int i = 0; i < nBars; ++i)
    {
        float a = barCols[i].a;
        if (a < 0.003) continue;
        float sd = sdBox (p - bars[i].xy, bars[i].zw);
        vec3 col = barCols[i].rgb;
        c = mix (c, col, exp (-max (sd, 0.0) / 13.0) * 0.45 * a);
        c = mix (c, min (col * 1.15, vec3 (1.0)), (1.0 - smoothstep (-0.8, 0.8, sd)) * a);
    }

    c += (hash (p * 1.7 + fract (time)) - 0.5) * 0.03;
    outColor = vec4 (c, 1.0);
}
)";

// light pipeline: separable blur and the rainbow-light composite
static const char* vertTex = R"(#version 150
uniform mat4 modelViewProjectionMatrix;
in vec4 position;
in vec2 texcoord;
out vec2 uv;
out vec2 vPos;
void main() { uv = texcoord; vPos = position.xy; gl_Position = modelViewProjectionMatrix * position; }
)";

static const char* fragBlur = R"(#version 150
uniform sampler2D tex0;
uniform vec2 dir;
in vec2 uv;
out vec4 outColor;
void main()
{
    const float wts[7] = float[7] (0.1964825501511404, 0.2969069646728344 * 0.5, 0.2969069646728344 * 0.5, 0.09447039785044732 * 0.5, 0.09447039785044732 * 0.5, 0.010381362401148057 * 0.5, 0.010381362401148057 * 0.5);
    vec4 c = texture (tex0, uv) * 0.1964825501511404;
    c += (texture (tex0, uv + dir * 1.411764705882353) + texture (tex0, uv - dir * 1.411764705882353)) * 0.2969069646728344;
    c += (texture (tex0, uv + dir * 3.2941176470588234) + texture (tex0, uv - dir * 3.2941176470588234)) * 0.09447039785044732;
    c += (texture (tex0, uv + dir * 5.176470588235294) + texture (tex0, uv - dir * 5.176470588235294)) * 0.010381362401148057;
    outColor = c;
}
)";

static const char* fragComp = R"(#version 150
uniform sampler2D tex0;   // ink
uniform sampler2D g1;     // narrow halo
uniform sampler2D g2;     // wide halo
uniform float time;
in vec2 uv;
in vec2 vPos;
out vec4 outColor;
vec3 hsv (float h, float s, float v) { vec3 k = clamp (abs (mod (h * 6.0 + vec3 (0.0, 4.0, 2.0), 6.0) - 3.0) - 1.0, 0.0, 1.0); return v * mix (vec3 (1.0), k, s); }
float lum (vec3 c) { return max (c.r, max (c.g, c.b)); }
vec3 field (vec2 p)
{
    vec2 d = p - vec2 (600.0, 400.0);
    float h = atan (d.y, d.x) / 6.28318 * 0.6 + p.x * 0.0011 + p.y * 0.0013 + 0.10 * sin (p.y * 0.006 + time * 0.21) + 0.07 * sin (p.x * 0.005 - time * 0.13) + time * 0.02;
    return hsv (fract (h), 0.62, 1.0);
}
void main()
{
    vec4 a = texture (tex0, uv), b = texture (g1, uv), c = texture (g2, uv);
    vec3 f = field (vPos);
    float pulse = 0.82 + 0.18 * sin (time * 0.7 + vPos.y * 0.012 + vPos.x * 0.004);
    float la = lum (a.rgb);
    vec3 core = mix (a.rgb, f * la, 0.55) + vec3 (0.10) * la;            // light, tinted by the flowing field
    vec3 glow = mix (b.rgb, f * lum (b.rgb), 0.7) * 0.9 * pulse + f * lum (c.rgb) * 0.85 * pulse;
    outColor = vec4 (core + glow, 1.0);
}
)";

// ================================================================================================ helpers
static float pitchClass (float hz) { float x = std::log2 (hz / 261.63f); return x - std::floor (x); }
static float ease (float x) { x = ofClamp (x, 0, 1); return x * x * (3 - 2 * x); }

static std::string roman (int v)
{
    if (v <= 0) return "N";
    std::string out;
    const int vals[] { 1000, 900, 500, 400, 100, 90, 50, 40, 10, 9, 5, 4, 1 };
    const char* syms[] { "M", "CM", "D", "CD", "C", "XC", "L", "XL", "X", "IX", "V", "IV", "I" };
    for (int i = 0; i < 13; ++i) while (v >= vals[i]) { out += syms[i]; v -= vals[i]; }
    return out;
}

static const char* styleNames[] { "REGVLA", "ORBIS", "LVMEN", "RADIVS", "SCINTILLA", "CHORDA", "IRIS", "AESTVS" };
static const char* styleNotes[] {
    "engraved ruler, a pointer",
    "a rainbow disc that turns, its ring fills",
    "a glowing rainbow pill, a pearl at the end",
    "a cone of light that grows from the label",
    "a single glowing bar riding the track",
    "a plucked string, the bead is the value",
    "an aperture of rings opening",
    "a tide filling the track, its surface moving" };

static const char* glyphNames[] { "GVTTA", "SPIRA", "FLOS", "VNDA", "NODVS", "ORBITA", "FASCES", "MOIRE" };
static const char* glyphNotes[] {
    "a drop of light that swells and trembles",
    "a spiral that winds tighter as it grows",
    "petals of light opening",
    "rings whose wobble grows with the value",
    "a Lissajous knot; the value is its ratio",
    "a comet on a widening orbit",
    "a bundle of hairlines that bends",
    "two sets of rings sliding apart into moire" };

ofFloatColor ofApp::hueOf (float hz, float sat, float bri, float a) { return ofFloatColor::fromHsb (pitchClass (hz), sat, bri, a); }

void ofApp::setup()
{
    ofDisableArbTex();
    ofSetFrameRate (60);
    ofSetVerticalSync (true);
    shader.setupShaderFromSource (GL_VERTEX_SHADER, vert);
    shader.setupShaderFromSource (GL_FRAGMENT_SHADER, frag);
    shader.bindDefaults();
    shader.linkProgram();
    blurSh.setupShaderFromSource (GL_VERTEX_SHADER, vertTex); blurSh.setupShaderFromSource (GL_FRAGMENT_SHADER, fragBlur); blurSh.bindDefaults(); blurSh.linkProgram();
    compSh.setupShaderFromSource (GL_VERTEX_SHADER, vertTex); compSh.setupShaderFromSource (GL_FRAGMENT_SHADER, fragComp); compSh.bindDefaults(); compSh.linkProgram();
    const std::string serif = "/System/Library/Fonts/Supplemental/Hoefler Text.ttc";
    serifL.load (serif, 30, true, true); serifL.setLetterSpacing (1.08f);
    serifM.load (serif, 13, true, true);
    serifS.load (serif, 9, true, true);
    serifXS.load (serif, 8, true, true);
}

void ofApp::text (const std::string& s, float x, float y, ofTrueTypeFont& f, ofFloatColor c, int align)
{
    const float wd = f.stringWidth (s);
    const float xx = align == 1 ? x - wd * 0.5f : align == 2 ? x - wd : x;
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

void ofApp::glowCircle (float x, float y, float r, ofFloatColor c, int layers)
{
    ofSetCircleResolution (48);
    for (int k = layers; k >= 1; --k)
    {
        auto cc = c; cc.a = c.a * 0.10f;
        ofSetColor (cc);
        ofDrawCircle (x, y, r * (1.0f + 0.55f * (float) k));
    }
    ofSetColor (c); ofDrawCircle (x, y, r);
}

// ================================================================================================ sliders
// value 0..1, hue 0..1. Eight designs; all of them breathe a little on their own.
void ofApp::slider (int style, float x, float y, float wd, float v, float hue, float t, ofFloatColor ink, ofFloatColor faint, int seed)
{
    const float cy = y - 4;
    auto rainbow = [&] (float u, float a = 1.0f, float bri = 1.0f) { return ofFloatColor::fromHsb (std::fmod (hue + u * 0.35f + 1.0f, 1.0f), 0.75f, bri, a); };
    const float breathe = 0.5f + 0.5f * std::sin (t * 1.1f + seed * 0.9f);
    switch (style)
    {
        case 0:   // REGVLA
        {
            ofSetColor (faint); ofDrawLine (x, cy, x + wd, cy);
            for (int k = 0; k <= 16; ++k) ofDrawLine (x + k * wd / 16, cy, x + k * wd / 16, cy - (k % 4 == 0 ? 5 : 2.5f));
            const float xx = x + v * wd;
            ofSetColor (rainbow (0)); ofDrawTriangle (xx, cy - 2, xx - 4.5f, cy + 7, xx + 4.5f, cy + 7);
            break;
        }
        case 1:   // ORBIS: conic disc turning with value, ring fill around it, sitting on a hairline
        {
            ofSetColor (faint); ofDrawLine (x, cy, x + wd - 26, cy);
            const float ox = x + wd - 10, r = 9 + 0.8f * breathe;
            ofMesh fan; fan.setMode (OF_PRIMITIVE_TRIANGLE_FAN);
            fan.addVertex ({ ox, cy, 0 }); fan.addColor (ofFloatColor (1, 0.97f, 0.93f));
            for (int k = 0; k <= 48; ++k)
            {
                const float a = k / 48.0f * TWO_PI;
                fan.addVertex ({ ox + r * std::cos (a), cy + r * std::sin (a), 0 });
                fan.addColor (ofFloatColor::fromHsb (std::fmod (k / 48.0f + v + t * 0.03f, 1.0f), 0.72f, 0.98f));
            }
            fan.draw();
            std::vector<glm::vec2> arc; std::vector<ofFloatColor> ac;
            for (int k = 0; k <= 60; ++k)
            {
                const float u = k / 60.0f * v;
                const float a = -HALF_PI + u * TWO_PI;
                arc.push_back ({ ox + (r + 4) * std::cos (a), cy + (r + 4) * std::sin (a) });
                ac.push_back (rainbow (u));
            }
            if (v > 0.01f) thickLine (arc, ac, 1.6f);
            ofSetColor (rainbow (v)); ofDrawCircle (x + v * (wd - 26), cy, 1.8f);
            break;
        }
        case 2:   // LVMEN: glowing rainbow pill
        {
            ofSetColor (faint.r, faint.g, faint.b, faint.a * 0.5f);
            ofDrawRectRounded (x, cy - 3, wd, 6, 3);
            const float xx = x + v * wd;
            for (int k = 4; k >= 0; --k)
            {
                ofMesh m; m.setMode (OF_PRIMITIVE_TRIANGLE_STRIP);
                const float h = 3.0f + k * 2.2f, a = k == 0 ? 1.0f : 0.09f;
                for (int i = 0; i <= 30; ++i)
                {
                    const float u = i / 30.0f, px = x + u * (xx - x);
                    m.addVertex ({ px, cy - h, 0 }); m.addColor (rainbow (u * v, a));
                    m.addVertex ({ px, cy + h, 0 }); m.addColor (rainbow (u * v, a));
                }
                m.draw();
            }
            glowCircle (xx, cy, 4.5f + breathe * 0.6f, ofFloatColor (1, 0.98f, 0.94f, 1), 4);
            break;
        }
        case 3:   // RADIVS: cone of light growing from the start of the track
        {
            const float L = 8 + v * wd;
            for (int k = 0; k < 24; ++k)
            {
                const float u0 = k / 24.0f, u1 = (k + 1) / 24.0f;
                ofMesh m; m.setMode (OF_PRIMITIVE_TRIANGLES);
                const float spread = 7.0f + 1.5f * breathe;
                auto P = [&] (float u, float s) { return glm::vec3 (x + u * L, cy + s * spread * u, 0); };
                const auto c0 = rainbow (u0 * v, 0.15f + 0.85f * u0 * u0), c1 = rainbow (u1 * v, 0.15f + 0.85f * u1 * u1);
                m.addVertex (P (u0, -1)); m.addColor (c0); m.addVertex (P (u1, -1)); m.addColor (c1); m.addVertex (P (u1, 1)); m.addColor (c1);
                m.addVertex (P (u0, -1)); m.addColor (c0); m.addVertex (P (u1, 1)); m.addColor (c1); m.addVertex (P (u0, 1)); m.addColor (c0);
                m.draw();
            }
            glowCircle (x + L, cy, 2.2f, rainbow (v), 5);
            ofSetColor (faint.r, faint.g, faint.b, faint.a * 0.4f); ofDrawLine (x + L, cy, x + wd, cy);
            break;
        }
        case 4:   // SCINTILLA: a glowing bar riding the track, ghost bars as ticks
        {
            for (int k = 0; k <= 12; ++k)
            {
                ofSetColor (faint.r, faint.g, faint.b, faint.a * 0.45f);
                ofDrawRectangle (x + k * wd / 12 - 0.6f, cy - 3, 1.2f, 6);
            }
            const float xx = x + v * wd, hh = 8 + 2 * breathe;
            const auto c = rainbow (0);
            for (int k = 6; k >= 1; --k) { auto cc = c; cc.a = 0.09f; ofSetColor (cc); ofDrawRectRounded (xx - 2.5f - k * 2.2f, cy - hh - k * 2.2f, 5 + k * 4.4f, 2 * hh + k * 4.4f, 3 + k * 2); }
            ofSetColor (c); ofDrawRectangle (xx - 2.5f, cy - hh, 5, 2 * hh);
            break;
        }
        case 5:   // CHORDA: a plucked string, bead at the value
        {
            std::vector<glm::vec2> p; std::vector<ofFloatColor> cs;
            const float bx = x + v * wd;
            for (int i = 0; i <= 80; ++i)
            {
                const float u = i / 80.0f, px = x + u * wd;
                const float env = px < bx ? (px - x) / std::max (1.0f, bx - x) : (x + wd - px) / std::max (1.0f, x + wd - bx);
                const float yy = cy + 3.0f * env * std::sin (t * (9.0f + seed) + u * 3.0f) * (0.4f + 0.6f * breathe);
                p.push_back ({ px, yy }); cs.push_back (rainbow (u, 0.9f, 0.9f));
            }
            thickLine (p, cs, 1.2f);
            glowCircle (bx, cy, 3.5f, rainbow (v), 4);
            ofSetColor (faint); ofDrawCircle (x, cy, 1.5f); ofDrawCircle (x + wd, cy, 1.5f);
            break;
        }
        case 6:   // IRIS: rings opening at the end of the track
        {
            const float ox = x + wd - 12;
            ofSetColor (faint.r, faint.g, faint.b, faint.a * 0.5f); ofDrawLine (x, cy, ox - 14, cy);
            const int rings = 7;
            for (int k = 0; k < rings; ++k)
            {
                const float u = (k + 1) / (float) rings;
                const bool on = u <= v + 0.001f;
                std::vector<glm::vec2> p; std::vector<ofFloatColor> cs;
                const float r = 2.0f + u * 13.0f * (0.92f + 0.08f * breathe);
                for (int i = 0; i <= 40; ++i) { const float a = i / 40.0f * TWO_PI; p.push_back ({ ox + r * std::cos (a), cy + r * std::sin (a) }); cs.push_back (on ? rainbow (u, 0.95f) : ofFloatColor (faint.r, faint.g, faint.b, faint.a * 0.6f)); }
                thickLine (p, cs, on ? 1.4f : 0.7f);
            }
            ofSetColor (rainbow (v)); ofDrawCircle (x + v * (ox - 14 - x), cy, 2);
            break;
        }
        default:  // AESTVS: tide fill with a moving surface
        {
            const float xx = x + v * wd;
            ofMesh m; m.setMode (OF_PRIMITIVE_TRIANGLE_STRIP);
            for (int i = 0; i <= 50; ++i)
            {
                const float u = i / 50.0f, px = x + u * (xx - x);
                const float top = cy - 5 - 2.2f * std::sin (u * 9.0f - t * 2.2f + seed) * (0.6f + 0.4f * breathe);
                m.addVertex ({ px, top, 0 }); m.addColor (rainbow (u * v, 0.95f));
                m.addVertex ({ px, cy + 5, 0 }); m.addColor (rainbow (u * v + 0.2f, 0.25f));
            }
            m.draw();
            ofSetColor (faint.r, faint.g, faint.b, faint.a * 0.6f); ofDrawLine (xx, cy + 5, x + wd, cy + 5);
            ofSetColor (faint.r, faint.g, faint.b, faint.a * 0.3f); ofDrawLine (x, cy + 5, xx, cy + 5);
            break;
        }
    }
}

// ================================================================================================ scene
glm::vec3 ofApp::weightsFor (int v, float t) const
{
    if (v == 0) return { 1, 0, 0 };
    if (v == 1) return { 0, 1, 0 };
    if (v == 2) return { 0, 0, 1 };
    if (v >= 4) return { 1, 0, 0 };
    // CONFLVENTIA: 9 s hold, 7 s morph, around the three worlds
    const float seg = 16.0f;
    const float ph = std::fmod (t, seg * 3) / seg;
    const int i = (int) ph; const float f = ease ((ph - i - 9.0f / seg) / (7.0f / seg));
    glm::vec3 a (0), b (0);
    a[i % 3] = 1; b[(i + 1) % 3] = 1;
    return a * (1 - f) + b * f;
}

glm::vec4 ofApp::discState (int i, float t) const
{
    static const float ys[] { 222, 334, 446, 552, 668 };
    static const float Rs[] { 104, 82, 70, 58, 50 };
    const float hz[] { 1500.0f / 1200.0f * 261.63f, tones[0].hz, tones[1].hz, tones[2].hz, tones[3].hz };
    const float n1 = ofSignedNoise (t * 0.07f, i * 3.1f), n2 = ofSignedNoise (t * 0.05f + 9.0f, i * 1.7f);
    const float R = Rs[i] * (1.0f + 0.10f * std::sin (t * (0.35f + 0.07f * i) + i) + 0.05f * n1);
    return { 600 + 10.0f * n2, ys[i] + 7.0f * n1, R, pitchClass (hz[i]) + 0.03f * std::sin (t * 0.13f + i) };
}

void ofApp::background (glm::vec3 w, float t)
{
    // circles along the centre: breathe, turn, soften and sharpen
    std::vector<glm::vec4> d, dB;
    const float ys[] { 222, 334, 446, 552, 668 };
    const float Rs[] { 104, 82, 70, 58, 50 };
    const float hz[] { 1500.0f / 1200.0f * 261.63f, tones[0].hz, tones[1].hz, tones[2].hz, tones[3].hz };
    (void) ys; (void) Rs; (void) hz;
    for (int i = 0; i < 5; ++i)
    {
        const float n2 = ofSignedNoise (t * 0.05f + 9.0f, i * 1.7f);
        d.push_back (discState (i, t));
        dB.push_back ({ t * 0.02f * (i % 2 ? 1 : -1) + 0.2f * n2, 2.0f + 1.0f * (0.5f + 0.5f * std::sin (t * 0.09f + i * 2.0f)),
                        0.008f + 0.010f * (0.5f + 0.5f * std::sin (t * 0.6f + i)), 0.30f + 0.22f * (0.5f + 0.5f * std::sin (t * 0.17f + i * 1.3f)) });
    }

    // the star of cones: sways, stretches, turns slowly
    std::vector<glm::vec4> rays, rc;
    int k = 0;
    auto ray = [&] (float hzv, float sal, float lenMul)
    {
        const float base = -HALF_PI + (float) k * TWO_PI / 15.0f + t * 0.025f;
        const float ang = base + 0.16f * ofSignedNoise (t * 0.15f, k * 0.7f);
        const float L = (80.0f + sal * 250.0f) * lenMul * (1.0f + 0.22f * ofSignedNoise (t * 0.2f + 4.0f, k * 1.3f));
        rays.push_back ({ ang, L, 0, (0.20f + sal * 0.30f) * (0.8f + 0.3f * (0.5f + 0.5f * std::sin (t * 0.4f + k))) });
        const auto c = hueOf (hzv, 0.7f, 1.0f);
        rc.push_back ({ c.r, c.g, c.b, 1 });
        ++k;
    };
    for (auto& tn : tones) { ray (tn.hz, tn.sal, 1.0f); ray (tn.hz * 2, tn.sal * 0.6f, 0.8f); }
    for (float f : primaries) ray (f, 0.25f, 0.6f);

    // glowing bars: ear tones drift along the string, stretch, appear and vanish
    std::vector<glm::vec4> bars, bc;
    auto yOf = [] (float hzv) { return 690.0f - 520.0f * std::log2 (hzv / 100.0f) / std::log2 (30.0f); };
    for (int rep = 0; rep < 4; ++rep)
        for (size_t i = 0; i < tones.size(); ++i)
        {
            const float s = rep * 10.0f + i;
            const float life = 0.5f + 0.5f * std::sin (t * (0.23f + 0.04f * rep) + s * 1.7f);
            const float a = std::pow (life, 2.5f) * (rep == 0 ? 1.0f : 0.75f);
            const float x = 600 + 150.0f * ofSignedNoise (t * 0.06f, s * 0.37f) + (rep == 0 ? 0 : 120.0f * ofSignedNoise (s, 2.0f));
            const float y = yOf (tones[i].hz * (rep == 0 ? 1 : std::pow (2.0f, (float) (rep % 2 ? 1 : -1)))) + 40.0f * ofSignedNoise (t * 0.08f + 3.0f, s);
            const float hh = (8.0f + tones[i].sal * 26.0f) * (0.6f + 0.6f * life);
            bars.push_back ({ x, y, 5.0f + (rep == 0 ? 1.0f : 0.0f), hh });
            const auto c = hueOf (tones[i].hz, 0.85f, 1.0f);
            bc.push_back ({ c.r, c.g, c.b, a * w.z });
        }
    for (size_t i = 0; i < primaries.size(); ++i)
    {
        bars.push_back ({ 600 + (float) i * 22.0f - 22.0f + 6.0f * ofSignedNoise (t * 0.1f, i * 5.0f), yOf (primaries[i]), 4.0f, 22.0f * (0.9f + 0.2f * std::sin (t + i)) });
        bc.push_back ({ 1.0f, 0.97f, 0.88f, w.z });
    }

    shader.begin();
    shader.setUniform1f ("time", t);
    shader.setUniform3f ("w", w);
    shader.setUniform1f ("dark", darkMode ? 1.0f : 0.0f);
    shader.setUniform1i ("nDiscs", (int) d.size());
    shader.setUniform4fv ("discs", &d[0].x, (int) d.size());
    shader.setUniform4fv ("discsB", &dB[0].x, (int) dB.size());
    shader.setUniform2f ("starC", glm::vec2 (600 + 8.0f * ofSignedNoise (t * 0.1f, 50.0f), 650));
    shader.setUniform1i ("nRays", (int) rays.size());
    shader.setUniform4fv ("rays", &rays[0].x, (int) rays.size());
    shader.setUniform4fv ("rayCols", &rc[0].x, (int) rc.size());
    shader.setUniform1i ("nBars", (int) bars.size());
    shader.setUniform4fv ("bars", &bars[0].x, (int) bars.size());
    shader.setUniform4fv ("barCols", &bc[0].x, (int) bc.size());
    ofDrawRectangle (0, 0, 1200, 780);
    shader.end();
}

void ofApp::controls (glm::vec3 w, float t, ofFloatColor ink, ofFloatColor faint)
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
            const float val = 0.15f + 0.7f * (0.5f + 0.5f * std::sin ((float) r * 1.9f + (float) side * 3.0f));
            slider (sliderStyle, x0 + 110, y, 160, val, (float) (r + side * 12) / 24.0f, t, ink, faint, r + side * 12);
            const int val0 = side == 0 ? LV[r] : RV[r];
            text (r < 2 && side == 0 ? (r == 0 ? "I" : "QDT") : roman (val0), x0 + 300, y, serifS, faint, 2);
        }
    }
}

void ofApp::overlay (glm::vec3 w, float t, int v)
{
    const ofFloatColor inkL (0.28f, 0.12f, 0.22f), inkS (0.96f, 0.93f, 0.86f), inkC (0.36f, 0.12f, 0.10f);
    ofFloatColor ink (inkL.r * w.x + inkS.r * w.y + inkC.r * w.z, inkL.g * w.x + inkS.g * w.y + inkC.g * w.z, inkL.b * w.x + inkS.b * w.y + inkC.b * w.z);
    ofFloatColor faint = ink; faint.a = 0.5f + 0.2f * w.y;
    shadowText = w.y > 0.45f;
    if (darkMode) { ink = ofFloatColor (0.95f, 0.92f, 0.86f); faint = ink; faint.a = 0.55f; shadowText = false; }
    if (v == 7) { ink = ofFloatColor (1, 1, 1); faint = ofFloatColor (0.62f, 0.62f, 0.62f); }
    const float sx = 600;

    text ("MONOCHORDVM   AVRIS   INTERNAE", sx, 66, serifL, ink, 1);
    text ("in quo toni differentiales, qui in aere non sunt, ab aure ipsa generantur", sx, 90, serifS, faint, 1);

    // the string, trembling faintly
    std::vector<glm::vec2> sp; std::vector<ofFloatColor> sc;
    for (int i = 0; i <= 120; ++i)
    {
        const float y = 128 + i * 4.4f;
        sp.push_back ({ sx + 0.9f * std::sin (y * 0.07f + t * 7.0f) * (0.5f + 0.5f * std::sin (t * 0.5f)), y });
        auto c = ink; c.a = 0.8f; sc.push_back (c);
    }
    thickLine (sp, sc, 1.0f);

    struct Sp { float y, r; std::string a, b, c; float hz; };
    const std::vector<Sp> sps { { 222, 132, "f2 : f1", "5 : 4", "SESQVIQVARTA", 0 }, { 334, 114, "f2 - f1", "CCC", "DIFF.  QVADRATICA", tones[0].hz },
                                { 446, 96, "2f1 - f2", "CM", "DIFF.  CVBICA", tones[1].hz }, { 552, 78, "f1 + f2 - f3", "CDL", "TERTIA", tones[2].hz } };
    for (size_t i = 0; i < sps.size(); ++i)
    {
        const auto& s = sps[i];
        const auto hc = i == 0 ? ofFloatColor (ink) : hueOf (s.hz, 0.8f, w.y > 0.5f || darkMode ? 1.0f : 0.75f);
        std::vector<glm::vec2> p; std::vector<ofFloatColor> c;
        const float r = s.r * (1.0f + 0.03f * std::sin (t * 0.4f + i));
        for (int k = 0; k <= 120; ++k)
        {
            const float a = PI * (0.08f + 0.84f * k / 120.0f);
            p.push_back ({ sx + r * std::cos (a), s.y + r * std::sin (a) });
            c.push_back (ofFloatColor::fromHsb (std::fmod (k / 120.0f + i * 0.21f + t * 0.03f, 1.0f), 0.65f, w.y > 0.5f ? 1.0f : 0.8f, 0.45f + 0.3f * w.y));
        }
        thickLine (p, c, 1.1f);
        ofSetColor (hc); ofDrawCircle (sx, s.y, 2.6f);
        text (s.a, sx - s.r - 12, s.y + 5, serifM, ink, 2);
        text (s.b, sx + s.r + 12, s.y + 5, serifM, i == 0 ? ink : hc, 0);
        text (s.c, sx + s.r + 12, s.y + 18, serifXS, faint, 0);
    }

    // the ear's spiral fades out while the star takes its place
    const float spiralA = std::max (0.0f, 1.0f - w.y * 1.4f);
    if (spiralA > 0.01f)
    {
        std::vector<glm::vec2> p; std::vector<ofFloatColor> c;
        for (int i = 0; i < 600; ++i)
        {
            const float tt = i / 599.0f * 3.2f * TWO_PI;
            const float r = 70.0f * std::exp (-0.085f * tt) * (1.0f + 0.06f * std::sin (t * 0.7f + tt * 0.5f));
            p.push_back ({ sx + r * std::cos (tt + t * 0.15f) * 1.15f, 690 + r * std::sin (tt + t * 0.15f) * 0.55f });
            c.push_back (ofFloatColor::fromHsb (std::fmod (i / 600.0f * 1.5f + t * 0.04f, 1.0f), 0.7f, 0.95f, spiralA));
        }
        thickLine (p, c, 1.5f);
    }
    text ("COCHLEA", sx - 100, 696, serifM, ink, 2);
    text ("AVRIS  INTERNA", sx + 100, 696, serifM, ink, 0);

    if (darkMode && glyphs) glyphControls (t, ink, faint); else controls (w, t, ink, faint);

    // somnium wheel
    const float wx = 1080, wy = 690;
    std::vector<glm::vec2> p; std::vector<ofFloatColor> c;
    for (int k = 0; k <= 120; ++k) { const float a = k / 120.0f * TWO_PI + t * 0.05f; p.push_back ({ wx + 46 * std::cos (a), wy + 46 * std::sin (a) }); c.push_back (ofFloatColor::fromHsb (k / 120.0f, 0.7f, 0.9f)); }
    thickLine (p, c, 2.0f);
    static const char* st[] { "VIGILIA", "SOMNIVM", "I", "II", "III" };
    for (int k = 0; k < 5; ++k)
    {
        const float a = -HALF_PI + k * TWO_PI / 5.0f;
        text (st[k], wx + 66 * std::cos (a), wy + 66 * std::sin (a) + 4, serifS, k == 1 ? hueOf (900, 0.8f, 0.8f) : ink, 1);
    }
    ofSetColor (ink); ofDrawLine (wx, wy, wx + 40 * std::cos (t * 0.25f), wy + 40 * std::sin (t * 0.25f));
    text ("Ex A. Chechile, MMXX", 120, 742, serifS, faint);
    static const char* names[] { "I  \xC2\xB7  LVMEN", "II  \xC2\xB7  STELLA", "III  \xC2\xB7  SCINTILLAE", "IV  \xC2\xB7  CONFLVENTIA", "", "V  \xC2\xB7  LVMEN NOCTIS", "", "VI  \xC2\xB7  LVX" };
    const std::string ctl = darkMode && glyphs ? std::string ("sign: ") + glyphNames[glyphStyle] : std::string ("slider: ") + styleNames[sliderStyle];
    text (std::string (names[std::min (v, 7)]) + "     \xC2\xB7     " + ctl, 600, 764, serifS, faint, 1);
}

void ofApp::specimens (float t)
{
    // eight slider designs on the Lumen field, each shown three times, values drifting
    background ({ 1, 0, 0 }, t);
    ofSetColor (255, 250, 245, 205); ofDrawRectangle (0, 0, 1200, 780);   // veil the circles so the specimens read
    const ofFloatColor ink (0.28f, 0.12f, 0.22f); ofFloatColor faint = ink; faint.a = 0.5f;
    shadowText = false;
    text ("TABVLA  CVRSORVM", 600, 62, serifL, ink, 1);
    text ("eight sliders for the monochord  \xC2\xB7  values drift so you can see them move", 600, 86, serifS, faint, 1);
    static const char* labels[] { "QVADRATICA", "CVBICA", "SOMNIVM" };
    for (int s = 0; s < 8; ++s)
    {
        const float y = 140 + s * 78.0f;
        text (roman (s + 1) + ".  " + styleNames[s], 60, y, serifM, ink);
        text (styleNotes[s], 60, y + 16, serifS, faint);
        for (int k = 0; k < 3; ++k)
        {
            const float x0 = 330 + k * 290.0f;
            const float v = 0.5f + 0.45f * ofSignedNoise (t * 0.12f, s * 3.0f + k * 11.0f);
            text (labels[k], x0, y + 2, serifS, ink);
            slider (s, x0 + 100, y + 4, 150, v, std::fmod (k * 0.33f + s * 0.11f, 1.0f), t, ink, faint, s * 3 + k);
        }
        ofSetColor (faint.r, faint.g, faint.b, 0.15f); ofDrawLine (60, y + 34, 1140, y + 34);
    }
    text ("keys: q / Q cycles the slider used on the monochord", 600, 764, serifS, faint, 1);
}

// ================================================================================================ Lumen Noctis extras
void ofApp::lineStudies (float t)
{
    // a field of rainbow hairlines flowing behind the monochord, fading toward the panels
    ofEnableBlendMode (OF_BLENDMODE_ADD);
    for (int j = 0; j < 30; ++j)
    {
        const float y0 = 110.0f + j * 22.0f;
        std::vector<glm::vec2> p; std::vector<ofFloatColor> c;
        for (int i = 0; i <= 140; ++i)
        {
            const float x = 300.0f + i * (600.0f / 140.0f);
            const float y = y0 + 9.0f * std::sin (x * 0.007f + t * 0.35f + j * 0.6f) + 16.0f * ofSignedNoise (x * 0.003f, j * 0.4f, t * 0.07f);
            const float edge = std::sin ((float) i / 140.0f * PI);
            p.push_back ({ x, y });
            c.push_back (ofFloatColor::fromHsb (std::fmod (x / 900.0f + j * 0.03f + t * 0.02f, 1.0f), 0.7f, 1.0f, 0.10f * edge * edge));
        }
        thickLine (p, c, 1.0f);
    }
    ofEnableBlendMode (OF_BLENDMODE_ALPHA);
}

void ofApp::aureoles (float t)
{
    // rippling rings of light around each circle on the string
    ofEnableBlendMode (OF_BLENDMODE_ADD);
    for (int i = 0; i < 5; ++i)
    {
        const auto d = discState (i, t);
        for (int k = 0; k < 4; ++k)
        {
            std::vector<glm::vec2> p; std::vector<ofFloatColor> c;
            const float base = d.z * (1.10f + 0.11f * k);
            const float amp = 2.0f + 1.5f * k, fr = 5.0f + i + k * 2.0f;
            for (int q = 0; q <= 160; ++q)
            {
                const float a = q / 160.0f * TWO_PI;
                const float r = base + amp * std::sin (fr * a + t * (0.6f + 0.15f * k) * (k % 2 ? -1.0f : 1.0f) + i);
                p.push_back ({ d.x + r * std::cos (a), d.y + r * std::sin (a) });
                c.push_back (ofFloatColor::fromHsb (std::fmod (d.w + a / TWO_PI + t * 0.03f + 1.0f, 1.0f), 0.7f, 1.0f, 0.28f - 0.05f * k));
            }
            thickLine (p, c, 1.0f);
        }
    }
    ofEnableBlendMode (OF_BLENDMODE_ALPHA);
}

// ================================================================================================ control signs
void ofApp::glyph (int style, float cx, float cy, float r, float v, float hue, float t, int seed)
{
    auto rb = [&] (float u, float a = 1.0f, float b = 1.0f) { return ofFloatColor::fromHsb (std::fmod (hue + u + 2.0f, 1.0f), 0.75f, b, a); };
    ofEnableBlendMode (OF_BLENDMODE_ADD);
    switch (style)
    {
        case 0:   // GVTTA
        {
            const float R = r * (0.32f + 0.68f * v);
            for (int layer = 5; layer >= 0; --layer)
            {
                ofMesh m; m.setMode (OF_PRIMITIVE_TRIANGLE_FAN);
                const float sc = 1.0f + 0.22f * layer, al = layer == 0 ? 0.9f : 0.07f;
                m.addVertex ({ cx, cy, 0 }); m.addColor (ofFloatColor (1, 0.97f, 0.92f, al));
                for (int k = 0; k <= 64; ++k)
                {
                    const float a = k / 64.0f * TWO_PI;
                    const float rr = R * sc * (1.0f + 0.16f * ofSignedNoise (std::cos (a) * 1.3f, std::sin (a) * 1.3f, t * 0.45f + seed));
                    m.addVertex ({ cx + rr * std::cos (a), cy + rr * std::sin (a), 0 });
                    m.addColor (rb (0.35f * (1.0f + std::sin (a + t * 0.3f)), al));
                }
                m.draw();
            }
            break;
        }
        case 1:   // SPIRA
        {
            const float turns = 0.4f + 3.4f * v;
            std::vector<glm::vec2> p; std::vector<ofFloatColor> c;
            for (int i = 0; i <= 260; ++i)
            {
                const float u = i / 260.0f;
                const float a = u * turns * TWO_PI + t * 0.7f + seed;
                const float rr = r * u * (1.0f + 0.05f * std::sin (t * 2.0f + u * 9.0f));
                p.push_back ({ cx + rr * std::cos (a), cy + rr * std::sin (a) });
                c.push_back (rb (u * 0.8f, 0.3f + 0.7f * u));
            }
            thickLine (p, c, 2.4f);
            ofNoFill(); ofSetColor (rb (0, 0.12f)); ofDrawCircle (cx, cy, r); ofFill();
            break;
        }
        case 2:   // FLOS
        {
            const int n = 7;
            for (int k = 0; k < n; ++k)
            {
                const float a = k * TWO_PI / n + t * 0.15f + 0.12f * std::sin (t * 0.9f + k + seed);
                const float len = r * (0.40f + 0.95f * v) * (0.88f + 0.12f * std::sin (t * 1.3f + k * 2.0f));
                ofMesh m; m.setMode (OF_PRIMITIVE_TRIANGLE_FAN);
                m.addVertex ({ cx, cy, 0 }); m.addColor (ofFloatColor (1, 0.97f, 0.92f, 0.5f));
                for (int q = 0; q <= 24; ++q)
                {
                    const float s = q / 24.0f;
                    const float along = len * std::sin (s * PI * 0.5f + PI * 0.5f * s);
                    const float off = (s - 0.5f) * 1.3f;
                    const float rr = len * std::sin (s * PI);
                    (void) along;
                    m.addVertex ({ cx + rr * std::cos (a + off), cy + rr * std::sin (a + off), 0 });
                    m.addColor (rb ((float) k / n * 0.6f, 0.75f * (0.3f + 0.7f * std::sin (s * PI))));
                }
                m.draw();
            }
            break;
        }
        case 3:   // VNDA
        {
            for (int j = 0; j < 6; ++j)
            {
                const float base = r * (0.22f + 0.14f * j);
                const float amp = v * r * 0.13f, fr = 3.0f + j;
                std::vector<glm::vec2> p; std::vector<ofFloatColor> c;
                for (int q = 0; q <= 120; ++q)
                {
                    const float a = q / 120.0f * TWO_PI;
                    const float rr = base + amp * std::sin (fr * a + t * (1.0f + 0.25f * j) * (j % 2 ? -1 : 1) + seed);
                    p.push_back ({ cx + rr * std::cos (a), cy + rr * std::sin (a) });
                    c.push_back (rb (j / 6.0f * 0.7f + a / TWO_PI * 0.2f, 0.85f));
                }
                thickLine (p, c, 1.0f);
            }
            break;
        }
        case 4:   // NODVS
        {
            const float ratio = 1.0f + 2.0f * v;
            std::vector<glm::vec2> p; std::vector<ofFloatColor> c;
            for (int i = 0; i <= 500; ++i)
            {
                const float s = i / 500.0f * TWO_PI * 3.0f;
                p.push_back ({ cx + r * 0.95f * std::sin (s + t * 0.35f + seed), cy + r * 0.95f * std::sin (ratio * s) });
                c.push_back (rb (i / 500.0f * 0.9f, 0.75f));
            }
            thickLine (p, c, 1.0f);
            break;
        }
        case 5:   // ORBITA
        {
            const float rr = r * (0.25f + 0.75f * v), rot = t * 0.25f + seed;
            auto P = [&] (float a) { const float x = rr * std::cos (a), y = rr * 0.55f * std::sin (a); return glm::vec2 (cx + x * std::cos (rot) - y * std::sin (rot), cy + x * std::sin (rot) + y * std::cos (rot)); };
            std::vector<glm::vec2> p; std::vector<ofFloatColor> c;
            for (int q = 0; q <= 100; ++q) { p.push_back (P (q / 100.0f * TWO_PI)); c.push_back (rb (q / 100.0f, 0.15f)); }
            thickLine (p, c, 0.8f);
            const float a0 = t * 1.6f + seed;
            p.clear(); c.clear();
            for (int k = 0; k <= 60; ++k) { p.push_back (P (a0 - k * 0.05f)); c.push_back (rb (k / 60.0f * 0.5f, 1.0f - k / 60.0f)); }
            thickLine (p, c, 2.2f);
            glowCircle (P (a0).x, P (a0).y, 2.5f, ofFloatColor (1, 0.97f, 0.92f, 1), 4);
            break;
        }
        case 6:   // FASCES
        {
            for (int j = 0; j < 9; ++j)
            {
                const float yo = (j - 4) * r * 0.2f;
                const float xm = std::sqrt (std::max (0.0f, r * r - yo * yo));
                std::vector<glm::vec2> p; std::vector<ofFloatColor> c;
                for (int q = 0; q <= 50; ++q)
                {
                    const float x = -xm + 2 * xm * q / 50.0f;
                    const float bend = v * r * 0.75f * (1.0f - (x / r) * (x / r));
                    const float y = yo - bend + 1.8f * std::sin (x * 0.25f + t * 2.0f + j * 0.6f + seed);
                    p.push_back ({ cx + x, cy + y + v * r * 0.35f });
                    c.push_back (rb (j / 9.0f * 0.7f + x / r * 0.1f, 0.85f));
                }
                thickLine (p, c, 1.0f);
            }
            break;
        }
        default:  // MOIRE
        {
            const float d = v * r * 0.45f;
            for (int fam = 0; fam < 2; ++fam)
            {
                const float ox = cx + (fam == 0 ? -d : d) + 1.5f * std::sin (t * 0.8f + fam + seed);
                for (float rr = 2.5f; rr < r - d * 0.5f; rr += 2.6f)
                {
                    std::vector<glm::vec2> p; std::vector<ofFloatColor> c;
                    for (int q = 0; q <= 60; ++q) { const float a = q / 60.0f * TWO_PI; p.push_back ({ ox + rr * std::cos (a), cy + rr * std::sin (a) }); c.push_back (rb (fam * 0.5f + rr / r * 0.3f, 0.32f)); }
                    thickLine (p, c, 0.8f);
                }
            }
            break;
        }
    }
    ofEnableBlendMode (OF_BLENDMODE_ALPHA);
}

void ofApp::glyphControls (float t, ofFloatColor ink, ofFloatColor faint)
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
        for (int i = 0; i < 12; ++i)
        {
            const int col = i % 3, row = i / 3;
            const float gx = x0 + 50 + col * 100, gy = 196 + row * 112;
            const float val = 0.15f + 0.7f * (0.5f + 0.5f * std::sin ((float) i * 1.9f + (float) side * 3.0f));
            glyph (glyphStyle, gx, gy, 26, val, (float) (i + side * 12) / 24.0f, t, i + side * 12);
            text (side == 0 ? L[i] : Rn[i], gx, gy + 46, serifS, ink, 1);
            const int v0 = side == 0 ? LV[i] : RV[i];
            text (i < 2 && side == 0 ? (i == 0 ? "I" : "QDT") : roman (v0), gx, gy + 58, serifXS, faint, 1);
        }
    }
}

void ofApp::glyphSpecimens (float t)
{
    darkMode = true;
    background ({ 1, 0, 0 }, t);
    ofSetColor (6, 5, 12, 215); ofDrawRectangle (0, 0, 1200, 780);
    lineStudies (t);
    const ofFloatColor ink (0.95f, 0.92f, 0.86f); ofFloatColor faint = ink; faint.a = 0.55f;
    shadowText = false;
    text ("TABVLA  SIGNORVM", 600, 62, serifL, ink, 1);
    text ("eight living controls  \xC2\xB7  drag up or down on a sign to change it  \xC2\xB7  values drift here so you can see them move", 600, 86, serifS, faint, 1);
    for (int s = 0; s < 8; ++s)
    {
        const int col = s % 4, row = s / 4;
        const float x0 = 40 + col * 285.0f, y0 = 130 + row * 315.0f;
        text (roman (s + 1) + ".  " + glyphNames[s], x0 + 10, y0 + 18, serifM, ink);
        text (glyphNotes[s], x0 + 10, y0 + 34, serifS, faint);
        for (int k = 0; k < 3; ++k)
        {
            const float v = 0.5f + 0.47f * ofSignedNoise (t * 0.10f, s * 3.0f + k * 11.0f);
            const float gx = x0 + 52 + k * 88, gy = y0 + 120 + (k == 1 ? 70 : 0);
            glyph (s, gx, gy, 32, v, std::fmod (k * 0.33f + s * 0.11f, 1.0f), t, s * 3 + k);
            static const char* lab[] { "QVADRATICA", "CVBICA", "SOMNIVM" };
            text (lab[k], gx, gy + 54, serifXS, faint, 1);
        }
    }
    text ("keys: w / W cycles the sign used on Lumen Noctis (6)  \xC2\xB7  e switches signs and sliders", 600, 764, serifS, faint, 1);
}

void ofApp::ensureLightFbos()
{
    if (fboFor == renderScale) return;
    auto mk = [] (ofFbo& f, int w, int h, int samples)
    { ofFboSettings st; st.width = w; st.height = h; st.internalformat = GL_RGBA16F; st.numSamples = samples; st.textureTarget = GL_TEXTURE_2D;
      st.minFilter = GL_LINEAR; st.maxFilter = GL_LINEAR; st.wrapModeHorizontal = GL_CLAMP_TO_EDGE; st.wrapModeVertical = GL_CLAMP_TO_EDGE; f.allocate (st); };
    const int W = (int) (1200 * renderScale), H = (int) (780 * renderScale);
    mk (inkF, W, H, 4);
    mk (tmpF, W / 2, H / 2, 0); mk (g1F, W / 2, H / 2, 0); mk (g2F, W / 4, H / 4, 0);
    fboFor = renderScale;
}

void ofApp::lightScene (int v, float t)
{
    // 1) the night and its circles, as before
    darkMode = true;
    const glm::vec3 w (1, 0, 0);
    background (w, t);

    // 2) everything else into the ink layer
    ensureLightFbos();
    inkF.begin();
    ofClear (0, 0, 0, 0);
    ofPushMatrix(); ofScale (renderScale, renderScale);
    ofEnableBlendMode (OF_BLENDMODE_ADD);
    lineStudies (t);
    aureoles (t);
    overlay (w, t, v);
    ofPopMatrix();
    inkF.end();

    // 3) halos: narrow (half size) and wide (quarter size)
    auto blur = [&] (ofFbo& src, ofFbo& dst, glm::vec2 d)
    {
        dst.begin(); ofClear (0, 0, 0, 0);
        ofEnableBlendMode (OF_BLENDMODE_DISABLED);
        blurSh.begin(); blurSh.setUniformTexture ("tex0", src.getTexture(), 0); blurSh.setUniform2f ("dir", d);
        src.draw (0, 0, dst.getWidth(), dst.getHeight());
        blurSh.end(); dst.end();
    };
    const float hw = 1.0f / (float) tmpF.getWidth(), hh = 1.0f / (float) tmpF.getHeight();
    blur (inkF, tmpF, { hw * 1.2f, 0 }); blur (tmpF, g1F, { 0, hh * 1.2f });
    blur (g1F, tmpF, { hw * 3.5f, 0 }); blur (tmpF, g2F, { 0, hh * 3.5f });

    // 4) composite: light, tinted by a flowing rainbow, added to the night
    ofEnableBlendMode (OF_BLENDMODE_ADD);
    compSh.begin();
    compSh.setUniformTexture ("tex0", inkF.getTexture(), 0);
    compSh.setUniformTexture ("g1", g1F.getTexture(), 1);
    compSh.setUniformTexture ("g2", g2F.getTexture(), 2);
    compSh.setUniform1f ("time", t);
    inkF.draw (0, 780, 1200, -780);   // fbo textures come back upside down
    compSh.end();
    ofEnableBlendMode (OF_BLENDMODE_ALPHA);
}

void ofApp::drawScene (int v, float t)
{
    ofEnableAlphaBlending();
    darkMode = v >= 5;
    if (v == 7) { lightScene (v, t); return; }
    if (v == 4) { specimens (t); return; }
    if (v == 6) { glyphSpecimens (t); return; }
    const auto w = weightsFor (v, t);
    background (w, t);
    if (darkMode) { lineStudies (t); aureoles (t); }
    overlay (w, t, v);
}

// ================================================================================================ app
void ofApp::saveFrame (int v, float t, const std::string& path, float scale)
{
    static ofFbo fbo; static float fboScale = 0;
    if (fboScale != scale) { ofFboSettings s; s.width = (int) (1200 * scale); s.height = (int) (780 * scale); s.internalformat = GL_RGB; s.numSamples = 4; fbo.allocate (s); fboScale = scale; }
    fbo.begin();
    ofClear (0, 0, 0, 255);
    renderScale = scale;
    ofPushMatrix(); ofScale (scale, scale);
    drawScene (v, t);
    ofPopMatrix();
    fbo.end();
    static ofPixels px; fbo.readToPixels (px);
    ofSaveImage (px, path, OF_IMAGE_QUALITY_BEST);
}

void ofApp::draw()
{
    if (! exportDir.empty())
    {
        (void) 0;
        for (int s = 0; s < 8; ++s) { glyphStyle = s; saveFrame (5, 30.0f + s * 2.0f, exportDir + "/noctis-" + ofToString (s + 1) + "-" + glyphNames[s] + ".png", 1.0f); }
        saveFrame (5, 24.0f, exportDir + "/noctis.png", 2.0f);
        saveFrame (7, 24.0f, exportDir + "/lux.png", 2.0f);
        for (int s2 : { 0, 4, 5 }) { glyphStyle = s2; saveFrame (7, 30.0f + s2, exportDir + "/lux-" + glyphNames[s2] + ".png", 1.0f); }
        saveFrame (6, 24.0f, exportDir + "/signa.png", 2.0f);
        glyphs = false; sliderStyle = 1; saveFrame (5, 26.0f, exportDir + "/noctis-with-orbis-sliders.png", 1.0f); glyphs = true;
        ofExit (0);
        return;
    }
    if (! framesDir.empty())
    {
        const int fps = 30;
        // noctis: 32 s, the sign changes every 4 s;  signa: 12 s
        for (int v : { 7 })
        {
            const std::string dir = framesDir + "/" + (v == 7 ? "lux" : v == 5 ? "noctis" : "signa");
            ofDirectory::createDirectory (dir, false, true);
            const int frames = (v == 6 ? (int) framesSeconds : 32) * fps;
            for (int f = 0; f < frames; ++f)
            {
                const float t = 10.0f + (float) f / fps;
                if (v != 6) glyphStyle = (f / (4 * fps)) % 8;
                saveFrame (v, t, dir + "/" + ofToString (f, 5, '0') + ".jpg", 1.0f);
            }
        }
        ofExit (0);
        return;
    }
    const float t = paused ? tPaused : ofGetElapsedTimef();
    ofPushMatrix();
    const float sc = std::min (ofGetWidth() / 1200.0f, ofGetHeight() / 780.0f);
    renderScale = sc * ((ofAppGLFWWindow*) ofGetWindowPtr())->getPixelScreenCoordScale();
    ofScale (sc, sc);
    drawScene (view, t);
    ofPopMatrix();
}

void ofApp::keyPressed (int key)
{
    if (key >= '1' && key <= '8') view = key - '1';
    if (key == 'w') glyphStyle = (glyphStyle + 1) % 8;
    if (key == 'W') glyphStyle = (glyphStyle + 7) % 8;
    if (key == 'e') glyphs = ! glyphs;
    if (key == 'q') sliderStyle = (sliderStyle + 1) % 8;
    if (key == 'Q') sliderStyle = (sliderStyle + 7) % 8;
    if (key == ' ') { paused = ! paused; tPaused = ofGetElapsedTimef(); }
    if (key == 's') saveFrame (view, ofGetElapsedTimef(), ofToDataPath ("oneiro-" + ofGetTimestampString() + ".png"), 2.0f);
}
