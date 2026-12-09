#include "PresetManager.h"

PresetManager::PresetManager(juce::AudioProcessorValueTreeState& apvts)
    : valueTreeState(apvts)
{
    buildFactoryPresets();
    getUserPresetsDirectory().createDirectory();
}

juce::File PresetManager::getUserPresetsDirectory() const
{
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("PJES Technologies")
        .getChildFile("PJES PRO EQ")
        .getChildFile("Presets");
}

juce::File PresetManager::getUserPresetFile(const juce::String& name) const
{
    const auto safeName = juce::File::createLegalFileName(name.trim());
    return getUserPresetsDirectory().getChildFile(safeName + ".pjespreset");
}

juce::ValueTree PresetManager::createBaseState() const
{
    auto copy = valueTreeState.copyState();
    for (int b = 1; b <= 8; ++b)
    {
        const auto prefix = "band" + juce::String(b) + "_";
        if (auto pFreq = copy.getChildWithProperty("id", prefix + "freq"); pFreq.isValid())
            pFreq.setProperty("value", 1000.0f, nullptr);
        if (auto pGain = copy.getChildWithProperty("id", prefix + "gain"); pGain.isValid())
            pGain.setProperty("value", 0.0f, nullptr);
        if (auto pQ = copy.getChildWithProperty("id", prefix + "q"); pQ.isValid())
            pQ.setProperty("value", 1.0f, nullptr);
        if (auto pType = copy.getChildWithProperty("id", prefix + "type"); pType.isValid())
            pType.setProperty("value", 0, nullptr);
        if (auto pBypass = copy.getChildWithProperty("id", prefix + "bypass"); pBypass.isValid())
            pBypass.setProperty("value", 1.0f, nullptr);
        if (auto pSolo = copy.getChildWithProperty("id", prefix + "solo"); pSolo.isValid())
            pSolo.setProperty("value", 0.0f, nullptr);
    }
    return copy;
}

void PresetManager::applyBandSnapshot(juce::ValueTree& state, int bandIndex1Based,
                                     double freqHz, double gainDb, double q,
                                     int filterTypeIndex, bool bypass, bool solo) const
{
    const auto prefix = "band" + juce::String(bandIndex1Based) + "_";
    if (auto p = state.getChildWithProperty("id", prefix + "freq"); p.isValid())
        p.setProperty("value", static_cast<float>(freqHz), nullptr);
    if (auto p = state.getChildWithProperty("id", prefix + "gain"); p.isValid())
        p.setProperty("value", static_cast<float>(gainDb), nullptr);
    if (auto p = state.getChildWithProperty("id", prefix + "q"); p.isValid())
        p.setProperty("value", static_cast<float>(q), nullptr);
    if (auto p = state.getChildWithProperty("id", prefix + "type"); p.isValid())
        p.setProperty("value", filterTypeIndex, nullptr);
    if (auto p = state.getChildWithProperty("id", prefix + "bypass"); p.isValid())
        p.setProperty("value", bypass ? 1.0f : 0.0f, nullptr);
    if (auto p = state.getChildWithProperty("id", prefix + "solo"); p.isValid())
        p.setProperty("value", solo ? 1.0f : 0.0f, nullptr);
}

void PresetManager::initialiseDefaultState()
{
    valueTreeState.replaceState(createBaseState());
}

void PresetManager::resetToFlat()
{
    valueTreeState.replaceState(createBaseState());
}

