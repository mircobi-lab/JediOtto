// JediOtto - immagine del pannello senza DAW, con un accordo che suona.
// Uso: JediOttoSnapshot <pannello.png> [preset]
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "../Source/PluginProcessor.h"

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    JediOttoProcessor proc;
    const double sr = 48000.0; const int block = 512;
    proc.setPlayConfigDetails (0, 2, sr, block);
    proc.prepareToPlay (sr, block);
    if (argc > 1 && juce::String (argv[1]) == "--preset")    // ogni suono: un accordo, picco e valori anomali
    {
        juce::AudioBuffer<float> b (2, block);
        for (int pr = 0; pr < proc.getNumPrograms(); ++pr)
        {
            proc.setCurrentProgram (pr); proc.requestPanic();
            juce::MidiBuffer m;
            for (int n : { 48, 60, 64, 67, 72 }) m.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 110), 0);
            float pk = 0; bool bad = false;
            for (int i = 0; i < 200; ++i)
            {
                if (i == 120) for (int n : { 48, 60, 64, 67, 72 }) m.addEvent (juce::MidiMessage::noteOff (1, n), 0);
                proc.processBlock (b, m); m.clear();
                for (int c = 0; c < 2; ++c) for (int k = 0; k < block; ++k) { const float x = b.getSample (c, k); if (! std::isfinite (x)) bad = true; pk = juce::jmax (pk, std::abs (x)); }
            }
            auto v = [&] (const char* id) { return proc.params.getRawParameterValue (id)->load(); };
            std::printf ("%-22s picco %5.2f %s  a_wave %.0f a_level %.2f a_at1 %.2f c_level %.2f c_rvmix %.2f a_cut %.2f\n", proc.getProgramName (pr).toRawUTF8(), pk, bad ? "NAN!" : "",
                         v ("a_wave"), v ("a_level"), v ("a_at1"), v ("g_level"), v ("g_rvmix"), v ("a_cutoff"));
        }
        return 0;
    }
    proc.setCurrentProgram (argc > 2 ? std::atoi (argv[2]) : 1);
    if (argc > 3)    // onda da mettere sul tone A (per provare le onde della ROM)
        if (auto* p = proc.params.getParameter ("a_wave")) p->setValueNotifyingHost (p->convertTo0to1 ((float) std::atoi (argv[3])));
    juce::AudioBuffer<float> buf (2, block);
    juce::MidiBuffer midi;
    for (int n : { 57, 60, 64, 67 }) midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0);
    float pk = 0;
    for (int i = 0; i < 80; ++i) { proc.processBlock (buf, midi); midi.clear(); pk = juce::jmax (pk, buf.getMagnitude (0, block)); }
    std::printf ("picco %.3f\n", pk);
    std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
    juce::MessageManager::getInstance()->runDispatchLoopUntil (400);
    juce::File out (juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "jediotto.png"));
    out.deleteFile();
    juce::FileOutputStream os (out);
    juce::PNGImageFormat().writeImageToStream (ed->createComponentSnapshot (ed->getLocalBounds()), os);
    return 0;
}
