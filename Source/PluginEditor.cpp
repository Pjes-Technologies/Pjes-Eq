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
}

void AnalogKnobLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                             float sliderPosProportional, float rotaryStartAngle,
                                             float rotaryEndAngle, juce::Slider&)
{
    const float radius = juce::jmin(width, height) * 0.42f;
    if (radius <= 4.0f)
        return;

    const float centreX = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
    const float centreY = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    const int numTicks = 11;
    for (int i = 0; i < numTicks; ++i)
    {
        const float t = static_cast<float>(i) / static_cast<float>(numTicks - 1);
        const float tickAngle = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
        const float innerR = radius + 2.5f;
        const float outerR = radius + 6.0f;
        const float x1 = centreX + innerR * std::sin(tickAngle);
        const float y1 = centreY - innerR * std::cos(tickAngle);
        const float x2 = centreX + outerR * std::sin(tickAngle);
        const float y2 = centreY - outerR * std::cos(tickAngle);
        g.setColour(juce::Colour(0xff475569));
        g.drawLine(x1, y1, x2, y2, 1.2f);
    }

    g.setColour(juce::Colour(0xaa000000));
    g.fillEllipse(centreX - radius + 1.5f, centreY - radius + 2.5f, radius * 2.0f, radius * 2.0f);

    if (style == Style::BlueAnalog)
    {
        juce::ColourGradient capGrad(juce::Colour(0xff60a5fa), centreX - radius * 0.4f, centreY - radius * 0.5f,
                                     juce::Colour(0xff1d4ed8), centreX + radius * 0.5f, centreY + radius * 0.6f, true);
        g.setGradientFill(capGrad);
        g.fillEllipse(centreX - radius, centreY - radius, radius * 2.0f, radius * 2.0f);

        g.setColour(juce::Colour(0xff93c5fd).withAlpha(0.65f));
        g.drawEllipse(centreX - radius + 0.8f, centreY - radius + 0.8f, (radius - 0.8f) * 2.0f, (radius - 0.8f) * 2.0f, 1.4f);

        const float innerR = radius * 0.72f;
        g.setColour(juce::Colour(0xff2563eb));
        g.fillEllipse(centreX - innerR, centreY - innerR, innerR * 2.0f, innerR * 2.0f);

        const float px = centreX + (radius * 0.82f) * std::sin(angle);
        const float py = centreY - (radius * 0.82f) * std::cos(angle);
        g.setColour(juce::Colours::white);
        g.drawLine(centreX, centreY, px, py, 2.5f);
    }
    else
    {
        juce::ColourGradient bodyGrad(juce::Colour(0xff2d333d), centreX - radius * 0.4f, centreY - radius * 0.5f,
                                     juce::Colour(0xff0d1015), centreX + radius * 0.5f, centreY + radius * 0.6f, true);
        g.setGradientFill(bodyGrad);
        g.fillEllipse(centreX - radius, centreY - radius, radius * 2.0f, radius * 2.0f);

        g.setColour(juce::Colour(0xff475569));
        g.drawEllipse(centreX - radius + 0.6f, centreY - radius + 0.6f, (radius - 0.6f) * 2.0f, (radius - 0.6f) * 2.0f, 1.2f);

        const float innerR = radius * 0.68f;
        g.setColour(juce::Colour(0xff141820));
        g.fillEllipse(centreX - innerR, centreY - innerR, innerR * 2.0f, innerR * 2.0f);

        const juce::Colour lightCol = juce::Colour(0xff38bdf8);
        const float lightDist = radius * 0.70f;
        const float lx = centreX + lightDist * std::sin(angle);
        const float ly = centreY - lightDist * std::cos(angle);

        g.setColour(lightCol.withAlpha(0.35f));
        g.fillEllipse(lx - 6.0f, ly - 6.0f, 12.0f, 12.0f);
        g.setColour(lightCol);
        g.fillEllipse(lx - 3.0f, ly - 3.0f, 6.0f, 6.0f);
        g.setColour(juce::Colours::white);
        g.fillEllipse(lx - 1.3f, ly - 1.3f, 2.6f, 2.6f);
    }
}

