#pragma once
#include "ofMain.h"

// Oneirophone · Monochordum, moving rainbow sketches (openFrameworks).
// 1 Lumen · 2 Stella · 3 Scintillae · 4 Confluence · 5 slider specimens · 6 Lumen Noctis (dark) · 7 control signs
// 8 Lumen Noctis LVX: everything drawn as rainbow light
// w / W cycles the control sign · e toggles signs and sliders in Noctis
// q / Q cycles the slider style · space pauses · s saves a 2x still
// --export <dir>   stills;   --frames <dir> <seconds>   numbered frames of every view for video
class ofApp : public ofBaseApp
{
public:
    void setup() override;
    void update() override {}
    void draw() override;
    void keyPressed (int key) override;

    std::string exportDir, framesDir;
    float framesSeconds = 10;

private:
    struct Tone { float hz; std::string label; float sal; };
    glm::vec3 weightsFor (int view, float t) const;
    void drawScene (int view, float t);
    void background (glm::vec3 w, float t);
    void overlay (glm::vec3 w, float t, int view);
    void controls (glm::vec3 w, float t, ofFloatColor ink, ofFloatColor faint);
    void specimens (float t);
    void glyph (int style, float cx, float cy, float r, float v, float hue, float t, int seed);
    void glyphControls (float t, ofFloatColor ink, ofFloatColor faint);
    void glyphSpecimens (float t);
    void lineStudies (float t);
    void aureoles (float t);
    glm::vec4 discState (int i, float t) const;
    void lightScene (int v, float t);
    void ensureLightFbos();
    void slider (int style, float x, float y, float width, float value, float hue, float t, ofFloatColor ink, ofFloatColor faint, int seed);
    void thickLine (const std::vector<glm::vec2>& pts, const std::vector<ofFloatColor>& cols, float width);
    void glowCircle (float x, float y, float r, ofFloatColor c, int layers = 6);
    void text (const std::string& s, float x, float y, ofTrueTypeFont& f, ofFloatColor c, int align = 0);
    void saveFrame (int view, float t, const std::string& path, float scale);
    ofFloatColor hueOf (float hz, float sat = 0.75f, float bri = 1.0f, float a = 1.0f);

    ofShader shader, blurSh, compSh;
    ofFbo inkF, tmpF, g1F, g2F;
    float renderScale = 1.0f, fboFor = -1.0f;
    ofTrueTypeFont serifL, serifM, serifS, serifXS;
    int view = 7, sliderStyle = 1;
    bool paused = false, shadowText = false, darkMode = false, glyphs = true;
    int glyphStyle = 0;
    float tPaused = 0;
    std::vector<float> primaries { 1200, 1500, 2250 };
    std::vector<Tone> tones { { 300, "f2 - f1", 0.51f }, { 900, "2f1 - f2", 0.42f }, { 450, "f1 + f2 - f3", 0.31f },
                              { 750, "f3 - f2", 0.45f }, { 1050, "f3 - f1", 0.26f }, { 150, "2f1 - f3", 0.11f } };
};
