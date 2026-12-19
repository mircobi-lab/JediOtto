#include "PluginEditor.h"
#include "Waves.h"

namespace ui = mbstudio::ui;
namespace C = mbstudio::ui::colours;
using namespace jediotto;

namespace
{
constexpr int W = 1500, H = 830;
// parametri che la palette puo' regolare sui 4 tones insieme
const char* paletteIds[] = { "level", "cutoff", "res", "pan", "fine", "at1", "at4", "fenv", "l1pitch" };
const char* paletteNames[] = { "TVA LEVEL", "TVF CUTOFF", "TVF RESONANCE", "PAN", "PITCH FINE", "TVA ATTACK", "TVA RELEASE", "TVF ENV DEPTH", "LFO1 PITCH" };
}

JediOttoEditor::Ctl* JediOttoEditor::make (Ctl::Type type, const juce::String& id, const juce::String& label, bool tone, const char* led)
{
    auto c = std::make_unique<Ctl>();
    c->type = type; c->id = id; c->label = label; c->tone = tone;
    switch (type)
    {
        case Ctl::Fader: c->slider = std::make_unique<juce::Slider> (juce::Slider::LinearVertical, juce::Slider::TextBoxBelow);
                         c->slider->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 40, 14); break;
        case Ctl::Knob:  c->slider = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow);
                         c->slider->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 40, 14); break;
        case Ctl::Toggle: c->button = std::make_unique<juce::TextButton> (label);
                         c->button->setClickingTogglesState (true); c->button->getProperties().set ("ledColour", led); break;
        case Ctl::Combo: c->combo = std::make_unique<juce::ComboBox>(); break;
    }
    addAndMakeVisible (c->comp());
    auto* raw = c.get();
    ctls.push_back (std::move (c));
    bind (*raw);
    return raw;
}

void JediOttoEditor::bind (Ctl& c)
{
    const juce::String pid = c.tone ? toneId (editTone, c.id.toRawUTF8()) : "g_" + c.id;
    c.sa.reset(); c.ba.reset(); c.ca.reset();
    if (c.combo)
    {
        c.combo->clear (juce::dontSendNotification);
        if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (proc.params.getParameter (pid))) c.combo->addItemList (p->choices, 1);
        c.ca = std::make_unique<APVTS::ComboBoxAttachment> (proc.params, pid, *c.combo);
    }
    else if (c.button) c.ba = std::make_unique<APVTS::ButtonAttachment> (proc.params, pid, *c.button);
    else c.sa = std::make_unique<APVTS::SliderAttachment> (proc.params, pid, *c.slider);
}