PjesProEqAudioProcessorEditor::PjesProEqAudioProcessorEditor(PjesProEqAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor(p)
{
    setSize(defaultWidth, defaultHeight);
    setResizable(true, true);
    setResizeLimits(880, 640, 1920, 1200);

    addAndMakeVisible(presetBox);
    rebuildPresetList();
    presetBox.onChange = [this]()
    {
        const auto text = presetBox.getText();
        if (text.isNotEmpty() && audioProcessor.presetManager.loadPresetByName(text))
        {
            attachSelectedBandControls();
            repaint();
        }
    };

    auto setupBtn = [this](juce::TextButton& btn, bool toggle = false)
    {
        btn.setClickingTogglesState(toggle);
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
        showInspectorCard = true;
        attachSelectedBandControls();
        layoutInspectorCard();
        repaint();
    };

    setupBtn(nextBandButton);
    nextBandButton.onClick = [this]()
    {
        selectedBandIndex = (selectedBandIndex + 1) % PjesProEqAudioProcessor::numBands;
        showInspectorCard = true;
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

    filterTypeBox.addItemList({ "Bell", "Low Cut", "High Cut", "Low Shelf", "High Shelf", "Notch", "Band Pass" }, 1);
    addAndMakeVisible(filterTypeBox);

    spectrumModeBox.addItemList({ "Pre + Post", "Pre Only", "Post Only" }, 1);
    addAndMakeVisible(spectrumModeBox);

    auto setupRotary = [this](juce::Slider& s, AnalogKnobLookAndFeel& lnf, const juce::String& suffix = {})
    {
        s.setLookAndFeel(&lnf);
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 16);
        if (suffix.isNotEmpty())
            s.setTextValueSuffix(suffix);
        addAndMakeVisible(s);
    };

    setupRotary(inputKnob, blackLitKnobLnf, " dB");
    setupRotary(outputKnob, blackLitKnobLnf, " dB");
    setupRotary(freqKnob, blueKnobLnf, " Hz");
    setupRotary(gainKnob, blueKnobLnf, " dB");
    setupRotary(qKnob, blueKnobLnf);

    scaleKnob.setLookAndFeel(&blackLitKnobLnf);
    scaleKnob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    scaleKnob.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 52, 16);
    scaleKnob.setRange(50.0, 200.0, 1.0);
    scaleKnob.setValue(100.0, juce::dontSendNotification);
    scaleKnob.onValueChange = [this]()
    {
        curveScalePercent = static_cast<float>(scaleKnob.getValue());
        repaint();
    };
    addAndMakeVisible(scaleKnob);

    auto setupCardSlider = [this](juce::Slider& s, const juce::String& suffix)
    {
        s.setSliderStyle(juce::Slider::LinearHorizontal);
        s.setTextBoxStyle(juce::Slider::TextBoxRight, false, 58, 16);
        if (suffix.isNotEmpty())
            s.setTextValueSuffix(suffix);
        addAndMakeVisible(s);
    };

    setupCardSlider(cardFreqSlider, " Hz");
    setupCardSlider(cardGainSlider, " dB");
    setupCardSlider(cardQSlider, "");
    setupCardSlider(cardRatioSlider, ":1");
    setupCardSlider(cardKneeSlider, " dB");
    setupCardSlider(cardReleaseSlider, " ms");

    inputAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "input_gain", inputKnob);
    outputAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "output_gain", outputKnob);
    bypassAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(audioProcessor.apvts, "global_bypass", globalBypassButton);
    autoGainAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(audioProcessor.apvts, "autogain_enable", autoGainButton);
    resonanceAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(audioProcessor.apvts, "resonance_enable", resonanceButton);
    sibilanceAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(audioProcessor.apvts, "deesser_enable", sibilanceButton);
    spectrumAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(audioProcessor.apvts, "spectrum_mode", spectrumModeBox);

    cardRatioAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "dyn_ratio", cardRatioSlider);
    cardKneeAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "dyn_knee", cardKneeSlider);
    cardReleaseAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "dyn_release", cardReleaseSlider);

    attachSelectedBandControls();
    startTimerHz(30);
}

