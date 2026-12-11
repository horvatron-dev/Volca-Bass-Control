#pragma once
#include <JuceHeader.h>

class VolcaBassControlAudioProcessor : public juce::AudioProcessor
{
public:
    VolcaBassControlAudioProcessor();
    ~VolcaBassControlAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return true; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Default"; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;
    void setMidiChannel(int channel);
    int getMidiChannel() const { return midiChannel; }
    void setSequencerRunning(bool shouldRun) { sequencerRunning.store(shouldRun); }
    bool isSequencerRunning() const { return sequencerRunning.load(); }
    void setStepEnabled(int step, bool enabled);
    bool isStepEnabled(int step) const;
    void setStepNote(int step, int note);
    int getStepNote(int step) const;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    int midiChannel = 1;
    std::atomic<bool> sequencerRunning { false };
    std::array<std::atomic<bool>, 16> stepEnabled;
    std::array<std::atomic<int>, 16> stepNotes;
    std::array<float, 12> lastSentValues {};
    double sampleRateHz = 44100.0;
    bool wasHostPlaying = false;
    int lastClockTick = -1;
    int lastSequencerStep = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VolcaBassControlAudioProcessor)
};
