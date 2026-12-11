#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class VolcaBassControlAudioProcessorEditor : public juce::AudioProcessorEditor,
                                             private juce::Timer
{
public:
    explicit VolcaBassControlAudioProcessorEditor(VolcaBassControlAudioProcessor&);
    ~VolcaBassControlAudioProcessorEditor() override = default;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void addKnob(const juce::String& id, const juce::String& label, int cc);
    void selectStep(int step);
    VolcaBassControlAudioProcessor& processor;
    juce::OwnedArray<juce::Slider> sliders;
    juce::OwnedArray<juce::Label> labels, ccLabels;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> attachments;
    juce::TextButton runButton { "SEQUENCER OFF" };
    juce::ComboBox channelBox;
    juce::Slider noteSlider;
    juce::Label noteLabel;
    std::array<std::unique_ptr<juce::TextButton>, 16> steps;
    int selectedStep = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VolcaBassControlAudioProcessorEditor)
};
