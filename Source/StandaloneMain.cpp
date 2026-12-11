#include <JuceHeader.h>

namespace {
constexpr int ccNumbers[12] = {5, 11, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49};
const char* names[12] = {"Slide Time","Expression","Octave","LFO Rate","LFO Intensity",
                         "VCO Pitch 1","VCO Pitch 2","VCO Pitch 3","EG Attack",
                         "EG Decay / Release","Cutoff EG Intensity","Gate Time"};
const juce::Colour bg(0xff24201a), panel(0xff332b20), amber(0xffffb52e),
                   cream(0xffffedc5), dark(0xff171512);
}

class StandaloneWindow final : public juce::DocumentWindow
{
public:
    StandaloneWindow() : DocumentWindow("Volca Bass Control",
        juce::Colour(0xff24201a), DocumentWindow::allButtons)
    {
        setUsingNativeTitleBar(true);
        setContentOwned(new class StandalonePanel(), true);
        centreWithSize(960, 680);
        setResizable(true, true);
        setVisible(true);
    }
    void closeButtonPressed() override { juce::JUCEApplication::getInstance()->systemRequestedQuit(); }
};

class StandalonePanel final : public juce::Component, private juce::Timer
{
public:
    StandalonePanel()
    {
        setSize(960, 680);
        devices.addItemList(juce::MidiOutput::getAvailableDevices().size() == 0
            ? juce::StringArray("No MIDI outputs found")
            : deviceNames(), 1);
        addAndMakeVisible(devices);
        devices.onChange = [this] { openSelectedDevice(); };

        for (int c = 1; c <= 16; ++c) channels.addItem("MIDI CH " + juce::String(c), c);
        channels.setSelectedId(1);
        addAndMakeVisible(channels);

        for (int i = 0; i < 12; ++i) {
            sliders[(size_t)i] = std::make_unique<juce::Slider>();
            auto& s = *sliders[(size_t)i];
            s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
            s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 55, 20);
            s.setRange(0, 127, 1);
            s.setValue(i == 1 ? 127 : (i == 2 || i == 3 || i == 7 || i == 9 || i == 10 || i == 11 ? 64 : 0));
            s.setColour(juce::Slider::rotarySliderFillColourId, amber);
            s.setColour(juce::Slider::rotarySliderOutlineColourId, cream);
            s.setColour(juce::Slider::textBoxTextColourId, cream);
            s.setColour(juce::Slider::textBoxBackgroundColourId, dark);
            addAndMakeVisible(s);
            s.onValueChange = [this, i] { sendCC(ccNumbers[i], (int)sliders[(size_t)i]->getValue()); };
            labels[(size_t)i] = std::make_unique<juce::Label>();
            labels[(size_t)i]->setText(names[i], juce::dontSendNotification);
            labels[(size_t)i]->setJustificationType(juce::Justification::centred);
            labels[(size_t)i]->setColour(juce::Label::textColourId, cream);
            addAndMakeVisible(*labels[(size_t)i]);
        }

        for (int i = 0; i < 16; ++i) {
            steps[(size_t)i] = std::make_unique<juce::TextButton>(juce::String(i + 1));
            auto& b = *steps[(size_t)i];
            b.setClickingTogglesState(true);
            b.setToggleState(i % 2 == 0, juce::dontSendNotification);
            b.setColour(juce::TextButton::buttonColourId, panel);
            b.setColour(juce::TextButton::buttonOnColourId, amber);
            b.setColour(juce::TextButton::textColourOffId, cream);
            addAndMakeVisible(b);
        }
        note.setRange(0, 127, 1); note.setValue(36);
        note.setSliderStyle(juce::Slider::LinearHorizontal);
        note.setTextBoxStyle(juce::Slider::TextBoxRight, false, 55, 20);
        addAndMakeVisible(note);
        noteLabel.setText("STEP NOTE", juce::dontSendNotification);
        noteLabel.setColour(juce::Label::textColourId, cream);
        addAndMakeVisible(noteLabel);

