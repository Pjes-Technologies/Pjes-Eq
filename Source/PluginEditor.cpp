#include "PluginEditor.h"
#include <algorithm>
#include <cmath>

namespace
{
constexpr double kPi = 3.14159265358979323846;
constexpr double kMinFreq = 20.0;
constexpr double kMaxFreq = 20000.0;
constexpr double kMinGain = -12.0;
constexpr double kMaxGain = 9.0;

juce::String formatFreqLabel(double hz)
{
    if (hz >= 1000.0)
        return juce::String(hz / 1000.0, 2) + " kHz";
    return juce::String(hz, hz < 100.0 ? 1 : 0) + " Hz";
}

void configureMiniSlider(juce::Slider& s, const juce::String& suffix)
{
    s.setSliderStyle(juce::Slider::LinearHorizontal);
    s.setTextBoxStyle(juce::Slider::TextBoxRight, false, 44, 13);
    if (suffix.isNotEmpty())
        s.setTextValueSuffix(suffix);
    s.setColour(juce::Slider::trackColourId, juce::Colour(0xff3b82f6));
    s.setColour(juce::Slider::backgroundColourId, juce::Colour(0xff111620));
    s.setColour(juce::Slider::thumbColourId, juce::Colour(0xfff8fafc));
    s.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffe2e8f0));
    s.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
}
}

void AnalogKnobLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                             float sliderPosProportional, float rotaryStartAngle,
                                             float rotaryEndAngle, juce::Slider&)
{
    const float radius = juce::jmin(width, height) * 0.42f;
    if (radius <= 3.0f)
        return;

    const float centreX = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
    const float centreY = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    if (radius >= 12.0f)
    {
        const int numTicks = 11;
        for (int i = 0; i < numTicks; ++i)
        {
            const float t = static_cast<float>(i) / static_cast<float>(numTicks - 1);
            const float tickAngle = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
            const float innerR = radius + 2.2f;
            const float outerR = radius + 5.0f;
            g.setColour(juce::Colour(0xff64748b));
            g.drawLine(centreX + innerR * std::sin(tickAngle), centreY - innerR * std::cos(tickAngle),
                       centreX + outerR * std::sin(tickAngle), centreY - outerR * std::cos(tickAngle), 1.1f);
        }
    }

    g.setColour(juce::Colour(0xcc000000));
    g.fillEllipse(centreX - radius + 1.5f, centreY - radius + 2.5f, radius * 2.0f, radius * 2.0f);

    if (style == Style::BlueAnalog)
    {
        juce::ColourGradient capGrad(juce::Colour(0xff93c5fd), centreX - radius * 0.4f, centreY - radius * 0.5f,
                                     juce::Colour(0xff1e40af), centreX + radius * 0.5f, centreY + radius * 0.6f, true);
        g.setGradientFill(capGrad);
        g.fillEllipse(centreX - radius, centreY - radius, radius * 2.0f, radius * 2.0f);

        g.setColour(juce::Colour(0xffdbeafe).withAlpha(0.85f));
        g.drawEllipse(centreX - radius + 0.8f, centreY - radius + 0.8f, (radius - 0.8f) * 2.0f, (radius - 0.8f) * 2.0f, 1.3f);

        const float innerR = radius * 0.72f;
        g.setColour(juce::Colour(0xff2563eb));
        g.fillEllipse(centreX - innerR, centreY - innerR, innerR * 2.0f, innerR * 2.0f);

        const float px = centreX + (radius * 0.82f) * std::sin(angle);
        const float py = centreY - (radius * 0.82f) * std::cos(angle);
        g.setColour(juce::Colours::white);
        g.drawLine(centreX, centreY, px, py, radius < 14.0f ? 1.8f : 2.5f);
    }
    else
    {
        juce::ColourGradient rimGrad(juce::Colour(0xffe2e8f0), centreX - radius * 0.5f, centreY - radius * 0.5f,
                                     juce::Colour(0xff475569), centreX + radius * 0.5f, centreY + radius * 0.6f, true);
        g.setGradientFill(rimGrad);
        g.fillEllipse(centreX - radius, centreY - radius, radius * 2.0f, radius * 2.0f);

        const float bodyR = radius * 0.84f;
        juce::ColourGradient bodyGrad(juce::Colour(0xff2d3544), centreX - bodyR * 0.4f, centreY - bodyR * 0.5f,
                                      juce::Colour(0xff0b0e14), centreX + bodyR * 0.5f, centreY + bodyR * 0.6f, true);
        g.setGradientFill(bodyGrad);
        g.fillEllipse(centreX - bodyR, centreY - bodyR, bodyR * 2.0f, bodyR * 2.0f);

        const float innerR = bodyR * 0.72f;
        g.setColour(juce::Colour(0xff131720));
        g.fillEllipse(centreX - innerR, centreY - innerR, innerR * 2.0f, innerR * 2.0f);

        const float lightDist = bodyR * 0.74f;
        const float lx = centreX + lightDist * std::sin(angle);
        const float ly = centreY - lightDist * std::cos(angle);

        g.setColour(juce::Colour(0x5538bdf8));
        g.fillEllipse(lx - 4.5f, ly - 4.5f, 9.0f, 9.0f);
        g.setColour(juce::Colour(0xfff1f5f9));
        g.fillEllipse(lx - 2.4f, ly - 2.4f, 4.8f, 4.8f);
        g.setColour(juce::Colours::white);
        g.fillEllipse(lx - 1.0f, ly - 1.0f, 2.0f, 2.0f);
    }
}

void AnalogButtonLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                                   const juce::Colour&,
                                                   bool shouldDrawButtonAsHighlighted,
                                                   bool shouldDrawButtonAsDown)
{
    auto outer = button.getLocalBounds().toFloat().reduced(0.5f);
    const float cr = 5.0f;
    const bool active = button.getToggleState() || shouldDrawButtonAsDown;

    // Grounded outer shadow + recessed bezel well
    g.setColour(juce::Colour(0xb0000000));
    g.fillRoundedRectangle(outer.translated(0.0f, 1.5f), cr);

    g.setColour(juce::Colour(0xff06080c));
    g.fillRoundedRectangle(outer, cr);
    g.setColour(juce::Colour(0xff384357));
    g.drawRoundedRectangle(outer, cr, 1.0f);

    // Raised hardware button cap
    auto cap = outer.reduced(1.8f);
    if (!active)
        cap = cap.withTrimmedBottom(1.6f);
    else
        cap = cap.translated(0.0f, 1.2f).withTrimmedBottom(0.6f);

    juce::Colour topCol = active
        ? juce::Colour(0xff2563eb)
        : (shouldDrawButtonAsHighlighted ? juce::Colour(0xff333f54) : juce::Colour(0xff252d3c));
    juce::Colour botCol = active
        ? juce::Colour(0xff1d4ed8)
        : (shouldDrawButtonAsHighlighted ? juce::Colour(0xff1e2634) : juce::Colour(0xff151b26));

    juce::ColourGradient grad(topCol, cap.getX(), cap.getY(), botCol, cap.getX(), cap.getBottom(), false);
    g.setGradientFill(grad);
    g.fillRoundedRectangle(cap, cr - 1.0f);

    // Top bevel highlight
    g.setColour(active ? juce::Colour(0x88bfdbfe) : juce::Colour(0x48ffffff));
    g.drawHorizontalLine(juce::roundToInt(cap.getY() + 1.0f), cap.getX() + 2.5f, cap.getRight() - 2.5f);

    // Crisp cap border
    g.setColour(active ? juce::Colour(0xff93c5fd) : juce::Colour(0xff475569));
    g.drawRoundedRectangle(cap, cr - 1.0f, 1.1f);
}

void AnalogButtonLookAndFeel::drawButtonText(juce::Graphics& g, juce::TextButton& button,
                                               bool, bool shouldDrawButtonAsDown)
{
    auto textArea = button.getLocalBounds();
    if (button.getToggleState() || shouldDrawButtonAsDown)
        textArea = textArea.translated(0, 1);

    const bool hasLed = button.getClickingTogglesState() && textArea.getWidth() >= 48;
    if (hasLed)
        textArea = textArea.withTrimmedLeft(13);

    g.setColour(button.getToggleState() ? juce::Colours::white : juce::Colour(0xfff1f5f9));
    g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    g.drawFittedText(button.getButtonText(), textArea, juce::Justification::centred, 1);
}

