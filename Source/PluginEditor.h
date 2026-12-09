#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"
#include <array>

class AnalogKnobLookAndFeel : public juce::LookAndFeel_V4
{
public:
    enum class Style
    {
        BlueAnalog,
        BlackLit
    };

    explicit AnalogKnobLookAndFeel(Style knobStyle) : style(knobStyle) {}
    void setScale(float newScale) { scale = newScale; }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider& slider) override;

private:
    Style style;
    float scale = 1.0f;
};

class AnalogButtonLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void setScale(float newScale) { scale = newScale; }
    void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override;

    void drawButtonText(juce::Graphics& g, juce::TextButton& button,
                        bool shouldDrawButtonAsHighlighted,
                        bool shouldDrawButtonAsDown) override;

private:
    float scale = 1.0f;
};

class PresetBrowserComponent;

class PjesProEqAudioProcessorEditor : public juce::AudioProcessorEditor,
                                     public juce::Timer
{
public:
    explicit PjesProEqAudioProcessorEditor(PjesProEqAudioProcessor&);
    ~PjesProEqAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void paintOverChildren(juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

    void mouseMove(const juce::MouseEvent&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseDoubleClick(const juce::MouseEvent&) override;
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool keyPressed(const juce::KeyPress&) override;

private:
    static constexpr int defaultWidth = 960;
    static constexpr int defaultHeight = 665;

    PjesProEqAudioProcessor& audioProcessor;

    AnalogKnobLookAndFeel blueKnobLnf { AnalogKnobLookAndFeel::Style::BlueAnalog };
    AnalogKnobLookAndFeel blackLitKnobLnf { AnalogKnobLookAndFeel::Style::BlackLit };
    AnalogKnobLookAndFeel silverRimKnobLnf { AnalogKnobLookAndFeel::Style::BlackLit };
    AnalogButtonLookAndFeel analogButtonLnf;

    juce::Rectangle<int> topBarBounds;
    juce::Rectangle<int> leftMeterBounds;
    juce::Rectangle<int> rightMeterBounds;
    juce::Rectangle<int> graphBounds;
    juce::Rectangle<int> inspectorCardBounds;
    juce::Rectangle<int> bottomBarBounds;

    juce::ComboBox presetBox;
    juce::TextButton presetsButton { "PRESETS" };
    std::unique_ptr<PresetBrowserComponent> presetBrowser;
    juce::TextButton savePresetButton { "Save" };
    juce::TextButton resetFlatButton { "Flat" };
    juce::TextButton slotAButton { "A" };
    juce::TextButton slotBButton { "B" };
    juce::TextButton abToggleButton { "A/B" };
    juce::TextButton undoButton { "Undo" };
    juce::TextButton redoButton { "Redo" };
    juce::TextButton aiBalanceButton { "AI Balance" };

    juce::Slider inputKnob;
    juce::Slider outputKnob;
    juce::Slider freqKnob;
    juce::Slider gainKnob;
    juce::Slider qKnob;
    juce::Slider scaleKnob;

    // Tiny floating band editor knobs (FREQ, GAIN, Q) + per-band filter type
    juce::Slider cardFreqKnob;
    juce::Slider cardGainKnob;
    juce::Slider cardQKnob;
    juce::ComboBox cardFilterTypeBox;

    // Dynamic-band inspector controls.
    juce::TextButton cardDynEnableButton { "DYN" };
    juce::TextButton cardFullBandButton { "FULL" };
    juce::TextButton cardSidechainButton { "SC" };
    juce::Slider cardThresholdSlider;
    juce::Slider cardRatioSlider;
    juce::Slider cardKneeSlider;
    juce::Slider cardAttackSlider;
    juce::Slider cardReleaseSlider;

    juce::TextButton cardPowerButton { "P" };
    juce::TextButton cardSoloButton { "S" };
    juce::TextButton cardCloseButton { "X" };
    juce::TextButton cardShapeButton { "~" };
    juce::TextButton cardChannelButton { "ST" };
    juce::TextButton settingsGearButton { "*" };
    juce::ComboBox sizeScaleComboBox;

    juce::TextButton globalBypassButton { "BYPASS" };
    juce::TextButton autoGainButton { "AUTO" };
    juce::TextButton resonanceButton { "RES" };
    juce::TextButton sibilanceButton { "SIBILANCE" };
    juce::TextButton prevBandButton { "<" };
    juce::TextButton nextBandButton { ">" };
    juce::TextButton bandBypassButton { "BND BYP" };
    juce::TextButton bandSoloButton { "SOLO" };
    juce::ComboBox filterTypeBox;
    juce::ComboBox spectrumModeBox;
    juce::TextButton channelModeButton { "STEREO" };
    juce::TextButton oledModeButton { "OLED" };

    juce::TextButton zeroLatButton { "ZERO LAT" };
    juce::TextButton naturalPhaseButton { "NATURAL" };
    juce::TextButton linearPhaseButton { "LINEAR" };

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> inputAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> outputAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> autoGainAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> resonanceAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> sibilanceAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> spectrumAttach;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> activeFreqAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> activeGainAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> activeQAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> cardFreqAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> cardGainAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> cardQAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> activeTypeAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> activeCardTypeAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> activeBypassAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> activeSoloAttach;

    int selectedBandIndex = 0;
    int draggedBandIndex = -1;
    bool graphParameterGestureActive = false;
    bool showInspectorCard = false;
    bool draggingInspectorCard = false;
    int cardChannelRouting = 0;
    int phaseModeIndex = 0;
    float animPhase = 0.0f;
    float inputPeakHoldL = 0.0f;
    float inputPeakHoldR = 0.0f;
    float outputPeakHoldL = 0.0f;
    float outputPeakHoldR = 0.0f;
    float simulatedGainReductionDb = 0.0f;
    juce::Point<float> cardDragOffset { 0.0f, 0.0f };
    juce::Point<float> customCardTopLeft { -1.0f, -1.0f };
    float uiScale = 1.0f;
    float curveScalePercent = 100.0f;
    bool hoverInGraph = false;
    double hoverFreqHz = 1000.0;
    double hoverGainDb = 0.0;

    std::array<float, DspEngine::numSpectrumBins> preSpectrum {};
    std::array<float, DspEngine::numSpectrumBins> postSpectrum {};
    std::array<float, DspEngine::numSpectrumBins> peakHoldSpectrum {};

    void rebuildPresetList();
    void openPresetBrowser();
    void attachSelectedBandControls();
    void layoutInspectorCard();
    void setPhaseMode(int modeIdx);
    int hitTestBandNode(juce::Point<float> pt) const;
    int findInactiveBandIndex() const;
    float freqToX(double freqHz) const;
    double xToFreq(float x) const;
    float gainToY(double gainDb) const;
    double yToGain(float y) const;
    double evaluateBandMagnitudeDb(int bandIdx, double freqHz) const;
    double evaluateTotalCurveDb(double freqHz) const;

    void drawSegmentedMeter(juce::Graphics& g, juce::Rectangle<int> bounds,
                            float peakL, float peakR, float holdL, float holdR,
                            bool clipped, const juce::String& title);
    void drawSpectrumAndCurves(juce::Graphics& g, juce::Rectangle<int> area);
    void drawInspectorCard(juce::Graphics& g, juce::Rectangle<int> card);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PjesProEqAudioProcessorEditor)
};
