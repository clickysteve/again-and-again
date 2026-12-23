#pragma once
#include <JuceHeader.h>
#include "TapeEngine.h"
#include "Presets.h"

// Where saved presets are kept. The tests point this somewhere else.
struct Shelves { static juce::File& presets(); };

class AgainProcessor : public juce::AudioProcessor
{
public:
    AgainProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    void reset() override { engine.reset(); }
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 30.0; }

    // Presets live in the plugin's own menu: hosts that restore a "program" on load would otherwise overwrite the saved settings.
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    float value (const char* id) const { return apvts.getRawParameterValue (id)->load (std::memory_order_relaxed); }
    again::Sound readSound() const;
    again::Controls readControls() const;
    void setParameter (const juce::String& id, float plain);
    void moveInto (int room, int place);          // a place, and its own size
    void loadPreset (int index);
    static bool isButton (const juce::String& id) { return id == "record" || id == "top" || id == "clap" || id == "hold"; }

    // Presets you have saved, by name.
    static constexpr const char* kPresetEnding = ".againandagain";
    static juce::String tidyName (const juce::String&);
    static juce::File presetFile (const juce::String& name) { return Shelves::presets().getChildFile (name + kPresetEnding); }
    static juce::StringArray savedPresets();
    bool savePreset (const juce::String& name);
    bool loadSavedPreset (const juce::String& name);
    juce::String savedPresetName() const { return apvts.state.getProperty ("savedPreset").toString(); }

    bool loadSound (const juce::File&);                      // a sound file becomes the passage
    bool saveTake (int number, const juce::File&) const;     // a take becomes a sound file

    juce::AudioProcessorValueTreeState apvts;
    again::TapeEngine engine;
    static const juce::StringArray& syncNames();
    static double syncBeats (int index);
    static const juce::StringArray& keyNames();

private:
    void apply (const std::function<bool (const juce::String& id, float& plain)>&);
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    std::vector<float> spare; again::Host host;
    juce::CriticalSection stateLock; again::TakePtr packedFrom; juce::String packed;   // the passage, ready to go in a project file
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AgainProcessor)
};