PjesProEqAudioProcessorEditor::PjesProEqAudioProcessorEditor(PjesProEqAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor(p)
{
    setSize(defaultWidth, defaultHeight);
    setResizable(true, true);
    setResizeLimits(720, 500, 5120, 2160);
    setWantsKeyboardFocus(true);
    setLookAndFeel(&analogButtonLnf);

    peakHoldSpectrum.fill(-90.0f);

    selectedBandIndex = 0;
    showInspectorCard = false;

    addAndMakeVisible(presetBox);
    rebuildPresetList();
    presetBox.onChange = [this]()
    {
        const auto text = presetBox.getText();
        if (text.isNotEmpty() && audioProcessor.presetManager.loadPresetByName(text))
        {
            selectedBandIndex = 0;

            for (int i = 0; i < PjesProEqAudioProcessor::numBands; ++i)
            {
                const auto& bp = audioProcessor.bands[static_cast<size_t>(i)];

                if (bp.bypass == nullptr || bp.bypass->load() <= 0.5f)
                {
                    selectedBandIndex = i;
                    break;
                }
            }

            draggedBandIndex = -1;
            attachSelectedBandControls();
            repaint();
        }
    };

    auto setupBtn = [this](juce::TextButton& btn, bool toggle = false)
    {
        btn.setClickingTogglesState(toggle);
        btn.setLookAndFeel(&analogButtonLnf);
        addAndMakeVisible(btn);
    };

    setupBtn(savePresetButton);
    savePresetButton.onClick = [this]()
    {
        const auto name = "Custom " + juce::String(audioProcessor.presetManager.getUserPresetNames().size() + 1);
        if (audioProcessor.presetManager.saveUserPreset(name))
        {
            rebuildPresetList();
            presetBox.setText(name, juce::dontSendNotification);
        }
    };

    setupBtn(resetFlatButton);
    resetFlatButton.onClick = [this]()
    {
        audioProcessor.presetManager.resetToFlat();
        repaint();
    };

    setupBtn(slotAButton);
    slotAButton.onClick = [this]() { audioProcessor.switchToSlotA(); attachSelectedBandControls(); repaint(); };

    setupBtn(slotBButton);
    slotBButton.onClick = [this]() { audioProcessor.switchToSlotB(); attachSelectedBandControls(); repaint(); };

    setupBtn(abToggleButton);
    abToggleButton.onClick = [this]() { audioProcessor.toggleAB(); attachSelectedBandControls(); repaint(); };

    setupBtn(undoButton);
    undoButton.onClick = [this]() { audioProcessor.undoChange(); repaint(); };

    setupBtn(redoButton);
    redoButton.onClick = [this]() { audioProcessor.redoChange(); repaint(); };

    setupBtn(aiBalanceButton, true);
    aiBalanceButton.onClick = [this]()
    {
        if (auto* param = dynamic_cast<juce::AudioParameterBool*>(audioProcessor.apvts.getParameter("ai_balance")))
            *param = aiBalanceButton.getToggleState();
        repaint();
    };

    setupBtn(globalBypassButton, true);
    setupBtn(autoGainButton, true);
    setupBtn(resonanceButton, true);
    setupBtn(sibilanceButton, true);

    setupBtn(prevBandButton);
    prevBandButton.onClick = [this]()
    {
        selectedBandIndex = (selectedBandIndex + PjesProEqAudioProcessor::numBands - 1) % PjesProEqAudioProcessor::numBands;
        attachSelectedBandControls();
        layoutInspectorCard();
        repaint();
    };

    setupBtn(nextBandButton);
    nextBandButton.onClick = [this]()
    {
        selectedBandIndex = (selectedBandIndex + 1) % PjesProEqAudioProcessor::numBands;
        attachSelectedBandControls();
        layoutInspectorCard();
        repaint();
    };

    setupBtn(bandBypassButton, true);
    setupBtn(bandSoloButton, true);

    setupBtn(channelModeButton, true);
    channelModeButton.onClick = [this]()
    {
        const bool isMono = channelModeButton.getToggleState();
        channelModeButton.setButtonText(isMono ? "MONO" : "STEREO");
        if (auto* param = dynamic_cast<juce::AudioParameterChoice*>(audioProcessor.apvts.getParameter("channel_mode")))
            *param = isMono ? 1 : 0;
    };

    setupBtn(oledModeButton, true);
    oledModeButton.setToggleState(true, juce::dontSendNotification);
    oledModeButton.onClick = [this]()
    {
        if (auto* param = dynamic_cast<juce::AudioParameterBool*>(audioProcessor.apvts.getParameter("oled_mode")))
            *param = oledModeButton.getToggleState();
        repaint();
    };

    setupBtn(zeroLatButton, true);
    zeroLatButton.setToggleState(true, juce::dontSendNotification);
    zeroLatButton.onClick = [this]() { setPhaseMode(0); };

    setupBtn(naturalPhaseButton, true);
    naturalPhaseButton.onClick = [this]() { setPhaseMode(1); };

    setupBtn(linearPhaseButton, true);
    linearPhaseButton.onClick = [this]() { setPhaseMode(2); };

    setupBtn(cardPowerButton, true);
    cardPowerButton.onClick = [this]()
    {
        const auto pfx = "band" + juce::String(selectedBandIndex + 1) + "_";
        if (auto* pB = dynamic_cast<juce::AudioParameterBool*>(audioProcessor.apvts.getParameter(pfx + "bypass")))
            *pB = !cardPowerButton.getToggleState();
        repaint();
    };

    setupBtn(cardSoloButton, true);
    cardSoloButton.onClick = [this]()
    {
        const auto pfx = "band" + juce::String(selectedBandIndex + 1) + "_";
        if (auto* pS = dynamic_cast<juce::AudioParameterBool*>(audioProcessor.apvts.getParameter(pfx + "solo")))
            *pS = cardSoloButton.getToggleState();
        repaint();
    };

    setupBtn(cardCloseButton, false);
    cardCloseButton.onClick = [this]()
    {
        showInspectorCard = false;
        layoutInspectorCard();
        repaint();
    };

    setupBtn(cardShapeButton, false);
    cardShapeButton.onClick = [this]()
    {
        const auto pfx = "band" + juce::String(selectedBandIndex + 1) + "_";
        if (auto* pT = dynamic_cast<juce::AudioParameterChoice*>(audioProcessor.apvts.getParameter(pfx + "type")))
            *pT = (pT->getIndex() + 1) % 7;
        repaint();
    };

    setupBtn(cardChannelButton, false);
    cardChannelButton.onClick = [this]()
    {
        const char* chLabels[3] = { "ST", "M", "S" };
        cardChannelRouting = (cardChannelRouting + 1) % 3;
        cardChannelButton.setButtonText(chLabels[cardChannelRouting]);
        repaint();
    };

    setupBtn(cardDynEnableButton, true);
    setupBtn(cardFullBandButton, true);
    setupBtn(cardSidechainButton, true);

    cardThresholdSlider.setRange(-60.0, 0.0, 0.5);
    cardThresholdSlider.setValue(-18.0, juce::dontSendNotification);
    configureMiniSlider(cardThresholdSlider, " dB");
    addAndMakeVisible(cardThresholdSlider);

    cardRatioSlider.setRange(1.0, 20.0, 0.1);
    cardRatioSlider.setValue(2.5, juce::dontSendNotification);
    configureMiniSlider(cardRatioSlider, ":1");
    addAndMakeVisible(cardRatioSlider);

    cardKneeSlider.setRange(0.0, 24.0, 0.5);
    cardKneeSlider.setValue(6.0, juce::dontSendNotification);
    configureMiniSlider(cardKneeSlider, " dB");
    addAndMakeVisible(cardKneeSlider);

    cardAttackSlider.setRange(0.1, 100.0, 0.1);
    cardAttackSlider.setValue(5.0, juce::dontSendNotification);
    configureMiniSlider(cardAttackSlider, " ms");
    addAndMakeVisible(cardAttackSlider);

    cardReleaseSlider.setRange(5.0, 500.0, 1.0);
    cardReleaseSlider.setValue(80.0, juce::dontSendNotification);
    configureMiniSlider(cardReleaseSlider, " ms");
    addAndMakeVisible(cardReleaseSlider);

    setupBtn(settingsGearButton, true);
    settingsGearButton.setToggleState(true, juce::dontSendNotification);
    settingsGearButton.onClick = [this]()
    {
        if (auto* param = dynamic_cast<juce::AudioParameterBool*>(audioProcessor.apvts.getParameter("oled_mode")))
        {
            *param = !param->get();
            oledModeButton.setToggleState(param->get(), juce::dontSendNotification);
            repaint();
        }
    };

    addAndMakeVisible(settingsGearButton);

    sizeScaleComboBox.addItemList({
        "Mini", "Small", "Medium", "Large", "Very Large",
        "100%", "125%", "150%", "175%", "200%", "225%", "250%", "300%"
    }, 1);
    sizeScaleComboBox.setSelectedId(3, juce::dontSendNotification);
    sizeScaleComboBox.onChange = [this]()
    {
        switch (sizeScaleComboBox.getSelectedId())
        {
            case 1:  setSize(960, 665); break;   // Mini
            case 2:  setSize(1280, 665); break;  // Small
            case 3:  setSize(1680, 665); break;  // Medium
            case 4:  setSize(2000, 665); break;  // Large
            case 5:  setSize(2400, 665); break;  // Very Large
            case 6:  setSize(1680, 665); break;  // 100%
            case 7:  setSize(2100, 831); break;  // 125%
            case 8:  setSize(2520, 998); break;  // 150%
            case 9:  setSize(2940, 1164); break; // 175%
            case 10: setSize(3360, 1330); break; // 200%
            case 11: setSize(3780, 1496); break; // 225%
            case 12: setSize(4200, 1663); break; // 250%
            case 13: setSize(5040, 1995); break; // 300%
            default: break;
        }
    };
    addAndMakeVisible(sizeScaleComboBox);

    const juce::StringArray filterTypes { "Bell", "Low Cut", "High Cut", "Low Shelf", "High Shelf", "Notch", "Band Pass" };
    filterTypeBox.addItemList(filterTypes, 1);
    addAndMakeVisible(filterTypeBox);

    cardFilterTypeBox.addItemList(filterTypes, 1);
    addAndMakeVisible(cardFilterTypeBox);

    spectrumModeBox.addItemList({ "Pre + Post", "Pre Only", "Post Only" }, 1);
    addAndMakeVisible(spectrumModeBox);

    auto setupRotary = [this](juce::Slider& s, AnalogKnobLookAndFeel& lnf, const juce::String& suffix, int tbW, int tbH)
    {
        s.setLookAndFeel(&lnf);
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, tbW, tbH);
        s.setDoubleClickReturnValue(true, 0.0);
        if (suffix.isNotEmpty())
            s.setTextValueSuffix(suffix);
        addAndMakeVisible(s);
    };

    setupRotary(inputKnob, silverRimKnobLnf, " dB", 58, 15);
    setupRotary(outputKnob, silverRimKnobLnf, " dB", 58, 15);
    setupRotary(freqKnob, blueKnobLnf, " Hz", 58, 15);
    setupRotary(gainKnob, blueKnobLnf, " dB", 58, 15);
    setupRotary(qKnob, blueKnobLnf, {}, 58, 15);

    setupRotary(cardFreqKnob, blueKnobLnf, " Hz", 58, 13);
    setupRotary(cardGainKnob, blueKnobLnf, " dB", 54, 13);
    setupRotary(cardQKnob, blueKnobLnf, {}, 48, 13);

    scaleKnob.setLookAndFeel(&silverRimKnobLnf);
    scaleKnob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    scaleKnob.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 50, 15);
    scaleKnob.setRange(50.0, 200.0, 1.0);
    scaleKnob.setValue(100.0, juce::dontSendNotification);
    scaleKnob.setDoubleClickReturnValue(true, 100.0);
    scaleKnob.onValueChange = [this]()
    {
        curveScalePercent = static_cast<float>(scaleKnob.getValue());
        repaint();
    };
    addAndMakeVisible(scaleKnob);

    inputAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "input_gain", inputKnob);
    outputAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "output_gain", outputKnob);
    bypassAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(audioProcessor.apvts, "global_bypass", globalBypassButton);
    autoGainAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(audioProcessor.apvts, "autogain_enable", autoGainButton);
    resonanceAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(audioProcessor.apvts, "res_enable", resonanceButton);
    sibilanceAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(audioProcessor.apvts, "deess_enable", sibilanceButton);
    spectrumAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(audioProcessor.apvts, "spectrum_mode", spectrumModeBox);

    attachSelectedBandControls();
    layoutInspectorCard();
    startTimerHz(30);
}

