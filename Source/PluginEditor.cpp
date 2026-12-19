#include "PluginEditor.h"

namespace ui = mbstudio::ui;
namespace C = mbstudio::ui::colours;
using namespace setteritmi;

namespace
{
constexpr int W = 1060, H = 658;
const char* padKnobIds[] { "lvl", "tune", "dec", "tone", "pan" };
const char* padKnobLabels[] { "LIVELLO", "INTONAZIONE", "DECADIMENTO", "TONO", "PAN" };

void rubber (juce::Graphics& g, juce::Rectangle<float> r, float radius, bool dim)
{
    g.setColour (juce::Colours::black.withAlpha (.55f));
    g.fillRoundedRectangle (r.translated (0, 2), radius);
    juce::ColourGradient grad (dim ? C::key.darker (.3f) : C::keyTop, r.getX(), r.getY(), dim ? C::key.darker (.5f) : C::key, r.getX(), r.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (r, radius);
    g.setColour (C::keyEdge.withAlpha (dim ? .5f : 1.f));
    g.drawRoundedRectangle (r.reduced (.5f), radius, 1.f);
    g.setColour (juce::Colours::white.withAlpha (dim ? .02f : .06f));
    g.drawHorizontalLine ((int) r.getY() + 1, r.getX() + radius, r.getRight() - radius);
}
}

// ---------------- pad ----------------
void SetteRitmiEditor::Pad::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.f, 1.f).withTrimmedBottom (2.f);
    rubber (g, r, 5.f, ! present);
    if (flash > .01f)
    {
        g.setColour (C::ledGreen.withAlpha (.22f * flash));
        g.fillRoundedRectangle (r.reduced (2.f), 4.f);
    }
    if (selected)
    {
        g.setColour (C::ledBlue.withAlpha (.35f));
        g.drawRoundedRectangle (r.expanded (1.f), 6.f, 3.f);
        g.setColour (C::ledBlue);
        g.drawRoundedRectangle (r.reduced (.5f), 5.f, 1.4f);
    }
    ui::paintLed (g, { r.getRight() - 12.f, r.getY() + 11.f }, 3.5f, C::ledGreen, present ? flash : 0.f);
    g.setColour (C::printDim.withAlpha (present ? 1.f : .4f));
    g.setFont (ui::Fonts::label (11.f));
    g.drawText (juce::String (index + 1).paddedLeft ('0', 2), r.reduced (8.f, 4.f).removeFromTop (14.f), juce::Justification::centredLeft);
    if (! present)
    {
        g.setColour (C::printDim.withAlpha (.25f));
        g.setFont (ui::Fonts::display (22.f));
        g.drawText ("-", r, juce::Justification::centred);
        return;
    }
    g.setColour (C::print);
    g.setFont (ui::Fonts::display (code.length() > 3 ? 24.f : 28.f));
    g.drawText (code, r.withTrimmedBottom (14.f), juce::Justification::centred);
    if (user)
    {
        // suono caricato: LED ambra fisso in basso a sinistra e nome del file in ambra
        ui::paintLed (g, { r.getX() + 12.f, r.getY() + 11.f + 14.f }, 3.f, C::ledAmber, 1.f);
        g.setColour (C::ledAmber);
        g.setFont (ui::Fonts::label (10.5f));
        g.drawFittedText (name, r.reduced (6.f, 5.f).removeFromBottom (14.f).toNearestInt(), juce::Justification::centred, 1, .7f);
        return;
    }
    g.setColour (C::printDim);
    g.setFont (ui::Fonts::label (10.5f));
    g.drawFittedText (name, r.reduced (6.f, 5.f).removeFromBottom (14.f).toNearestInt(), juce::Justification::centred, 1, .8f);
}

void SetteRitmiEditor::Pad::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) { if (onMenu) onMenu (index); return; }
    const float vel = juce::jlimit (.35f, 1.f, 1.f - .65f * (float) e.y / (float) juce::jmax (1, getHeight()));
    if (onHit) onHit (index, vel);
}

