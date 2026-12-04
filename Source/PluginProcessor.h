#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "DspEngine.h"
#include "PresetManager.h"
#include <array>
#include <atomic>

class PjesProEqAudioProcessor : public juce::AudioProcessor
{
public:
    static constexpr int numBands = 8;

    enum class FilterType
    {
        Bell = 0,
        LowCut,
        HighCut,
        LowShelf,
        HighShelf,
        Notch,
        BandPass
    };

    enum class ChannelMode
    {
        Stereo = 0,
        Mono
    };

    enum class SpectrumMode
    {
        PreAndPost = 0,
        PreOnly,
        PostOnly
    };

    struct BandParams
    {
        std::atomic<float>* freq = nullptr;
        std::atomic<float>* gain = nullptr;
        std::atomic<float>* q = nullptr;
        std::atomic<float>* type = nullptr;
        std::atomic<float>* bypass = nullptr;
        std::atomic<float>* solo = nullptr;
        juce::Colour colour;
    };

    PjesProEqAudioProcessor();
    ~PjesProEqAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    using juce::AudioProcessor::processBlock;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    void storeSlotA();
    void storeSlotB();
    void switchToSlotA();
    void switchToSlotB();
    void toggleAB();
    bool isUsingSlotA() const noexcept { return activeSlot == 'A'; }

    void undoChange();
    void redoChange();
    bool canUndo() const;
    bool canRedo() const;

    float getInputPeakL() const noexcept { return dspEngine.getInputPeakL(); }
    float getInputPeakR() const noexcept { return dspEngine.getInputPeakR(); }
    float getOutputPeakL() const noexcept { return dspEngine.getOutputPeakL(); }
    float getOutputPeakR() const noexcept { return dspEngine.getOutputPeakR(); }
    float getLimiterGainReductionDb() const noexcept { return dspEngine.getLimiterGainReductionDb(); }
    float getAutoGainCompensationDb() const noexcept { return dspEngine.getAutoGainCompensationDb(); }
    bool hasInputClipped() const noexcept { return dspEngine.hasInputClipped(); }
    bool hasOutputClipped() const noexcept { return dspEngine.hasOutputClipped(); }

    void copyPreSpectrum(std::array<float, DspEngine::numSpectrumBins>& dest) const noexcept
    {
        dspEngine.copyPreSpectrum(dest);
    }

    void copyPostSpectrum(std::array<float, DspEngine::numSpectrumBins>& dest) const noexcept
    {
        dspEngine.copyPostSpectrum(dest);
    }

    double getDspSampleRate() const noexcept { return dspEngine.getSampleRate(); }

    juce::UndoManager undoManager;
    juce::AudioProcessorValueTreeState apvts;
    PresetManager presetManager;
    DspEngine dspEngine;

    std::array<BandParams, numBands> bands;

    std::atomic<float>* inputGainParam = nullptr;
    std::atomic<float>* outputGainParam = nullptr;
    std::atomic<float>* globalBypassParam = nullptr;
    std::atomic<float>* resonanceEnableParam = nullptr;
    std::atomic<float>* resonanceAmountParam = nullptr;
    std::atomic<float>* deEsserEnableParam = nullptr;
    std::atomic<float>* deEsserThresholdParam = nullptr;
    std::atomic<float>* deEsserAmountParam = nullptr;
    std::atomic<float>* deEsserFreqParam = nullptr;
    std::atomic<float>* autoGainEnableParam = nullptr;
    std::atomic<float>* channelModeParam = nullptr;
    std::atomic<float>* spectrumModeParam = nullptr;
    std::atomic<float>* oledModeParam = nullptr;
    std::atomic<float>* aiBalanceParam = nullptr;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void bindParameterPointers();

    juce::ValueTree slotAState;
    juce::ValueTree slotBState;
    char activeSlot = 'A';

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PjesProEqAudioProcessor)
};