void PresetManager::buildFactoryPresets()
{
    factoryPresets.clear();

    struct PresetSpec
    {
        const char* name;
        const char* category;
        struct BandSpec { int band; double f; double g; double q; int type; bool bypass; };
        std::initializer_list<BandSpec> bands;
    };

    const PresetSpec specs[] = {
        { "Vocal Clarity", "Vocals", {
            { 1, 90.0, -2.5, 1.0, 1, false },
            { 2, 260.0, -1.8, 1.4, 0, false },
            { 3, 2800.0, 2.8, 1.2, 0, false },
            { 4, 6500.0, 2.2, 1.0, 0, false },
            { 5, 12500.0, 2.5, 0.8, 4, false }
        }},
        { "Vocal Presence", "Vocals", {
            { 1, 85.0, -2.0, 1.0, 1, false },
            { 2, 320.0, -1.5, 1.3, 0, false },
            { 3, 3800.0, 3.6, 1.1, 0, false },
            { 4, 8200.0, 2.4, 1.2, 0, false },
            { 5, 14000.0, 3.0, 0.75, 4, false }
        }},
        { "Warm Vocals", "Vocals", {
            { 1, 110.0, 1.8, 0.85, 3, false },
            { 2, 240.0, 1.5, 1.0, 0, false },
            { 3, 1800.0, -1.2, 1.3, 0, false },
            { 4, 5200.0, 1.2, 1.1, 0, false },
            { 5, 11500.0, -1.8, 0.8, 4, false }
        }},
        { "Podcast Voice", "Vocals", {
            { 1, 80.0, -3.0, 1.1, 1, false },
            { 2, 160.0, 2.2, 0.9, 0, false },
            { 3, 420.0, -2.2, 1.5, 0, false },
            { 4, 3200.0, 2.6, 1.1, 0, false },
            { 5, 9500.0, 1.6, 0.9, 4, false }
        }},
        { "Bass Enhancement", "Bass", {
            { 1, 48.0, 3.5, 0.8, 3, false },
            { 2, 95.0, 2.4, 1.1, 0, false },
            { 3, 280.0, -2.5, 1.4, 0, false },
            { 4, 800.0, 1.2, 1.0, 0, false },
            { 5, 12000.0, -1.0, 0.8, 4, false }
        }},
        { "Kick Enhancement", "Drums & Percussion", {
            { 1, 32.0, -2.0, 1.0, 1, false },
            { 2, 62.0, 3.8, 1.2, 0, false },
            { 3, 340.0, -3.0, 1.5, 0, false },
            { 4, 3500.0, 2.5, 1.2, 0, false },
            { 5, 8500.0, 1.5, 0.9, 0, false }
        }},
        { "Drum Punch", "Drums & Percussion", {
            { 1, 40.0, -1.5, 1.0, 1, false },
            { 2, 85.0, 2.8, 1.0, 0, false },
            { 3, 450.0, -2.4, 1.4, 0, false },
            { 4, 2400.0, 2.2, 1.1, 0, false },
            { 5, 10000.0, 2.8, 0.8, 4, false }
        }},
        { "Guitar Clarity", "Guitars", {
            { 1, 85.0, -2.0, 1.0, 1, false },
            { 2, 220.0, 1.6, 1.1, 0, false },
            { 3, 550.0, -1.8, 1.4, 0, false },
            { 4, 2600.0, 2.7, 1.1, 0, false },
            { 5, 7800.0, 2.0, 0.9, 4, false }
        }},
        { "Piano Enhancement", "Keys & Synths", {
            { 1, 60.0, -1.5, 0.9, 1, false },
            { 2, 140.0, 1.6, 0.9, 3, false },
            { 3, 380.0, -1.6, 1.3, 0, false },
            { 4, 3400.0, 2.0, 1.0, 0, false },
            { 5, 9500.0, 2.4, 0.8, 4, false }
        }},
        { "Mastering Balance", "Mix & Mastering", {
            { 1, 30.0, -1.5, 0.9, 1, false },
            { 2, 120.0, 1.0, 0.8, 3, false },
            { 3, 350.0, -0.9, 1.3, 0, false },
            { 4, 3000.0, 1.0, 1.0, 0, false },
            { 5, 12000.0, 1.4, 0.75, 4, false }
        }},
        { "Lead Vocal Air", "Vocals", {
            { 1, 12000.0, 3.0f, 0.7f, 4, false },
        }},
        { "De-Ess Tame", "Vocals", {
            { 1, 6800.0, -4.0f, 4.0f, 0, false },
        }},
        { "Snare Crack & Body", "Drums & Percussion", {
            { 1, 100.0, 0.0f, 0.7f, 1, false },
            { 2, 180.0, 3.0f, 1.4f, 0, false },
            { 3, 500.0, -3.0f, 2.0f, 0, false },
            { 4, 4200.0, 3.0f, 1.5f, 0, false },
        }},
        { "Hi-Hat Shimmer", "Drums & Percussion", {
            { 1, 400.0, 0.0f, 0.7f, 1, false },
            { 2, 10000.0, 3.0f, 0.7f, 4, false },
        }},
        { "Sub Bass Clean", "Bass", {
            { 1, 25.0, 0.0f, 0.7f, 1, false },
            { 2, 120.0, 0.0f, 0.7f, 2, false },
        }},
        { "Electric Bass Punchy", "Bass", {
            { 1, 40.0, 0.0f, 0.7f, 1, false },
            { 2, 90.0, 2.5f, 1.2f, 0, false },
            { 3, 320.0, -3.0f, 1.7f, 0, false },
            { 4, 1400.0, 2.0f, 1.5f, 0, false },
        }},
        { "Bass Definition", "Bass", {
            { 1, 35.0, 0.0f, 0.7f, 1, false },
            { 2, 110.0, 1.5f, 1.0f, 0, false },
            { 3, 700.0, 2.0f, 1.2f, 0, false },
            { 4, 2500.0, 1.5f, 1.0f, 0, false },
        }},
        { "Acoustic Guitar Natural", "Guitars", {
            { 1, 90.0, 0.0f, 0.7f, 1, false },
            { 2, 230.0, -2.5f, 2.0f, 0, false },
            { 3, 10000.0, 2.0f, 0.7f, 4, false },
        }},
        { "Electric Guitar Rhythm", "Guitars", {
            { 1, 100.0, 0.0f, 0.7f, 1, false },
            { 2, 2500.0, 2.5f, 1.4f, 0, false },
            { 3, 8500.0, 0.0f, 0.7f, 2, false },
        }},
        { "Synth Pad Wide", "Keys & Synths", {
            { 1, 160.0, 0.0f, 0.7f, 1, false },
            { 2, 8000.0, 0.0f, 0.7f, 2, false },
        }},
        { "Synth Lead Presence", "Keys & Synths", {
            { 1, 120.0, 0.0f, 0.7f, 1, false },
            { 2, 2200.0, 2.5f, 1.2f, 0, false },
            { 3, 7500.0, 1.5f, 0.9f, 4, false },
        }},
        { "Gentle Mix Polish", "Mix & Mastering", {
            { 1, 25.0, 0.0f, 0.7f, 1, false },
            { 2, 75.0, 1.0f, 0.7f, 3, false },
            { 3, 330.0, -1.0f, 1.7f, 0, false },
            { 4, 13000.0, 1.5f, 0.7f, 4, false },
        }},
        { "Mix Bus Glue", "Mix & Mastering", {
            { 1, 30.0, 0.0f, 0.7f, 1, false },
            { 2, 100.0, 0.8f, 0.8f, 3, false },
            { 3, 300.0, -0.8f, 1.5f, 0, false },
            { 4, 10000.0, 1.0f, 0.7f, 4, false },
        }},
        { "Mastering Air", "Mix & Mastering", {
            { 1, 35.0, 0.0f, 0.7f, 1, false },
            { 2, 12000.0, 1.8f, 0.7f, 4, false },
        }},
        { "De-Mud", "Corrective & Utility", {
            { 1, 300.0, -3.5f, 2.0f, 0, false },
        }},
        { "De-Box", "Corrective & Utility", {
            { 1, 500.0, -3.0f, 2.5f, 0, false },
        }},
        { "De-Harsh", "Corrective & Utility", {
            { 1, 3500.0, -3.0f, 3.0f, 0, false },
        }},
        { "Hum Notch 50 Hz", "Corrective & Utility", {
            { 1, 50.0, -12.0f, 12.0f, 5, false },
        }},
        { "Hum Notch 60 Hz", "Corrective & Utility", {
            { 1, 60.0, -12.0f, 12.0f, 5, false },
        }},
        { "Telephone Radio", "Creative & Special FX", {
            { 1, 400.0, 0.0f, 1.0f, 1, false },
            { 2, 3000.0, 0.0f, 1.0f, 2, false },
            { 3, 1500.0, 4.0f, 1.5f, 0, false },
        }},
        { "Underwater Muffled", "Creative & Special FX", {
            { 1, 500.0, 0.0f, 0.9f, 2, false },
        }},
        { "Vintage Warmth", "Creative & Special FX", {
            { 1, 120.0, 1.5f, 0.8f, 3, false },
            { 2, 450.0, -1.5f, 1.2f, 0, false },
            { 3, 9000.0, -2.0f, 0.8f, 4, false },
        }},
        { "Reggae Bass Foundation", "Reggae", {
            { 1, 35.0, 0.0f, 0.7f, 1, false },
            { 2, 80.0, 3.0f, 1.0f, 0, false },
            { 3, 250.0, -2.0f, 1.4f, 0, false },
            { 4, 900.0, 1.5f, 1.0f, 0, false },
        }},
        { "Reggae Skank Guitar", "Reggae", {
            { 1, 120.0, 0.0f, 0.7f, 1, false },
            { 2, 1200.0, 1.5f, 1.0f, 0, false },
            { 3, 3200.0, 2.5f, 1.2f, 0, false },
            { 4, 8500.0, 1.0f, 0.8f, 4, false },
        }},
        { "Reggae Vocal Tone", "Reggae", {
            { 1, 90.0, 0.0f, 0.7f, 1, false },
            { 2, 280.0, -2.0f, 1.5f, 0, false },
            { 3, 3500.0, 2.0f, 1.2f, 0, false },
            { 4, 11000.0, 1.5f, 0.8f, 4, false },
        }},
        { "Reggae Drum & Mix", "Reggae", {
            { 1, 35.0, 0.0f, 0.7f, 1, false },
            { 2, 75.0, 2.0f, 1.0f, 0, false },
            { 3, 400.0, -2.0f, 1.5f, 0, false },
            { 4, 7000.0, 1.5f, 0.8f, 4, false },
        }},
        { "Gospel Praise & Dance", "Gospel – Dance & Worship", {
            { 1, 35.0, 0.0f, 0.7f, 1, false },
            { 2, 90.0, 2.0f, 1.0f, 0, false },
            { 3, 350.0, -1.5f, 1.4f, 0, false },
            { 4, 4000.0, 2.0f, 1.2f, 0, false },
            { 5, 11000.0, 1.5f, 0.8f, 4, false },
        }},
        { "Gospel Worship Vocal", "Gospel – Dance & Worship", {
            { 1, 85.0, 0.0f, 0.7f, 1, false },
            { 2, 280.0, -2.0f, 1.5f, 0, false },
            { 3, 3200.0, 2.5f, 1.2f, 0, false },
            { 4, 12000.0, 2.0f, 0.7f, 4, false },
        }},
        { "Gospel Keys Presence", "Gospel – Dance & Worship", {
            { 1, 75.0, 0.0f, 0.7f, 1, false },
            { 2, 300.0, -1.5f, 1.4f, 0, false },
            { 3, 2500.0, 2.0f, 1.0f, 0, false },
            { 4, 9000.0, 1.5f, 0.8f, 4, false },
        }},
        { "Gospel Drum Energy", "Gospel – Dance & Worship", {
            { 1, 35.0, 0.0f, 0.7f, 1, false },
            { 2, 70.0, 2.5f, 1.0f, 0, false },
            { 3, 420.0, -2.0f, 1.5f, 0, false },
            { 4, 4500.0, 2.0f, 1.2f, 0, false },
        }},
        { "Gospel Worship Warmth", "Gospel – Dance & Worship", {
            { 1, 100.0, 1.5f, 0.8f, 3, false },
            { 2, 300.0, -1.5f, 1.3f, 0, false },
            { 3, 8000.0, 1.0f, 0.8f, 4, false },
        }},
        { "Afrobeat Kick Punch", "Afrobeat", {
            { 1, 30.0, 0.0f, 0.7f, 1, false },
            { 2, 65.0, 3.5f, 1.2f, 0, false },
            { 3, 350.0, -2.5f, 1.5f, 0, false },
            { 4, 4000.0, 2.0f, 1.2f, 0, false },
        }},
        { "Afrobeat Rolling Bass", "Afrobeat", {
            { 1, 35.0, 0.0f, 0.7f, 1, false },
            { 2, 100.0, 2.5f, 1.0f, 0, false },
            { 3, 300.0, -2.0f, 1.5f, 0, false },
            { 4, 1200.0, 1.8f, 1.2f, 0, false },
        }},
        { "Afrobeat Percussion", "Afrobeat", {
            { 1, 100.0, 0.0f, 0.7f, 1, false },
            { 2, 2500.0, 2.0f, 1.2f, 0, false },
            { 3, 6500.0, 2.0f, 1.0f, 0, false },
            { 4, 11000.0, 1.5f, 0.8f, 4, false },
        }},
        { "Afrobeat Bright Guitars", "Afrobeat", {
            { 1, 100.0, 0.0f, 0.7f, 1, false },
            { 2, 350.0, -1.5f, 1.4f, 0, false },
            { 3, 2800.0, 2.5f, 1.2f, 0, false },
            { 4, 9500.0, 1.5f, 0.8f, 4, false },
        }},
        { "Afrobeat Vocal Clarity", "Afrobeat", {
            { 1, 90.0, 0.0f, 0.7f, 1, false },
            { 2, 300.0, -2.0f, 1.5f, 0, false },
            { 3, 3800.0, 2.5f, 1.2f, 0, false },
            { 4, 12000.0, 2.0f, 0.8f, 4, false },
        }}
    };

    for (const auto& s : specs)
    {
        auto state = createBaseState();
        for (const auto& b : s.bands)
            applyBandSnapshot(state, b.band, b.f, b.g, b.q, b.type, b.bypass, false);
        factoryPresets.push_back({ juce::String(s.name), juce::String(s.category), true, state });
    }
}