PjesProEqAudioProcessorEditor::~PjesProEqAudioProcessorEditor()
{
    setLookAndFeel(nullptr);
    savePresetButton.setLookAndFeel(nullptr);
    resetFlatButton.setLookAndFeel(nullptr);
    slotAButton.setLookAndFeel(nullptr);
    slotBButton.setLookAndFeel(nullptr);
    abToggleButton.setLookAndFeel(nullptr);
    undoButton.setLookAndFeel(nullptr);
    redoButton.setLookAndFeel(nullptr);
    aiBalanceButton.setLookAndFeel(nullptr);
    globalBypassButton.setLookAndFeel(nullptr);
    autoGainButton.setLookAndFeel(nullptr);
    resonanceButton.setLookAndFeel(nullptr);
    sibilanceButton.setLookAndFeel(nullptr);
    prevBandButton.setLookAndFeel(nullptr);
    nextBandButton.setLookAndFeel(nullptr);
    bandBypassButton.setLookAndFeel(nullptr);
    bandSoloButton.setLookAndFeel(nullptr);
    channelModeButton.setLookAndFeel(nullptr);
    oledModeButton.setLookAndFeel(nullptr);
    zeroLatButton.setLookAndFeel(nullptr);
    naturalPhaseButton.setLookAndFeel(nullptr);
    linearPhaseButton.setLookAndFeel(nullptr);
    cardPowerButton.setLookAndFeel(nullptr);
    cardSoloButton.setLookAndFeel(nullptr);
    cardCloseButton.setLookAndFeel(nullptr);
    cardShapeButton.setLookAndFeel(nullptr);
    cardChannelButton.setLookAndFeel(nullptr);
    cardDynEnableButton.setLookAndFeel(nullptr);
    cardFullBandButton.setLookAndFeel(nullptr);
    cardSidechainButton.setLookAndFeel(nullptr);
    settingsGearButton.setLookAndFeel(nullptr);

    inputKnob.setLookAndFeel(nullptr);
    outputKnob.setLookAndFeel(nullptr);
    freqKnob.setLookAndFeel(nullptr);
    gainKnob.setLookAndFeel(nullptr);
    qKnob.setLookAndFeel(nullptr);
    scaleKnob.setLookAndFeel(nullptr);
    cardFreqKnob.setLookAndFeel(nullptr);
    cardGainKnob.setLookAndFeel(nullptr);
    cardQKnob.setLookAndFeel(nullptr);
}

void PjesProEqAudioProcessorEditor::setPhaseMode(int modeIdx)
{
    phaseModeIndex = juce::jlimit(0, 2, modeIdx);
    zeroLatButton.setToggleState(phaseModeIndex == 0, juce::dontSendNotification);
    naturalPhaseButton.setToggleState(phaseModeIndex == 1, juce::dontSendNotification);
    linearPhaseButton.setToggleState(phaseModeIndex == 2, juce::dontSendNotification);
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*>(audioProcessor.apvts.getParameter("phase_mode")))
        *p = phaseModeIndex;
    repaint();
}

void PjesProEqAudioProcessorEditor::rebuildPresetList()
{
    presetBox.clear(juce::dontSendNotification);
    int itemId = 1;
    for (const auto& fp : audioProcessor.presetManager.getFactoryPresets())
        presetBox.addItem(fp.name, itemId++);
    for (const auto& un : audioProcessor.presetManager.getUserPresetNames())
    {
        bool exists = false;
        for (int i = 0; i < presetBox.getNumItems(); ++i)
            if (presetBox.getItemText(i) == un)
                exists = true;
        if (!exists)
            presetBox.addItem(un, itemId++);
    }
    if (presetBox.getNumItems() > 0 && presetBox.getSelectedId() == 0)
        presetBox.setSelectedItemIndex(0, juce::dontSendNotification);
}

void PjesProEqAudioProcessorEditor::attachSelectedBandControls()
{
    activeFreqAttach.reset();
    activeGainAttach.reset();
    activeQAttach.reset();
    cardFreqAttach.reset();
    cardGainAttach.reset();
    cardQAttach.reset();
    activeTypeAttach.reset();
    activeCardTypeAttach.reset();
    activeBypassAttach.reset();
    activeSoloAttach.reset();

    const int b = selectedBandIndex + 1;
    const auto pfx = "band" + juce::String(b) + "_";

    activeFreqAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, pfx + "freq", freqKnob);
    activeGainAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, pfx + "gain", gainKnob);
    activeQAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, pfx + "q", qKnob);

    cardFreqAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, pfx + "freq", cardFreqKnob);
    cardGainAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, pfx + "gain", cardGainKnob);
    cardQAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, pfx + "q", cardQKnob);

    activeTypeAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(audioProcessor.apvts, pfx + "type", filterTypeBox);
    activeCardTypeAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(audioProcessor.apvts, pfx + "type", cardFilterTypeBox);
    activeBypassAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(audioProcessor.apvts, pfx + "bypass", bandBypassButton);
    activeSoloAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(audioProcessor.apvts, pfx + "solo", bandSoloButton);

    const auto& bp = audioProcessor.bands[static_cast<size_t>(selectedBandIndex)];
    const bool isByp = bp.bypass != nullptr && bp.bypass->load() > 0.5f;
    const bool isSolo = bp.solo != nullptr && bp.solo->load() > 0.5f;
    cardPowerButton.setToggleState(!isByp, juce::dontSendNotification);
    cardSoloButton.setToggleState(isSolo, juce::dontSendNotification);
}

void PjesProEqAudioProcessorEditor::layoutInspectorCard()
{
    const int cardW = 340;
    const int cardH = 176;

    int x = graphBounds.getX() + (graphBounds.getWidth() - cardW) * 56 / 100;
    int y = graphBounds.getBottom() - cardH - 20;

    if (customCardTopLeft.x >= 0.0f && customCardTopLeft.y >= 0.0f)
    {
        x = juce::roundToInt(customCardTopLeft.x);
        y = juce::roundToInt(customCardTopLeft.y);
    }

    x = juce::jlimit(graphBounds.getX() + 6, juce::jmax(graphBounds.getX() + 6, graphBounds.getRight() - cardW - 6), x);
    y = juce::jlimit(graphBounds.getY() + 6, juce::jmax(graphBounds.getY() + 6, graphBounds.getBottom() - cardH - 6), y);

    inspectorCardBounds = juce::Rectangle<int>(x, y, cardW, cardH);

    const bool vis = showInspectorCard;
    cardPowerButton.setVisible(vis);
    cardSoloButton.setVisible(vis);
    cardCloseButton.setVisible(vis);
    cardShapeButton.setVisible(vis);
    cardChannelButton.setVisible(vis);
    cardFilterTypeBox.setVisible(vis);
    cardDynEnableButton.setVisible(vis);
    cardFullBandButton.setVisible(vis);
    cardSidechainButton.setVisible(vis);
    cardFreqKnob.setVisible(vis);
    cardGainKnob.setVisible(vis);
    cardQKnob.setVisible(vis);
    cardThresholdSlider.setVisible(vis);
    cardRatioSlider.setVisible(vis);
    cardKneeSlider.setVisible(vis);
    cardAttackSlider.setVisible(vis);
    cardReleaseSlider.setVisible(vis);

    if (!vis)
        return;

    const int topY = inspectorCardBounds.getY() + 6;
    cardPowerButton.setBounds(inspectorCardBounds.getX() + 8, topY, 22, 18);
    cardSoloButton.setBounds(inspectorCardBounds.getX() + 33, topY, 22, 18);
    cardShapeButton.setBounds(inspectorCardBounds.getX() + 58, topY, 24, 18);
    cardChannelButton.setBounds(inspectorCardBounds.getX() + 85, topY, 26, 18);
    cardFilterTypeBox.setBounds(inspectorCardBounds.getX() + 114, topY, 84, 18);
    cardDynEnableButton.setBounds(inspectorCardBounds.getX() + 202, topY, 34, 18);
    cardFullBandButton.setBounds(inspectorCardBounds.getX() + 239, topY, 36, 18);
    cardSidechainButton.setBounds(inspectorCardBounds.getX() + 278, topY, 32, 18);
    cardCloseButton.setBounds(inspectorCardBounds.getRight() - 26, topY, 20, 18);

    const int knobTop = inspectorCardBounds.getY() + 54;
    const int knobH = 74;
    cardFreqKnob.setBounds(inspectorCardBounds.getX() + 8, knobTop, 68, knobH);
    cardGainKnob.setBounds(inspectorCardBounds.getX() + 78, knobTop, 68, knobH);
    cardQKnob.setBounds(inspectorCardBounds.getX() + 148, knobTop, 62, knobH);

    const int compX = inspectorCardBounds.getX() + 216;
    const int compW = 116;
    int compY = inspectorCardBounds.getY() + 54;
    cardThresholdSlider.setBounds(compX, compY, compW, 16);
    compY += 20;
    cardRatioSlider.setBounds(compX, compY, compW, 16);
    compY += 20;
    cardKneeSlider.setBounds(compX, compY, compW, 16);
    compY += 20;
    cardAttackSlider.setBounds(compX, compY, compW, 16);
    compY += 20;
    cardReleaseSlider.setBounds(compX, compY, compW, 16);
}

void PjesProEqAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();

    topBarBounds = area.removeFromTop(28);
    bottomBarBounds = area.removeFromBottom(88);

    // Narrow side rails leave the majority of the interface for the EQ graph.
    auto leftCol = area.removeFromLeft(96);
    auto rightCol = area.removeFromRight(96);

    graphBounds = area.reduced(4, 6);

    // Exactly one stereo meter and one gain control in each side rail.
    constexpr int sideKnobH = 82;

    auto leftKnobArea = leftCol.removeFromBottom(sideKnobH);
    inputKnob.setBounds(leftKnobArea.reduced(2, 2));

    const auto leftMeterArea = leftCol.reduced(8, 3);
    leftMeterBounds = leftMeterArea.withWidth(56)
        .withX(leftMeterArea.getCentreX() - 28);

    auto rightKnobArea = rightCol.removeFromBottom(sideKnobH);
    outputKnob.setBounds(rightKnobArea.reduced(2, 2));

    const auto rightMeterArea = rightCol.reduced(8, 3);
    rightMeterBounds = rightMeterArea.withWidth(56)
        .withX(rightMeterArea.getCentreX() - 28);

    layoutInspectorCard();

    // Header preset and workflow controls.
    auto topRow = topBarBounds.withTrimmedLeft(128)
                              .withTrimmedRight(104)
                              .reduced(0, 5);

    presetBox.setBounds(topRow.removeFromLeft(140));
    topRow.removeFromLeft(4);

    savePresetButton.setBounds(topRow.removeFromLeft(46));
    topRow.removeFromLeft(3);

    resetFlatButton.setBounds(topRow.removeFromLeft(40));
    topRow.removeFromLeft(6);

    slotAButton.setBounds(topRow.removeFromLeft(24));
    topRow.removeFromLeft(2);

    slotBButton.setBounds(topRow.removeFromLeft(24));
    topRow.removeFromLeft(2);

    abToggleButton.setBounds(topRow.removeFromLeft(32));
    topRow.removeFromLeft(6);

    undoButton.setBounds(topRow.removeFromLeft(42));
    topRow.removeFromLeft(2);

    redoButton.setBounds(topRow.removeFromLeft(42));
    topRow.removeFromLeft(6);

    aiBalanceButton.setBounds(topRow.removeFromLeft(72));

    // Main control panel occupies the central graph width only.
    auto centralControls = bottomBarBounds
        .withX(graphBounds.getX())
        .withWidth(graphBounds.getWidth())
        .reduced(12, 5);

    auto bot = centralControls.withTrimmedTop(10);

    // Left-side global controls.
    auto midLeft = bot.removeFromLeft(216);

    auto topToggles = midLeft.removeFromTop(26);
    globalBypassButton.setBounds(topToggles.removeFromLeft(66));
    topToggles.removeFromLeft(4);

    autoGainButton.setBounds(topToggles.removeFromLeft(54));
    topToggles.removeFromLeft(4);

    resonanceButton.setBounds(topToggles.removeFromLeft(50));

    auto botLeftRow = midLeft.removeFromTop(26).withTrimmedTop(3);

    scaleKnob.setBounds(botLeftRow.removeFromLeft(50));
    botLeftRow.removeFromLeft(5);

    prevBandButton.setBounds(botLeftRow.removeFromLeft(26));
    botLeftRow.removeFromLeft(3);

    nextBandButton.setBounds(botLeftRow.removeFromLeft(26));
    botLeftRow.removeFromLeft(5);

    sibilanceButton.setBounds(botLeftRow.removeFromLeft(74));

    // Central frequency, gain and Q controls align with the graph centre.
    constexpr int knobGroupW = 228;
    const int knobGroupX = graphBounds.getCentreX() - knobGroupW / 2;
    const int knobTop = bottomBarBounds.getY() + 30;
    constexpr int knobH = 54;

    freqKnob.setBounds(knobGroupX, knobTop, 72, knobH);
    gainKnob.setBounds(knobGroupX + 78, knobTop, 72, knobH);
    qKnob.setBounds(knobGroupX + 156, knobTop, 72, knobH);

    // Right-side processing controls. Use a local rectangle;
    // never modify bottomBarBounds while laying out children.
    auto rightArea = bot.removeFromRight(258);

    auto phaseRow = rightArea.removeFromTop(26);
    zeroLatButton.setBounds(phaseRow.removeFromLeft(68));
    phaseRow.removeFromLeft(4);

    naturalPhaseButton.setBounds(phaseRow.removeFromLeft(68));
    phaseRow.removeFromLeft(4);

    linearPhaseButton.setBounds(phaseRow.removeFromLeft(64));

    auto modeRow = rightArea.removeFromTop(26).withTrimmedTop(3);
    filterTypeBox.setBounds(modeRow.removeFromLeft(80));
    modeRow.removeFromLeft(4);

    spectrumModeBox.setBounds(modeRow.removeFromLeft(80));
    modeRow.removeFromLeft(4);

    channelModeButton.setBounds(modeRow.removeFromLeft(60));

    // Keep sizing and settings controls in the free area of the top bar.
    sizeScaleComboBox.setBounds(getWidth() - 260, 4, 122, 20);
    settingsGearButton.setBounds(getWidth() - 130, 5, 18, 18);
}

void PjesProEqAudioProcessorEditor::timerCallback()
{
    animPhase += 0.08f;
    if (animPhase > 1000.0f)
        animPhase = 0.0f;

    audioProcessor.copyPreSpectrum(preSpectrum);
    audioProcessor.copyPostSpectrum(postSpectrum);

    for (size_t i = 0; i < peakHoldSpectrum.size(); ++i)
    {
        const float current = juce::jmax(preSpectrum[i], postSpectrum[i]);
        if (current > peakHoldSpectrum[i])
            peakHoldSpectrum[i] = current;
        else
            peakHoldSpectrum[i] = juce::jmax(-90.0f, peakHoldSpectrum[i] - 0.35f);
    }

    const float inL = audioProcessor.getInputPeakL();
    const float inR = audioProcessor.getInputPeakR();
    const float outL = audioProcessor.getOutputPeakL();
    const float outR = audioProcessor.getOutputPeakR();

    inputPeakHoldL = inL > inputPeakHoldL ? inL : juce::jmax(0.0f, inputPeakHoldL - 0.015f);
    inputPeakHoldR = inR > inputPeakHoldR ? inR : juce::jmax(0.0f, inputPeakHoldR - 0.015f);
    outputPeakHoldL = outL > outputPeakHoldL ? outL : juce::jmax(0.0f, outputPeakHoldL - 0.015f);
    outputPeakHoldR = outR > outputPeakHoldR ? outR : juce::jmax(0.0f, outputPeakHoldR - 0.015f);

    if (cardDynEnableButton.getToggleState())
    {
        const float outDb = outL > 1.0e-5f ? juce::Decibels::gainToDecibels(juce::jmax(outL, outR), -60.0f) : -60.0f;
        const float thresh = static_cast<float>(cardThresholdSlider.getValue());
        const float ratio = juce::jmax(1.0f, static_cast<float>(cardRatioSlider.getValue()));
        const float excess = juce::jmax(0.0f, outDb - thresh);
        const float targetGr = excess > 0.0f ? -(excess * (1.0f - 1.0f / ratio)) : 0.0f;
        simulatedGainReductionDb += (targetGr - simulatedGainReductionDb) * 0.25f;
    }
    else
    {
        simulatedGainReductionDb += (0.0f - simulatedGainReductionDb) * 0.25f;
    }

    repaint();
}

float PjesProEqAudioProcessorEditor::freqToX(double freqHz) const
{
    const double clamped = juce::jlimit(kMinFreq, kMaxFreq, freqHz);
    const double norm = (std::log10(clamped) - std::log10(kMinFreq))
                        / (std::log10(kMaxFreq) - std::log10(kMinFreq));
    return static_cast<float>(graphBounds.getX() + norm * graphBounds.getWidth());
}

double PjesProEqAudioProcessorEditor::xToFreq(float x) const
{
    const double norm = juce::jlimit(0.0, 1.0,
        (static_cast<double>(x) - graphBounds.getX()) / juce::jmax(1, graphBounds.getWidth()));
    return std::pow(10.0, std::log10(kMinFreq) + norm * (std::log10(kMaxFreq) - std::log10(kMinFreq)));
}

float PjesProEqAudioProcessorEditor::gainToY(double gainDb) const
{
    const double scaled = gainDb * (static_cast<double>(curveScalePercent) / 100.0);
    const double norm = (scaled - kMinGain) / (kMaxGain - kMinGain);
    return static_cast<float>(graphBounds.getBottom() - norm * graphBounds.getHeight());
}

double PjesProEqAudioProcessorEditor::yToGain(float y) const
{
    const double norm = juce::jlimit(0.0, 1.0,
        (static_cast<double>(graphBounds.getBottom()) - y) / juce::jmax(1, graphBounds.getHeight()));
    const double rawDb = kMinGain + norm * (kMaxGain - kMinGain);
    return rawDb / (static_cast<double>(curveScalePercent) / 100.0);
}

int PjesProEqAudioProcessorEditor::hitTestBandNode(juce::Point<float> pt) const
{
    for (int i = 0; i < PjesProEqAudioProcessor::numBands; ++i)
    {
        const auto& bp = audioProcessor.bands[static_cast<size_t>(i)];

        if (bp.bypass != nullptr && bp.bypass->load() > 0.5f)
            continue;

        const double f = bp.freq != nullptr ? static_cast<double>(bp.freq->load()) : 1000.0;
        const float nodeY = gainToY(evaluateBandMagnitudeDb(i, f));
        const juce::Point<float> nodePt(freqToX(f), nodeY);
        if (nodePt.getDistanceFrom(pt) <= 13.0f)
            return i;
    }
    return -1;
}

int PjesProEqAudioProcessorEditor::findInactiveBandIndex() const
{
    for (int i = 0; i < PjesProEqAudioProcessor::numBands; ++i)
    {
        const auto& bp = audioProcessor.bands[static_cast<size_t>(i)];
        if (bp.bypass != nullptr && bp.bypass->load() > 0.5f)
            return i;
    }
    return (selectedBandIndex + 1) % PjesProEqAudioProcessor::numBands;
}

