#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
const juce::Colour bandColours[8] = {
    juce::Colour(0xff38bdf8),
    juce::Colour(0xfff59e0b),
    juce::Colour(0xff22c55e),
    juce::Colour(0xfff97316),
    juce::Colour(0xffa855f7),
    juce::Colour(0xffec4899),
    juce::Colour(0xff14b8a6),
    juce::Colour(0xffeab308)
};
}

PjesProEqAudioProcessor::PjesProEqAudioProcessor()
    : AudioProcessor(BusesProperties()
                     .withInput("Input", juce::AudioChannelSet::stereo(), true)
                     .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, &undoManager, "PARAMETERS", createParameterLayout()),
      presetManager(apvts)
{
    for (int i = 0; i < numBands; ++i)
        bands[static_cast<size_t>(i)].colour = bandColours[static_cast<size_t>(i) % 8];

    bindParameterPointers();
    presetManager.initialiseDefaultState();
    undoManager.clearUndoHistory();
    slotAState = apvts.copyState();
    slotBState = apvts.copyState();
}

juce::AudioProcessorValueTreeState::ParameterLayout PjesProEqAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    const juce::StringArray filterChoices {
        "Bell", "Low Cut", "High Cut", "Low Shelf", "High Shelf", "Notch", "Band Pass"
    };

    const double defaultFreqs[8]  = { 65.0, 250.0, 1000.0, 4200.0, 11000.0, 120.0, 2500.0, 8000.0 };
    const float  defaultGains[8]  = { 2.5f, -2.0f,  1.5f,   3.0f,  -1.5f,   0.0f,  0.0f,   0.0f };
    const float  defaultQs[8]     = { 0.9f,  1.2f,  1.0f,   1.1f,   0.8f,   1.0f,  1.0f,   1.0f };
    const bool   defaultBypass[8] = { false, false, false,  false,  false,  true,  true,   true };

    juce::NormalisableRange<float> freqRange(20.0f, 20000.0f, 0.1f);
    freqRange.setSkewForCentre(1000.0f);

    for (int b = 1; b <= numBands; ++b)
    {
        const auto idx = static_cast<size_t>(b - 1);
        const auto pfx = "band" + juce::String(b) + "_";
        const auto lbl = "Band " + juce::String(b) + " ";

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ pfx + "freq", 1 }, lbl + "Freq",
            freqRange, static_cast<float>(defaultFreqs[idx]),
            juce::AudioParameterFloatAttributes().withLabel("Hz")));

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ pfx + "gain", 1 }, lbl + "Gain",
            juce::NormalisableRange<float>(-12.0f, 9.0f, 0.1f), defaultGains[idx],
            juce::AudioParameterFloatAttributes().withLabel("dB")));

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ pfx + "q", 1 }, lbl + "Q",
            juce::NormalisableRange<float>(0.1f, 18.0f, 0.01f, 0.5f), defaultQs[idx]));

        layout.add(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID{ pfx + "type", 1 }, lbl + "Filter Type",
            filterChoices, 0));

        layout.add(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID{ pfx + "bypass", 1 }, lbl + "Bypass", defaultBypass[idx]));

        layout.add(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID{ pfx + "solo", 1 }, lbl + "Solo", false));
    }

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "input_gain", 1 }, "Input Gain",
        juce::NormalisableRange<float>(-24.0f, 24.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "output_gain", 1 }, "Output Gain",
        juce::NormalisableRange<float>(-24.0f, 24.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "global_bypass", 1 }, "Global Bypass", false));

    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "res_enable", 1 }, "Resonance Suppression", false));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "res_amount", 1 }, "Resonance Amount",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 40.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "deess_enable", 1 }, "Smart De-Esser", false));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "deess_thresh", 1 }, "De-Esser Threshold",
        juce::NormalisableRange<float>(-60.0f, 0.0f, 0.1f), -38.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "deess_amount", 1 }, "De-Esser Amount",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 6.0f));

    juce::NormalisableRange<float> deessFreqRange(2000.0f, 14000.0f, 1.0f);
    deessFreqRange.setSkewForCentre(6500.0f);
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "deess_freq", 1 }, "De-Esser Freq",
        deessFreqRange, 6500.0f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));

    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "autogain_enable", 1 }, "Auto Gain", false));

    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "channel_mode", 1 }, "Channel Mode",
        juce::StringArray { "Stereo", "Mono" }, 0));

    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "spectrum_mode", 1 }, "Spectrum Mode",
        juce::StringArray { "Pre + Post", "Pre Only", "Post Only" }, 0));

    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "oled_mode", 1 }, "OLED Mode", true));

    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "ai_balance", 1 }, "AI Spectral Balance", false));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "dyn_ratio", 1 }, "Dynamics Ratio",
        juce::NormalisableRange<float>(1.0f, 20.0f, 0.1f, 0.6f), 4.0f,
        juce::AudioParameterFloatAttributes().withLabel(":1")));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "dyn_knee", 1 }, "Dynamics Knee",
        juce::NormalisableRange<float>(0.0f, 24.0f, 0.5f), 6.0f,
        juce::AudioParameterFloatAttributes().withLabel(" dB")));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "dyn_release", 1 }, "Dynamics Release",
        juce::NormalisableRange<float>(10.0f, 1000.0f, 1.0f, 0.5f), 80.0f,
        juce::AudioParameterFloatAttributes().withLabel(" ms")));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "dyn_attack", 1 }, "Dynamics Attack",
        juce::NormalisableRange<float>(0.1f, 100.0f, 0.1f, 0.5f), 5.0f,
        juce::AudioParameterFloatAttributes().withLabel(" ms")));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "dyn_threshold", 1 }, "Dynamics Threshold",
        juce::NormalisableRange<float>(-60.0f, 0.0f, 0.1f), -42.6f,
        juce::AudioParameterFloatAttributes().withLabel(" dB")));

    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "phase_mode", 1 }, "Phase Mode",
        juce::StringArray{ "Zero Lat", "Natural", "Linear" }, 0));

    return layout;
}