juce::StringArray PresetManager::getUserPresetNames() const
{
    juce::StringArray names;
    juce::Array<juce::File> files;
    getUserPresetsDirectory().findChildFiles(files, juce::File::findFiles, false, "*.pjespreset");
    files.sort();
    for (const auto& f : files)
        names.add(f.getFileNameWithoutExtension());
    return names;
}

juce::StringArray PresetManager::getAllPresetNames() const
{
    juce::StringArray names;
    for (const auto& fp : factoryPresets)
        names.add(fp.name);
    for (const auto& un : getUserPresetNames())
        if (!names.contains(un))
            names.add(un);
    return names;
}

bool PresetManager::loadPresetByName(const juce::String& name)
{
    for (const auto& fp : factoryPresets)
    {
        if (fp.name == name)
        {
            valueTreeState.replaceState(fp.state.createCopy());
            return true;
        }
    }

    const auto file = getUserPresetFile(name);
    if (!file.existsAsFile())
        return false;

    std::unique_ptr<juce::XmlElement> xml(juce::parseXML(file));
    if (xml == nullptr || !isValidPresetXml(*xml))
        return false;

    if (auto* stateXml = xml->getChildByName(valueTreeState.state.getType().toString()))
    {
        valueTreeState.replaceState(juce::ValueTree::fromXml(*stateXml));
        return true;
    }
    return false;
}

