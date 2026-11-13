#include "ofMain.h"
#include "ofApp.h"

int main (int argc, char** argv)
{
    ofGLWindowSettings settings;
    settings.setSize (1200, 780);
    settings.setGLVersion (3, 2);
    settings.windowMode = OF_WINDOW;
    auto window = ofCreateWindow (settings);
    auto app = std::make_shared<ofApp>();
    for (int i = 1; i < argc; ++i)
    {
        if (std::string (argv[i]) == "--export" && i + 1 < argc) app->exportDir = argv[i + 1];
        if (std::string (argv[i]) == "--frames" && i + 1 < argc) { app->framesDir = argv[i + 1]; if (i + 2 < argc) app->framesSeconds = std::stof (argv[i + 2]); }
    }
    ofRunApp (window, app);
    ofRunMainLoop();
}
