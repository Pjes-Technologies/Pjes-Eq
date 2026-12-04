#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

class PjesEqAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit PjesEqAudioProcessorEditor(PjesEqAudioProcessor&);
    ~PjesEqAudioProcessorEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    PjesEqAudioProcessor& audioProcessor;
    juce::Slider gainSlider;
    juce::Label gainLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gainAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PjesEqAudioProcessorEditor)
};
