#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "MBStudioLookAndFeel.h"

class JediOttoEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit JediOttoEditor (JediOttoProcessor&);
    ~JediOttoEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using APVTS = juce::AudioProcessorValueTreeState;
    // un controllo legato a un parametro; tone = true se segue il tone in modifica
    struct Ctl
    {
        enum Type { Fader, Knob, Toggle, Combo } type;
        juce::String id, label; bool tone;
        std::unique_ptr<juce::Slider> slider; std::unique_ptr<juce::TextButton> button; std::unique_ptr<juce::ComboBox> combo;
        std::unique_ptr<APVTS::SliderAttachment> sa; std::unique_ptr<APVTS::ButtonAttachment> ba; std::unique_ptr<APVTS::ComboBoxAttachment> ca;
        juce::Component& comp() { return slider ? (juce::Component&) *slider : (button ? (juce::Component&) *button : (juce::Component&) *combo); }
    };
    struct Section { juce::String title; juce::Rectangle<int> area; std::vector<Ctl*> top, controls; bool knobs = false; };

    void timerCallback() override;
    Ctl* make (Ctl::Type, const juce::String& id, const juce::String& label, bool tone, const char* led = "ff3ee05c");
    void bind (Ctl&);
    void selectTone (int t);
    void bindPalette();
    void refreshPresets();
    void layoutSection (Section&, int faderW);

    JediOttoProcessor& proc;
    mbstudio::ui::HardwareLookAndFeel lnf;
    std::vector<std::unique_ptr<Ctl>> ctls;
    std::vector<Section> toneRow1, toneRow2, fxRow;
    std::vector<Ctl*> commonKnobs;
    Ctl* voicesCombo = nullptr;

    std::array<std::unique_ptr<juce::TextButton>, jediotto::numTones> layer, edit;
    std::array<std::unique_ptr<APVTS::ButtonAttachment>, jediotto::numTones> layerA;
    std::array<std::unique_ptr<juce::Slider>, jediotto::numTones> palette;
    std::array<std::unique_ptr<APVTS::SliderAttachment>, jediotto::numTones> paletteA;
    juce::ComboBox paletteTarget;
    int editTone = 0;

    juce::ComboBox presetBox;
    juce::TextButton prevButton { "<" }, nextButton { ">" }, loadButton { "CARICA" }, saveButton { "SALVA" }, panicButton { "PANIC" };
    juce::MidiKeyboardComponent keyboard;
    std::unique_ptr<juce::FileChooser> chooser;

    juce::Rectangle<int> header, lcd, layerArea, paletteArea, commonArea;
    int panicFlash = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (JediOttoEditor)
};
