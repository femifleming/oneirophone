#pragma once
#include "ofMain.h"

// Oneirophone · Monochordum, rainbow iterations (openFrameworks sketches).
// Keys 1-5 switch variation, s saves a 2x still, space pauses. --export <dir> writes all five and quits.
class ofApp : public ofBaseApp
{
public:
    void setup() override;
    void update() override;
    void draw() override;
    void keyPressed (int key) override;

    std::string exportDir;

private:
    struct Tone { float hz; std::string label; float sal; };
    void drawScene (int variant, float t, float w, float h);
    void background (int variant, float t, float w, float h);
    void overlay (int variant, float t);
    void ribbons (float t);
    void thickLine (const std::vector<glm::vec2>& pts, const std::vector<ofFloatColor>& cols, float width);
    void rulers (int variant, float t, ofFloatColor ink, ofFloatColor faint);
    void text (const std::string& s, float x, float y, ofTrueTypeFont& f, ofFloatColor c, int align = 0);
    void saveStill (int variant, float t, const std::string& path);
    ofFloatColor hueOf (float hz, float sat = 0.75f, float bri = 1.0f, float a = 1.0f);

    ofShader shader;
    ofTrueTypeFont serifL, serifM, serifS, mono;
    int variant = 0;
    bool paused = false, shadowText = false;
    float tPaused = 0;
    std::vector<float> primaries { 1200, 1500, 2250 };
    std::vector<Tone> tones { { 300, "f2 - f1", 0.51f }, { 900, "2f1 - f2", 0.42f }, { 450, "f1 + f2 - f3", 0.31f },
                              { 750, "f3 - f2", 0.45f }, { 1050, "f3 - f1", 0.26f }, { 150, "2f1 - f3", 0.11f } };
};
