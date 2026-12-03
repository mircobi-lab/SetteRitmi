// MBStudio91 SetteRitmi - sette batterie elettroniche in una, suoni creati da zero.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "Drums.h"

namespace setteritmi
{
juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
juce::String padId (const char* what, int pad);     // "lvl1" ... "pan16"
juce::File userFolder();
}

class SetteRitmiProcessor : public juce::AudioProcessor
{
public:
    SetteRitmiProcessor();
    ~SetteRitmiProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "SetteRitmi"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "SetteRitmi"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // dal pannello
    void hitPad (int pad, float velocity) { if (pad >= 0 && pad < sette::numPads) pending[(size_t) pad] = juce::jlimit (1, 127, juce::roundToInt (velocity * 127.f)); }
    void requestPanic() { panicRequested = true; }
    std::atomic<bool> recording { false };
    sette::PadParams padParams (int pad) const;
    int machine() const { return juce::roundToInt (p ("machine")->load()); }
    int pattern() const { return juce::roundToInt (p ("pattern")->load()); }
    juce::String patternName (int i) const;
    void clearPattern (int i);
    void copyPattern (int from, int to);
    juce::File exportKit();                          // WAV di tutti i pad nella cartella utente

    // kit di suoni caricati: una cartella intera o un file per pad
    bool loadPadSample (int pad, const juce::File&);
    void clearPadSample (int pad);
    int loadKitFolder (const juce::File&);           // restituisce quanti suoni ha caricato
    void clearAllSamples();
    bool hasSample (int pad) const { return pad >= 0 && pad < sette::numPads && engine.samples[(size_t) pad].load() != nullptr; }
    juce::String sampleName (int pad) const;
    juce::File sampleFile (int pad) const { return pad >= 0 && pad < sette::numPads ? padFiles[(size_t) pad] : juce::File(); }
    bool isAudioFile (const juce::File& f) const;
    juce::String kitName;
    std::atomic<int> samplesVersion { 0 };

    juce::AudioProcessorValueTreeState params;
    sette::Engine engine;
    std::array<juce::String, sette::numPatterns> names;

private:
    juce::ValueTree patternsToTree() const;
    void patternsFromTree (const juce::ValueTree&);
    void replaceAll (const juce::ValueTree&);

    int padForNote (int machine, int note, bool chromatic) const;
    void setSample (int pad, std::unique_ptr<sette::Sample>, const juce::File&);
    void collectGarbage (bool all);

    juce::AudioFormatManager formats;
    std::array<juce::File, sette::numPads> padFiles;
    std::array<std::unique_ptr<sette::Sample>, sette::numPads> loaded;
    std::vector<std::pair<std::unique_ptr<sette::Sample>, juce::uint32>> graveyard;   // tenuti in vita finche' una voce puo' suonarli
    std::array<std::atomic<int>, sette::numPads> pending {};
    std::atomic<bool> panicRequested { false };
    std::vector<sette::Event> events;
    std::map<juce::String, std::atomic<float>*> raw;
    std::atomic<float>* p (const juce::String& id) const { return raw.at (id); }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SetteRitmiProcessor)
};
