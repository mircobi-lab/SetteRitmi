#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "MBStudioLookAndFeel.h"

class SetteRitmiEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    explicit SetteRitmiEditor (SetteRitmiProcessor&);
    ~SetteRitmiEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    bool isInterestedInFileDrag (const juce::StringArray&) override { return true; }
    void filesDropped (const juce::StringArray&, int x, int y) override;

private:
    using APVTS = juce::AudioProcessorValueTreeState;

    // pad in gomma: colpo col clic (più in alto = più forte), si illumina a ogni colpo
    struct Pad : juce::Component
    {
        std::function<void (int, float)> onHit;
        std::function<void (int)> onMenu;
        int index = 0; bool present = true, selected = false, user = false;
        juce::String code, name; float flash = 0; uint32_t lastHits = 0;
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
    };
    // tasto di passo del sequencer
    struct StepKey : juce::Component
    {
        std::function<void (int)> onClick;
        int index = 0; bool on = false, playing = false, accentMode = false, inLength = true;
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override { if (onClick) onClick (index); }
    };
    // schermo: macchina, tempo, pattern, strumento scelto e griglia del pattern
    struct Display : juce::Component
    {
        SetteRitmiEditor* ed = nullptr;
        void paint (juce::Graphics&) override;
    };
    struct Knob
    {
        juce::Slider s { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
        juce::String label;
        std::unique_ptr<APVTS::SliderAttachment> a;
    };

    void timerCallback() override;
    void selectPad (int pad);
    void attachPadKnobs();
    void refreshPatternControls();
    void refreshPads();
    void padMenu (int pad);
    void chooseKit();
    void chooseSample (int pad);
    Knob& knob (const juce::String& label, const juce::String& id);

    SetteRitmiProcessor& proc;
    mbstudio::ui::HardwareLookAndFeel lnf;
    std::array<Pad, sette::numPads> pads;
    std::array<StepKey, sette::numSteps> keys;
    Display display;
    std::array<juce::TextButton, sette::numMachines> machineButtons;
    juce::OwnedArray<Knob> padKnobs, masterKnobs;

    juce::TextButton panicButton { "PANIC" }, exportButton { "ESPORTA KIT" }, playButton { "PLAY" }, recButton { "REC" },
                     prevPattern { "<" }, nextPattern { ">" }, accentButton { "ACCENTO" }, clearRow { "CANCELLA RIGA" },
                     clearAll { "CANCELLA TUTTO" }, copyButton { "COPIA AVANTI" },
                     kitButton { "CARICA KIT" }, internalButton { "KIT INTERNO" };
    std::unique_ptr<juce::FileChooser> chooser;
    juce::ComboBox patternBox, lengthBox, scaleBox, midiBox;
    std::unique_ptr<APVTS::ButtonAttachment> playA;
    std::unique_ptr<APVTS::ComboBoxAttachment> patternA, midiA;

    int selected = 0, lastSamples = -1, lastMachine = -1, lastPattern = -1, panicFlash = 0;
    juce::String message; int messageTime = 0;
    juce::Rectangle<int> header, machineRow, padArea, displayArea, padKnobArea, masterKnobArea, transportRow, stepRow;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SetteRitmiEditor)
};
