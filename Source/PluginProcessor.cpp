#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
struct CcSpec { const char* id; const char* name; int cc; int initial; };
constexpr CcSpec ccSpecs[] = {
    {"slide", "Slide Time", 5, 0}, {"expression", "Expression", 11, 127},
    {"octave", "Octave", 40, 64}, {"lfoRate", "LFO Rate", 41, 64},
    {"lfoIntensity", "LFO Intensity", 42, 0}, {"vco1", "VCO Pitch 1", 43, 64},
    {"vco2", "VCO Pitch 2", 44, 64}, {"vco3", "VCO Pitch 3", 45, 64},
    {"attack", "EG Attack", 46, 0}, {"decay", "EG Decay / Release", 47, 64},
    {"cutoffEg", "Cutoff EG Intensity", 48, 64}, {"gate", "Gate Time", 49, 64}
};
}

VolcaBassControlAudioProcessor::VolcaBassControlAudioProcessor()
    : AudioProcessor(BusesProperties()),
      parameters(*this, nullptr, "VOLCA_STATE", createParameterLayout())
{
    for (int i = 0; i < 16; ++i) {
        stepEnabled[(size_t)i].store(i % 2 == 0);
        stepNotes[(size_t)i].store(36);
    }
    lastSentValues.fill(-1000.0f);
}

juce::AudioProcessorValueTreeState::ParameterLayout
VolcaBassControlAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (const auto& spec : ccSpecs)
        layout.add(std::make_unique<juce::AudioParameterInt>(
            juce::ParameterID { spec.id, 1 }, spec.name, 0, 127, spec.initial));
    return layout;
}

void VolcaBassControlAudioProcessor::prepareToPlay(double sr, int)
{
    sampleRateHz = sr;
    wasHostPlaying = false;
    lastClockTick = -1;
    lastSequencerStep = -1;
}

void VolcaBassControlAudioProcessor::setMidiChannel(int channel)
{
    midiChannel = juce::jlimit(1, 16, channel);
}

void VolcaBassControlAudioProcessor::setStepEnabled(int step, bool enabled)
{
    if (juce::isPositiveAndBelow(step, 16))
        stepEnabled[(size_t)step].store(enabled);
}
bool VolcaBassControlAudioProcessor::isStepEnabled(int step) const
{
    return juce::isPositiveAndBelow(step, 16) && stepEnabled[(size_t)step].load();
}
void VolcaBassControlAudioProcessor::setStepNote(int step, int note)
{
    if (juce::isPositiveAndBelow(step, 16))
        stepNotes[(size_t)step].store(juce::jlimit(0, 127, note));
}
int VolcaBassControlAudioProcessor::getStepNote(int step) const
{
    return juce::isPositiveAndBelow(step, 16) ? stepNotes[(size_t)step].load() : 36;
}

