#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace setteritmi
{
juce::String padId (const char* what, int pad) { return juce::String (what) + juce::String (pad + 1); }

juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    StringArray mach; for (auto& m : sette::machines()) mach.add (m.id);
    StringArray pats; for (int i = 1; i <= sette::numPatterns; ++i) pats.add (String (i).paddedLeft ('0', 2));
    auto pct = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100)) + "%"; })
                                              .withValueFromStringFunction ([] (const String& t) { return t.getFloatValue() / 100.f; });
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "machine", 1 }, "Macchina", mach, 5));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "pattern", 1 }, "Pattern", pats, 0));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "run", 1 }, "Play", false));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "tempo", 1 }, "Tempo", NormalisableRange<float> (40.f, 240.f, 0.1f), 120.f,
                                                  AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 1); })));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "swing", 1 }, "Swing", NormalisableRange<float> (.5f, .75f), .5f, pct));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "accent", 1 }, "Accento", NormalisableRange<float> (0.f, 1.f), .5f, pct));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "drive", 1 }, "Saturazione", NormalisableRange<float> (0.f, 1.f), 0.f, pct));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "volume", 1 }, "Volume", NormalisableRange<float> (0.f, 1.f), .8f,
                                                  AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
                                                  { return v <= 0.001f ? String ("-inf") : String (20.f * std::log10 (v * v * 1.5625f), 1) + " dB"; })));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "midimap", 1 }, "Mappa MIDI", StringArray { "GM", "CROMATICA" }, 0));
    for (int i = 0; i < sette::numPads; ++i)
    {
        const String n = "Pad " + String (i + 1) + " ";
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { padId ("lvl", i), 1 }, n + "livello", NormalisableRange<float> (0.f, 1.f), .8f, pct));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { padId ("tune", i), 1 }, n + "intonazione", NormalisableRange<float> (-12.f, 12.f, .01f), 0.f,
                                                      AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return (v > 0 ? "+" : "") + String (v, 1) + " st"; })));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { padId ("dec", i), 1 }, n + "decadimento", NormalisableRange<float> (0.f, 1.f), .5f, pct));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { padId ("tone", i), 1 }, n + "tono", NormalisableRange<float> (0.f, 1.f), .5f, pct));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { padId ("pan", i), 1 }, n + "pan", NormalisableRange<float> (-1.f, 1.f), 0.f,
                                                      AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
                                                      { return std::abs (v) < .01f ? String ("C") : (v < 0 ? "L" : "R") + String (roundToInt (std::abs (v) * 100)); })));
    }
    return l;
}

juce::File userFolder()
{
    auto f = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("MBStudio91").getChildFile ("SetteRitmi");
    f.createDirectory();
    return f;
}
}

using namespace setteritmi;

SetteRitmiProcessor::SetteRitmiProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      params (*this, nullptr, "SetteRitmi", createLayout())
{
    for (auto* par : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (par)) raw[rp->paramID] = params.getRawParameterValue (rp->paramID);
    const auto& f = sette::factoryPatterns();
    for (size_t i = 0; i < f.size() && i < names.size(); ++i) names[i] = f[i].name;
    events.reserve (512);
}

bool SetteRitmiProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void SetteRitmiProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate);
    events.reserve ((size_t) juce::jmax (512, samplesPerBlock));
}

sette::PadParams SetteRitmiProcessor::padParams (int i) const
{
    sette::PadParams pp;
    pp.level = p (padId ("lvl", i))->load(); pp.tune = p (padId ("tune", i))->load(); pp.decay = p (padId ("dec", i))->load();
    pp.tone = p (padId ("tone", i))->load(); pp.pan = p (padId ("pan", i))->load();
    return pp;
}

void SetteRitmiProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    buffer.clear();
    if (panicRequested.exchange (false)) engine.panic();

    sette::GlobalParams g;
    g.machine = juce::jlimit (0, sette::numMachines - 1, machine());
    g.pattern = juce::jlimit (0, sette::numPatterns - 1, pattern());
    g.run = p ("run")->load() > .5f;
    g.tempo = p ("tempo")->load(); g.swing = p ("swing")->load(); g.accent = p ("accent")->load();
    g.drive = p ("drive")->load(); g.volume = p ("volume")->load();
    std::array<sette::PadParams, sette::numPads> pp;
    for (int i = 0; i < sette::numPads; ++i) pp[(size_t) i] = padParams (i);
    engine.setParams (g, pp);

    sette::Transport tr;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            tr.hostPlaying = pos->getIsPlaying() && pos->getPpqPosition().hasValue();
            if (auto ppq = pos->getPpqPosition()) tr.ppq = *ppq;
            if (auto bpm = pos->getBpm()) tr.bpm = *bpm;
        }

    events.clear();
    const bool rec = recording.load();
    for (int i = 0; i < sette::numPads; ++i)
        if (const int v = pending[(size_t) i].exchange (0); v > 0) events.push_back ({ 0, i, (float) v / 127.f, rec });
    const bool chromatic = p ("midimap")->load() > .5f;
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        if (m.isNoteOn())
        {
            const int pad = sette::padForNote (g.machine, m.getNoteNumber(), chromatic);
            if (pad >= 0 && events.size() < events.capacity()) events.push_back ({ juce::jlimit (0, n - 1, meta.samplePosition), pad, m.getFloatVelocity(), rec });
        }
        else if (m.isAllSoundOff() || m.isAllNotesOff()) engine.panic();
    }
    std::stable_sort (events.begin(), events.end(), [] (const sette::Event& a, const sette::Event& b) { return a.offset < b.offset; });
    engine.process (buffer.getWritePointer (0), buffer.getWritePointer (1), n, tr, events.data(), (int) events.size());
}