// ---------------- tasti di passo ----------------
void SetteRitmiEditor::StepKey::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.f).withTrimmedBottom (2.f);
    rubber (g, r, 4.f, ! inLength);
    const auto ledColour = playing ? C::ledAmber : (accentMode ? C::ledBlue : C::ledGreen);
    const float level = playing ? 1.f : (on ? .95f : 0.f);
    auto bar = juce::Rectangle<float> (r.getCentreX() - 12.f, r.getY() + 9.f, 24.f, 5.f);
    g.setColour (C::ledOff);
    g.fillRoundedRectangle (bar, 2.f);
    if (level > 0)
    {
        g.setColour (ledColour.withAlpha (.25f * level));
        g.fillRoundedRectangle (bar.expanded (5.f, 4.f), 5.f);
        g.setColour (ledColour.withAlpha (level));
        g.fillRoundedRectangle (bar, 2.f);
        if (playing && on)
        {
            g.setColour ((accentMode ? C::ledBlue : C::ledGreen).withAlpha (.9f));
            g.fillRoundedRectangle (bar.reduced (6.f, 1.f), 1.f);
        }
    }
    g.setColour (inLength ? C::print : C::printDim.withAlpha (.45f));
    g.setFont (ui::Fonts::display (20.f));
    g.drawText (juce::String (index + 1), r.withTrimmedTop (18.f), juce::Justification::centred);
}

