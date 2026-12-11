#include "PluginEditor.h"

namespace {
const juce::Colour body(0xff24201a), panel(0xff332b20), amber(0xffffb52e),
                   cream(0xffffedc5), silver(0xffc7c5bd), dark(0xff171512);
}

VolcaBassControlAudioProcessorEditor::VolcaBassControlAudioProcessorEditor(
    VolcaBassControlAudioProcessor& p) : AudioProcessorEditor(&p), processor(p)
{
    setSize(900, 610);
    const struct { const char* id; const char* name; int cc; } defs[] = {
        {"octave","OCTAVE",40},{"vco1","VCO PITCH 1",43},{"vco2","VCO PITCH 2",44},
        {"vco3","VCO PITCH 3",45},{"lfoRate","LFO RATE",41},{"lfoIntensity","LFO INT.",42},
        {"attack","EG ATTACK",46},{"decay","EG DECAY / RELEASE",47},
        {"cutoffEg","CUTOFF EG",48},{"slide","SLIDE TIME",5},
        {"expression","EXPRESSION",11},{"gate","GATE TIME",49}
    };
    for (const auto& d : defs) addKnob(d.id, d.name, d.cc);

    addAndMakeVisible(runButton);
    runButton.setClickingTogglesState(true);
    runButton.setColour(juce::TextButton::buttonColourId, panel);
    runButton.setColour(juce::TextButton::textColourOffId, cream);
    runButton.onClick = [this] {
        processor.setSequencerRunning(runButton.getToggleState());
        runButton.setButtonText(runButton.getToggleState() ? "SEQUENCER ON" : "SEQUENCER OFF");
    };

    addAndMakeVisible(channelBox);
    for (int i = 1; i <= 16; ++i) channelBox.addItem("MIDI CH " + juce::String(i), i);
    channelBox.setSelectedId(1);
    channelBox.onChange = [this] { processor.setMidiChannel(channelBox.getSelectedId()); };

    for (int i = 0; i < 16; ++i) {
        steps[(size_t)i] = std::make_unique<juce::TextButton>(juce::String(i + 1));
        auto* b = steps[(size_t)i].get();
        addAndMakeVisible(b);
        b->setClickingTogglesState(true);
        b->setToggleState(processor.isStepEnabled(i), juce::dontSendNotification);
        b->setColour(juce::TextButton::buttonColourId, panel);
        b->setColour(juce::TextButton::buttonOnColourId, amber);
        b->setColour(juce::TextButton::textColourOffId, cream);
        b->onClick = [this, i, b] {
            processor.setStepEnabled(i, b->getToggleState());
            selectStep(i);
        };
    }

    addAndMakeVisible(noteSlider);
    noteSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    noteSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 55, 20);
    noteSlider.setRange(0, 127, 1);
    noteSlider.setValue(processor.getStepNote(0), juce::dontSendNotification);
    noteSlider.setColour(juce::Slider::trackColourId, amber);
    noteSlider.setColour(juce::Slider::textBoxTextColourId, cream);
    noteSlider.setColour(juce::Slider::textBoxBackgroundColourId, dark);
    noteSlider.onValueChange = [this] {
        processor.setStepNote(selectedStep, (int)noteSlider.getValue());
        noteLabel.setText("STEP " + juce::String(selectedStep + 1) +
                          " NOTE", juce::dontSendNotification);
    };
    addAndMakeVisible(noteLabel);
    noteLabel.setText("STEP 1 NOTE", juce::dontSendNotification);
    noteLabel.setColour(juce::Label::textColourId, cream);
    startTimerHz(4);
}

