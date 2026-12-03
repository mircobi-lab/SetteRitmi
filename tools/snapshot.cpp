// SetteRitmi - immagine del pannello senza DAW, con il pattern che suona.
// Uso: SetteRitmiSnapshot <pannello.png> [macchina 0-6] [pattern 0-15]
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "../Source/PluginProcessor.h"

static void set (SetteRitmiProcessor& p, const char* id, float v)
{
    if (auto* par = p.params.getParameter (id)) par->setValueNotifyingHost (par->convertTo0to1 (v));
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    SetteRitmiProcessor proc;
    const double sr = 48000.0; const int block = 512;
    proc.setPlayConfigDetails (0, 2, sr, block);
    proc.prepareToPlay (sr, block);
    set (proc, "machine", argc > 2 ? (float) std::atoi (argv[2]) : 5.f);
    set (proc, "pattern", argc > 3 ? (float) std::atoi (argv[3]) : 0.f);
    set (proc, "run", 1.f);
    juce::AudioBuffer<float> buf (2, block);
    juce::MidiBuffer midi;
    // kit: carica come kit utente la cartella esportata della 909 (se c'e'), nei pad della macchina scelta
    if (argc > 4) std::printf ("kit caricato: %d suoni\n", proc.loadKitFolder (juce::File (argv[4])));
    std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
    float pk = 0;
    for (int i = 0; i < 140; ++i)
    {
        if (i == 120) proc.hitPad (1, 1.f);
        proc.processBlock (buf, midi);
        pk = juce::jmax (pk, buf.getMagnitude (0, block));
    }
    std::printf ("picco %.3f  passo %d\n", pk, proc.engine.step.load());
    juce::MessageManager::getInstance()->runDispatchLoopUntil (300);
    juce::File out (juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "setteritmi.png"));
    out.deleteFile();
    juce::FileOutputStream os (out);
    juce::PNGImageFormat().writeImageToStream (ed->createComponentSnapshot (ed->getLocalBounds()), os);
    // stato: salva, cambia, ricarica
    juce::MemoryBlock mb; proc.getStateInformation (mb);
    proc.engine.bank[0].clear();
    proc.setStateInformation (mb.getData(), (int) mb.getSize());
    std::printf ("stato ripristinato: riga BD del pattern 1 = %04x, suoni caricati nel pad 1: %s\n", (unsigned) proc.engine.bank[0].rows[0].load(),
                 proc.sampleName (0).toRawUTF8());
    auto dir = proc.exportKit();
    std::printf ("kit in %s: %d file\n", dir.getFullPathName().toRawUTF8(), dir.getNumberOfChildFiles (juce::File::findFiles, "*.wav"));
    return 0;
}