// ---------------- schermo ----------------
void SetteRitmiEditor::Display::paint (juce::Graphics& g)
{
    auto& P = ed->proc;
    auto r = getLocalBounds().toFloat();
    ui::paintRecess (g, r, 4.f);
    r = r.reduced (14.f, 10.f);
    const int mi = juce::jlimit (0, sette::numMachines - 1, P.machine());
    const auto& m = sette::machines()[(size_t) mi];
    const int pi = juce::jlimit (0, sette::numPatterns - 1, P.pattern());
    const auto& pat = P.engine.bank[(size_t) pi];

    // a sinistra: macchina, pattern, strumento
    auto left = r.removeFromLeft (232.f);
    g.setColour (C::print);
    g.setFont (ui::Fonts::display (30.f));
    g.drawText (juce::String (m.name), left.removeFromTop (30.f), juce::Justification::centredLeft);
    g.setColour (C::ledAmber);
    g.setFont (ui::Fonts::label (13.f));
    g.drawText (juce::String (m.kind), left.removeFromTop (18.f), juce::Justification::centredLeft);
    left.removeFromTop (12.f);
    g.setColour (C::print);
    g.setFont (ui::Fonts::display (21.f));
    auto nm = P.patternName (pi);
    g.drawText ("PATTERN " + juce::String (pi + 1).paddedLeft ('0', 2) + (nm.isNotEmpty() ? "  " + nm : juce::String()), left.removeFromTop (22.f), juce::Justification::centredLeft);
    g.setColour (C::printDim);
    g.setFont (ui::Fonts::label (13.f));
    g.drawText (juce::String (pat.length.load()) + " PASSI   " + sette::scaleName (pat.scale.load()) + "   SWING "
                    + juce::String (juce::roundToInt (P.params.getRawParameterValue ("swing")->load() * 100)) + "%",
                left.removeFromTop (18.f), juce::Justification::centredLeft);
    left.removeFromTop (10.f);
    const int sp = ed->selected;
    const bool user = P.hasSample (sp);
    g.setColour (user ? C::ledAmber : m.has (sp) ? C::ledGreen : C::printDim);
    g.setFont (ui::Fonts::display (19.f));
    const juce::String what = user ? "SUONO  " + P.sampleName (sp).toUpperCase()
                                   : m.has (sp) ? juce::String (m.pads[(size_t) sp].code) + "  " + juce::String (m.pads[(size_t) sp].name) : juce::String ("VUOTO");
    g.drawFittedText ("PAD " + juce::String (sp + 1).paddedLeft ('0', 2) + "  " + what, left.removeFromTop (22.f).toNearestInt(), juce::Justification::centredLeft, 1, .7f);
    if (P.kitName.isNotEmpty() && ed->messageTime <= 0)
    {
        g.setColour (C::ledAmber);
        g.setFont (ui::Fonts::label (12.f));
        g.drawFittedText ("KIT CARICATO: " + P.kitName.toUpperCase(), left.removeFromTop (18.f).toNearestInt(), juce::Justification::centredLeft, 1, .7f);
    }
    if (ed->messageTime > 0)
    {
        g.setColour (C::ledAmber);
        g.setFont (ui::Fonts::label (12.f));
        g.drawFittedText (ed->message, left.toNearestInt(), juce::Justification::bottomLeft, 2, .8f);
    }

    // in alto a destra: tempo
    auto top = r.removeFromTop (50.f);
    const bool host = P.engine.followingHostNow();
    const bool running = P.params.getRawParameterValue ("run")->load() > .5f;
    auto bpmArea = top.removeFromRight (150.f);
    g.setColour (C::print);
    g.setFont (ui::Fonts::thin (46.f));
    const juce::String bpm = host ? juce::String ("DAW") : juce::String (P.params.getRawParameterValue ("tempo")->load(), 1);
    g.drawText (bpm, bpmArea, juce::Justification::centredRight);
    g.setFont (ui::Fonts::label (12.f));
    g.setColour (C::printDim);
    g.drawText ("BPM", top.removeFromRight (40.f).withTrimmedTop (22.f), juce::Justification::centredRight);
    ui::paintLed (g, { top.getX() + 14.f, top.getCentreY() + 6.f }, 4.f, host ? C::ledBlue : C::ledGreen, running ? 1.f : 0.f);
    g.drawText (running ? (host ? "SEGUE IL DAW" : "SUONA") : "FERMO", top.withTrimmedLeft (26.f).withTrimmedTop (12.f), juce::Justification::centredLeft);

    // griglia del pattern: 16 strumenti e accento
    auto grid = r.withTrimmedTop (6.f);
    const float cw = grid.getWidth() / (float) sette::numSteps, rh = grid.getHeight() / (float) (sette::numPads + 1);
    const int playing = running ? P.engine.step.load() : -1;
    const int len = pat.length.load();
    for (int row = 0; row <= sette::numPads; ++row)
    {
        const bool acc = row == sette::accentRow;
        const bool exists = acc || m.has (row);
        for (int s = 0; s < sette::numSteps; ++s)
        {
            auto cell = juce::Rectangle<float> (grid.getX() + s * cw, grid.getY() + row * rh, cw, rh).reduced (1.2f, .9f);
            juce::Colour c = C::ledOff;
            if (s >= len) c = C::ledOff.darker (.6f);
            else if (pat.get (row, s) && exists) c = acc ? C::ledBlue : (row == sp ? C::print : C::ledGreen.withAlpha (.85f));
            else if (row == sp) c = C::ledOff.brighter (.25f);
            if (s == playing) c = c == C::ledOff || c == C::ledOff.brighter (.25f) ? C::ledAmber.withAlpha (.35f) : C::ledAmber;
            g.setColour (c);
            g.fillRect (cell);
        }
    }
}

// ---------------- editor ----------------
SetteRitmiEditor::Knob& SetteRitmiEditor::knob (const juce::String& label, const juce::String& id)
{
    auto* k = new Knob();
    k->label = label;
    k->s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 15);
    addAndMakeVisible (k->s);
    if (id.isNotEmpty()) k->a = std::make_unique<APVTS::SliderAttachment> (proc.params, id, k->s);
    return *k;
}