PjesProEqAudioProcessorEditor::~PjesProEqAudioProcessorEditor()
{
    inputKnob.setLookAndFeel(nullptr);
    outputKnob.setLookAndFeel(nullptr);
    freqKnob.setLookAndFeel(nullptr);
    gainKnob.setLookAndFeel(nullptr);
    qKnob.setLookAndFeel(nullptr);
    scaleKnob.setLookAndFeel(nullptr);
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
    activeTypeAttach.reset();
    activeBypassAttach.reset();
    activeSoloAttach.reset();

    cardFreqAttach.reset();
    cardGainAttach.reset();
    cardQAttach.reset();

    const int b = selectedBandIndex + 1;
    const auto pfx = "band" + juce::String(b) + "_";

    activeFreqAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, pfx + "freq", freqKnob);
    activeGainAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, pfx + "gain", gainKnob);
    activeQAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, pfx + "q", qKnob);
    activeTypeAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(audioProcessor.apvts, pfx + "type", filterTypeBox);
    activeBypassAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(audioProcessor.apvts, pfx + "bypass", bandBypassButton);
    activeSoloAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(audioProcessor.apvts, pfx + "solo", bandSoloButton);
    const auto& bp = audioProcessor.bands[static_cast<size_t>(selectedBandIndex)];
    const bool isByp = bp.bypass != nullptr && bp.bypass->load() > 0.5f;
    const bool isSolo = bp.solo != nullptr && bp.solo->load() > 0.5f;
    cardPowerButton.setToggleState(!isByp, juce::dontSendNotification);
    cardSoloButton.setToggleState(isSolo, juce::dontSendNotification);


    cardFreqAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, pfx + "freq", cardFreqSlider);
    cardGainAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, pfx + "gain", cardGainSlider);
    cardQAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, pfx + "q", cardQSlider);
}

void PjesProEqAudioProcessorEditor::layoutInspectorCard()
{
    const int cardW = juce::jmin(420, juce::jmax(320, graphBounds.getWidth() / 2));
    const int cardH = 216;

    int x = graphBounds.getRight() - cardW - 18;
    int y = graphBounds.getBottom() - cardH - 18;

    if (customCardTopLeft.x >= 0.0f && customCardTopLeft.y >= 0.0f)
    {
        x = juce::roundToInt(customCardTopLeft.x);
        y = juce::roundToInt(customCardTopLeft.y);
    }

    x = juce::jlimit(graphBounds.getX() + 6, juce::jmax(graphBounds.getX() + 6, graphBounds.getRight() - cardW - 6), x);
    y = juce::jlimit(graphBounds.getY() + 6, juce::jmax(graphBounds.getY() + 6, graphBounds.getBottom() - cardH - 6), y);

    inspectorCardBounds = juce::Rectangle<int>(x, y, cardW, cardH);
    inspectorCloseBounds = juce::Rectangle<int>(
        inspectorCardBounds.getRight() - 28,
        inspectorCardBounds.getY() + 8,
        20,
        20);

    const bool vis = showInspectorCard;
    cardFreqSlider.setVisible(vis);
    cardGainSlider.setVisible(vis);
    cardQSlider.setVisible(vis);
    cardRatioSlider.setVisible(vis);
    cardKneeSlider.setVisible(vis);
    cardReleaseSlider.setVisible(vis);

    if (!vis)
        return;

    auto rowsArea = inspectorCardBounds.reduced(10, 8).withTrimmedTop(24);
    const int rowH = juce::jmax(22, rowsArea.getHeight() / 6);
    const int labelW = 54;

    juce::Slider* sliders[6] = {
        &cardFreqSlider, &cardGainSlider, &cardQSlider,
        &cardRatioSlider, &cardKneeSlider, &cardReleaseSlider
    };

    for (int i = 0; i < 6; ++i)
    {
        auto row = rowsArea.removeFromTop(rowH);
        row.removeFromLeft(labelW);
        sliders[i]->setBounds(row.reduced(2, 1));
    }
}

void PjesProEqAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();
    topBarBounds = area.removeFromTop(38);
    bottomBarBounds = area.removeFromBottom(112);

    auto leftCol = area.removeFromLeft(66);
    auto rightCol = area.removeFromRight(66);
    graphBounds = area.reduced(6, 4);

    const int sideKnobH = 86;
    inputKnob.setBounds(leftCol.removeFromBottom(sideKnobH).reduced(2, 2));
    leftMeterBounds = leftCol.reduced(5, 4);

    outputKnob.setBounds(rightCol.removeFromBottom(sideKnobH).reduced(2, 2));
    rightMeterBounds = rightCol.reduced(5, 4);

    layoutInspectorCard();

    auto topRow = topBarBounds.reduced(180, 6);
    presetBox.setBounds(topRow.removeFromLeft(175));
    topRow.removeFromLeft(6);
    savePresetButton.setBounds(topRow.removeFromLeft(54));
    topRow.removeFromLeft(4);
    resetFlatButton.setBounds(topRow.removeFromLeft(48));
    topRow.removeFromLeft(10);
    slotAButton.setBounds(topRow.removeFromLeft(30));
    topRow.removeFromLeft(3);
    slotBButton.setBounds(topRow.removeFromLeft(30));
    topRow.removeFromLeft(3);
    abToggleButton.setBounds(topRow.removeFromLeft(38));
    topRow.removeFromLeft(10);
    undoButton.setBounds(topRow.removeFromLeft(50));
    topRow.removeFromLeft(3);
    redoButton.setBounds(topRow.removeFromLeft(50));
    topRow.removeFromLeft(10);
    aiBalanceButton.setBounds(topRow.removeFromLeft(84));

    auto bot = bottomBarBounds.reduced(72, 8);

    auto midLeft = bot.removeFromLeft(220);
    auto topToggles = midLeft.removeFromTop(28);
    globalBypassButton.setBounds(topToggles.removeFromLeft(68));
    topToggles.removeFromLeft(4);
    autoGainButton.setBounds(topToggles.removeFromLeft(58));
    topToggles.removeFromLeft(4);
    resonanceButton.setBounds(topToggles.removeFromLeft(56));

    auto dynRow = midLeft.removeFromTop(28).withTrimmedTop(4);
    sibilanceButton.setBounds(dynRow.removeFromLeft(92));

    auto bandNav = midLeft.removeFromTop(28).withTrimmedTop(4);
    prevBandButton.setBounds(bandNav.removeFromLeft(28));
    bandNav.removeFromLeft(4);
    nextBandButton.setBounds(bandNav.removeFromLeft(28));
    bandNav.removeFromLeft(8);
    bandBypassButton.setBounds(bandNav.removeFromLeft(56));
    bandNav.removeFromLeft(4);
    bandSoloButton.setBounds(bandNav.removeFromLeft(48));

    scaleKnob.setBounds(bot.removeFromLeft(64));
    bot.removeFromLeft(10);

    freqKnob.setBounds(bot.removeFromLeft(76));
    bot.removeFromLeft(6);
    gainKnob.setBounds(bot.removeFromLeft(76));
    bot.removeFromLeft(6);
    qKnob.setBounds(bot.removeFromLeft(76));
    bot.removeFromLeft(12);

    auto rightModes = bot.removeFromLeft(196);
    filterTypeBox.setBounds(rightModes.removeFromTop(28));
    rightModes.removeFromTop(6);
    spectrumModeBox.setBounds(rightModes.removeFromTop(28));
    rightModes.removeFromTop(6);
    auto smallRow = rightModes.removeFromTop(28);
    channelModeButton.setBounds(smallRow.removeFromLeft(92));
    smallRow.removeFromLeft(8);
    oledModeButton.setBounds(smallRow.removeFromLeft(92));
}