JediOttoEditor::JediOttoEditor (JediOttoProcessor& p)
    : AudioProcessorEditor (p), proc (p), keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&lnf);

    addAndMakeVisible (presetBox);
    presetBox.onChange = [this] { const int id = presetBox.getSelectedId(); if (id > 0 && id - 1 != proc.getCurrentProgram()) { proc.setCurrentProgram (id - 1); repaint(); } };
    for (auto* b : { &prevButton, &nextButton, &loadButton, &saveButton, &panicButton }) addAndMakeVisible (*b);
    prevButton.onClick = [this] { proc.setCurrentProgram (juce::jmax (0, proc.getCurrentProgram() - 1)); refreshPresets(); repaint(); };
    nextButton.onClick = [this] { proc.setCurrentProgram (juce::jmin (proc.getNumPrograms() - 1, proc.getCurrentProgram() + 1)); refreshPresets(); repaint(); };
    panicButton.getProperties().set ("led", true);
    panicButton.getProperties().set ("ledColour", "ffff3b30");
    panicButton.onClick = [this] { proc.requestPanic(); proc.keyboardState.allNotesOff (0); panicFlash = 15; };
    saveButton.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Salva patch JediOtto", JediOttoProcessor::presetFolder().getChildFile (proc.currentName.toLowerCase() + ".jd8"), "*.jd8");
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting, [this] (const juce::FileChooser& fc)
        { if (fc.getResult() != juce::File()) proc.savePreset (fc.getResult().withFileExtension ("jd8")); repaint(); });
    };
    loadButton.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Carica patch JediOtto", JediOttoProcessor::presetFolder(), "*.jd8");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc)
        { if (fc.getResult().existsAsFile()) proc.loadPreset (fc.getResult()); repaint(); });
    };

    // LAYER (tone accesi) ed EDIT (tone da modificare)
    for (int t = 0; t < numTones; ++t)
    {
        layer[(size_t) t] = std::make_unique<juce::TextButton> (toneLetter (t));
        layer[(size_t) t]->setClickingTogglesState (true);
        layer[(size_t) t]->getProperties().set ("ledColour", "ff3ee05c");
        addAndMakeVisible (*layer[(size_t) t]);
        layerA[(size_t) t] = std::make_unique<APVTS::ButtonAttachment> (proc.params, toneId (t, "on"), *layer[(size_t) t]);
        edit[(size_t) t] = std::make_unique<juce::TextButton> (toneLetter (t));
        edit[(size_t) t]->setClickingTogglesState (true);
        edit[(size_t) t]->setRadioGroupId (8);
        edit[(size_t) t]->getProperties().set ("ledColour", "ffffb020");
        edit[(size_t) t]->onClick = [this, t] { selectTone (t); };
        addAndMakeVisible (*edit[(size_t) t]);
        palette[(size_t) t] = std::make_unique<juce::Slider> (juce::Slider::LinearVertical, juce::Slider::TextBoxBelow);
        palette[(size_t) t]->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 40, 14);
        addAndMakeVisible (*palette[(size_t) t]);
    }
    for (int i = 0; i < (int) std::size (paletteIds); ++i) paletteTarget.addItem (paletteNames[i], i + 1);
    paletteTarget.setSelectedId (1, juce::dontSendNotification);
    paletteTarget.onChange = [this] { bindPalette(); };
    addAndMakeVisible (paletteTarget);

    // comuni
    commonKnobs = { make (Ctl::Knob, "level", "VOLUME", false), make (Ctl::Knob, "bend", "BEND", false),
                    make (Ctl::Knob, "atpitch", "AFTER VIB", false), make (Ctl::Knob, "atcut", "AFTER TVF", false) };
    voicesCombo = make (Ctl::Combo, "voices", "VOCI", false);

    auto F = [this] (const char* id, const char* label) { return make (Ctl::Fader, id, label, true); };
    auto K = [this] (const char* id, const char* label) { return make (Ctl::Knob, id, label, false); };
    toneRow1 = {
        { "WG", {}, { make (Ctl::Combo, "wave", "WAVE", true) }, { F ("coarse", "PITCH"), F ("fine", "FINE"), F ("random", "RANDOM"), F ("kf", "KEY F") } },
        { "PITCH ENV", {}, {}, { F ("pdepth", "DEPTH"), F ("pl0", "L0"), F ("pt1", "T1"), F ("pl1", "L1"), F ("pt2", "T2") } },
        { "TVF", {}, { make (Ctl::Combo, "ftype", "TYPE", true), make (Ctl::Toggle, "f24", "24 dB", true, "ffffb020") },
          { F ("cutoff", "FREQ"), F ("res", "RES"), F ("fkey", "KEY F"), F ("fenv", "ENV"), F ("fvel", "VELO") } },
        { "TVF ENV", {}, {}, { F ("ft1", "T1"), F ("fl1", "L1"), F ("ft2", "T2"), F ("fl2", "L2"), F ("ft3", "T3"), F ("fl3", "SUS"), F ("ft4", "T4") } },
    };
    toneRow2 = {
        { "TVA", {}, {}, { F ("level", "LEVEL"), F ("pan", "PAN"), F ("avel", "VELO") } },
        { "TVA ENV", {}, {}, { F ("at1", "T1"), F ("al1", "L1"), F ("at2", "T2"), F ("al2", "L2"), F ("at3", "T3"), F ("al3", "SUS"), F ("at4", "T4") } },
        { "LFO 1", {}, { make (Ctl::Combo, "l1wave", "WAVE", true), make (Ctl::Toggle, "l1sync", "KEY SYNC", true, "ffffb020") },
          { F ("l1rate", "RATE"), F ("l1delay", "DELAY"), F ("l1fade", "FADE"), F ("l1pitch", "PITCH"), F ("l1tvf", "TVF"), F ("l1tva", "TVA") } },
        { "LFO 2", {}, { make (Ctl::Combo, "l2wave", "WAVE", true), make (Ctl::Toggle, "l2sync", "KEY SYNC", true, "ffffb020") },
          { F ("l2rate", "RATE"), F ("l2delay", "DELAY"), F ("l2fade", "FADE"), F ("l2pitch", "PITCH"), F ("l2tvf", "TVF"), F ("l2tva", "TVA") } },
    };
    auto T = [this] (const char* id, const char* label) { return make (Ctl::Toggle, id, label, false, "ff3d8bff"); };
    fxRow = {
        { "EQ", {}, {}, { K ("eqlow", "LOW"), K ("eqmid", "MID"), K ("eqmidf", "FREQ"), K ("eqhigh", "HIGH") }, true },
        { "A DIST", {}, { T ("dist", "ON") }, { K ("distdrive", "DRIVE"), K ("distlevel", "LEVEL") }, true },
        { "A PHASER", {}, { T ("ph", "ON") }, { K ("phrate", "RATE"), K ("phdepth", "DEPTH"), K ("phres", "RES"), K ("phmix", "MIX") }, true },
        { "A SPECTRUM", {}, { T ("sp", "ON"), make (Ctl::Combo, "spstyle", "", false) }, { K ("spamt", "AMOUNT") }, true },
        { "A ENH", {}, { T ("en", "ON") }, { K ("enamt", "AMOUNT") }, true },
        { "B CHORUS", {}, { T ("ch", "ON") }, { K ("chrate", "RATE"), K ("chdepth", "DEPTH"), K ("chmix", "MIX") }, true },
        { "B DELAY", {}, { T ("dl", "ON"), T ("dlsync", "SYNC"), make (Ctl::Combo, "dldiv", "", false) }, { K ("dltime", "TIME"), K ("dlfb", "FEEDB"), K ("dlmix", "MIX") }, true },
        { "B REVERB", {}, { T ("rv", "ON") }, { K ("rvsize", "SIZE"), K ("rvdamp", "DAMP"), K ("rvmix", "MIX") }, true },
    };

    keyboard.setAvailableRange (36, 96);
    keyboard.setOctaveForMiddleC (4);
    keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, C::ledAmber.withAlpha (0.6f));
    keyboard.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, C::ledBlue.withAlpha (0.25f));
    addAndMakeVisible (keyboard);

    selectTone (0);
    refreshPresets();
    setSize (W, H);
    startTimerHz (25);
}