SetteRitmiEditor::SetteRitmiEditor (SetteRitmiProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&lnf);
    display.ed = this;
    addAndMakeVisible (display);

    for (int i = 0; i < sette::numPads; ++i)
    {
        auto& pd = pads[(size_t) i];
        pd.index = i;
        pd.onHit = [this] (int pad, float vel) { proc.hitPad (pad, vel); selectPad (pad); };
        pd.onMenu = [this] (int pad) { selectPad (pad); padMenu (pad); };
        addAndMakeVisible (pd);
    }
    for (int i = 0; i < sette::numSteps; ++i)
    {
        auto& k = keys[(size_t) i];
        k.index = i;
        k.onClick = [this] (int s)
        {
            auto& pat = proc.engine.bank[(size_t) juce::jlimit (0, sette::numPatterns - 1, proc.pattern())];
            pat.toggle (accentButton.getToggleState() ? sette::accentRow : selected, s);
        };
        addAndMakeVisible (k);
    }
    for (int i = 0; i < sette::numMachines; ++i)
    {
        auto& b = machineButtons[(size_t) i];
        b.setButtonText (sette::machines()[(size_t) i].id);
        b.setClickingTogglesState (true);
        b.setRadioGroupId (91);
        b.getProperties().set ("ledColour", "ff3d8bff");
        b.onClick = [this, i]
        {
            if (! machineButtons[(size_t) i].getToggleState()) return;
            if (auto* par = proc.params.getParameter ("machine")) par->setValueNotifyingHost (par->convertTo0to1 ((float) i));
        };
        addAndMakeVisible (b);
    }

    for (int i = 0; i < 5; ++i) padKnobs.add (&knob (padKnobLabels[i], {}));
    masterKnobs.add (&knob ("TEMPO", "tempo"));
    masterKnobs.add (&knob ("SWING", "swing"));
    masterKnobs.add (&knob ("ACCENTO", "accent"));
    masterKnobs.add (&knob ("SATURAZIONE", "drive"));
    masterKnobs.add (&knob ("VOLUME", "volume"));

    kitButton.onClick = [this] { chooseKit(); };
    internalButton.onClick = [this] { proc.clearAllSamples(); message = "TORNATI AI SUONI DELLA MACCHINA"; messageTime = 90; };
    for (auto* b : { &kitButton, &internalButton, &panicButton, &exportButton, &playButton, &recButton, &prevPattern, &nextPattern, &accentButton, &clearRow, &clearAll, &copyButton })
        addAndMakeVisible (*b);
    panicButton.getProperties().set ("led", true);
    panicButton.getProperties().set ("ledColour", "ffff3b30");
    panicButton.onClick = [this] { proc.requestPanic(); panicFlash = 15; };
    exportButton.onClick = [this]
    {
        auto dir = proc.exportKit();
        message = "KIT SALVATO IN " + dir.getFullPathName().toUpperCase();
        messageTime = 150;
        dir.revealToUser();
    };
    playButton.setClickingTogglesState (true);
    playButton.getProperties().set ("ledColour", "ff3ee05c");
    playA = std::make_unique<APVTS::ButtonAttachment> (proc.params, "run", playButton);
    recButton.setClickingTogglesState (true);
    recButton.getProperties().set ("ledColour", "ffff3b30");
    recButton.onClick = [this] { proc.recording = recButton.getToggleState(); };
    accentButton.setClickingTogglesState (true);
    accentButton.getProperties().set ("ledColour", "ff3d8bff");

    auto setPattern = [this] (int idx)
    {
        if (auto* par = proc.params.getParameter ("pattern")) par->setValueNotifyingHost (par->convertTo0to1 ((float) juce::jlimit (0, sette::numPatterns - 1, idx)));
    };
    prevPattern.onClick = [this, setPattern] { setPattern (proc.pattern() - 1); };
    nextPattern.onClick = [this, setPattern] { setPattern (proc.pattern() + 1); };
    copyButton.onClick = [this, setPattern]
    {
        const int from = proc.pattern();
        if (from + 1 >= sette::numPatterns) return;
        proc.copyPattern (from, from + 1);
        setPattern (from + 1);
    };
    clearRow.onClick = [this]
    {
        auto& pat = proc.engine.bank[(size_t) proc.pattern()];
        pat.rows[(size_t) (accentButton.getToggleState() ? sette::accentRow : selected)] = 0;
    };
    clearAll.onClick = [this] { proc.clearPattern (proc.pattern()); refreshPatternControls(); };

    if (auto* par = dynamic_cast<juce::AudioParameterChoice*> (proc.params.getParameter ("pattern"))) patternBox.addItemList (par->choices, 1);
    patternA = std::make_unique<APVTS::ComboBoxAttachment> (proc.params, "pattern", patternBox);
    midiBox.addItemList ({ "MIDI GM", "MIDI CROMATICA" }, 1);
    midiA = std::make_unique<APVTS::ComboBoxAttachment> (proc.params, "midimap", midiBox);
    for (int i = 1; i <= sette::numSteps; ++i) lengthBox.addItem (juce::String (i) + " PASSI", i);
    for (int i = 0; i < 4; ++i) scaleBox.addItem (sette::scaleName (i), i + 1);
    lengthBox.onChange = [this] { proc.engine.bank[(size_t) proc.pattern()].length = juce::jmax (1, lengthBox.getSelectedId()); };
    scaleBox.onChange = [this] { proc.engine.bank[(size_t) proc.pattern()].scale = juce::jmax (0, scaleBox.getSelectedId() - 1); };
    for (auto* c : { &patternBox, &lengthBox, &scaleBox, &midiBox }) addAndMakeVisible (*c);

    selectPad (0);
    setSize (W, H);
    timerCallback();
    startTimerHz (30);
}

