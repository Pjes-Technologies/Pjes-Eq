#include "PluginEditor.h"

PjesProEqAudioProcessorEditor::PjesProEqAudioProcessorEditor(
    PjesProEqAudioProcessor& processor)
    : juce::AudioProcessorEditor(processor),
      audioProcessor(processor)
{
    setSize(defaultWidth, defaultHeight);
}

PjesProEqAudioProcessorEditor::~PjesProEqAudioProcessorEditor() = default;

void PjesProEqAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff0b0e14));
}

void PjesProEqAudioProcessorEditor::paintOverChildren(juce::Graphics&) {}
void PjesProEqAudioProcessorEditor::resized() {}
void PjesProEqAudioProcessorEditor::timerCallback() {}
void PjesProEqAudioProcessorEditor::mouseMove(const juce::MouseEvent&) {}
void PjesProEqAudioProcessorEditor::mouseDown(const juce::MouseEvent&) {}
void PjesProEqAudioProcessorEditor::mouseDrag(const juce::MouseEvent&) {}
void PjesProEqAudioProcessorEditor::mouseUp(const juce::MouseEvent&) {}
void PjesProEqAudioProcessorEditor::mouseDoubleClick(const juce::MouseEvent&) {}
void PjesProEqAudioProcessorEditor::mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) {}
bool PjesProEqAudioProcessorEditor::keyPressed(const juce::KeyPress&) { return false; }
