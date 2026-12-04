#include "PluginProcessor.h"
#include "PluginEditor.h"

PjesEqAudioProcessorEditor::PjesEqAudioProcessorEditor(PjesEqAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setSize(420, 240);

    gainSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    gainSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 80, 24);
    addAndMakeVisible(gainSlider);

    gainLabel.setText("Output Gain (dB)", juce::dontSendNotification);
    gainLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(gainLabel);

    gainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, "gain", gainSlider
    );
}

void PjesEqAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff101828));
    g.setColour(juce::Colours::white);
    g.setFont(20.0f);
    g.drawFittedText("PJES EQ", getLocalBounds().removeFromTop(42), juce::Justification::centred, 1);
}

void PjesEqAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(20);
    area.removeFromTop(24);
    gainLabel.setBounds(area.removeFromTop(24));
    gainSlider.setBounds(area.reduced(10));
}
