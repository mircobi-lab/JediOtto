#include "Params.h"
#include "Waves.h"
#include <string_view>
#include <unordered_map>

namespace jediotto
{
namespace
{
std::vector<const char*> waveNames()
{
    static std::vector<std::string> keep = WaveBank::get().names();
    std::vector<const char*> v;
    for (auto& s : keep) v.push_back (s.c_str());
    return v;
}
}

const char* toneLetter (int t) { static const char* l[] = { "A", "B", "C", "D" }; return l[t & 3]; }
juce::String toneId (int tone, const char* id) { return juce::String (toneLetter (tone)).toLowerCase() + "_" + id; }

const std::vector<ParamDef>& toneDefs()
{
    using K = Kind;
    static const std::vector<ParamDef> d = {
        { "on", "On", K::Bool, 0, 1, 0 },
        { "wave", "Wave", K::Choice, 0, 0, 0, waveNames() },
        { "coarse", "Coarse", K::Int, -48, 48, 0 }, { "fine", "Fine", K::Float, -50, 50, 0 },
        { "random", "Random pitch", K::Float, 0, 1, 0 }, { "kf", "Pitch key follow", K::Float, -1, 2, 1 },
        { "pdepth", "Pitch env depth", K::Float, -12, 12, 0 }, { "pl0", "Pitch env L0", K::Float, -1, 1, 1 },
        { "pt1", "Pitch env T1", K::Float, 0, 1, 0.2f }, { "pl1", "Pitch env L1", K::Float, -1, 1, 0 }, { "pt2", "Pitch env T2", K::Float, 0, 1, 0.3f },
        { "ftype", "TVF type", K::Choice, 0, 0, 0, filterNames() }, { "f24", "TVF 24 dB", K::Bool, 0, 1, 0 },
        { "cutoff", "TVF cutoff", K::Float, 0, 1, 1 }, { "res", "TVF resonance", K::Float, 0, 1, 0 },
        { "fkey", "TVF key follow", K::Float, 0, 1, 0.5f }, { "fenv", "TVF env depth", K::Float, -1, 1, 0 }, { "fvel", "TVF velocity", K::Float, 0, 1, 0 },
        { "ft1", "TVF T1", K::Float, 0, 1, 0 }, { "fl1", "TVF L1", K::Float, 0, 1, 1 }, { "ft2", "TVF T2", K::Float, 0, 1, 0.4f },
        { "fl2", "TVF L2", K::Float, 0, 1, 0.6f }, { "ft3", "TVF T3", K::Float, 0, 1, 0.4f }, { "fl3", "TVF L3", K::Float, 0, 1, 0.5f }, { "ft4", "TVF T4", K::Float, 0, 1, 0.3f },
        { "level", "TVA level", K::Float, 0, 1, 0.8f }, { "pan", "TVA pan", K::Float, -1, 1, 0 }, { "avel", "TVA velocity", K::Float, 0, 1, 0.5f },
        { "at1", "TVA T1", K::Float, 0, 1, 0 }, { "al1", "TVA L1", K::Float, 0, 1, 1 }, { "at2", "TVA T2", K::Float, 0, 1, 0.3f },
        { "al2", "TVA L2", K::Float, 0, 1, 1 }, { "at3", "TVA T3", K::Float, 0, 1, 0.3f }, { "al3", "TVA L3", K::Float, 0, 1, 1 }, { "at4", "TVA T4", K::Float, 0, 1, 0.3f },
        { "l1rate", "LFO1 rate", K::Float, 0, 1, 0.5f }, { "l1delay", "LFO1 delay", K::Float, 0, 1, 0 }, { "l1fade", "LFO1 fade", K::Float, 0, 1, 0 },
        { "l1wave", "LFO1 wave", K::Choice, 0, 0, 0, lfoWaveNames() }, { "l1sync", "LFO1 key sync", K::Bool, 0, 1, 0 },
        { "l1pitch", "LFO1 pitch", K::Float, -1, 1, 0 }, { "l1tvf", "LFO1 TVF", K::Float, -1, 1, 0 }, { "l1tva", "LFO1 TVA", K::Float, -1, 1, 0 },
        { "l2rate", "LFO2 rate", K::Float, 0, 1, 0.3f }, { "l2delay", "LFO2 delay", K::Float, 0, 1, 0 }, { "l2fade", "LFO2 fade", K::Float, 0, 1, 0 },
        { "l2wave", "LFO2 wave", K::Choice, 0, 0, 0, lfoWaveNames() }, { "l2sync", "LFO2 key sync", K::Bool, 0, 1, 0 },
        { "l2pitch", "LFO2 pitch", K::Float, -1, 1, 0 }, { "l2tvf", "LFO2 TVF", K::Float, -1, 1, 0 }, { "l2tva", "LFO2 TVA", K::Float, -1, 1, 0 },
    };
    return d;
}

const std::vector<ParamDef>& commonDefs()
{
    using K = Kind;
    static const std::vector<ParamDef> d = {
        { "level", "Patch level", K::Float, 0, 1, 0.8f }, { "bend", "Bend range", K::Int, 0, 12, 2 },
        { "atpitch", "Aftertouch vibrato", K::Float, 0, 1, 0 }, { "atcut", "Aftertouch cutoff", K::Float, 0, 1, 0 },
        { "voices", "Voices", K::Choice, 0, 0, 2, { "8", "16", "24", "32" } },
        { "eqlow", "EQ low", K::Float, -12, 12, 0 }, { "eqmid", "EQ mid", K::Float, -12, 12, 0 }, { "eqmidf", "EQ mid freq", K::Float, 0, 1, 0.5f }, { "eqhigh", "EQ high", K::Float, -12, 12, 0 },
        { "dist", "Distortion", K::Bool, 0, 1, 0 }, { "distdrive", "Dist drive", K::Float, 0, 1, 0.4f }, { "distlevel", "Dist level", K::Float, 0, 1, 0.7f },
        { "ph", "Phaser", K::Bool, 0, 1, 0 }, { "phrate", "Phaser rate", K::Float, 0, 1, 0.3f }, { "phdepth", "Phaser depth", K::Float, 0, 1, 0.6f },
        { "phres", "Phaser resonance", K::Float, 0, 1, 0.4f }, { "phmix", "Phaser mix", K::Float, 0, 1, 0.5f },
        { "sp", "Spectrum", K::Bool, 0, 1, 0 }, { "spstyle", "Spectrum style", K::Choice, 0, 0, 0, spectrumNames() }, { "spamt", "Spectrum amount", K::Float, 0, 1, 0.5f },
        { "en", "Enhancer", K::Bool, 0, 1, 0 }, { "enamt", "Enhancer amount", K::Float, 0, 1, 0.4f },
        { "ch", "Chorus", K::Bool, 0, 1, 1 }, { "chrate", "Chorus rate", K::Float, 0, 1, 0.3f }, { "chdepth", "Chorus depth", K::Float, 0, 1, 0.5f }, { "chmix", "Chorus mix", K::Float, 0, 1, 0.4f },
        { "dl", "Delay", K::Bool, 0, 1, 0 }, { "dltime", "Delay time", K::Float, 0, 1, 0.4f }, { "dlfb", "Delay feedback", K::Float, 0, 1, 0.35f },
        { "dlmix", "Delay mix", K::Float, 0, 1, 0.25f }, { "dlsync", "Delay sync", K::Bool, 0, 1, 0 }, { "dldiv", "Delay division", K::Choice, 0, 0, 4, delayDivNames() },
        { "rv", "Reverb", K::Bool, 0, 1, 1 }, { "rvsize", "Reverb size", K::Float, 0, 1, 0.6f }, { "rvdamp", "Reverb damp", K::Float, 0, 1, 0.5f }, { "rvmix", "Reverb mix", K::Float, 0, 1, 0.22f },
    };
    return d;
}

namespace
{
void addParam (juce::AudioProcessorValueTreeState::ParameterLayout& l, const juce::String& id, const juce::String& name, const ParamDef& d)
{
    using namespace juce;
    switch (d.kind)
    {
        case Kind::Bool: l.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, d.def > 0.5f)); break;
        case Kind::Int: l.add (std::make_unique<AudioParameterInt> (ParameterID { id, 1 }, name, (int) d.min, (int) d.max, (int) d.def)); break;
        case Kind::Choice:
        {
            StringArray items; for (auto* c : d.choices) items.add (c);
            l.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, items, (int) d.def)); break;
        }
        default:
        {
            // 0..1 si legge 0-100 come sui cursori del JD-800; gli altri col proprio valore
            const bool unit = d.min == 0 && d.max == 1, bip = d.min == -1 && d.max == 1;
            auto attr = AudioParameterFloatAttributes().withStringFromValueFunction ([unit, bip] (float v, int)
            {
                if (unit) return String (roundToInt (v * 100.f));
                if (bip) return String (roundToInt (v * 50.f));
                return String (v, 1);
            });
            l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (d.min, d.max), d.def, attr));
        }
    }
}
}

juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int t = 0; t < numTones; ++t)
        for (auto& d : toneDefs())
        {
            ParamDef dd = d;
            if (juce::String (d.id) == "on") dd.def = t == 0 ? 1.f : 0.f;      // solo il tone A acceso all'inizio
            addParam (l, toneId (t, d.id), juce::String ("Tone ") + toneLetter (t) + " " + d.name, dd);
        }
    for (auto& d : commonDefs()) addParam (l, juce::String ("g_") + d.id, d.name, d);
    return l;
}

ParamReader::ParamReader (juce::AudioProcessorValueTreeState& s)
{
    for (int t = 0; t < numTones; ++t) for (auto& d : toneDefs()) tones[(size_t) t].push_back (s.getRawParameterValue (toneId (t, d.id)));
    for (auto& d : commonDefs()) common.push_back (s.getRawParameterValue (juce::String ("g_") + d.id));
}

Patch ParamReader::read() const
{
    static const auto index = [] (const std::vector<ParamDef>& defs)
    {
        std::unordered_map<std::string_view, size_t> m;
        for (size_t i = 0; i < defs.size(); ++i) m[defs[i].id] = i;
        return m;
    };
    static const auto ti = index (toneDefs()), ci = index (commonDefs());
    Patch p;
    for (int t = 0; t < numTones; ++t)
    {
        auto f = [&] (std::string_view id) { return tones[(size_t) t][ti.at (id)]->load(); };
        auto i = [&] (std::string_view id) { return juce::roundToInt (f (id)); };
        auto b = [&] (std::string_view id) { return f (id) > 0.5f; };
        auto& x = p.tone[(size_t) t];
        x.on = b ("on"); x.wave = i ("wave"); x.coarse = i ("coarse"); x.fine = f ("fine"); x.random = f ("random"); x.keyFollow = f ("kf");
        x.pDepth = f ("pdepth"); x.pL0 = f ("pl0"); x.pT1 = f ("pt1"); x.pL1 = f ("pl1"); x.pT2 = f ("pt2");
        x.fType = i ("ftype"); x.slope24 = b ("f24"); x.cutoff = f ("cutoff"); x.res = f ("res"); x.fKey = f ("fkey"); x.fEnv = f ("fenv"); x.fVel = f ("fvel");
        x.fT1 = f ("ft1"); x.fL1 = f ("fl1"); x.fT2 = f ("ft2"); x.fL2 = f ("fl2"); x.fT3 = f ("ft3"); x.fL3 = f ("fl3"); x.fT4 = f ("ft4");
        x.level = f ("level"); x.pan = f ("pan"); x.aVel = f ("avel");
        x.aT1 = f ("at1"); x.aL1 = f ("al1"); x.aT2 = f ("at2"); x.aL2 = f ("al2"); x.aT3 = f ("at3"); x.aL3 = f ("al3"); x.aT4 = f ("at4");
        x.lRate = { f ("l1rate"), f ("l2rate") }; x.lDelay = { f ("l1delay"), f ("l2delay") }; x.lFade = { f ("l1fade"), f ("l2fade") };
        x.lWave = { i ("l1wave"), i ("l2wave") }; x.lSync = { b ("l1sync"), b ("l2sync") };
        x.lPitch = { f ("l1pitch"), f ("l2pitch") }; x.lTvf = { f ("l1tvf"), f ("l2tvf") }; x.lTva = { f ("l1tva"), f ("l2tva") };
    }
    auto f = [&] (std::string_view id) { return common[ci.at (id)]->load(); };
    auto b = [&] (std::string_view id) { return f (id) > 0.5f; };
    auto& c = p.common;
    c.level = f ("level"); c.bendRange = f ("bend"); c.atPitch = f ("atpitch"); c.atCutoff = f ("atcut");
    c.voices = 8 * (juce::roundToInt (f ("voices")) + 1);
    c.eqLow = f ("eqlow"); c.eqMid = f ("eqmid"); c.eqMidFreq = f ("eqmidf"); c.eqHigh = f ("eqhigh");
    c.distOn = b ("dist"); c.distDrive = f ("distdrive"); c.distLevel = f ("distlevel");
    c.phOn = b ("ph"); c.phRate = f ("phrate"); c.phDepth = f ("phdepth"); c.phRes = f ("phres"); c.phMix = f ("phmix");
    c.spOn = b ("sp"); c.spStyle = juce::roundToInt (f ("spstyle")); c.spAmount = f ("spamt");
    c.enOn = b ("en"); c.enAmount = f ("enamt");
    c.chOn = b ("ch"); c.chRate = f ("chrate"); c.chDepth = f ("chdepth"); c.chMix = f ("chmix");
    c.dlOn = b ("dl"); c.dlTime = f ("dltime"); c.dlFeedback = f ("dlfb"); c.dlMix = f ("dlmix"); c.dlSync = b ("dlsync"); c.dlDiv = juce::roundToInt (f ("dldiv"));
    c.rvOn = b ("rv"); c.rvSize = f ("rvsize"); c.rvDamp = f ("rvdamp"); c.rvMix = f ("rvmix");
    return p;
}