void PjesProEqAudioProcessorEditor::timerCallback()
{
    audioProcessor.copyPreSpectrum(preSpectrum);
    audioProcessor.copyPostSpectrum(postSpectrum);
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
        const double f = bp.freq != nullptr ? static_cast<double>(bp.freq->load()) : 1000.0;
        const double g = bp.gain != nullptr ? static_cast<double>(bp.gain->load()) : 0.0;
        const juce::Point<float> nodePt(freqToX(f), gainToY(g));
        if (nodePt.getDistanceFrom(pt) <= 13.0f)
            return i;
    }
    return -1;
}

void PjesProEqAudioProcessorEditor::mouseDown(const juce::MouseEvent& e)
{
    if (showInspectorCard && inspectorCloseBounds.expanded(3).contains(e.getPosition()))
    {
        showInspectorCard = false;
        layoutInspectorCard();
        repaint();
        return;
    }

    if (showInspectorCard && inspectorCardBounds.contains(e.getPosition()))
    {
        // Drag card when clicking header/empty card region outside sliders
        if (e.getPosition().y <= inspectorCardBounds.getY() + 28)
        {
            draggingInspectorCard = true;
            cardDragOffset = e.getPosition() - inspectorCardBounds.getTopLeft();
        }
        return;
    }

    const int hit = hitTestBandNode(e.position);
    if (hit >= 0)
    {
        selectedBandIndex = hit;
        draggedBandIndex = hit;
        showInspectorCard = true;
        attachSelectedBandControls();
        layoutInspectorCard();
        repaint();
    }
    else if (graphBounds.contains(e.getPosition()))
    {
        const double newFreq = juce::jlimit(kMinFreq, kMaxFreq, xToFreq(e.position.x));
        const double newGain = juce::jlimit(kMinGain, kMaxGain, yToGain(e.position.y));
        const auto pfx = "band" + juce::String(selectedBandIndex + 1) + "_";

        if (auto* pF = audioProcessor.apvts.getParameter(pfx + "freq"))
            pF->setValueNotifyingHost(pF->convertTo0to1(static_cast<float>(newFreq)));
        if (auto* pG = audioProcessor.apvts.getParameter(pfx + "gain"))
            pG->setValueNotifyingHost(pG->convertTo0to1(static_cast<float>(newGain)));
        if (auto* pB = dynamic_cast<juce::AudioParameterBool*>(audioProcessor.apvts.getParameter(pfx + "bypass")))
            *pB = false;

        draggedBandIndex = selectedBandIndex;
        repaint();
    }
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
    const double newGain = juce::jlimit(kMinGain, kMaxGain, yToGain(e.position.y));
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
                                                       float peakL, float peakR, bool clipped,
                                                       const juce::String& title)
{
    g.setColour(juce::Colour(0xff101318));
    g.fillRoundedRectangle(bounds.toFloat(), 6.0f);
    g.setColour(juce::Colour(0xff262c36));
    g.drawRoundedRectangle(bounds.toFloat().reduced(0.5f), 6.0f, 1.0f);

    g.setColour(juce::Colour(0xffcbd5e1));
    g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    g.drawText(title, bounds.getX(), bounds.getY() + 4, bounds.getWidth(), 16, juce::Justification::centred);

    const float dbL = peakL > 1.0e-5f ? juce::Decibels::gainToDecibels(peakL, -40.0f) : -40.0f;
    const float dbR = peakR > 1.0e-5f ? juce::Decibels::gainToDecibels(peakR, -40.0f) : -40.0f;
    const float normL = juce::jlimit(0.0f, 1.0f, (dbL + 40.0f) / 40.0f);
    const float normR = juce::jlimit(0.0f, 1.0f, (dbR + 40.0f) / 40.0f);

    const int topPad = 24;
    const int botPad = 14;
    const int meterH = juce::jmax(20, bounds.getHeight() - topPad - botPad);
    const int numSegs = 26;
    const float segGap = 2.0f;
    const float segH = juce::jmax(2.0f, (static_cast<float>(meterH) - segGap * (numSegs - 1)) / numSegs);

    const int barW = 9;
    const int leftBarX = bounds.getCentreX() - barW - 2;
    const int rightBarX = bounds.getCentreX() + 2;

    for (int i = 0; i < numSegs; ++i)
    {
        const float segFrac = static_cast<float>(i + 1) / static_cast<float>(numSegs);
        const float y = static_cast<float>(topPad + meterH) - (i + 1) * (segH + segGap);

        juce::Colour activeCol = juce::Colour(0xff22c55e);
        if (segFrac > 0.85f)
            activeCol = juce::Colour(0xffef4444);
        else if (segFrac > 0.65f)
            activeCol = juce::Colour(0xfff59e0b);

        const juce::Colour offCol(0xff1e242d);

        g.setColour(normL >= segFrac ? activeCol : offCol);
        g.fillRect(static_cast<float>(leftBarX), y, static_cast<float>(barW), segH);

        g.setColour(normR >= segFrac ? activeCol : offCol);
        g.fillRect(static_cast<float>(rightBarX), y, static_cast<float>(barW), segH);
    }

    g.setColour(clipped ? juce::Colour(0xffef4444) : juce::Colour(0xff64748b));
    g.setFont(juce::FontOptions(10.0f));
    g.drawText(clipped ? "CLIP" : "0dB", bounds.getX(), bounds.getBottom() - 13, bounds.getWidth(), 12, juce::Justification::centred);
}

