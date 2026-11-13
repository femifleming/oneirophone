#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"

class OneiroProcessor : public juce::AudioProcessor
{
public:
    OneiroProcessor();
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Oneirophone"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    oneiro::Params readParams() const;

    juce::AudioProcessorValueTreeState apvts;
    oneiro::Engine engine;
    juce::MidiKeyboardState keyboard;   // on-screen keys
    int currentProgram = 0;

    struct Preset { const char* name; const char* text; std::vector<std::pair<const char*, float>> values; };
    static const std::vector<Preset>& presets();

    // user presets: ~/Music/Oneirophone/Presets/*.oneiro
    static juce::File userPresetFolder();
    static juce::Array<juce::File> userPresets();
    bool saveUserPreset (const juce::String& name);
    bool loadUserPreset (const juce::File&);
    juce::String userPresetName;   // non-empty while a user preset is loaded

private:
    float v (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OneiroProcessor)
};