SetteRitmiEditor::~SetteRitmiEditor()
{
    stopTimer();
    for (auto* k : padKnobs) k->a.reset();
    for (auto* k : masterKnobs) k->a.reset();
    playA.reset(); patternA.reset(); midiA.reset();
    setLookAndFeel (nullptr);
}

void SetteRitmiEditor::refreshPads()
{
    const auto& m = sette::machines()[(size_t) juce::jlimit (0, sette::numMachines - 1, proc.machine())];
    for (auto& pd : pads)
    {
        pd.user = proc.hasSample (pd.index);
        pd.present = m.has (pd.index) || pd.user;
        pd.code = m.has (pd.index) ? juce::String (m.pads[(size_t) pd.index].code) : juce::String ("SMP");
        if (pd.user)
        {
            // "01 BD cassa" -> BD; un nome qualsiasi -> SMP
            auto t = juce::StringArray::fromTokens (proc.sampleName (pd.index), " _-", "");
            t.removeEmptyStrings();
            pd.code = t.size() > 1 && t[0].containsOnly ("0123456789") && t[1].length() <= 4 && t[1] == t[1].toUpperCase() && t[1].containsAnyOf ("ABCDEFGHIJKLMNOPQRSTUVWXYZ")
                        ? t[1] : juce::String ("SMP");
        }
        pd.name = pd.user ? proc.sampleName (pd.index).toUpperCase() : juce::String (m.pads[(size_t) pd.index].name);
        pd.repaint();
    }
}

void SetteRitmiEditor::padMenu (int pad)
{
    juce::PopupMenu menu;
    menu.addSectionHeader ("PAD " + juce::String (pad + 1));
    menu.addItem (1, "Carica un suono in questo pad...");
    menu.addItem (2, "Torna al suono della macchina", proc.hasSample (pad));
    menu.addSeparator();
    menu.addItem (3, "Carica un kit (cartella)...");
    menu.addItem (4, "Tutti i pad ai suoni della macchina", proc.kitName.isNotEmpty() || [this] { for (int i = 0; i < sette::numPads; ++i) if (proc.hasSample (i)) return true; return false; }());
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&pads[(size_t) pad]), [this, pad] (int r)
    {
        if (r == 1) chooseSample (pad);
        else if (r == 2) proc.clearPadSample (pad);
        else if (r == 3) chooseKit();
        else if (r == 4) proc.clearAllSamples();
    });
}

void SetteRitmiEditor::chooseSample (int pad)
{
    auto start = proc.sampleFile (pad).existsAsFile() ? proc.sampleFile (pad).getParentDirectory() : userFolder();
    chooser = std::make_unique<juce::FileChooser> ("Suono per il pad " + juce::String (pad + 1), start, "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this, pad] (const juce::FileChooser& fc)
    {
        const auto f = fc.getResult();
        if (f == juce::File()) return;
        message = proc.loadPadSample (pad, f) ? "PAD " + juce::String (pad + 1) + ": " + f.getFileName().toUpperCase() : "FILE NON LEGGIBILE: " + f.getFileName().toUpperCase();
        messageTime = 120;
    });
}