void PjesProEqAudioProcessorEditor::drawSpectrumAndCurves(juce::Graphics& g, juce::Rectangle<int> area)
{
    g.setColour(juce::Colour(0xff0b0e13));
    g.fillRoundedRectangle(area.toFloat(), 6.0f);
    g.setColour(juce::Colour(0xff232933));
    g.drawRoundedRectangle(area.toFloat().reduced(0.5f), 6.0f, 1.0f);

    const double gridFreqs[] = { 30.0, 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0, 20000.0 };
    g.setFont(juce::FontOptions(10.0f));
    for (double f : gridFreqs)
    {
        const float x = freqToX(f);
        g.setColour(juce::Colour(0xff181d26));
        g.drawVerticalLine(static_cast<int>(std::round(x)), static_cast<float>(area.getY() + 2), static_cast<float>(area.getBottom() - 16));

        juce::String lbl = f >= 1000.0 ? (juce::String(juce::roundToInt(f / 1000.0)) + "k") : juce::String(juce::roundToInt(f));
        g.setColour(juce::Colour(0xff64748b));
        g.drawText(lbl, static_cast<int>(x) - 14, area.getBottom() - 15, 28, 14, juce::Justification::centred);
    }

    const double gridDbs[] = { -9.0, -6.0, -3.0, 0.0, 3.0, 6.0 };
    for (double db : gridDbs)
    {
        const float y = gainToY(db);
        if (y >= area.getY() + 6 && y <= area.getBottom() - 18)
        {
            g.setColour(std::abs(db) < 0.01 ? juce::Colour(0xff3b4454) : juce::Colour(0xff161b23));
            g.drawHorizontalLine(static_cast<int>(std::round(y)), static_cast<float>(area.getX() + 2), static_cast<float>(area.getRight() - 2));
        }
    }

    const int specMode = audioProcessor.spectrumModeParam != nullptr
        ? static_cast<int>(audioProcessor.spectrumModeParam->load()) : 0;
    const double fs = audioProcessor.getDspSampleRate() > 1000.0 ? audioProcessor.getDspSampleRate() : 44100.0;
    const int bins = DspEngine::numSpectrumBins;

    auto drawSpecLayer = [&](const std::array<float, DspEngine::numSpectrumBins>& src,
                           juce::Colour strokeCol, juce::Colour fillCol)
    {
        juce::Path p;
        bool started = false;
        const int step = 2;
        for (int i = 1; i < bins; i += step)
        {
            const double freq = (static_cast<double>(i) * fs) / static_cast<double>(DspEngine::fftSize);
            if (freq < kMinFreq || freq > kMaxFreq)
                continue;
            const float x = freqToX(freq);
            const float normDb = juce::jlimit(0.0f, 1.0f, (src[static_cast<size_t>(i)] + 85.0f) / 85.0f);
            const float y = static_cast<float>(area.getBottom() - 16) - normDb * static_cast<float>(area.getHeight() - 32);
            if (!started)
            {
                p.startNewSubPath(x, y);
                started = true;
            }
            else
            {
                p.lineTo(x, y);
            }
        }
        if (started)
        {
            juce::Path fillPath(p);
            fillPath.lineTo(static_cast<float>(area.getRight() - 2), static_cast<float>(area.getBottom() - 16));
            fillPath.lineTo(static_cast<float>(area.getX() + 2), static_cast<float>(area.getBottom() - 16));
            fillPath.closeSubPath();
            g.setColour(fillCol);
            g.fillPath(fillPath);

            g.setColour(strokeCol);
            g.strokePath(p, juce::PathStrokeType(1.2f));
        }
    };

    if (specMode == 0 || specMode == 1)
        drawSpecLayer(preSpectrum, juce::Colour(0x6694a3b8), juce::Colour(0x1c64748b));
    if (specMode == 0 || specMode == 2)
        drawSpecLayer(postSpectrum, juce::Colour(0xaa38bdf8), juce::Colour(0x2438bdf8));

    const int numPts = 180;
    for (int b = 0; b < PjesProEqAudioProcessor::numBands; ++b)
    {
        const auto& bp = audioProcessor.bands[static_cast<size_t>(b)];
        const bool bypassed = bp.bypass != nullptr ? (bp.bypass->load() > 0.5f) : false;
        if (bypassed)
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
        g.setColour(bp.colour.withAlpha(b == selectedBandIndex ? 0.85f : 0.35f));
        g.strokePath(bpPath, juce::PathStrokeType(b == selectedBandIndex ? 1.8f : 1.1f));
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
    g.setColour(juce::Colour(0xffe2e8f0));
    g.strokePath(totalPath, juce::PathStrokeType(2.2f));

    for (int b = 0; b < PjesProEqAudioProcessor::numBands; ++b)
    {
        const auto& bp = audioProcessor.bands[static_cast<size_t>(b)];
        const bool bypassed = bp.bypass != nullptr ? (bp.bypass->load() > 0.5f) : false;
        const double f = bp.freq != nullptr ? static_cast<double>(bp.freq->load()) : 1000.0;
        const double gDb = bp.gain != nullptr ? static_cast<double>(bp.gain->load()) : 0.0;
        const float cx = freqToX(f);
        const float cy = gainToY(gDb);
        const bool isSelected = (b == selectedBandIndex);

        const float r = isSelected ? 10.5f : 8.0f;
        g.setColour(bypassed ? juce::Colour(0xff334155) : bp.colour.withAlpha(0.28f));
        g.fillEllipse(cx - r * 1.4f, cy - r * 1.4f, r * 2.8f, r * 2.8f);

        g.setColour(bypassed ? juce::Colour(0xff475569) : bp.colour);
        g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);

        g.setColour(isSelected ? juce::Colours::white : juce::Colour(0xff0b0e13));
        g.drawEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f, isSelected ? 2.0f : 1.2f);

        g.setColour(juce::Colours::white);
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.drawText(juce::String(b + 1), static_cast<int>(cx - r), static_cast<int>(cy - r),
                   juce::roundToInt(r * 2.0f), juce::roundToInt(r * 2.0f), juce::Justification::centred);
    }
}