void PjesProEqAudioProcessorEditor::mouseMove(const juce::MouseEvent& e)
{
    if (graphBounds.contains(e.getPosition()))
    {
        hoverInGraph = true;
        hoverFreqHz = juce::jlimit(kMinFreq, kMaxFreq, xToFreq(e.position.x));
        hoverGainDb = juce::jlimit(kMinGain, kMaxGain, yToGain(e.position.y));
    }
    else if (hoverInGraph)
    {
        hoverInGraph = false;
    }
}

void PjesProEqAudioProcessorEditor::mouseDown(const juce::MouseEvent& e)
{
    const auto pos = e.getPosition();

    if (leftMeterBounds.contains(pos))
    {
        inputPeakHoldL = audioProcessor.getInputPeakL();
        inputPeakHoldR = audioProcessor.getInputPeakR();
        repaint(leftMeterBounds);
        return;
    }
    if (rightMeterBounds.contains(pos))
    {
        outputPeakHoldL = audioProcessor.getOutputPeakL();
        outputPeakHoldR = audioProcessor.getOutputPeakR();
        repaint(rightMeterBounds);
        return;
    }

    if (showInspectorCard && inspectorCardBounds.contains(pos))
    {
        if (pos.y <= inspectorCardBounds.getY() + 28)
        {
            draggingInspectorCard = true;
            cardDragOffset = pos - inspectorCardBounds.getTopLeft();
        }
        return;
    }

    if (e.mods.isPopupMenu() && graphBounds.contains(pos))
    {
        const int hit = hitTestBandNode(e.position);
        if (hit >= 0)
            selectedBandIndex = hit;
        showInspectorCard = true;
        customCardTopLeft = juce::Point<float>(static_cast<float>(pos.x + 12), static_cast<float>(pos.y - 24));
        attachSelectedBandControls();
        layoutInspectorCard();
        repaint();
        return;
    }

    const int hit = hitTestBandNode(e.position);
    if (hit >= 0)
    {
        selectedBandIndex = hit;
        draggedBandIndex = hit;
        attachSelectedBandControls();
        repaint();
    }
}

void PjesProEqAudioProcessorEditor::mouseDoubleClick(const juce::MouseEvent& e)
{
    if (!graphBounds.contains(e.getPosition()))
        return;

    const int hit = hitTestBandNode(e.position);
    if (hit >= 0)
    {
        const auto pfx = "band" + juce::String(hit + 1) + "_";
        if (auto* pB = dynamic_cast<juce::AudioParameterBool*>(audioProcessor.apvts.getParameter(pfx + "bypass")))
            *pB = true;
        if (hit == selectedBandIndex)
            cardPowerButton.setToggleState(false, juce::dontSendNotification);
        repaint();
        return;
    }

    const int targetBand = findInactiveBandIndex();
    selectedBandIndex = targetBand;

    const double newFreq = juce::jlimit(kMinFreq, kMaxFreq, xToFreq(e.position.x));
    const double newGain = juce::jlimit(kMinGain, kMaxGain, yToGain(e.position.y));
    const auto pfx = "band" + juce::String(targetBand + 1) + "_";

    if (auto* pF = audioProcessor.apvts.getParameter(pfx + "freq"))
        pF->setValueNotifyingHost(pF->convertTo0to1(static_cast<float>(newFreq)));
    if (auto* pG = audioProcessor.apvts.getParameter(pfx + "gain"))
        pG->setValueNotifyingHost(pG->convertTo0to1(static_cast<float>(newGain)));
    if (auto* pB = dynamic_cast<juce::AudioParameterBool*>(audioProcessor.apvts.getParameter(pfx + "bypass")))
        *pB = false;

    attachSelectedBandControls();
    repaint();
}

void PjesProEqAudioProcessorEditor::mouseDrag(const juce::MouseEvent& e)
{
    if (draggingInspectorCard && showInspectorCard)
    {
        const auto newTopLeft = e.getPosition() - cardDragOffset;
        customCardTopLeft = juce::Point<float>(static_cast<float>(newTopLeft.x), static_cast<float>(newTopLeft.y));
        layoutInspectorCard();
        repaint();
        return;
    }

    if (draggedBandIndex < 0 || draggedBandIndex >= PjesProEqAudioProcessor::numBands)
        return;

    const double newFreq = juce::jlimit(kMinFreq, kMaxFreq, xToFreq(e.position.x));
    const auto& band = audioProcessor.bands[static_cast<size_t>(draggedBandIndex)];
    const int filterType = band.type != nullptr
        ? static_cast<int>(band.type->load()) : 0;

    const double currentGain = band.gain != nullptr
        ? static_cast<double>(band.gain->load()) : 0.0;

    double newGain = currentGain;
    const double targetResponseDb = yToGain(e.position.y);

    if (filterType == 0)
        newGain = targetResponseDb;       // Bell
    else if (filterType == 3 || filterType == 4)
        newGain = targetResponseDb * 2.0; // Low Shelf / High Shelf

    newGain = juce::jlimit(kMinGain, kMaxGain, newGain);

    const auto pfx = "band" + juce::String(draggedBandIndex + 1) + "_";

    if (auto* pF = audioProcessor.apvts.getParameter(pfx + "freq"))
        pF->setValueNotifyingHost(pF->convertTo0to1(static_cast<float>(newFreq)));

    if (auto* pG = audioProcessor.apvts.getParameter(pfx + "gain"))
        pG->setValueNotifyingHost(pG->convertTo0to1(static_cast<float>(newGain)));
    repaint();
}

void PjesProEqAudioProcessorEditor::mouseUp(const juce::MouseEvent&)
{
    draggedBandIndex = -1;
    draggingInspectorCard = false;
}

void PjesProEqAudioProcessorEditor::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    if (!graphBounds.contains(e.getPosition()))
        return;

    const int hit = hitTestBandNode(e.position);
    const int target = hit >= 0 ? hit : selectedBandIndex;
    selectedBandIndex = target;

    const auto pfx = "band" + juce::String(target + 1) + "_";
    if (auto* pQ = audioProcessor.apvts.getParameter(pfx + "q"))
    {
        const float delta = wheel.deltaY * (e.mods.isShiftDown() ? 0.02f : 0.08f);
        const float next01 = juce::jlimit(0.0f, 1.0f, pQ->getValue() + delta);
        pQ->setValueNotifyingHost(next01);
        repaint();
    }
}

bool PjesProEqAudioProcessorEditor::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::deleteKey || key == juce::KeyPress::backspaceKey)
    {
        const auto pfx = "band" + juce::String(selectedBandIndex + 1) + "_";
        if (auto* pB = dynamic_cast<juce::AudioParameterBool*>(audioProcessor.apvts.getParameter(pfx + "bypass")))
        {
            *pB = true;
            cardPowerButton.setToggleState(false, juce::dontSendNotification);
            repaint();
            return true;
        }
    }
    return false;
}

double PjesProEqAudioProcessorEditor::evaluateBandMagnitudeDb(int bandIdx, double freqHz) const
{
    const auto& bp = audioProcessor.bands[static_cast<size_t>(bandIdx)];
    const bool bypassed = bp.bypass != nullptr ? (bp.bypass->load() > 0.5f) : false;
    if (bypassed)
        return 0.0;

    const double fs = audioProcessor.getDspSampleRate() > 1000.0 ? audioProcessor.getDspSampleRate() : 44100.0;
    const double f0 = juce::jlimit(20.0, fs * 0.48, bp.freq != nullptr ? static_cast<double>(bp.freq->load()) : 1000.0);
    const double gainDb = bp.gain != nullptr ? static_cast<double>(bp.gain->load()) : 0.0;
    const double q = juce::jlimit(0.1, 18.0, bp.q != nullptr ? static_cast<double>(bp.q->load()) : 1.0);
    const int type = bp.type != nullptr ? static_cast<int>(bp.type->load()) : 0;

    const double w0 = 2.0 * kPi * f0 / fs;
    const double w = 2.0 * kPi * juce::jlimit(20.0, fs * 0.48, freqHz) / fs;
    const double cosW0 = std::cos(w0);
    const double sinW0 = std::sin(w0);
    const double alpha = sinW0 / (2.0 * q);

    double a0 = 1.0, a1 = 0.0, a2 = 0.0, b0 = 1.0, b1 = 0.0, b2 = 0.0;

    switch (type)
    {
        case 1:
            b0 = (1.0 + cosW0) * 0.5;
            b1 = -(1.0 + cosW0);
            b2 = (1.0 + cosW0) * 0.5;
            a0 = 1.0 + alpha;
            a1 = -2.0 * cosW0;
            a2 = 1.0 - alpha;
            break;
        case 2:
            b0 = (1.0 - cosW0) * 0.5;
            b1 = 1.0 - cosW0;
            b2 = (1.0 - cosW0) * 0.5;
            a0 = 1.0 + alpha;
            a1 = -2.0 * cosW0;
            a2 = 1.0 - alpha;
            break;
        case 3:
        {
            const double A = std::pow(10.0, gainDb / 40.0);
            const double twoSq = 2.0 * std::sqrt(A) * alpha;
            b0 = A * ((A + 1.0) - (A - 1.0) * cosW0 + twoSq);
            b1 = 2.0 * A * ((A - 1.0) - (A + 1.0) * cosW0);
            b2 = A * ((A + 1.0) - (A - 1.0) * cosW0 - twoSq);
            a0 = (A + 1.0) + (A - 1.0) * cosW0 + twoSq;
            a1 = -2.0 * ((A - 1.0) + (A + 1.0) * cosW0);
            a2 = (A + 1.0) + (A - 1.0) * cosW0 - twoSq;
            break;
        }
        case 4:
        {
            const double A = std::pow(10.0, gainDb / 40.0);
            const double twoSq = 2.0 * std::sqrt(A) * alpha;
            b0 = A * ((A + 1.0) + (A - 1.0) * cosW0 + twoSq);
            b1 = -2.0 * A * ((A - 1.0) + (A + 1.0) * cosW0);
            b2 = A * ((A + 1.0) + (A - 1.0) * cosW0 - twoSq);
            a0 = (A + 1.0) - (A - 1.0) * cosW0 + twoSq;
            a1 = 2.0 * ((A - 1.0) - (A + 1.0) * cosW0);
            a2 = (A + 1.0) - (A - 1.0) * cosW0 - twoSq;
            break;
        }
        case 5:
            b0 = 1.0;
            b1 = -2.0 * cosW0;
            b2 = 1.0;
            a0 = 1.0 + alpha;
            a1 = -2.0 * cosW0;
            a2 = 1.0 - alpha;
            break;
        case 6:
            b0 = alpha;
            b1 = 0.0;
            b2 = -alpha;
            a0 = 1.0 + alpha;
            a1 = -2.0 * cosW0;
            a2 = 1.0 - alpha;
            break;
        case 0:
        default:
        {
            const double A = std::pow(10.0, gainDb / 40.0);
            b0 = 1.0 + alpha * A;
            b1 = -2.0 * cosW0;
            b2 = 1.0 - alpha * A;
            a0 = 1.0 + alpha / A;
            a1 = -2.0 * cosW0;
            a2 = 1.0 - alpha / A;
            break;
        }
    }

    b0 /= a0; b1 /= a0; b2 /= a0; a1 /= a0; a2 /= a0;

    const double cosW = std::cos(w);
    const double sinW = std::sin(w);
    const double cos2W = std::cos(2.0 * w);
    const double sin2W = std::sin(2.0 * w);

    const double numReal = b0 + b1 * cosW + b2 * cos2W;
    const double numImag = -(b1 * sinW + b2 * sin2W);
    const double denReal = 1.0 + a1 * cosW + a2 * cos2W;
    const double denImag = -(a1 * sinW + a2 * sin2W);

    const double numMagSq = numReal * numReal + numImag * numImag;
    const double denMagSq = juce::jmax(1.0e-18, denReal * denReal + denImag * denImag);
    return 10.0 * std::log10(juce::jmax(1.0e-12, numMagSq / denMagSq));
}