bool PresetManager::saveUserPreset(const juce::String& name)
{
    const auto trimmed = name.trim();
    if (trimmed.isEmpty())
        return false;

    getUserPresetsDirectory().createDirectory();

    juce::XmlElement root("PJES_PRO_EQ_PRESET");
    root.setAttribute("plugin", "PJES PRO EQ");
    root.setAttribute("vendor", "PJES Technologies");
    root.setAttribute("version", 1);
    root.setAttribute("name", trimmed);

    auto stateCopy = valueTreeState.copyState();
    if (auto stateXml = stateCopy.createXml())
        root.addChildElement(stateXml.release());

    return root.writeTo(getUserPresetFile(trimmed));
}

bool PresetManager::renameUserPreset(const juce::String& oldName, const juce::String& newName)
{
    const auto oldFile = getUserPresetFile(oldName);
    const auto trimmedNew = newName.trim();
    if (!oldFile.existsAsFile() || trimmedNew.isEmpty())
        return false;

    const auto newFile = getUserPresetFile(trimmedNew);
    if (oldFile == newFile)
        return true;

    return oldFile.moveFileTo(newFile);
}

bool PresetManager::deleteUserPreset(const juce::String& name)
{
    const auto file = getUserPresetFile(name);
    if (!file.existsAsFile())
        return false;
    return file.deleteFile();
}