void PjesProEqAudioProcessorEditor::drawInspectorCard(juce::Graphics& g, juce::Rectangle<int> card)
{
    const auto& bp = audioProcessor.bands[static_cast<size_t>(selectedBandIndex)];
    const juce::Colour bandCol = bp.colour;
    const float cornerR = 12.0f;

    g.setColour(juce::Colour(0xff10141c).interpolatedWith(bandCol, 0.22f).withAlpha(0.94f));
    g.fillRoundedRectangle(card.toFloat(), cornerR);

    g.setColour(bandCol.withAlpha(0.90f));
    g.drawRoundedRectangle(card.toFloat().reduced(0.6f), cornerR, 1.5f);

    // Header title + drag hint + close X
    g.setColour(bandCol.brighter(0.25f));
    g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
    const double f = bp.freq != nullptr ? static_cast<double>(bp.freq->load()) : 1000.0;
    const double gDb = bp.gain != nullptr ? static_cast<double>(bp.gain->load()) : 0.0;
    const double q = bp.q != nullptr ? static_cast<double>(bp.q->load()) : 1.0;
    g.drawText("BAND " + juce::String(selectedBandIndex + 1) + "  •  " + formatFreqLabel(f)
        + "  " + (gDb >= 0.0 ? "+" : "") + juce::String(gDb, 1) + "dB  Q" + juce::String(q, 2),
        card.getX() + 12, card.getY() + 6, card.getWidth() - 44, 20, juce::Justification::left);

    g.setColour(juce::Colour(0xff1e2532).interpolatedWith(bandCol, 0.25f));
    g.fillRoundedRectangle(inspectorCloseBounds.toFloat(), 5.0f);
    g.setColour(juce::Colours::white);
    g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
    g.drawText("X", inspectorCloseBounds, juce::Justification::centred);

    // Labels for the 6 distinct sliders: Freq, Gain, Q, Ratio, Knee, Release
    const char* labels[6] = { "FREQ", "GAIN", "Q", "RATIO", "KNEE", "REL" };
    auto rowsArea = card.reduced(10, 8).withTrimmedTop(24);
    const int rowH = juce::jmax(22, rowsArea.getHeight() / 6);

    g.setColour(juce::Colour(0xffe2e8f0));
    g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
    for (int i = 0; i < 6; ++i)
    {
        auto row = rowsArea.removeFromTop(rowH);
        g.drawText(labels[i], row.removeFromLeft(54), juce::Justification::left);
    }
}