JediOttoEditor::~JediOttoEditor() { setLookAndFeel (nullptr); }

void JediOttoEditor::selectTone (int t)
{
    editTone = t;
    edit[(size_t) t]->setToggleState (true, juce::dontSendNotification);
    for (auto& c : ctls) if (c->tone) bind (*c);
    repaint();
}

void JediOttoEditor::bindPalette()
{
    const int k = juce::jlimit (0, (int) std::size (paletteIds) - 1, paletteTarget.getSelectedId() - 1);
    for (int t = 0; t < numTones; ++t)
    {
        paletteA[(size_t) t].reset();
        paletteA[(size_t) t] = std::make_unique<APVTS::SliderAttachment> (proc.params, toneId (t, paletteIds[k]), *palette[(size_t) t]);
    }
    repaint (paletteArea);
}

void JediOttoEditor::refreshPresets()
{
    presetBox.clear (juce::dontSendNotification);
    presetBox.addSectionHeading ("MBSTUDIO91");
    for (int i = 0; i < proc.getNumPrograms(); ++i)
        presetBox.addItem (juce::String (i + 1).paddedLeft ('0', 2) + "  " + juce::String::fromUTF8 (proc.getProgramName (i).toRawUTF8()), i + 1);
    presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
}

void JediOttoEditor::timerCallback()
{
    if (presetBox.getSelectedId() != proc.getCurrentProgram() + 1) refreshPresets();
    if (paletteA[0] == nullptr) bindPalette();
    if (panicFlash > 0) { --panicFlash; panicButton.setToggleState (panicFlash > 0, juce::dontSendNotification); }
    repaint (layerArea);
    repaint (lcd);
}

