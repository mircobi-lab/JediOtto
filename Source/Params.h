// JediOtto - tabella dei parametri: una riga per parametro, usata da processore, pannello e preset.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"

namespace jediotto
{
enum class Kind { Float, Bool, Choice, Int };
struct ParamDef
{
    const char* id;          // per i tones senza prefisso: "cutoff" diventa "a_cutoff", "b_cutoff"...
    const char* name;
    Kind kind;
    float min, max, def;
    std::vector<const char*> choices {};
};

const std::vector<ParamDef>& toneDefs();
const std::vector<ParamDef>& commonDefs();
juce::String toneId (int tone, const char* id);           // 0 -> "a_..."
const char* toneLetter (int tone);
juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

// lettura veloce di tutti i parametri dal thread audio
class ParamReader
{
public:
    explicit ParamReader (juce::AudioProcessorValueTreeState&);
    Patch read() const;
private:
    std::array<std::vector<std::atomic<float>*>, numTones> tones;
    std::vector<std::atomic<float>*> common;
};

struct Preset { juce::String name; std::vector<std::pair<juce::String, float>> values; };
std::vector<Preset> factoryPresets();
}