bool PresetManager::exportPresetToFile(const juce::String& name, const juce::File& targetFile) const
{
    for (const auto& fp : factoryPresets)
    {
        if (fp.name == name)
        {
            juce::XmlElement root("PJES_PRO_EQ_PRESET");
            root.setAttribute("plugin", "PJES PRO EQ");
            root.setAttribute("vendor", "PJES Technologies");
            root.setAttribute("version", 1);
            root.setAttribute("name", fp.name);
            if (auto stateXml = fp.state.createXml())
                root.addChildElement(stateXml.release());
            return root.writeTo(targetFile);
        }
    }

    const auto userFile = getUserPresetFile(name);
    if (userFile.existsAsFile())
        return userFile.copyFileTo(targetFile);

    return false;
}

bool PresetManager::importPresetFromFile(const juce::File& sourceFile, juce::String* importedNameOut)
{
    if (!sourceFile.existsAsFile())
        return false;

    std::unique_ptr<juce::XmlElement> xml(juce::parseXML(sourceFile));
    if (xml == nullptr || !isValidPresetXml(*xml))
        return false;

    const auto importedName = xml->getStringAttribute("name", sourceFile.getFileNameWithoutExtension()).trim();
    const auto safeName = importedName.isEmpty() ? juce::String("Imported Preset") : importedName;

    if (auto* stateXml = xml->getChildByName(valueTreeState.state.getType().toString()))
    {
        auto vt = juce::ValueTree::fromXml(*stateXml);
        if (!vt.isValid())
            return false;

        xml->setAttribute("name", safeName);
        if (!xml->writeTo(getUserPresetFile(safeName)))
            return false;

        valueTreeState.replaceState(vt);
        if (importedNameOut != nullptr)
            *importedNameOut = safeName;
        return true;
    }

    return false;
}

bool PresetManager::isValidPresetXml(const juce::XmlElement& xml)
{
    if (!xml.hasTagName("PJES_PRO_EQ_PRESET"))
        return false;
    const auto plugin = xml.getStringAttribute("plugin");
    if (plugin.isNotEmpty() && plugin != "PJES PRO EQ")
        return false;
    return xml.getChildByName("PARAMETERS") != nullptr;
}