juce::String SetteRitmiProcessor::patternName (int i) const
{
    return i >= 0 && i < sette::numPatterns ? names[(size_t) i] : juce::String();
}

void SetteRitmiProcessor::clearPattern (int i)
{
    if (i < 0 || i >= sette::numPatterns) return;
    engine.bank[(size_t) i].clear();
    names[(size_t) i] = {};
}

void SetteRitmiProcessor::copyPattern (int from, int to)
{
    if (from < 0 || to < 0 || from >= sette::numPatterns || to >= sette::numPatterns || from == to) return;
    auto& a = engine.bank[(size_t) from]; auto& b = engine.bank[(size_t) to];
    for (size_t r = 0; r < a.rows.size(); ++r) b.rows[r] = a.rows[r].load();
    b.length = a.length.load(); b.scale = a.scale.load();
    names[(size_t) to] = names[(size_t) from];
}

juce::ValueTree SetteRitmiProcessor::patternsToTree() const
{
    juce::ValueTree t ("PATTERNS");
    for (int i = 0; i < sette::numPatterns; ++i)
    {
        const auto& pat = engine.bank[(size_t) i];
        juce::ValueTree c ("P");
        c.setProperty ("i", i, nullptr);
        c.setProperty ("name", names[(size_t) i], nullptr);
        c.setProperty ("len", pat.length.load(), nullptr);
        c.setProperty ("scale", pat.scale.load(), nullptr);
        juce::StringArray rows;
        for (auto& r : pat.rows) rows.add (juce::String::toHexString ((int) r.load()));
        c.setProperty ("rows", rows.joinIntoString (","), nullptr);
        t.appendChild (c, nullptr);
    }
    return t;
}

void SetteRitmiProcessor::patternsFromTree (const juce::ValueTree& t)
{
    for (auto c : t)
    {
        const int i = c.getProperty ("i", -1);
        if (i < 0 || i >= sette::numPatterns) continue;
        auto& pat = engine.bank[(size_t) i];
        names[(size_t) i] = c.getProperty ("name").toString();
        pat.length = juce::jlimit (1, sette::numSteps, (int) c.getProperty ("len", 16));
        pat.scale = juce::jlimit (0, 3, (int) c.getProperty ("scale", 0));
        auto rows = juce::StringArray::fromTokens (c.getProperty ("rows").toString(), ",", "");
        for (int r = 0; r < (int) pat.rows.size(); ++r)
            pat.rows[(size_t) r] = (uint16_t) (r < rows.size() ? rows[r].getHexValue32() & 0xffff : 0);
    }
}

void SetteRitmiProcessor::replaceAll (const juce::ValueTree& t)
{
    params.replaceState (t.createCopy());
    // replaceState salta i parametri gia' uguali dopo l'arrotondamento: li riallinea uno per uno
    for (auto* par : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (par))
            if (auto* v = params.getRawParameterValue (rp->paramID))
                rp->setValueNotifyingHost (rp->convertTo0to1 (v->load()));
}

void SetteRitmiProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    juce::XmlElement xml ("SETTERITMI");
    xml.addChildElement (params.copyState().createXml().release());
    xml.addChildElement (patternsToTree().createXml().release());
    copyXmlToBinary (xml, dest);
}

void SetteRitmiProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName ("SETTERITMI")) return;
    if (auto* c = xml->getChildByName (params.state.getType())) replaceAll (juce::ValueTree::fromXml (*c));
    if (auto* c = xml->getChildByName ("PATTERNS")) patternsFromTree (juce::ValueTree::fromXml (*c));
}

juce::File SetteRitmiProcessor::exportKit()
{
    const int mi = juce::jlimit (0, sette::numMachines - 1, machine());
    const auto& m = sette::machines()[(size_t) mi];
    auto dir = userFolder().getChildFile ("Kit").getChildFile ("SetteRitmi " + juce::String (m.id));
    dir.createDirectory();
    juce::WavAudioFormat wav;
    const double sr = 48000.0;
    for (int i = 0; i < sette::numPads; ++i)
    {
        if (! m.has (i)) continue;
        auto pp = padParams (i);
        auto x = sette::Engine::renderHit (mi, i, pp, sr, 6.f);
        if (x.empty()) continue;
        float pk = 1e-9f; for (float v : x) pk = juce::jmax (pk, std::abs (v));
        const float gain = std::pow (10.f, -1.f / 20.f) / pk;     // -1 dBFS
        juce::AudioBuffer<float> b (1, (int) x.size());
        for (int s = 0; s < (int) x.size(); ++s) b.setSample (0, s, x[(size_t) s] * gain);
        const auto& r = m.pads[(size_t) i];
        auto f = dir.getChildFile (juce::String (i + 1).paddedLeft ('0', 2) + " " + juce::String (r.code) + " " + juce::String (r.name).toLowerCase() + ".wav");
        f.deleteFile();
        std::unique_ptr<juce::OutputStream> os (f.createOutputStream().release());
        if (os == nullptr) continue;
        auto opts = juce::AudioFormatWriterOptions().withSampleRate (sr).withNumChannels (1).withBitsPerSample (24);
        if (auto w = wav.createWriterFor (os, opts)) w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
    }
    return dir;
}

juce::AudioProcessorEditor* SetteRitmiProcessor::createEditor() { return new SetteRitmiEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SetteRitmiProcessor(); }