void PjesProEqAudioProcessorEditor::paint(juce::Graphics& g)
{
    const bool oled = audioProcessor.oledModeParam == nullptr || audioProcessor.oledModeParam->load() > 0.5f;
    g.fillAll(oled ? juce::Colour(0xff090b0f) : juce::Colour(0xff141820));

    g.setColour(juce::Colour(0xff11151c));
    g.fillRect(topBarBounds);
    g.setColour(juce::Colour(0xff232a36));
    g.drawHorizontalLine(topBarBounds.getBottom() - 1, 0.0f, static_cast<float>(getWidth()));

    g.setColour(juce::Colours::white);
    g.setFont(juce::FontOptions(15.0f, juce::Font::bold));
    g.drawText("PJES PRO EQ", 14, topBarBounds.getY(), 155, topBarBounds.getHeight(), juce::Justification::centredLeft);

    g.setColour(juce::Colour(0xff94a3b8));
    g.setFont(juce::FontOptions(12.0f));
    g.drawText("PJES Technologies", getWidth() - 155, topBarBounds.getY(), 141, topBarBounds.getHeight(), juce::Justification::centredRight);

    drawSegmentedMeter(g, leftMeterBounds,
                       audioProcessor.getInputPeakL(), audioProcessor.getInputPeakR(),
                       audioProcessor.hasInputClipped(), "IN");
    drawSegmentedMeter(g, rightMeterBounds,
                       audioProcessor.getOutputPeakL(), audioProcessor.getOutputPeakR(),
                       audioProcessor.hasOutputClipped(), "OUT");

    drawSpectrumAndCurves(g, graphBounds);

    if (showInspectorCard)
        drawInspectorCard(g, inspectorCardBounds);

    g.setColour(juce::Colour(0xff10141b));
    g.fillRect(bottomBarBounds);
    g.setColour(juce::Colour(0xff232a36));
    g.drawHorizontalLine(bottomBarBounds.getY(), 0.0f, static_cast<float>(getWidth()));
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
            g.setColour(activeCol.withAlpha(0.38f));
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
            g.setColour(juce::Colour(0xff475569));
            g.drawEllipse(cx - 3.0f, cy - 3.0f, 6.0f, 6.0f, 0.9f);
        }
    };

    drawLed(resonanceButton, juce::Colour(0xfff59e0b));
    drawLed(sibilanceButton, juce::Colour(0xff38bdf8));
}