void PjesProEqAudioProcessor::bindParameterPointers()
{
    for (int b = 1; b <= numBands; ++b)
    {
        auto& band = bands[static_cast<size_t>(b - 1)];
        const auto pfx = "band" + juce::String(b) + "_";
        band.freq   = apvts.getRawParameterValue(pfx + "freq");
        band.gain   = apvts.getRawParameterValue(pfx + "gain");
        band.q      = apvts.getRawParameterValue(pfx + "q");
        band.type   = apvts.getRawParameterValue(pfx + "type");
        band.bypass = apvts.getRawParameterValue(pfx + "bypass");
        band.solo   = apvts.getRawParameterValue(pfx + "solo");
    }

    inputGainParam        = apvts.getRawParameterValue("input_gain");
    outputGainParam       = apvts.getRawParameterValue("output_gain");
    globalBypassParam     = apvts.getRawParameterValue("global_bypass");
    resonanceEnableParam  = apvts.getRawParameterValue("res_enable");
    resonanceAmountParam  = apvts.getRawParameterValue("res_amount");
    deEsserEnableParam    = apvts.getRawParameterValue("deess_enable");
    deEsserThresholdParam = apvts.getRawParameterValue("deess_thresh");
    deEsserAmountParam    = apvts.getRawParameterValue("deess_amount");
    deEsserFreqParam      = apvts.getRawParameterValue("deess_freq");
    autoGainEnableParam   = apvts.getRawParameterValue("autogain_enable");
    channelModeParam      = apvts.getRawParameterValue("channel_mode");
    spectrumModeParam     = apvts.getRawParameterValue("spectrum_mode");
    oledModeParam         = apvts.getRawParameterValue("oled_mode");
    aiBalanceParam        = apvts.getRawParameterValue("ai_balance");
}

void PjesProEqAudioProcessor::storeSlotA() { slotAState = apvts.copyState(); }
void PjesProEqAudioProcessor::storeSlotB() { slotBState = apvts.copyState(); }

void PjesProEqAudioProcessor::switchToSlotA()
{
    if (activeSlot == 'B') slotBState = apvts.copyState();
    activeSlot = 'A';
    if (slotAState.isValid()) apvts.replaceState(slotAState.createCopy());
}