void SetteRitmiEditor::chooseKit()
{
    auto start = userFolder().getChildFile ("Kit");
    start.createDirectory();
    chooser = std::make_unique<juce::FileChooser> ("Scegli la cartella del kit", start);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [this] (const juce::FileChooser& fc)
    {
        const auto d = fc.getResult();
        if (! d.isDirectory()) return;
        const int n = proc.loadKitFolder (d);
        message = n > 0 ? "KIT " + d.getFileName().toUpperCase() + ": " + juce::String (n) + " SUONI" : "NESSUN FILE AUDIO IN " + d.getFileName().toUpperCase();
        messageTime = 150;
    });
}

void SetteRitmiEditor::filesDropped (const juce::StringArray& files, int x, int y)
{
    if (files.isEmpty()) return;
    const juce::File first (files[0]);
    if (first.isDirectory())
    {
        const int n = proc.loadKitFolder (first);
        message = n > 0 ? "KIT " + first.getFileName().toUpperCase() + ": " + juce::String (n) + " SUONI" : "NESSUN FILE AUDIO IN " + first.getFileName().toUpperCase();
        messageTime = 150;
        return;
    }
    // file lasciati su un pad: il primo va li', gli altri nei pad seguenti
    int pad = selected;
    for (auto& pd : pads) if (pd.getBounds().contains (x, y)) pad = pd.index;
    int n = 0;
    for (auto& path : files)
    {
        if (pad + n >= sette::numPads) break;
        if (proc.loadPadSample (pad + n, juce::File (path))) ++n;
    }
    message = n > 0 ? juce::String (n) + (n == 1 ? " SUONO CARICATO" : " SUONI CARICATI") + " DAL PAD " + juce::String (pad + 1) : "FILE NON LEGGIBILE";
    messageTime = 120;
    selectPad (pad);
}

void SetteRitmiEditor::selectPad (int pad)
{
    selected = juce::jlimit (0, sette::numPads - 1, pad);
    for (auto& pd : pads) pd.selected = pd.index == selected;
    for (auto& pd : pads) pd.repaint();
    attachPadKnobs();
    repaint (padKnobArea.expanded (0, 20));
}

void SetteRitmiEditor::attachPadKnobs()
{
    for (int i = 0; i < 5; ++i)
    {
        auto* k = padKnobs[i];
        k->a.reset();
        k->a = std::make_unique<APVTS::SliderAttachment> (proc.params, padId (padKnobIds[i], selected), k->s);
    }
}

void SetteRitmiEditor::refreshPatternControls()
{
    auto& pat = proc.engine.bank[(size_t) juce::jlimit (0, sette::numPatterns - 1, proc.pattern())];
    lengthBox.setSelectedId (pat.length.load(), juce::dontSendNotification);
    scaleBox.setSelectedId (pat.scale.load() + 1, juce::dontSendNotification);
}