void JediOttoEditor::layoutSection (Section& s, int faderW)
{
    auto a = s.area.withTrimmedTop (26);
    if (! s.top.empty())
    {
        auto row = a.removeFromTop (28);
        const int each = juce::jmin (120, row.getWidth() / (int) s.top.size());
        for (auto* c : s.top) c->comp().setBounds (row.removeFromLeft (each).reduced (2, 1));
    }
    else if (! s.knobs) a.removeFromTop (28);
    a.removeFromTop (16);
    const int w = juce::jmin (faderW, a.getWidth() / juce::jmax (1, (int) s.controls.size()));
    for (auto* c : s.controls) c->comp().setBounds (a.removeFromLeft (w).reduced (s.knobs ? 2 : 4, 0));
}

void JediOttoEditor::resized()
{
    auto r = getLocalBounds().reduced (14, 10);
    header = r.removeFromTop (64);
    {
        auto h = header;
        panicButton.setBounds (h.removeFromRight (80).withSizeKeepingCentre (80, 28)); h.removeFromRight (10);
        saveButton.setBounds (h.removeFromRight (74).withSizeKeepingCentre (74, 28)); h.removeFromRight (6);
        loadButton.setBounds (h.removeFromRight (82).withSizeKeepingCentre (82, 28)); h.removeFromRight (10);
        nextButton.setBounds (h.removeFromRight (30).withSizeKeepingCentre (30, 28));
        presetBox.setBounds (h.removeFromRight (290).withSizeKeepingCentre (290, 28));
        prevButton.setBounds (h.removeFromRight (30).withSizeKeepingCentre (30, 28));
        h.removeFromRight (16);
        lcd = h.withTrimmedLeft (370).reduced (0, 4);
    }
    r.removeFromTop (8);
    keyboard.setBounds (r.removeFromBottom (78));
    keyboard.setKeyWidth ((float) keyboard.getWidth() / 36.f);
    r.removeFromBottom (8);
    auto fx = r.removeFromBottom (118);
    r.removeFromBottom (8);

    // colonna sinistra: layer, edit, palette, comuni
    auto left = r.removeFromLeft (300);
    r.removeFromLeft (14);
    layerArea = left.removeFromTop (92);
    {
        auto a = layerArea.withTrimmedTop (26);
        auto row1 = a.removeFromTop (28).withTrimmedLeft (56), row2 = a.withTrimmedTop (6).removeFromTop (28).withTrimmedLeft (56);
        const int bw = row1.getWidth() / numTones;
        for (int t = 0; t < numTones; ++t)
        {
            layer[(size_t) t]->setBounds (row1.removeFromLeft (bw).reduced (3, 0));
            edit[(size_t) t]->setBounds (row2.removeFromLeft (bw).reduced (3, 0));
        }
    }
    left.removeFromTop (10);
    commonArea = left.removeFromBottom (120);
    {
        auto a = commonArea.withTrimmedTop (26);
        auto comboRow = a.removeFromBottom (0);
        juce::ignoreUnused (comboRow);
        const int kw = a.getWidth() / 5;
        for (auto* c : commonKnobs) c->comp().setBounds (a.removeFromLeft (kw).withTrimmedTop (16).reduced (2, 0));
        voicesCombo->comp().setBounds (a.withTrimmedTop (30).removeFromTop (26).reduced (2, 0));
    }
    left.removeFromBottom (10);
    paletteArea = left;
    {
        auto a = paletteArea.withTrimmedTop (26);
        paletteTarget.setBounds (a.removeFromTop (28).withTrimmedLeft (56));
        a.removeFromTop (22);
        const int pw = (a.getWidth() - 56) / numTones;
        a.removeFromLeft (56);
        for (int t = 0; t < numTones; ++t) palette[(size_t) t]->setBounds (a.removeFromLeft (pw).reduced (10, 0));
    }

    // tone in modifica: due righe di sezioni
    auto row1 = r.removeFromTop (r.getHeight() / 2 - 4);
    r.removeFromTop (8);
    auto row2 = r;
    auto place = [this] (std::vector<Section>& secs, juce::Rectangle<int> row, int faderW)
    {
        int total = 0; for (auto& s : secs) total += (int) s.controls.size();
        const int gap = 12;
        const int unit = (row.getWidth() - gap * ((int) secs.size() - 1)) / juce::jmax (1, total);
        for (auto& s : secs)
        {
            const int w = juce::jmax (unit * (int) s.controls.size(), s.top.size() >= 2 ? 200 : 0);
            s.area = row.removeFromLeft (w);
            row.removeFromLeft (gap);
            layoutSection (s, faderW);
        }
    };
    place (toneRow1, row1, 56);
    place (toneRow2, row2, 56);
    // effetti: ogni sezione larga quanto le sue manopole o i suoi tasti
    for (auto& s : fxRow)
    {
        int topW = 0; for (auto* c : s.top) topW += c->combo ? 104 : 68;
        const int w = juce::jmax ((int) s.controls.size() * 54, topW);
        s.area = fx.removeFromLeft (w);
        fx.removeFromLeft (10);
        auto a = s.area.withTrimmedTop (26);
        auto row = a.removeFromTop (28);
        for (auto* c : s.top) c->comp().setBounds (row.removeFromLeft (c->combo ? 104 : 68).reduced (2, 1));
        a.removeFromTop (16);
        for (auto* c : s.controls) c->comp().setBounds (a.removeFromLeft (54).reduced (2, 0));
    }
}