void VolcaBassControlAudioProcessor::processBlock(juce::AudioBuffer<float>& audio,
                                                   juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    for (int ch = 0; ch < audio.getNumChannels(); ++ch)
        audio.clear(ch, 0, audio.getNumSamples());

    juce::MidiBuffer output;
    for (const auto metadata : midi)
        output.addEvent(metadata.getMessage(), metadata.samplePosition);

    const int channel = midiChannel;
    for (int i = 0; i < 12; ++i) {
        const float value = parameters.getRawParameterValue(ccSpecs[i].id)->load();
        if (std::abs(value - lastSentValues[(size_t)i]) > 0.01f) {
            output.addEvent(juce::MidiMessage::controllerEvent(
                channel, ccSpecs[i].cc, juce::roundToInt(value)), 0);
            lastSentValues[(size_t)i] = value;
        }
    }

    if (auto* head = getPlayHead()) {
        if (auto pos = head->getPosition()) {
            const bool playing = pos->getIsPlaying();
            if (playing && !wasHostPlaying)
                output.addEvent(juce::MidiMessage::midiStart(), 0);
            else if (!playing && wasHostPlaying)
                output.addEvent(juce::MidiMessage::midiStop(), 0);
            wasHostPlaying = playing;

            const auto ppqOpt = pos->getPpqPosition();
            const auto bpmOpt = pos->getBpm();
            if (playing && ppqOpt.has_value() && bpmOpt.has_value() &&
                *bpmOpt > 0.0 && sampleRateHz > 0.0) {
                const double ppqStart = *ppqOpt;
                const double ppqEnd = ppqStart +
                    (double)audio.getNumSamples() * (*bpmOpt / 60.0) / sampleRateHz;

                // Emit every MIDI clock boundary crossed by this audio block.
                int tick = (int)std::floor(ppqStart * 24.0) + 1;
                const int finalTick = (int)std::floor(ppqEnd * 24.0);
                for (; tick <= finalTick; ++tick) {
                    const double boundaryPpq = (double)tick / 24.0;
                    const int sample = juce::jlimit(0, audio.getNumSamples() - 1,
                        juce::roundToInt((boundaryPpq - ppqStart) *
                                         60.0 / *bpmOpt * sampleRateHz));
                    output.addEvent(juce::MidiMessage::midiClock(), sample);
                }

                // Sixteenth-note sequence. The Volca Bass is triggered by Note On;
                // do not synthesize unsupported internal-pattern editing.
                if (sequencerRunning.load()) {
                    int stepTick = (int)std::floor(ppqStart * 4.0) + 1;
                    const int finalStepTick = (int)std::floor(ppqEnd * 4.0);
                    for (; stepTick <= finalStepTick; ++stepTick) {
                        const int step = ((stepTick % 16) + 16) % 16;
                        if (!isStepEnabled(step)) continue;
                        const double boundaryPpq = (double)stepTick / 4.0;
                        const int sample = juce::jlimit(0, audio.getNumSamples() - 1,
                            juce::roundToInt((boundaryPpq - ppqStart) *
                                             60.0 / *bpmOpt * sampleRateHz));
                        output.addEvent(juce::MidiMessage::noteOn(
                            channel, getStepNote(step), (juce::uint8)100), sample);
                    }
                }
            }
            if (!playing) {
                lastClockTick = -1;
                lastSequencerStep = -1;
            }
        }
    }
    midi.swapWith(output);
}

void VolcaBassControlAudioProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    auto state = parameters.copyState();
    juce::ValueTree steps("SEQUENCER");
    steps.setProperty("channel", midiChannel, nullptr);
    steps.setProperty("running", sequencerRunning.load(), nullptr);
    for (int i = 0; i < 16; ++i) {
        juce::ValueTree step("STEP");
        step.setProperty("enabled", isStepEnabled(i), nullptr);
        step.setProperty("note", getStepNote(i), nullptr);
        steps.addChild(step, -1, nullptr);
    }
    state.addChild(steps, -1, nullptr);
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, dest);
}

void VolcaBassControlAudioProcessor::setStateInformation(const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size));
    if (xml == nullptr || !xml->hasTagName(parameters.state.getType())) return;
    auto state = juce::ValueTree::fromXml(*xml);
    parameters.replaceState(state);
    auto steps = state.getChildWithName("SEQUENCER");
    if (steps.isValid()) {
        setMidiChannel((int)steps.getProperty("channel", 1));
        sequencerRunning.store((bool)steps.getProperty("running", false));
        for (int i = 0; i < juce::jmin(16, steps.getNumChildren()); ++i) {
            auto step = steps.getChild(i);
            setStepEnabled(i, (bool)step.getProperty("enabled", true));
            setStepNote(i, (int)step.getProperty("note", 36));
        }
    }
}

juce::AudioProcessorEditor* VolcaBassControlAudioProcessor::createEditor()
{
    return new VolcaBassControlAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VolcaBassControlAudioProcessor();
}