void SetteRitmiEditor::timerCallback()
{
    const int mi = juce::jlimit (0, sette::numMachines - 1, proc.machine());
    if (mi != lastMachine)
    {
        lastMachine = mi;
        refreshPads();
        for (int i = 0; i < sette::numMachines; ++i) machineButtons[(size_t) i].setToggleState (i == mi, juce::dontSendNotification);
    }
    if (proc.samplesVersion.load() != lastSamples) { lastSamples = proc.samplesVersion.load(); refreshPads(); }
    const int pi = proc.pattern();
    auto& pat = proc.engine.bank[(size_t) juce::jlimit (0, sette::numPatterns - 1, pi)];
    if (pi != lastPattern || lengthBox.getSelectedId() != pat.length.load() || scaleBox.getSelectedId() != pat.scale.load() + 1)
    {
        lastPattern = pi;
        refreshPatternControls();
    }
    for (auto& pd : pads)
    {
        const uint32_t h = proc.engine.hits[(size_t) pd.index].load();
        const float before = pd.flash;
        if (h != pd.lastHits) { pd.lastHits = h; pd.flash = 1.f; }
        else pd.flash *= .78f;
        if (pd.flash < .02f) pd.flash = 0;
        if (std::abs (before - pd.flash) > .005f) pd.repaint();
    }
    const bool running = proc.params.getRawParameterValue ("run")->load() > .5f;
    const int playing = running ? proc.engine.step.load() : -1;
    const bool acc = accentButton.getToggleState();
    const int row = acc ? sette::accentRow : selected;
    for (auto& k : keys)
    {
        const bool on = pat.get (row, k.index), pl = k.index == playing, inLen = k.index < pat.length.load();
        if (on != k.on || pl != k.playing || acc != k.accentMode || inLen != k.inLength)
        {
            k.on = on; k.playing = pl; k.accentMode = acc; k.inLength = inLen;
            k.repaint();
        }
    }
    if (recButton.getToggleState() != proc.recording.load()) recButton.setToggleState (proc.recording.load(), juce::dontSendNotification);
    if (panicFlash > 0 && --panicFlash == 0) panicButton.setToggleState (false, juce::dontSendNotification);
    else if (panicFlash > 0) panicButton.setToggleState (true, juce::dontSendNotification);
    if (messageTime > 0) --messageTime;
    display.repaint();
}

void SetteRitmiEditor::resized()
{
    header = { 0, 0, W, 56 };
    machineRow = { 20, 66, W - 40, 38 };
    padArea = { 20, 124, 452, 352 };
    displayArea = { 496, 124, 544, 184 };
    padKnobArea = { 496, 316, 544, 84 };
    masterKnobArea = { 496, 402, 544, 84 };
    transportRow = { 20, 498, W - 40, 32 };
    stepRow = { 20, 544, W - 40, 80 };

    auto hr = header.reduced (20, 12);
    panicButton.setBounds (hr.removeFromRight (90));
    hr.removeFromRight (10);
    exportButton.setBounds (hr.removeFromRight (130));
    hr.removeFromRight (10);
    midiBox.setBounds (hr.removeFromRight (136));
    hr.removeFromRight (10);
    internalButton.setBounds (hr.removeFromRight (110));
    hr.removeFromRight (10);
    kitButton.setBounds (hr.removeFromRight (104));

    auto mr = machineRow;
    mr.removeFromLeft (100);
    for (auto& b : machineButtons) { b.setBounds (mr.removeFromLeft (76)); mr.removeFromLeft (8); }

    const int pw = (padArea.getWidth() - 3 * 8) / 4, ph = (padArea.getHeight() - 3 * 8) / 4;
    for (int i = 0; i < sette::numPads; ++i)
    {
        // pad 1 in basso a sinistra, come sulle macchine a pad
        const int col = i % 4, rowFromBottom = i / 4;
        pads[(size_t) i].setBounds (padArea.getX() + col * (pw + 8), padArea.getBottom() - (rowFromBottom + 1) * ph - rowFromBottom * 8, pw, ph);
    }
    display.setBounds (displayArea);

    auto placeKnobs = [] (juce::OwnedArray<Knob>& ks, juce::Rectangle<int> area)
    {
        area.removeFromTop (28);
        const int w = area.getWidth() / ks.size();
        for (auto* k : ks) k->s.setBounds (area.removeFromLeft (w).withSizeKeepingCentre (86, 56));
    };
    placeKnobs (padKnobs, padKnobArea);
    placeKnobs (masterKnobs, masterKnobArea);

    auto tr = transportRow;
    auto put = [&] (juce::Component& c, int w) { c.setBounds (tr.removeFromLeft (w)); tr.removeFromLeft (8); };
    put (playButton, 76); put (recButton, 64);
    tr.removeFromLeft (8);
    put (prevPattern, 30); put (patternBox, 70); put (nextPattern, 30);
    tr.removeFromLeft (8);
    put (lengthBox, 104); put (scaleBox, 76);
    tr.removeFromLeft (8);
    put (accentButton, 96);
    copyButton.setBounds (tr.removeFromRight (132)); tr.removeFromRight (8);
    clearAll.setBounds (tr.removeFromRight (136)); tr.removeFromRight (8);
    clearRow.setBounds (tr.removeFromRight (130));

    const int gap = 6, groupGap = 10;
    const int kw = (stepRow.getWidth() - 12 * gap - 3 * groupGap) / sette::numSteps;
    int x = stepRow.getX();
    for (int i = 0; i < sette::numSteps; ++i)
    {
        keys[(size_t) i].setBounds (x, stepRow.getY() + 16, kw, stepRow.getHeight() - 16);
        x += kw + ((i % 4 == 3) ? groupGap : gap);
    }
}