void JediOttoEditor::paint (juce::Graphics& g)
{
    ui::paintChassis (g, getLocalBounds());
    // livrea: linea in alto che ricorda lo strumento originale (arancio dei due display della JD-800 sul suo grigio)
    {
        struct Part { juce::Colour c; float weight; };
        const Part parts[] = { { juce::Colour (0xff8d9096), 1.f }, { juce::Colour (0xffff8c1a), 2.f }, { juce::Colour (0xff8d9096), 1.f } };
        const float w = (float) getWidth(), h = 4.f;
        float total = 0.f, x = 0.f;
        for (const auto& pt : parts) total += pt.weight;
        for (const auto& pt : parts) { const float pw = w * pt.weight / total; g.setColour (pt.c); g.fillRect (x, 0.f, pw + 1.f, h); x += pw; }
        g.setColour (juce::Colours::black.withAlpha (.6f)); g.fillRect (0.f, h, w, 1.f);
    }
    ui::paintBrand (g, header.toFloat().removeFromLeft (320).withSizeKeepingCentre (320, 36), "JEDIOTTO");
    ui::paintPrinted (g, juce::Rectangle<float> ((float) presetBox.getX(), (float) presetBox.getBottom() + 1.f, (float) presetBox.getWidth(), 12.f), proc.currentName, 10.f);

    // display: patch, tone in modifica, onda con il suo disegno
    {
        auto a = lcd.toFloat();
        ui::paintRecess (g, a);
        auto in = a.reduced (12.f, 6.f);
        const int w = juce::roundToInt (proc.params.getRawParameterValue (toneId (editTone, "wave"))->load());
        const auto& wave = WaveBank::get()[w];
        auto pic = in.removeFromRight (120.f);
        g.setColour (C::ledGreen);
        juce::Path pth;
        if (wave.multi)
        {
            const auto& z = wave.zones[wave.zones.size() / 2];
            const int N = juce::jmin ((int) z.data.size(), 24000);
            for (int x = 0; x < (int) pic.getWidth() && N > 0; ++x)
            {
                float pk = 0; const int s0 = x * N / (int) pic.getWidth(), s1 = juce::jmax (s0 + 1, (x + 1) * N / (int) pic.getWidth());
                for (int i = s0; i < s1; ++i) pk = juce::jmax (pk, std::abs (z.data[(size_t) i]));
                g.drawVerticalLine ((int) pic.getX() + x, pic.getCentreY() - pk * pic.getHeight() * 0.42f, pic.getCentreY() + pk * pic.getHeight() * 0.42f);
            }
        }
        else if (! wave.oneShot)
        {
            const auto& tab = wave.levels[2];
            const int cyc = juce::jmin (wave.cycles, 2), N = (int) tab.size() / wave.cycles * cyc;
            for (int x = 0; x < (int) pic.getWidth(); ++x)
            {
                const float v = tab[(size_t) (x * N / (int) pic.getWidth())];
                const float y = pic.getCentreY() - v * pic.getHeight() * 0.42f;
                if (x == 0) pth.startNewSubPath (pic.getX(), y); else pth.lineTo (pic.getX() + (float) x, y);
            }
        }
        else
        {
            const int N = juce::jmin ((int) wave.sample.size(), 24000);
            for (int x = 0; x < (int) pic.getWidth(); ++x)
            {
                float pk = 0; const int s0 = x * N / (int) pic.getWidth(), s1 = (x + 1) * N / (int) pic.getWidth();
                for (int i = s0; i < s1; ++i) pk = juce::jmax (pk, std::abs (wave.sample[(size_t) i]));
                g.drawVerticalLine ((int) pic.getX() + x, pic.getCentreY() - pk * pic.getHeight() * 0.42f, pic.getCentreY() + pk * pic.getHeight() * 0.42f);
            }
        }
        g.strokePath (pth, juce::PathStrokeType (1.5f));
        g.setFont (ui::Fonts::display (22.f));
        g.setColour (C::print);
        g.drawText (juce::String::fromUTF8 (proc.currentName.toRawUTF8()), in.removeFromTop (24.f), juce::Justification::centredLeft, true);
        g.setFont (ui::Fonts::label (11.f));
        g.setColour (C::printDim);
        g.drawText (juce::String (WaveBank::get().romMessage()), in.removeFromBottom (12.f), juce::Justification::left, true);
        g.drawText ("EDIT TONE " + juce::String (toneLetter (editTone)) + "   " + juce::String (wave.name) + "  (" + juce::String (wave.group) + ")   VOCI " + juce::String (proc.voicesPlaying.load()),
                    in, juce::Justification::centredLeft, true);
    }

    auto chip = [&] (juce::Rectangle<int> a, const juce::String& title)
    {
        auto f = a.toFloat();
        ui::paintEngravedLine (g, f.getTopLeft(), f.getTopRight());
        ui::paintChip (g, juce::Rectangle<float> (f.getX(), f.getY() + 5.f, 12.f + (float) title.length() * 7.2f, 15.f), title);
    };
    chip (layerArea, "TONE");
    {
        auto a = layerArea.withTrimmedTop (26);
        ui::paintPrinted (g, a.removeFromTop (28).removeFromLeft (52).toFloat(), "LAYER", 11.f, juce::Justification::left);
        ui::paintPrinted (g, a.withTrimmedTop (6).removeFromTop (28).removeFromLeft (52).toFloat(), "EDIT", 11.f, juce::Justification::left);
        // attivita' di ogni tone, piccola barra sotto i tasti LAYER
        for (int t = 0; t < numTones; ++t)
        {
            auto b = layer[(size_t) t]->getBounds().toFloat();
            const float v = juce::jlimit (0.f, 1.f, proc.toneLevel[(size_t) t].load() * 1.5f);
            g.setColour (C::ledGreen.withAlpha (0.2f + 0.8f * v));
            g.fillRect (b.getX() + 6.f, b.getBottom() + 1.f, (b.getWidth() - 12.f) * v, 2.f);
        }
    }
    chip (paletteArea, "PALETTE");
    {
        auto a = paletteArea.withTrimmedTop (26);
        ui::paintPrinted (g, a.removeFromTop (28).removeFromLeft (52).toFloat(), "SLIDER", 11.f, juce::Justification::left);
        for (int t = 0; t < numTones; ++t)
        {
            auto b = palette[(size_t) t]->getBounds().toFloat();
            ui::paintPrinted (g, b.withY (b.getY() - 16.f).withHeight (13.f), toneLetter (t), 12.f);
        }
    }
    chip (commonArea, "COMUNE");
    for (auto* c : commonKnobs) { auto b = c->comp().getBounds().toFloat(); ui::paintPrinted (g, b.withY (b.getY() - 15.f).withHeight (13.f).expanded (10.f, 0.f), c->label, 10.f); }
    { auto b = voicesCombo->comp().getBounds().toFloat(); ui::paintPrinted (g, b.withY (b.getY() - 15.f).withHeight (13.f), "VOCI", 10.f, juce::Justification::left); }

    for (auto* row : { &toneRow1, &toneRow2, &fxRow })
        for (auto& s : *row)
        {
            chip (s.area, row == &fxRow ? s.title : s.title + "  " + toneLetter (editTone));
            for (auto* c : s.controls)
            {
                auto b = c->comp().getBounds().toFloat();
                ui::paintPrinted (g, b.withY (b.getY() - 15.f).withHeight (13.f).expanded (8.f, 0.f), c->label, 10.f);
            }
        }
    ui::paintLogo (g, getLocalBounds().toFloat().removeFromBottom (10.f).removeFromRight (120.f), false, ui::Imprint::debossed, juce::Justification::right);
}