double PjesProEqAudioProcessorEditor::evaluateTotalCurveDb(double freqHz) const
{
    bool anySolo = false;
    for (int i = 0; i < PjesProEqAudioProcessor::numBands; ++i)
    {
        const auto& bp = audioProcessor.bands[static_cast<size_t>(i)];
        const bool bypassed = bp.bypass != nullptr ? (bp.bypass->load() > 0.5f) : false;
        const bool soloed = bp.solo != nullptr ? (bp.solo->load() > 0.5f) : false;
        if (!bypassed && soloed)
            anySolo = true;
    }

    double sumDb = 0.0;
    for (int i = 0; i < PjesProEqAudioProcessor::numBands; ++i)
    {
        const auto& bp = audioProcessor.bands[static_cast<size_t>(i)];
        const bool bypassed = bp.bypass != nullptr ? (bp.bypass->load() > 0.5f) : false;
        const bool soloed = bp.solo != nullptr ? (bp.solo->load() > 0.5f) : false;
        if (!bypassed && (!anySolo || soloed))
            sumDb += evaluateBandMagnitudeDb(i, freqHz);
    }
    return sumDb;
}

void PjesProEqAudioProcessorEditor::drawSegmentedMeter(juce::Graphics& g, juce::Rectangle<int> bounds,
                                                       float peakL, float peakR, float holdL, float holdR,
                                                       bool clipped, const juce::String& title)
{
    g.setColour(juce::Colour(0xff0d1015));
    g.fillRoundedRectangle(bounds.toFloat(), 4.0f);
    g.setColour(juce::Colour(0xff273040));
    g.drawRoundedRectangle(bounds.toFloat().reduced(0.5f), 4.0f, 1.0f);

    g.setColour(juce::Colour(0xfff1f5f9));
    g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
    g.drawText(title, bounds.getX(), bounds.getY() + 3, bounds.getWidth(), 14, juce::Justification::centred);

    const float dbL = peakL > 1.0e-5f ? juce::Decibels::gainToDecibels(peakL, -48.0f) : -48.0f;
    const float dbR = peakR > 1.0e-5f ? juce::Decibels::gainToDecibels(peakR, -48.0f) : -48.0f;
    const float hDbL = holdL > 1.0e-5f ? juce::Decibels::gainToDecibels(holdL, -48.0f) : -48.0f;
    const float hDbR = holdR > 1.0e-5f ? juce::Decibels::gainToDecibels(holdR, -48.0f) : -48.0f;

    const float normL = juce::jlimit(0.0f, 1.0f, (dbL + 48.0f) / 48.0f);
    const float normR = juce::jlimit(0.0f, 1.0f, (dbR + 48.0f) / 48.0f);
    const float hNormL = juce::jlimit(0.0f, 1.0f, (hDbL + 48.0f) / 48.0f);
    const float hNormR = juce::jlimit(0.0f, 1.0f, (hDbR + 48.0f) / 48.0f);

    const int topPad = 20;
    const int botPad = 14;
    const int meterH = juce::jmax(20, bounds.getHeight() - topPad - botPad);
    const int numSegs = 28;
    const float segGap = 1.5f;
    const float segH = juce::jmax(2.0f, (static_cast<float>(meterH) - segGap * (numSegs - 1)) / numSegs);

    const int barW = 7;
    const int leftBarX = bounds.getCentreX() - barW - 2;
    const int rightBarX = bounds.getCentreX() + 2;

    for (int i = 0; i < numSegs; ++i)
    {
        const float segFrac = static_cast<float>(i + 1) / static_cast<float>(numSegs);
        const float y = static_cast<float>(topPad + meterH) - (i + 1) * (segH + segGap);

        juce::Colour activeCol = juce::Colour(0xff22c55e);
        if (segFrac > 0.88f)
            activeCol = juce::Colour(0xffef4444);
        else if (segFrac > 0.62f)
            activeCol = juce::Colour(0xffeab308);

        const juce::Colour offCol(0xff191e27);

        g.setColour(normL >= segFrac ? activeCol : offCol);
        g.fillRect(static_cast<float>(leftBarX), y, static_cast<float>(barW), segH);

        g.setColour(normR >= segFrac ? activeCol : offCol);
        g.fillRect(static_cast<float>(rightBarX), y, static_cast<float>(barW), segH);
    }

    const float holdYL = static_cast<float>(topPad + meterH) - hNormL * static_cast<float>(meterH);
    const float holdYR = static_cast<float>(topPad + meterH) - hNormR * static_cast<float>(meterH);
    g.setColour(juce::Colour(0xfff8fafc));
    g.fillRect(static_cast<float>(leftBarX), holdYL, static_cast<float>(barW), 1.6f);
    g.fillRect(static_cast<float>(rightBarX), holdYR, static_cast<float>(barW), 1.6f);

    g.setColour(clipped ? juce::Colour(0xffef4444) : juce::Colour(0xff94a3b8));
    g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
    g.drawText(clipped ? "CLIP" : "dBFS", bounds.getX(), bounds.getBottom() - 13, bounds.getWidth(), 12, juce::Justification::centred);
}