        tempo.setRange(30.0, 300.0, 0.1); tempo.setValue(120.0);
        tempo.setTextBoxStyle(juce::Slider::TextBoxRight, false, 70, 22);
        addAndMakeVisible(tempo);
        play.setButtonText("PLAY"); stop.setButtonText("STOP");
        addAndMakeVisible(play); addAndMakeVisible(stop);
        play.onClick = [this] { startSequence(); };
        stop.onClick = [this] { stopSequence(); };
        startTimer(2);
    }

    ~StandalonePanel() override { stopSequence(); }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(bg); g.setColour(amber); g.fillRect(0, 0, getWidth(), 7);
        g.setColour(cream); g.setFont(juce::Font(27.0f, juce::Font::bold));
        g.drawText("VOLCA BASS", 24, 16, 300, 36, juce::Justification::left);
        g.setColour(amber); g.setFont(juce::Font(11.0f, juce::Font::bold));
        g.drawText("STANDALONE HARDWARE CONTROL  /  MIDI OUT", 26, 51, 420, 18,
                   juce::Justification::left);
        g.setColour(panel); g.fillRoundedRectangle(18.0f, 82.0f, getWidth()-36.0f, 390.0f, 10.0f);
        g.fillRoundedRectangle(18.0f, 485.0f, getWidth()-36.0f, 170.0f, 10.0f);
        g.setColour(amber); g.drawText("12 MIDI CC PARAMETERS", 32, 88, 260, 18, juce::Justification::left);
        g.drawText("16-STEP MIDI NOTE SEQUENCER", 32, 492, 320, 18, juce::Justification::left);
        g.setColour(cream.withAlpha(0.7f)); g.setFont(juce::Font(10.0f));
        g.drawText("TEMPO CLOCK: 24 PPQN  |  VOLCA CLOCK SOURCE: AUTO",
                   32, 630, 500, 14, juce::Justification::left);
    }

    void resized() override
    {
        devices.setBounds(500, 25, 260, 28); channels.setBounds(775, 25, 150, 28);
        for (int i = 0; i < 12; ++i) {
            int row = i / 6, col = i % 6;
            int x = 28 + col * 151, y = 116 + row * 174;
            labels[(size_t)i]->setBounds(x, y, 145, 20);
            sliders[(size_t)i]->setBounds(x + 13, y + 22, 120, 132);
        }
        for (int i = 0; i < 16; ++i)
            steps[(size_t)i]->setBounds(32 + i * 55, 530, 50, 42);
        noteLabel.setBounds(32, 584, 100, 24); note.setBounds(135, 584, 300, 24);
        play.setBounds(650, 580, 90, 32); stop.setBounds(750, 580, 90, 32);
        tempo.setBounds(650, 530, 190, 28);
    }

private:
    juce::StringArray deviceNames() const {
        juce::StringArray result;
        for (const auto& d : juce::MidiOutput::getAvailableDevices()) result.add(d.name);
        return result;
    }
    void openSelectedDevice() {
        output.reset();
        auto list = juce::MidiOutput::getAvailableDevices();
        int idx = devices.getSelectedItemIndex();
        if (juce::isPositiveAndBelow(idx, list.size()))
            output = juce::MidiOutput::openDevice(list[idx].identifier);
    }
    int channel() const { return juce::jlimit(1, 16, channels.getSelectedId()); }
    void sendCC(int cc, int value) {
        if (output) output->sendMessageNow(juce::MidiMessage::controllerEvent(channel(), cc, value));
    }
    void startSequence() {
        if (!output) openSelectedDevice();
        if (!output) return;
        running = true; startPpq = 0.0; nextClock = 0; nextStep = 0;
        output->sendMessageNow(juce::MidiMessage::midiStart());
        lastTime = juce::Time::getMillisecondCounterHiRes();
    }
    void stopSequence() {
        if (running && output) output->sendMessageNow(juce::MidiMessage::midiStop());
        running = false;
    }
    void timerCallback() override {
        if (!running || !output) return;
        const double now = juce::Time::getMillisecondCounterHiRes();
        const double elapsed = (now - lastTime) / 1000.0;
        lastTime = now;
        ppq += elapsed * tempo.getValue() / 60.0;
        const int clockTarget = (int)std::floor(ppq * 24.0);
        while (nextClock < clockTarget) {
            output->sendMessageNow(juce::MidiMessage::midiClock());
            ++nextClock;
        }
        const int stepTarget = (int)std::floor(ppq * 4.0);
        while (nextStep < stepTarget) {
            int step = nextStep % 16;
            if (steps[(size_t)step]->getToggleState()) {
                sendCC(49, 64);
                output->sendMessageNow(juce::MidiMessage::noteOn(channel(),
                    (int)note.getValue(), (juce::uint8)100));
            }
            ++nextStep;
        }
    }

    juce::ComboBox devices, channels;
    std::array<std::unique_ptr<juce::Slider>, 12> sliders;
    std::array<std::unique_ptr<juce::Label>, 12> labels;
    std::array<std::unique_ptr<juce::TextButton>, 16> steps;
    juce::Slider note, tempo;
    juce::Label noteLabel;
    juce::TextButton play, stop;
    std::unique_ptr<juce::MidiOutput> output;
    bool running = false;
    double ppq = 0.0, lastTime = 0.0;
    int nextClock = 0, nextStep = 0;
};

class VolcaBassStandaloneApp final : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return "Volca Bass Control"; }
    const juce::String getApplicationVersion() override { return "1.1.0"; }
    bool moreThanOneInstanceAllowed() override { return true; }
    void initialise(const juce::String&) override { window = std::make_unique<StandaloneWindow>(); }
    void shutdown() override { window.reset(); }
private:
    std::unique_ptr<StandaloneWindow> window;
};

START_JUCE_APPLICATION(VolcaBassStandaloneApp)
