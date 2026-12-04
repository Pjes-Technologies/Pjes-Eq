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

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider& slider) override;

private:
    Style style;
};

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

private:
    static constexpr int defaultWidth = 1080;
    static constexpr int defaultHeight = 831;

    PjesProEqAudioProcessor& audioProcessor;

    AnalogKnobLookAndFeel blueKnobLnf { AnalogKnobLookAndFeel::Style::BlueAnalog };
    AnalogKnobLookAndFeel blackLitKnobLnf { AnalogKnobLookAndFeel::Style::BlackLit };

    juce::Rectangle<int> topBarBounds;
    juce::Rectangle<int> leftMeterBounds;
    juce::Rectangle<int> rightMeterBounds;
    juce::Rectangle<int> graphBounds;
    juce::Rectangle<int> inspectorCardBounds;
    juce::Rectangle<int> inspectorCloseBounds;
    juce::Rectangle<int> bottomBarBounds;

    juce::ComboBox presetBox;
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

    // Floating curved-rectangle card sliders: Freq, Gain, Q, Ratio, Knee, Release
    juce::Slider cardFreqSlider;
    juce::Slider cardGainSlider;
    juce::Slider cardQSlider;
    juce::Slider cardRatioSlider;
    juce::Slider cardKneeSlider;
    juce::Slider cardReleaseSlider;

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
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> activeTypeAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> activeBypassAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> activeSoloAttach;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> cardFreqAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> cardGainAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> cardQAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> cardRatioAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> cardKneeAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> cardReleaseAttach;

    int selectedBandIndex = 0; // 0..7 (Band 1..8)
    int draggedBandIndex = -1;
    bool showInspectorCard = true;
    bool draggingInspectorCard = false;
    juce::Point<int> cardDragOffset { 0, 0 };
    juce::Point<float> customCardTopLeft { -1.0f, -1.0f };
    float curveScalePercent = 100.0f;
    bool hoverInGraph = false;
    double hoverFreqHz = 1000.0;
    double hoverGainDb = 0.0;

    std::array<float, DspEngine::numSpectrumBins> preSpectrum {};
    std::array<float, DspEngine::numSpectrumBins> postSpectrum {};

    void rebuildPresetList();
    void attachSelectedBandControls();
    void layoutInspectorCard();
    int hitTestBandNode(juce::Point<float> pt) const;
    float freqToX(double freqHz) const;
    double xToFreq(float x) const;
    float gainToY(double gainDb) const;
    double yToGain(float y) const;
    double evaluateBandMagnitudeDb(int bandIdx, double freqHz) const;
    double evaluateTotalCurveDb(double freqHz) const;

    void drawSegmentedMeter(juce::Graphics& g, juce::Rectangle<int> bounds,
                            float peakL, float peakR, bool clipped, const juce::String& title);
    void drawSpectrumAndCurves(juce::Graphics& g, juce::Rectangle<int> area);
    void drawInspectorCard(juce::Graphics& g, juce::Rectangle<int> card);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PjesProEqAudioProcessorEditor)
};