void SetteRitmiEditor::paint (juce::Graphics& g)
{
    ui::paintChassis (g, getLocalBounds());
    // livrea: linea in alto che ricorda lo strumento originale (arancio dei campi delle funzioni SHIFT della TR-909 sul suo corpo beige)
    {
        struct Part { juce::Colour c; float weight; };
        const Part parts[] = { { juce::Colour (0xffd9cfb8), 3.f }, { juce::Colour (0xffe8742a), 2.f } };
        const float w = (float) getWidth(), h = 4.f;
        float total = 0.f, x = 0.f;
        for (const auto& pt : parts) total += pt.weight;
        for (const auto& pt : parts) { const float pw = w * pt.weight / total; g.setColour (pt.c); g.fillRect (x, 0.f, pw + 1.f, h); x += pw; }
        g.setColour (juce::Colours::black.withAlpha (.6f)); g.fillRect (0.f, h, w, 1.f);
    }
    ui::paintBrand (g, header.reduced (20, 12).withWidth (360).toFloat(), "SETTE RITMI");
    ui::paintEngravedLine (g, { 20.f, 58.f }, { (float) W - 20.f, 58.f });

    ui::paintChip (g, { 20.f, (float) machineRow.getCentreY() - 8.f, 84.f, 16.f }, "MACCHINA");
    ui::paintEngravedLine (g, { 20.f, 114.f }, { (float) W - 20.f, 114.f });

    auto knobTitles = [&] (juce::Rectangle<int> area, const juce::String& chip, juce::OwnedArray<Knob>& ks)
    {
        ui::paintChip (g, { (float) area.getX(), (float) area.getY(), ui::chipWidth (chip, 14.f) + 14.f, 14.f }, chip, 14.f);
        for (auto* k : ks)
            ui::paintPrinted (g, k->s.getBounds().toFloat().withY ((float) area.getY() + 13.f).withHeight (14.f).expanded (20.f, 0), k->label, 12.f,
                              juce::Justification::centred, C::printDim);
    };
    const auto& m = sette::machines()[(size_t) juce::jlimit (0, sette::numMachines - 1, proc.machine())];
    const juce::String padChip = "STRUMENTO " + juce::String (selected + 1).paddedLeft ('0', 2) + (m.has (selected) ? " " + juce::String (m.pads[(size_t) selected].code) : juce::String());
    knobTitles (padKnobArea, padChip, padKnobs);
    knobTitles (masterKnobArea, "MASTER", masterKnobs);

    ui::paintEngravedLine (g, { 20.f, 491.f }, { (float) W - 20.f, 491.f });
    ui::paintChip (g, { 20.f, (float) stepRow.getY(), 152.f, 14.f },
                   accentButton.getToggleState() ? "PASSI  ACCENTO" : "PASSI  " + juce::String (m.has (selected) ? juce::String (m.pads[(size_t) selected].code) : juce::String ("PAD ") + juce::String (selected + 1)), 14.f);
    g.setColour (C::printDim);
    g.setFont (ui::Fonts::label (11.f));
    g.drawText ("CLIC SUL PAD: SUONA E SCEGLIE (PIU' IN ALTO = PIU' FORTE).  TASTO DESTRO O TRASCINA UN FILE: CARICA UN SUONO.  REC + PLAY: REGISTRA.",
                juce::Rectangle<int> (184, stepRow.getY(), W - 204, 14), juce::Justification::centredLeft);
    ui::paintLogo (g, { (float) W - 200.f, (float) H - 26.f, 180.f, 18.f }, false, ui::Imprint::debossed, juce::Justification::right);
}
