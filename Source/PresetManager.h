#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>

class PresetManager
{
public:
    struct PresetData
    {
        juce::String name;
        juce::String category;
        bool isFactory = false;
        juce::ValueTree state;
    };

    explicit PresetManager(juce::AudioProcessorValueTreeState& apvts);

    void initialiseDefaultState();
    void resetToFlat();

    const std::vector<PresetData>& getFactoryPresets() const noexcept { return factoryPresets; }
    juce::StringArray getUserPresetNames() const;
    juce::StringArray getAllPresetNames() const;

    bool loadPresetByName(const juce::String& name);
    bool saveUserPreset(const juce::String& name);
    bool renameUserPreset(const juce::String& oldName, const juce::String& newName);
    bool deleteUserPreset(const juce::String& name);
    bool exportPresetToFile(const juce::String& name, const juce::File& targetFile) const;
    bool importPresetFromFile(const juce::File& sourceFile, juce::String* importedNameOut = nullptr);

    static bool isValidPresetXml(const juce::XmlElement& xml);

private:
    juce::AudioProcessorValueTreeState& valueTreeState;
    std::vector<PresetData> factoryPresets;

    void buildFactoryPresets();
    juce::File getUserPresetsDirectory() const;
    juce::File getUserPresetFile(const juce::String& name) const;
    juce::ValueTree createBaseState() const;
    void applyBandSnapshot(juce::ValueTree& state, int bandIndex1Based,
                           double freqHz, double gainDb, double q,
                           int filterTypeIndex, bool bypass, bool solo) const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PresetManager)
};