void VolcaBassControlAudioProcessorEditor::addKnob(const juce::String& id,
                                                    const juce::String& name, int cc)
{
    auto slider = std::make_unique<juce::Slider>();
    slider->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 54, 18);
    slider->setRange(0, 127, 1);
    slider->setColour(juce::Slider::rotarySliderFillColourId, amber);
    slider->setColour(juce::Slider::rotarySliderOutlineColourId, silver);
    slider->setColour(juce::Slider::thumbColourId, cream);
    slider->setColour(juce::Slider::textBoxTextColourId, cream);
    slider->setColour(juce::Slider::textBoxBackgroundColourId, dark);
    addAndMakeVisible(*slider);
    attachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.parameters, id, *slider));
    sliders.add(slider.release());

    auto label = std::make_unique<juce::Label>();
    label->setText(name, juce::dontSendNotification);
    label->setJustificationType(juce::Justification::centred);
    label->setColour(juce::Label::textColourId, cream);
    addAndMakeVisible(*label);
    labels.add(label.release());

    auto ccLabel = std::make_unique<juce::Label>();
    ccLabel->setText("MIDI CC " + juce::String(cc), juce::dontSendNotification);
    ccLabel->setJustificationType(juce::Justification::centred);
    ccLabel->setColour(juce::Label::textColourId, amber);
    addAndMakeVisible(*ccLabel);
    ccLabels.add(ccLabel.release());
}

void VolcaBassControlAudioProcessorEditor::selectStep(int step)
{
    selectedStep = juce::jlimit(0, 15, step);
    noteSlider.setValue(processor.getStepNote(selectedStep), juce::dontSendNotification);
    noteLabel.setText("STEP " + juce::String(selectedStep + 1) + " NOTE",
                      juce::dontSendNotification);
}

void VolcaBassControlAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(body);
    g.setColour(amber); g.fillRect(0, 0, getWidth(), 7);
    g.setColour(cream); g.setFont(juce::Font(25.0f, juce::Font::bold));
    g.drawText("VOLCA BASS", 24, 17, 260, 34, juce::Justification::left);
    g.setColour(amber); g.setFont(juce::Font(10.0f, juce::Font::bold));
    g.drawText("HARDWARE CONTROL SYSTEM  /  MIDI", 26, 49, 300, 18,
               juce::Justification::left);
    g.setColour(panel);
    g.fillRoundedRectangle(16.0f, 76.0f, 868.0f, 322.0f, 9.0f);
    g.fillRoundedRectangle(16.0f, 410.0f, 868.0f, 174.0f, 9.0f);
    g.setColour(amber); g.setFont(juce::Font(11.0f, juce::Font::bold));
    g.drawText("MIDI-CONTROLLABLE PARAMETERS", 30, 82, 300, 18,
               juce::Justification::left);
    g.drawText("16-STEP MIDI SEQUENCER  /  HOST TEMPO SYNC", 30, 417, 420, 18,
               juce::Justification::left);
    g.setColour(cream.withAlpha(0.65f)); g.setFont(juce::Font(10.0f));
    g.drawText("TEMPO FOLLOWS HOST MIDI CLOCK  |  TEMPO IS NOT A MIDI CC",
               30, 565, 600, 14, juce::Justification::left);
}

void VolcaBassControlAudioProcessorEditor::resized()
{
    auto area = juce::Rectangle<int>(24, 105, 852, 276);
    const int cellW = area.getWidth() / 6, cellH = 138;
    for (int i = 0; i < sliders.size(); ++i) {
        const int col = i % 6, row = i / 6;
        auto cell = juce::Rectangle<int>(area.getX() + col * cellW,
                                         area.getY() + row * cellH, cellW, cellH);
        labels[i]->setBounds(cell.removeFromTop(20));
        sliders[i]->setBounds(cell.removeFromTop(96).reduced(10, 0));
        ccLabels[i]->setBounds(cell.removeFromTop(18));
    }
    runButton.setBounds(660, 25, 145, 30);
    channelBox.setBounds(720, 55, 150, 24);
    auto seq = juce::Rectangle<int>(30, 448, 840, 44);
    const int w = seq.getWidth() / 16;
    for (int i = 0; i < 16; ++i)
        steps[(size_t)i]->setBounds(seq.getX() + i * w + 2, seq.getY(), w - 4, 38);
    noteLabel.setBounds(30, 505, 100, 24);
    noteSlider.setBounds(130, 505, 430, 24);
}

void VolcaBassControlAudioProcessorEditor::timerCallback()
{
    if (runButton.getToggleState() != processor.isSequencerRunning()) {
        runButton.setToggleState(processor.isSequencerRunning(), juce::dontSendNotification);
        runButton.setButtonText(processor.isSequencerRunning() ? "SEQUENCER ON" : "SEQUENCER OFF");
    }
}