void PjesProEqAudioProcessorEditor::drawSpectrumAndCurves(juce::Graphics& g, juce::Rectangle<int> area)
{
    juce::ColourGradient wellGrad(juce::Colour(0xff0b0d11), static_cast<float>(area.getX()), static_cast<float>(area.getY()),
                                   juce::Colour(0xff111318), static_cast<float>(area.getX()), static_cast<float>(area.getBottom()), false);
    g.setGradientFill(wellGrad);
    g.fillRoundedRectangle(area.toFloat(), 4.0f);

    g.setColour(juce::Colour(0xff1f242e));
    g.drawRoundedRectangle(area.toFloat().reduced(0.5f), 4.0f, 1.0f);

    const int plotTop = area.getY() + 8;
    const int plotBottom = area.getBottom() - 18;
    const float zeroY = gainToY(0.0);

    const double gridFreqs[] = { 20.0, 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0, 20000.0 };
    const double gridDbs[] = { -12.0, -9.0, -6.0, -3.0, 0.0, 3.0, 6.0, 9.0, 12.0 };

    g.setColour(juce::Colour(0xff3a4150).withAlpha(0.55f));
    for (double f : gridFreqs)
    {
        const float x = freqToX(f);
        for (double db : gridDbs)
        {
            const float y = gainToY(db);
            if (y >= plotTop && y <= plotBottom)
            {
                g.drawHorizontalLine(static_cast<int>(std::round(y)), x - 3.0f, x + 3.0f);
                g.drawVerticalLine(static_cast<int>(std::round(x)), y - 3.0f, y + 3.0f);
            }
        }
    }

    g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
    for (double db : gridDbs)
    {
        const float y = gainToY(db);
        if (y >= plotTop && y <= plotBottom && std::abs(db) > 0.01)
        {
            g.setColour(db >= 0.0 ? juce::Colour(0xff60a5fa) : juce::Colour(0xff4ade80));
            const juce::String dbStr = (db > 0.0 ? "+" : "") + juce::String(static_cast<int>(db));
            g.drawText(dbStr, area.getX() + 6, static_cast<int>(y) - 7, 26, 14, juce::Justification::left);
        }
    }

    g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
    for (double f : gridFreqs)
    {
        const float x = freqToX(f);
        const bool highlight = std::abs(f - 20.0) < 0.1 || std::abs(f - 50.0) < 0.1 || std::abs(f - 1000.0) < 0.1;
        g.setColour(highlight ? juce::Colour(0xff4ade80) : juce::Colour(0xff94a3b8));
        juce::String lbl = f >= 1000.0
            ? (juce::String(juce::roundToInt(f / 1000.0)) + "k")
            : juce::String(juce::roundToInt(f));
        g.drawText(lbl, static_cast<int>(x) - 16, area.getBottom() - 16, 32, 14, juce::Justification::centred);
    }

    auto makeRainbowGradient = [&](float alphaMultiplier) -> juce::ColourGradient
    {
        juce::ColourGradient grad(juce::Colour(0xff06b6d4).withAlpha(alphaMultiplier), static_cast<float>(area.getX()), 0.0f,
                                  juce::Colour(0xffef4444).withAlpha(alphaMultiplier), static_cast<float>(area.getRight()), 0.0f, false);
        grad.addColour(0.18, juce::Colour(0xff3b82f6).withAlpha(alphaMultiplier));
        grad.addColour(0.42, juce::Colour(0xffa855f7).withAlpha(alphaMultiplier));
        grad.addColour(0.65, juce::Colour(0xffec4899).withAlpha(alphaMultiplier));
        grad.addColour(0.84, juce::Colour(0xfff97316).withAlpha(alphaMultiplier));
        return grad;
    };

    const int specMode = audioProcessor.spectrumModeParam != nullptr
        ? static_cast<int>(audioProcessor.spectrumModeParam->load()) : 0;
    const double fs = audioProcessor.getDspSampleRate() > 1000.0 ? audioProcessor.getDspSampleRate() : 44100.0;
    const int bins = DspEngine::numSpectrumBins;

    auto sampleSmoothedDb = [&](const std::array<float, DspEngine::numSpectrumBins>& src, double targetFreq) -> float
    {
        const double binWidth = fs / static_cast<double>(DspEngine::fftSize);
        const double centerBin = targetFreq / juce::jmax(1.0, binWidth);
        const int halfSpan = juce::jlimit(1, 14, static_cast<int>(centerBin * 0.065));
        const int i0 = juce::jlimit(1, bins - 1, static_cast<int>(centerBin) - halfSpan);
        const int i1 = juce::jlimit(1, bins - 1, static_cast<int>(centerBin) + halfSpan);
        float maxDb = -95.0f;
        for (int i = i0; i <= i1; ++i)
            maxDb = juce::jmax(maxDb, src[static_cast<size_t>(i)]);
        return maxDb;
    };

    auto drawRainbowRta = [&](const std::array<float, DspEngine::numSpectrumBins>& src, float fillAlpha, float strokeAlpha, float strokeWidth)
    {
        juce::Path p;
        const int numPts = 240;
        for (int i = 0; i <= numPts; ++i)
        {
            const float normX = static_cast<float>(i) / static_cast<float>(numPts);
            const float x = static_cast<float>(area.getX()) + normX * static_cast<float>(area.getWidth());
            const double f = xToFreq(x);
            const float dbVal = sampleSmoothedDb(src, f);
            const float normDb = juce::jlimit(0.0f, 1.0f, (dbVal + 85.0f) / 85.0f);
            const float y = static_cast<float>(plotBottom) - normDb * static_cast<float>(plotBottom - plotTop);
            if (i == 0) p.startNewSubPath(x, y);
            else p.lineTo(x, y);
        }

        juce::Path fillP(p);
        fillP.lineTo(static_cast<float>(area.getRight()), static_cast<float>(plotBottom));
        fillP.lineTo(static_cast<float>(area.getX()), static_cast<float>(plotBottom));
        fillP.closeSubPath();

        g.setGradientFill(makeRainbowGradient(fillAlpha));
        g.fillPath(fillP);

        g.setGradientFill(makeRainbowGradient(strokeAlpha));
        g.strokePath(p, juce::PathStrokeType(strokeWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    };

    if (specMode == 0 || specMode == 1)
        drawRainbowRta(preSpectrum, 0.14f, 0.45f, 1.15f);
    if (specMode == 0 || specMode == 2)
        drawRainbowRta(postSpectrum, 0.24f, 0.72f, 1.45f);

    auto isBandActiveOnGraph = [&](int b) -> bool
    {
        if (b < 0 || b >= PjesProEqAudioProcessor::numBands)
            return false;

        const auto& bp = audioProcessor.bands[static_cast<size_t>(b)];
        const bool bypassed = bp.bypass != nullptr ? (bp.bypass->load() > 0.5f) : false;
        if (bypassed)
            return false;

        // Every enabled band must have a visible curve and node,
        // including flat or zero-gain bands.
        return true;
    };

    const int numPts = 220;

    for (int b = 0; b < PjesProEqAudioProcessor::numBands; ++b)
    {
        if (!isBandActiveOnGraph(b))
            continue;

        juce::Path bpPath;
        for (int i = 0; i <= numPts; ++i)
        {
            const float x = static_cast<float>(area.getX()) + (static_cast<float>(i) / numPts) * static_cast<float>(area.getWidth());
            const double f = xToFreq(x);
            const float y = gainToY(evaluateBandMagnitudeDb(b, f));
            if (i == 0) bpPath.startNewSubPath(x, y);
            else bpPath.lineTo(x, y);
        }

        juce::Path shaded(bpPath);
        shaded.lineTo(static_cast<float>(area.getRight()), zeroY);
        shaded.lineTo(static_cast<float>(area.getX()), zeroY);
        shaded.closeSubPath();

        auto bandFillGrad = makeRainbowGradient(b == selectedBandIndex ? 0.52f : 0.34f);
        g.setGradientFill(bandFillGrad);
        g.fillPath(shaded);

        auto bandStrokeGrad = makeRainbowGradient(b == selectedBandIndex ? 0.98f : 0.72f);
        g.setGradientFill(bandStrokeGrad);
        g.strokePath(bpPath, juce::PathStrokeType(b == selectedBandIndex ? 2.0f : 1.3f,
                                                  juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    juce::Path totalPath;
    for (int i = 0; i <= numPts; ++i)
    {
        const float x = static_cast<float>(area.getX()) + (static_cast<float>(i) / numPts) * static_cast<float>(area.getWidth());
        const double f = xToFreq(x);
        const float y = gainToY(evaluateTotalCurveDb(f));
        if (i == 0) totalPath.startNewSubPath(x, y);
        else totalPath.lineTo(x, y);
    }

    juce::Path totalFill(totalPath);
    totalFill.lineTo(static_cast<float>(area.getRight()), zeroY);
    totalFill.lineTo(static_cast<float>(area.getX()), zeroY);
    totalFill.closeSubPath();

    auto totalFillGrad = makeRainbowGradient(0.45f);
    g.setGradientFill(totalFillGrad);
    g.fillPath(totalFill);

    g.setColour(juce::Colour(0xff94a3b8).withAlpha(0.55f));
    g.drawHorizontalLine(static_cast<int>(std::round(zeroY)), static_cast<float>(area.getX() + 2), static_cast<float>(area.getRight() - 2));

    auto totalStrokeGrad = makeRainbowGradient(1.0f);
    g.setGradientFill(totalStrokeGrad);
    g.strokePath(totalPath, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    for (int b = 0; b < PjesProEqAudioProcessor::numBands; ++b)
    {
        if (!isBandActiveOnGraph(b))
            continue;

        const auto& bp = audioProcessor.bands[static_cast<size_t>(b)];
        const double f = bp.freq != nullptr ? static_cast<double>(bp.freq->load()) : 1000.0;
        const float cx = freqToX(f);
        const float cy = gainToY(evaluateBandMagnitudeDb(b, f));
        const bool isSelected = (b == selectedBandIndex);

        const float r = isSelected ? 10.5f : 8.0f;
        g.setColour(bp.colour.withAlpha(isSelected ? 0.36f : 0.22f));
        g.fillEllipse(cx - r * 1.5f, cy - r * 1.5f, r * 3.0f, r * 3.0f);

        g.setColour(bp.colour);
        g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);

        g.setColour(isSelected ? juce::Colours::white : juce::Colour(0xff090c11));
        g.drawEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f, isSelected ? 2.2f : 1.3f);

        g.setColour(juce::Colours::white);
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        g.drawText(juce::String(b + 1), static_cast<int>(cx - r), static_cast<int>(cy - r),
                   juce::roundToInt(r * 2.0f), juce::roundToInt(r * 2.0f), juce::Justification::centred);
    }

    if (hoverInGraph)
    {
        const auto& sbp = audioProcessor.bands[static_cast<size_t>(selectedBandIndex)];
        const float selQ = sbp.q != nullptr ? sbp.q->load() : 1.0f;
        const juce::String hoverText = formatFreqLabel(hoverFreqHz) + "  "
            + (hoverGainDb >= 0.0 ? "+" : "") + juce::String(hoverGainDb, 1) + " dB  Q " + juce::String(selQ, 2);
        g.setColour(juce::Colour(0xe00f172a));
        g.fillRoundedRectangle(static_cast<float>(area.getRight() - 196), static_cast<float>(area.getY() + 8), 186.0f, 20.0f, 4.0f);
        g.setColour(juce::Colour(0xfff8fafc));
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.drawText(hoverText, area.getRight() - 194, area.getY() + 8, 182, 20, juce::Justification::centred);
    }
}

void PjesProEqAudioProcessorEditor::drawInspectorCard(juce::Graphics& g, juce::Rectangle<int> card)
{
    const auto& bp = audioProcessor.bands[static_cast<size_t>(selectedBandIndex)];
    const auto cardF = card.toFloat();
    const float cornerR = 8.0f;

    // Layer 1: Base shadow & backplate (dark studio gray)
    g.setColour(juce::Colour(0xa8000000));
    g.fillRoundedRectangle(cardF.translated(0.0f, 3.0f), cornerR);

    g.setColour(juce::Colour(0xff1e2229));
    g.fillRoundedRectangle(cardF, cornerR);

    // Layer 2: Stepped mid-gray studio chassis plate
    const auto midPlate = cardF.reduced(1.5f, 1.5f);
    juce::ColourGradient midGrad(juce::Colour(0xff323741), midPlate.getX(), midPlate.getY(),
                                 juce::Colour(0xff23272f), midPlate.getX(), midPlate.getBottom(), false);
    g.setGradientFill(midGrad);
    g.fillRoundedRectangle(midPlate, juce::jmax(2.0f, cornerR - 1.5f));

    // Top bevel highlight across the studio gray plate
    g.setColour(juce::Colour(0xff6b7280).withAlpha(0.45f));
    g.drawLine(midPlate.getX() + 6.0f, midPlate.getY() + 0.75f,
               midPlate.getRight() - 6.0f, midPlate.getY() + 0.75f, 1.0f);

    // Outer gray frame stroke
    g.setColour(juce::Colour(0xff4b5260));
    g.drawRoundedRectangle(cardF.reduced(0.5f), cornerR, 1.0f);

    // Layer 3: Recessed readout tray
    const auto tray = juce::Rectangle<float>(cardF.getX() + 8.0f, cardF.getY() + 24.0f,
                                           cardF.getWidth() - 16.0f, 18.0f);
    g.setColour(juce::Colour(0xff171a20));
    g.fillRoundedRectangle(tray, 4.0f);
    g.setColour(juce::Colour(0xff3f4654));
    g.drawRoundedRectangle(tray.reduced(0.5f), 4.0f, 0.8f);

    const double fVal = bp.freq != nullptr ? static_cast<double>(bp.freq->load()) : 1000.0;
    const double gVal = bp.gain != nullptr ? static_cast<double>(bp.gain->load()) : 0.0;
    const double qVal = bp.q != nullptr ? static_cast<double>(bp.q->load()) : 1.0;

    g.setColour(juce::Colour(0xfff1f5f9));
    g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    g.drawText("B" + juce::String(selectedBandIndex + 1) + "   "
               + formatFreqLabel(fVal) + "   "
               + (gVal >= 0.0 ? "+" : "") + juce::String(gVal, 1) + " dB   Q " + juce::String(qVal, 2),
               tray.toNearestInt().reduced(6, 0), juce::Justification::centredLeft);

    // Parameter labels over FREQ, GAIN, Q knobs in layered gray tags
    auto drawGrayTag = [&](const juce::Component& knob, const juce::String& label)
    {
        if (!knob.isVisible())
            return;
        const auto b = knob.getBounds();
        const float w = juce::jmax(32.0f, static_cast<float>(b.getWidth()) - 8.0f);
        const float x = static_cast<float>(b.getCentreX()) - w * 0.5f;
        const float y = static_cast<float>(b.getY()) - 12.0f;

        g.setColour(juce::Colour(0xff1b1f26));
        g.fillRoundedRectangle(x, y, w, 11.0f, 3.0f);
        g.setColour(juce::Colour(0xff9ca3af));
        g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
        g.drawText(label, juce::roundToInt(x), juce::roundToInt(y), juce::roundToInt(w), 11, juce::Justification::centred);
    };

    drawGrayTag(cardFreqKnob, "FREQ");
    drawGrayTag(cardGainKnob, "GAIN");
    drawGrayTag(cardQKnob,    "Q");

    // Layer 4: Dynamics / gain-reduction well in layered gray
    const int compX = card.getX() + 216;
    const int compW = 116;
    g.setColour(juce::Colour(0xffcbd5e1));
    g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
    g.drawText("COMP / DYN", compX, card.getY() + 44, compW, 11, juce::Justification::left);

    const float grNorm = juce::jlimit(0.0f, 1.0f, std::abs(simulatedGainReductionDb) / 18.0f);
    const int grBarY = card.getBottom() - 15;
    const auto grRect = juce::Rectangle<float>(static_cast<float>(compX), static_cast<float>(grBarY),
                                             static_cast<float>(compW), 9.0f);

    g.setColour(juce::Colour(0xff15181e));
    g.fillRoundedRectangle(grRect, 3.0f);
    if (grNorm > 0.005f)
    {
        g.setColour(juce::Colour(0xff9ca3af));
        g.fillRoundedRectangle(grRect.reduced(1.0f).withWidth(juce::jmax(2.0f, grNorm * (grRect.getWidth() - 2.0f))), 2.0f);
    }
    g.setColour(juce::Colour(0xff4b5260));
    g.drawRoundedRectangle(grRect, 3.0f, 0.9f);
}

void PjesProEqAudioProcessorEditor::paint(juce::Graphics& g)
{
    const bool oled = audioProcessor.oledModeParam == nullptr || audioProcessor.oledModeParam->load() > 0.5f;
    g.fillAll(oled ? juce::Colour(0xff090b10) : juce::Colour(0xff141820));

    g.setColour(juce::Colour(0xff121620));
    g.fillRect(topBarBounds);
    g.setColour(juce::Colour(0xff2a3346));
    g.drawHorizontalLine(topBarBounds.getBottom() - 1, 0.0f, static_cast<float>(getWidth()));

    g.setColour(juce::Colours::white);
    g.setFont(juce::FontOptions(14.0f, juce::Font::bold));
    g.drawText("PJES PRO EQ", 12, topBarBounds.getY(), 120, topBarBounds.getHeight(), juce::Justification::centredLeft);

    const int brandRightX = getWidth() - 10;
    g.setColour(juce::Colours::white);
    g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
    g.drawText("pjes-eq", brandRightX - 72, topBarBounds.getY(), 72, topBarBounds.getHeight(), juce::Justification::centredRight);
    g.setColour(juce::Colour(0xff38bdf8));
    g.drawLine(static_cast<float>(brandRightX - 88), static_cast<float>(topBarBounds.getCentreY()),
               static_cast<float>(brandRightX - 76), static_cast<float>(topBarBounds.getCentreY()), 1.8f);

    drawSegmentedMeter(g, leftMeterBounds,
                       audioProcessor.getInputPeakL(), audioProcessor.getInputPeakR(),
                       inputPeakHoldL, inputPeakHoldR,
                       audioProcessor.hasInputClipped(), "IN");
    drawSegmentedMeter(g, rightMeterBounds,
                       audioProcessor.getOutputPeakL(), audioProcessor.getOutputPeakR(),
                       outputPeakHoldL, outputPeakHoldR,
                       audioProcessor.hasOutputClipped(), "OUT");

    drawSpectrumAndCurves(g, graphBounds);

    if (showInspectorCard)
        drawInspectorCard(g, inspectorCardBounds);

    // Central EQ control panel, aligned to the spectrum graph.
    const auto centralPanel = bottomBarBounds
        .withX(graphBounds.getX())
        .withWidth(graphBounds.getWidth());

    g.setColour(juce::Colour(0xff11151f));
    g.fillRect(centralPanel);

    g.setColour(juce::Colour(0xff2a3346));
    g.drawHorizontalLine(
        bottomBarBounds.getY(),
        static_cast<float>(graphBounds.getX()),
        static_cast<float>(graphBounds.getRight()));

    // Separate the two meter rails visually from the central workspace.
    g.setColour(juce::Colour(0xff263044));
    g.drawVerticalLine(
        graphBounds.getX() - 1,
        static_cast<float>(topBarBounds.getBottom()),
        static_cast<float>(bottomBarBounds.getBottom()));

    g.drawVerticalLine(
        graphBounds.getRight(),
        static_cast<float>(topBarBounds.getBottom()),
        static_cast<float>(bottomBarBounds.getBottom()));

    const auto& bp = audioProcessor.bands[static_cast<size_t>(selectedBandIndex)];
    const int typeIdx = bp.type != nullptr
        ? static_cast<int>(bp.type->load()) : 0;

    const juce::String typeNames[] = {
        "BELL", "LOW CUT", "HIGH CUT", "LOW SHELF",
        "HIGH SHELF", "NOTCH", "BAND PASS"
    };

    const juce::String bandHeader =
        "BAND " + juce::String(selectedBandIndex + 1) + "  "
        + typeNames[juce::jlimit(0, 6, typeIdx)];

    g.setColour(juce::Colour(0xff38bdf8));
    g.setFont(juce::FontOptions(10.0f, juce::Font::bold));

    g.drawText(
        bandHeader,
        graphBounds.getCentreX() - 115,
        bottomBarBounds.getY() + 2,
        230,
        13,
        juce::Justification::centred);

    const int knobGroupX = graphBounds.getCentreX() - 114;

    g.setColour(juce::Colour(0xffe2e8f0));
    g.setFont(juce::FontOptions(9.5f, juce::Font::bold));

    g.drawText("FREQ", knobGroupX,
        bottomBarBounds.getY() + 17, 72, 11,
        juce::Justification::centred);

    g.drawText("GAIN", knobGroupX + 78,
        bottomBarBounds.getY() + 17, 72, 11,
        juce::Justification::centred);

    g.drawText("Q", knobGroupX + 156,
        bottomBarBounds.getY() + 17, 72, 11,
        juce::Justification::centred);

    // Side gain labels remain beneath their corresponding meter rails.
    g.drawText("INPUT",
        inputKnob.getX(), inputKnob.getY() - 10,
        inputKnob.getWidth(), 11,
        juce::Justification::centred);

    g.drawText("OUTPUT",
        outputKnob.getX(), outputKnob.getY() - 10,
        outputKnob.getWidth(), 11,
        juce::Justification::centred);

    g.setColour(juce::Colour(0xff64748b));
    g.setFont(juce::FontOptions(9.0f));
    g.drawText("VST3 / AU  •  PJES Technologies", 10, getHeight() - 19, 200, 15, juce::Justification::left);
}

void PjesProEqAudioProcessorEditor::paintOverChildren(juce::Graphics& g)
{
    auto drawLed = [&g](const juce::Button& btn, juce::Colour activeCol)
    {
        if (!btn.isVisible())
            return;
        const auto b = btn.getBounds();
        const float cx = static_cast<float>(b.getX()) + 9.0f;
        const float cy = static_cast<float>(b.getCentreY());
        const bool on = btn.getToggleState();

        if (on)
        {
            g.setColour(activeCol.withAlpha(0.45f));
            g.fillEllipse(cx - 5.5f, cy - 5.5f, 11.0f, 11.0f);
            g.setColour(activeCol);
            g.fillEllipse(cx - 3.2f, cy - 3.2f, 6.4f, 6.4f);
            g.setColour(juce::Colours::white);
            g.fillEllipse(cx - 1.2f, cy - 1.2f, 2.4f, 2.4f);
        }
        else
        {
            g.setColour(juce::Colour(0xff1e293b));
            g.fillEllipse(cx - 3.0f, cy - 3.0f, 6.0f, 6.0f);
            g.setColour(juce::Colour(0xff64748b));
            g.drawEllipse(cx - 3.0f, cy - 3.0f, 6.0f, 6.0f, 0.9f);
        }
    };

    drawLed(globalBypassButton, juce::Colour(0xffef4444));
    drawLed(autoGainButton, juce::Colour(0xff22c55e));
    drawLed(zeroLatButton, juce::Colour(0xff22c55e));
    drawLed(resonanceButton, juce::Colour(0xfff59e0b));
    drawLed(sibilanceButton, juce::Colour(0xff38bdf8));
}
