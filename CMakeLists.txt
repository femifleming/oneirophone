cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Universal binary")
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS")
project(Oneirophone VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
option(ONEIRO_COPY_AFTER_BUILD "Install into the user plug-in folders after building" OFF)
option(ONEIRO_BUILD_VST2 "Also build the VST2-compatible plug-in (FST headers)" ON)

if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    message(FATAL_ERROR "JUCE is missing - run: git submodule update --init")
endif()
add_subdirectory(JUCE)

if(APPLE)
    set(OP_FORMATS AU VST3 Standalone)
elseif(UNIX)
    set(OP_FORMATS VST3 LV2 Standalone)
else()
    set(OP_FORMATS VST3 Standalone)
endif()
if(ONEIRO_BUILD_VST2)
    juce_set_vst2_sdk_path("${CMAKE_CURRENT_SOURCE_DIR}/third_party/vst2-fst")
    list(APPEND OP_FORMATS VST)
endif()

# artwork drawn with Ronin (art/make_art.py renders art/*.lisp to Source/art/*.png)
juce_add_binary_data(OneiroArt SOURCES Source/art/background.png Source/art/icon.png)

juce_add_plugin(Oneirophone
    VERSION 1.0.0
    COMPANY_NAME "FreakiePie"
    BUNDLE_ID "com.freakiepie.oneirophone"
    PLUGIN_MANUFACTURER_CODE Frkp
    PLUGIN_CODE Onei
    FORMATS ${OP_FORMATS}
    PRODUCT_NAME "Oneirophone"
    DESCRIPTION "Difference tone instrument"
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Source/art/icon.png"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    VST3_CATEGORIES Instrument Synth
    VST2_CATEGORY kPlugCategSynth
    LV2URI "urn:freakiepie:oneirophone"
    COPY_PLUGIN_AFTER_BUILD ${ONEIRO_COPY_AFTER_BUILD})

target_sources(Oneirophone PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
set(OP_DEFS JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_MODAL_LOOPS_PERMITTED=0 _USE_MATH_DEFINES=1)
target_compile_definitions(Oneirophone PUBLIC ${OP_DEFS})
target_link_libraries(Oneirophone
    PRIVATE OneiroArt juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

juce_add_console_app(OneiroTest PRODUCT_NAME "OneiroTest")
target_sources(OneiroTest PRIVATE tests/Test.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(OneiroTest PRIVATE ${OP_DEFS} JucePlugin_Name="Oneirophone" JucePlugin_Build_Standalone=1
    JucePlugin_IsSynth=1 JucePlugin_WantsMidiInput=1 JucePlugin_ProducesMidiOutput=0 JucePlugin_IsMidiEffect=0
    JucePlugin_ManufacturerCode=0x46726b70 JucePlugin_PluginCode=0x4f6e6569 JucePlugin_VersionString="1.0.0"
    JucePlugin_Manufacturer="FreakiePie" JucePlugin_Desc="Oneirophone" JucePlugin_VersionCode=0x10000 ONEIRO_TEST=1)
target_link_libraries(OneiroTest PRIVATE OneiroArt juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
