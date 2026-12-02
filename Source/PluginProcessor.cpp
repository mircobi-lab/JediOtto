#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace jediotto;

JediOttoProcessor::JediOttoProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      params (*this, nullptr, "JediOtto", createLayout()),
      reader (params)
{
    presets = factoryPresets();
}

void JediOttoProcessor::prepareToPlay (double sampleRate, int samplesPerBlock) { engine.prepare (sampleRate, samplesPerBlock); }

void JediOttoProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    keyboardState.processNextMidiBuffer (midi, 0, n, true);
    auto patch = reader.read();
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) if (auto bpm = pos->getBpm()) patch.common.bpm = *bpm;
    engine.setPatch (patch);
    if (panicRequested.exchange (false)) engine.panic();

    auto* L = buffer.getWritePointer (0); auto* R = buffer.getWritePointer (1);
    int done = 0;
    for (const auto meta : midi)
    {
        const int pos = juce::jlimit (0, n, meta.samplePosition);
        if (pos > done) { engine.render (L + done, R + done, pos - done); done = pos; }
        const auto m = meta.getMessage();
        if (m.isNoteOn()) engine.noteOn (m.getNoteNumber(), m.getVelocity());
        else if (m.isNoteOff()) engine.noteOff (m.getNoteNumber());
        else if (m.isPitchWheel()) engine.pitchBend ((m.getPitchWheelValue() - 8192) / 8192.f);
        else if (m.isSustainPedalOn()) engine.sustain (true);
        else if (m.isSustainPedalOff()) engine.sustain (false);
        else if (m.isController() && m.getControllerNumber() == 1) engine.modWheel (m.getControllerValue() / 127.f);
        else if (m.isChannelPressure()) engine.aftertouch (m.getChannelPressureValue() / 127.f);
        else if (m.isAllSoundOff() || m.isAllNotesOff()) engine.panic();
    }
    if (done < n) engine.render (L + done, R + done, n - done);
    const auto act = engine.toneActivity();
    for (int t = 0; t < numTones; ++t) toneLevel[(size_t) t] = act[(size_t) t];
    voicesPlaying = engine.activeVoices();
}

void JediOttoProcessor::setCurrentProgram (int index)
{
    if (index < 0 || index >= (int) presets.size()) return;
    current = index;
    for (auto* p : getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (p)) r->setValueNotifyingHost (r->getDefaultValue());
    for (auto& [id, v] : presets[(size_t) index].values)
        if (auto* p = params.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 (v));
    currentName = presets[(size_t) index].name;
}

const juce::String JediOttoProcessor::getProgramName (int index)
{
    return index >= 0 && index < (int) presets.size() ? presets[(size_t) index].name : juce::String();
}

void JediOttoProcessor::replaceAll (const juce::ValueTree& t)
{
    params.replaceState (t.createCopy());
    // replaceState salta i parametri gia' uguali dopo l'arrotondamento: li riallinea uno per uno
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (auto* v = params.getRawParameterValue (rp->paramID))
                rp->setValueNotifyingHost (rp->convertTo0to1 (v->load()));
}

juce::File JediOttoProcessor::presetFolder()
{
    auto f = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("MBStudio91").getChildFile ("JediOtto");
    f.createDirectory();
    return f;
}

bool JediOttoProcessor::savePreset (const juce::File& f)
{
    auto xml = params.copyState().createXml();
    if (xml == nullptr) return false;
    currentName = f.getFileNameWithoutExtension().toUpperCase();
    return xml->writeTo (f);
}

bool JediOttoProcessor::loadPreset (const juce::File& f)
{
    auto xml = juce::XmlDocument::parse (f);
    if (xml == nullptr || ! xml->hasTagName (params.state.getType())) return false;
    replaceAll (juce::ValueTree::fromXml (*xml));
    currentName = f.getFileNameWithoutExtension().toUpperCase();
    return true;
}

void JediOttoProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    juce::XmlElement xml ("JEDIOTTO");
    xml.addChildElement (params.copyState().createXml().release());
    xml.setAttribute ("program", current);
    xml.setAttribute ("name", currentName);
    copyXmlToBinary (xml, dest);
}

void JediOttoProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName ("JEDIOTTO")) return;
    current = juce::jlimit (0, (int) presets.size() - 1, xml->getIntAttribute ("program", 0));
    currentName = xml->getStringAttribute ("name", "INIT");
    if (auto* c = xml->getChildByName (params.state.getType())) replaceAll (juce::ValueTree::fromXml (*c));
}

juce::AudioProcessorEditor* JediOttoProcessor::createEditor() { return new JediOttoEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new JediOttoProcessor(); }