// ---------------------------------------------------------------- suoni di fabbrica (originali)
std::vector<Preset> factoryPresets()
{
    std::vector<Preset> v;
    auto wave = [] (const char* name) { auto n = WaveBank::get().names(); for (size_t i = 0; i < n.size(); ++i) if (n[i] == name) return (float) i; return 0.f; };
    struct B
    {
        Preset p;
        B& t (int tone, std::initializer_list<std::pair<const char*, float>> kv) { p.values.push_back ({ toneId (tone, "on"), 1 }); for (auto& [k, x] : kv) p.values.push_back ({ toneId (tone, k), x }); return *this; }
        B& c (std::initializer_list<std::pair<const char*, float>> kv) { for (auto& [k, x] : kv) p.values.push_back ({ juce::String ("g_") + k, x }); return *this; }
    };
    auto make = [&] (const char* name) { B b; b.p.name = name; return b; };

    v.push_back (make ("INIT").p);
    v.push_back (make ("PIANO DI CRISTALLO")
        .t (0, { { "wave", wave ("E.PIANO") }, { "at2", .55f }, { "al2", .35f }, { "at3", .6f }, { "al3", 0 }, { "at4", .45f }, { "cutoff", .75f }, { "fenv", .3f }, { "ft2", .5f }, { "fl2", .2f }, { "fl3", .1f }, { "avel", .7f } })
        .t (1, { { "wave", wave ("MALLET HIT") }, { "level", .55f }, { "coarse", 12 }, { "at4", .3f }, { "pan", -.2f } })
        .t (2, { { "wave", wave ("GLASS") }, { "level", .4f }, { "at2", .5f }, { "al2", .2f }, { "at3", .6f }, { "al3", 0 }, { "at4", .5f }, { "pan", .3f }, { "fine", 7 } })
        .c ({ { "ch", 1 }, { "rv", 1 }, { "rvmix", .3f } }).p);
    v.push_back (make ("PAD GALASSIA")
        .t (0, { { "wave", wave ("STRING ENS") }, { "at1", .6f }, { "at4", .7f }, { "cutoff", .62f }, { "res", .2f }, { "l1rate", .25f }, { "l1tvf", .25f } })
        .t (1, { { "wave", wave ("CHOIR ENS") }, { "at1", .65f }, { "at4", .72f }, { "level", .6f }, { "pan", -.5f }, { "cutoff", .7f } })
        .t (2, { { "wave", wave ("SHIMMER PAD") }, { "at1", .7f }, { "at4", .75f }, { "level", .5f }, { "pan", .5f }, { "coarse", 12 }, { "fine", 5 } })
        .c ({ { "ch", 1 }, { "chmix", .5f }, { "rv", 1 }, { "rvsize", .85f }, { "rvmix", .4f } }).p);
    v.push_back (make ("SUPER LEAD 91")
        .t (0, { { "wave", wave ("SUPER SAW") }, { "cutoff", .62f }, { "res", .35f }, { "fenv", .35f }, { "ft2", .45f }, { "fl2", .4f }, { "fl3", .35f }, { "l1rate", .55f }, { "l1delay", .55f }, { "l1fade", .5f }, { "l1pitch", .18f }, { "at4", .35f } })
        .t (1, { { "wave", wave ("SQUARE") }, { "coarse", -12 }, { "level", .55f }, { "cutoff", .5f }, { "at4", .35f } })
        .c ({ { "dl", 1 }, { "dlsync", 1 }, { "dldiv", 3 }, { "rv", 1 }, { "rvmix", .18f } }).p);
    v.push_back (make ("BASSO DIGITALE")
        .t (0, { { "wave", wave ("BASS DEEP") }, { "coarse", -12 }, { "cutoff", .45f }, { "res", .3f }, { "fenv", .45f }, { "ft2", .35f }, { "fl2", .2f }, { "fl3", .15f }, { "at4", .2f } })
        .t (1, { { "wave", wave ("PLUCK") }, { "coarse", -12 }, { "level", .5f }, { "at4", .15f } })
        .c ({ { "ch", 0 }, { "rv", 0 }, { "eqlow", 3 } }).p);
    v.push_back (make ("ORGANO DEL DUOMO")
        .t (0, { { "wave", wave ("ORGAN 1") }, { "at1", .2f }, { "at4", .45f } })
        .t (1, { { "wave", wave ("ORGAN ENS") }, { "coarse", 12 }, { "level", .6f }, { "at1", .2f }, { "at4", .45f } })
        .t (2, { { "wave", wave ("KEY CLICK") }, { "level", .35f } })
        .c ({ { "rv", 1 }, { "rvsize", .95f }, { "rvmix", .45f }, { "ch", 0 } }).p);
    v.push_back (make ("CORO DI VOCI")
        .t (0, { { "wave", wave ("CHOIR ENS") }, { "at1", .55f }, { "at4", .6f }, { "cutoff", .72f } })
        .t (1, { { "wave", wave ("VOX AH") }, { "at1", .5f }, { "at4", .6f }, { "level", .5f }, { "l1rate", .5f }, { "l1pitch", .12f }, { "l1delay", .5f } })
        .t (2, { { "wave", wave ("BREATH ATTACK") }, { "level", .4f }, { "ftype", 2 }, { "cutoff", .6f } })
        .c ({ { "ch", 1 }, { "rv", 1 }, { "rvsize", .8f }, { "rvmix", .35f } }).p);
    v.push_back (make ("CAMPANE D'INVERNO")
        .t (0, { { "wave", wave ("BELL TONE") }, { "at2", .6f }, { "al2", .3f }, { "at3", .7f }, { "al3", 0 }, { "at4", .6f } })
        .t (1, { { "wave", wave ("METAL HIT") }, { "level", .6f }, { "coarse", 12 } })
        .t (2, { { "wave", wave ("GLASS") }, { "coarse", 24 }, { "level", .35f }, { "at2", .5f }, { "al2", .2f }, { "at3", .55f }, { "al3", 0 }, { "pan", .4f } })
        .c ({ { "ch", 1 }, { "rv", 1 }, { "rvsize", .85f }, { "rvmix", .35f } }).p);
    v.push_back (make ("BRASS DIGITALE")
        .t (0, { { "wave", wave ("BRASS") }, { "at1", .3f }, { "cutoff", .45f }, { "fenv", .5f }, { "ft1", .35f }, { "ft2", .45f }, { "fl2", .5f }, { "fl3", .45f }, { "at4", .35f }, { "fvel", .4f } })
        .t (1, { { "wave", wave ("SYNC SAW") }, { "at1", .32f }, { "level", .55f }, { "fine", 6 }, { "cutoff", .5f }, { "at4", .35f } })
        .c ({ { "ch", 1 }, { "rv", 1 }, { "rvmix", .2f }, { "en", 1 } }).p);
    v.push_back (make ("ARCHI DA FILM")
        .t (0, { { "wave", wave ("STRING ENS") }, { "at1", .55f }, { "at4", .6f }, { "cutoff", .66f }, { "fvel", .3f } })
        .t (1, { { "wave", wave ("STRINGS") }, { "at1", .5f }, { "at4", .6f }, { "coarse", 12 }, { "level", .45f }, { "l1rate", .5f }, { "l1pitch", .1f }, { "l1delay", .5f } })
        .t (2, { { "wave", wave ("BOW NOISE") }, { "level", .35f } })
        .c ({ { "ch", 1 }, { "rv", 1 }, { "rvsize", .8f }, { "rvmix", .35f } }).p);
    v.push_back (make ("PLUCK DI SPECCHI")
        .t (0, { { "wave", wave ("PLUCK") }, { "at4", .3f } })
        .t (1, { { "wave", wave ("SQUARE ENS") }, { "at2", .4f }, { "al2", .1f }, { "at3", .5f }, { "al3", 0 }, { "at4", .3f }, { "cutoff", .5f }, { "res", .45f }, { "fenv", .4f }, { "ft2", .35f }, { "fl2", .1f }, { "fl3", 0 } })
        .c ({ { "dl", 1 }, { "dlsync", 1 }, { "dldiv", 4 }, { "dlmix", .3f }, { "rv", 1 } }).p);
    v.push_back (make ("FLAUTO NELLA NEBBIA")
        .t (0, { { "wave", wave ("FLUTE") }, { "at1", .35f }, { "at4", .4f }, { "l1rate", .55f }, { "l1delay", .5f }, { "l1fade", .45f }, { "l1pitch", .12f } })
        .t (1, { { "wave", wave ("AIR NOISE") }, { "level", .3f }, { "at1", .3f }, { "at4", .35f }, { "ftype", 1 }, { "cutoff", .75f }, { "fkey", 1 } })
        .c ({ { "rv", 1 }, { "rvsize", .7f }, { "rvmix", .35f } }).p);
    v.push_back (make ("RISONANZA CHE CANTA")
        .t (0, { { "wave", wave ("RESO SAW") }, { "cutoff", .4f }, { "res", .8f }, { "f24", 1 }, { "fenv", .55f }, { "ft1", .4f }, { "ft2", .6f }, { "fl2", .3f }, { "fl3", .25f }, { "at4", .4f } })
        .c ({ { "ph", 1 }, { "rv", 1 } }).p);
    v.push_back (make ("FASE ANNI 90")
        .t (0, { { "wave", wave ("SAW") }, { "at1", .4f }, { "at4", .55f }, { "cutoff", .7f } })
        .t (1, { { "wave", wave ("SAW") }, { "fine", 12 }, { "at1", .4f }, { "at4", .55f }, { "pan", -.6f }, { "cutoff", .7f } })
        .t (2, { { "wave", wave ("SAW") }, { "fine", -12 }, { "at1", .4f }, { "at4", .55f }, { "pan", .6f }, { "cutoff", .7f } })
        .c ({ { "ph", 1 }, { "phrate", .2f }, { "phdepth", .8f }, { "phres", .6f }, { "rv", 1 } }).p);
    v.push_back (make ("CHITARRA SPORCA")
        .t (0, { { "wave", wave ("CLAV") }, { "at4", .25f }, { "cutoff", .7f } })
        .t (1, { { "wave", wave ("PLUCK") }, { "level", .6f }, { "at4", .25f } })
        .c ({ { "dist", 1 }, { "distdrive", .7f }, { "distlevel", .55f }, { "ch", 1 }, { "rv", 1 }, { "rvmix", .15f } }).p);
    v.push_back (make ("VOCE DIGITALE")
        .t (0, { { "wave", wave ("VOX EE") }, { "at1", .3f }, { "at4", .45f }, { "l1rate", .5f }, { "l1pitch", .1f }, { "l1delay", .45f } })
        .t (1, { { "wave", wave ("VOX OO") }, { "at1", .35f }, { "at4", .45f }, { "level", .6f }, { "l2rate", .15f }, { "l2tva", .5f } })
        .c ({ { "sp", 1 }, { "spstyle", 2 }, { "spamt", .4f }, { "ch", 1 }, { "rv", 1 }, { "rvmix", .3f } }).p);
    v.push_back (make ("MARE DI RUMORE")
        .t (0, { { "wave", wave ("PINK NOISE") }, { "at1", .7f }, { "at4", .75f }, { "ftype", 1 }, { "cutoff", .55f }, { "res", .6f }, { "l1rate", .1f }, { "l1tvf", .7f } })
        .t (1, { { "wave", wave ("RUMBLE") }, { "at1", .7f }, { "at4", .75f }, { "level", .6f } })
        .c ({ { "rv", 1 }, { "rvsize", .9f }, { "rvmix", .45f } }).p);
    v.push_back (make ("DIGI SEQUENZA")
        .t (0, { { "wave", wave ("DIGI 2") }, { "at2", .3f }, { "al2", .3f }, { "at3", .4f }, { "al3", 0 }, { "at4", .25f }, { "cutoff", .5f }, { "res", .5f }, { "fenv", .45f }, { "ft2", .3f }, { "fl2", .1f }, { "fl3", 0 }, { "l2rate", .6f }, { "l2wave", 3 }, { "l2tvf", .4f } })
        .c ({ { "dl", 1 }, { "dlsync", 1 }, { "dldiv", 5 }, { "dlmix", .3f }, { "dlfb", .45f }, { "rv", 1 } }).p);
    v.push_back (make ("QUATTRO TONI")
        .t (0, { { "wave", wave ("SAW") }, { "at1", .4f }, { "at4", .6f }, { "cutoff", .6f }, { "pan", -.7f } })
        .t (1, { { "wave", wave ("HOLLOW") }, { "at1", .45f }, { "at4", .6f }, { "coarse", 7 }, { "level", .55f }, { "pan", -.25f } })
        .t (2, { { "wave", wave ("DIGI 1") }, { "at1", .5f }, { "at4", .6f }, { "coarse", 12 }, { "level", .5f }, { "pan", .25f } })
        .t (3, { { "wave", wave ("SHIMMER PAD") }, { "at1", .55f }, { "at4", .65f }, { "coarse", 19 }, { "level", .4f }, { "pan", .7f } })
        .c ({ { "ch", 1 }, { "rv", 1 }, { "rvsize", .75f }, { "rvmix", .35f } }).p);
    return v;
}
}