void PjesProEqAudioProcessor::switchToSlotB()
{
    if (activeSlot == 'A') slotAState = apvts.copyState();
    activeSlot = 'B';
    if (slotBState.isValid()) apvts.replaceState(slotBState.createCopy());
}

void PjesProEqAudioProcessor::toggleAB()
{
    if (activeSlot == 'A') switchToSlotB();
    else switchToSlotA();
}

void PjesProEqAudioProcessor::undoChange() { if (undoManager.canUndo()) undoManager.undo(); }
void PjesProEqAudioProcessor::redoChange() { if (undoManager.canRedo()) undoManager.redo(); }
bool PjesProEqAudioProcessor::canUndo() const { return undoManager.canUndo(); }
bool PjesProEqAudioProcessor::canRedo() const { return undoManager.canRedo(); }

bool PjesProEqAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainOutputChannelSet() == layouts.getMainInputChannelSet();
}

void PjesProEqAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    dspEngine.prepare(sampleRate, samplesPerBlock, juce::jmax(1, getTotalNumOutputChannels()));
    setLatencySamples(dspEngine.getLatencySamples());
}

void PjesProEqAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    for (auto i = getTotalNumInputChannels(); i < getTotalNumOutputChannels(); ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    DspEngine::ProcessSettings snap;
    for (int i = 0; i < numBands; ++i)
    {
        const auto& bp = bands[static_cast<size_t>(i)];
        auto& bs = snap.bands[static_cast<size_t>(i)];
        bs.freqHz = bp.freq != nullptr ? static_cast<double>(bp.freq->load()) : 1000.0;
        bs.gainDb = bp.gain != nullptr ? static_cast<double>(bp.gain->load()) : 0.0;
        bs.q = bp.q != nullptr ? static_cast<double>(bp.q->load()) : 1.0;
        bs.filterType = bp.type != nullptr ? static_cast<int>(bp.type->load()) : 0;
        bs.bypass = bp.bypass != nullptr ? (bp.bypass->load() > 0.5f) : false;
        bs.solo = bp.solo != nullptr ? (bp.solo->load() > 0.5f) : false;
    }

    snap.inputGainDb = inputGainParam != nullptr ? inputGainParam->load() : 0.0f;
    snap.outputGainDb = outputGainParam != nullptr ? outputGainParam->load() : 0.0f;
    snap.globalBypass = globalBypassParam != nullptr ? (globalBypassParam->load() > 0.5f) : false;
    snap.resonanceEnable = resonanceEnableParam != nullptr ? (resonanceEnableParam->load() > 0.5f) : false;
    snap.resonanceAmount = resonanceAmountParam != nullptr ? resonanceAmountParam->load() : 40.0f;
    snap.deEsserEnable = deEsserEnableParam != nullptr ? (deEsserEnableParam->load() > 0.5f) : false;
    snap.deEsserThresholdDb = deEsserThresholdParam != nullptr ? deEsserThresholdParam->load() : -38.0f;
    snap.deEsserAmount = deEsserAmountParam != nullptr ? deEsserAmountParam->load() : 6.0f;
    snap.deEsserFreqHz = deEsserFreqParam != nullptr ? deEsserFreqParam->load() : 6500.0f;
    snap.autoGainEnable = autoGainEnableParam != nullptr ? (autoGainEnableParam->load() > 0.5f) : false;
    snap.channelMode = channelModeParam != nullptr ? static_cast<int>(channelModeParam->load()) : 0;
    snap.spectrumMode = spectrumModeParam != nullptr ? static_cast<int>(spectrumModeParam->load()) : 0;
    snap.aiBalance = aiBalanceParam != nullptr ? (aiBalanceParam->load() > 0.5f) : false;

    dspEngine.process(buffer, snap);
}

juce::AudioProcessorEditor* PjesProEqAudioProcessor::createEditor()
{
    return new PjesProEqAudioProcessorEditor(*this);
}

void PjesProEqAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void PjesProEqAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PjesProEqAudioProcessor();
}
