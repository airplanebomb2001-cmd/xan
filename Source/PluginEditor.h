#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class BatzlabAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit BatzlabAudioProcessorEditor(BatzlabAudioProcessor&);
    ~BatzlabAudioProcessorEditor() override = default;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    BatzlabAudioProcessor& audioProcessor;
    juce::OwnedArray<juce::Slider> sliders;
    juce::OwnedArray<juce::Label> labels;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> attachments;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BatzlabAudioProcessorEditor)
};
