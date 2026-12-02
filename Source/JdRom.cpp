#include "JdRom.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>

namespace jediotto
{
namespace fs = std::filesystem;
namespace
{
// permutazione dei bit d'indirizzo 0-18 (ingresso -> uscita) e dei bit di dato (uscita <- ingresso)
const int addrMap[19] = { 1, 4, 0, 2, 3, 15, 10, 17, 14, 5, 7, 12, 16, 6, 18, 11, 13, 9, 8 };
const int dataSrc[8] = { 2, 0, 4, 5, 7, 6, 3, 1 };

std::vector<uint8_t> descramble (const std::vector<uint8_t>& raw)
{
    std::vector<uint8_t> out (raw.size(), 0);
    for (uint32_t i = 0; i < (uint32_t) raw.size(); ++i)
    {
        uint32_t a = i & 0xFFF80000u;
        for (int b = 0; b < 19; ++b) a |= ((i >> b) & 1u) << addrMap[b];
        uint8_t v = 0;
        for (int o = 0; o < 8; ++o) v |= (uint8_t) (((raw[i] >> dataSrc[o]) & 1) << o);
        if (a < out.size()) out[a] = v;
    }
    return out;
}

uint32_t be (const std::vector<uint8_t>& d, size_t o, int n) { uint32_t v = 0; for (int k = 0; k < n; ++k) v = (v << 8) | d[o + (size_t) k]; return v; }

std::string norm (const std::string& s)
{
    std::string r;
    for (char c : s) if (std::isalnum ((unsigned char) c)) r += (char) std::tolower ((unsigned char) c);
    return r;
}

// elenco ufficiale delle onde del JD-800 (manuale Roland JD-800 Model Expansion), nell'ordine da 001 a 108
const char* officialNames[108] = {
    "Syn Saw 1", "Syn Saw 2", "FAT Saw", "FAT Square", "Syn Pulse1", "Syn Pulse2", "Syn Pulse3", "Syn Pulse4", "Syn Pulse5", "Pulse Mod",
    "Triangle", "Syn Sine", "Soft Pad", "Wire Str", "MIDI Clav", "Spark Vox1", "Spark Vox2", "Syn Sax", "Clav Wave", "Cello Wave",
    "BrightDigi", "Cutters", "Syn Bass", "Rad Hose", "Vocal Wave", "Wally Wave", "Brusky lp", "Digiwave", "Can Wave 1", "Can Wave 2",
    "EML 5th", "Wave Scan", "Nasty", "Wave Table", "Fine Wine", "Funk Bass1", "Funk Bass2", "ST Sust", "Harp Harm", "Full Organ",
    "Full Draw", "Doo", "ZZZ Vox", "Org Vox", "Male Vox", "Kalimba", "Xylo", "Marim Wave", "Log Drum", "AgogoBells",
    "Bottle Hit", "Gamelan 1", "Gamelan 2", "Gamelan 3", "Tabla", "Pole lp", "Pluck Harp", "Nylon Str", "Hooky", "Muters",
    "Klack Wave", "Crystal", "Digi Bell", "FingerBell", "Digi Chime", "Bell Wave", "Org Bell", "Scrape Gut", "ST Atk", "Hellow Bs",
    "Piano Atk", "EP Hard", "Clear Keys", "EP Distone", "Flute Push", "Shami", "Wood Crak", "Klmba Atk", "Block", "Org Atk 1",
    "Org Atk 2", "Cowbell", "Sm Metal", "StrikePole", "Pizz", "Switch", "Tuba Slap", "Plink", "Plunk", "EP Atk",
    "TVF_Trig", "Flute Tone", "Pan Pipe", "BottleBlow", "Shaku Atk", "FlugelWave", "French", "WhiteNoise", "Pink Noise", "Pitch Wind",
    "Vox Noise1", "Vox Noise2", "CrunchWind", "ThroatWind", "Metal Wind", "Windago", "Anklungs", "Wind Chime" };

struct RomSample { uint8_t level; uint32_t start, length, loopLen; uint8_t flags, root; uint16_t fine; };
struct RomWave { std::string name; std::vector<std::pair<int, int>> zones; };   // (tasto piu' alto, campione)

// campioni: delta a 8 bit, scorrimento di mezzo byte ogni 16 campioni nei primi 32 KB del MB
std::vector<float> decode (const std::vector<uint8_t>& d, uint32_t start, uint32_t length)
{
    std::vector<float> out (length);
    int64_t acc = 0;
    for (uint32_t j = 0; j < length; ++j)
    {
        const uint32_t a = start + j;
        if (a >= d.size()) { out.resize (j); break; }
        const int8_t v = (int8_t) d[a];
        const uint8_t sb = d[((a & 0xFFFFFu) >> 5) | (a & 0xF00000u)];
        const int shift = (a & 0x10) ? (sb >> 4) : (sb & 15);
        acc += (int64_t) v << shift;
        out[j] = (float) ((double) acc / 32768.0);
    }
    return out;
}
}

std::string defaultRomFolder()
{
    const char* home = std::getenv ("HOME");
#ifdef _WIN32
    if (const char* up = std::getenv ("USERPROFILE")) home = up;
#endif
    if (home == nullptr) return {};
    return (fs::path (home) / "Documents" / "MBStudio91" / "JediOtto" / "ROM").string();
}

std::string loadJdRoms (const std::string& folder, std::vector<Wave>& out)
{
    std::error_code ec;
    if (folder.empty() || ! fs::is_directory (folder, ec)) return "ROM JD-800: CARTELLA NON TROVATA";
    // le ROM si riconoscono dal contenuto: 1 MB, intestazione "1126_1/2/3" dopo lo sbroglio
    std::map<int, std::vector<uint8_t>> roms;
    for (auto& e : fs::directory_iterator (folder, ec))
    {
        if (! e.is_regular_file() || e.file_size() != 1048576) continue;
        std::ifstream f (e.path(), std::ios::binary);
        std::vector<uint8_t> raw ((std::istreambuf_iterator<char> (f)), {});
        if (raw.size() != 1048576) continue;
        auto d = descramble (raw);
        const std::string id (d.begin() + 0x20, d.begin() + 0x26);
        if (id.rfind ("1126_", 0) == 0 && id[5] >= '1' && id[5] <= '3') roms[id[5] - '0'] = std::move (d);
    }
    if (roms.size() < 3) return "ROM JD-800: TROVATE " + std::to_string (roms.size()) + " SU 3";

    std::map<std::string, Wave> byName;
    for (auto& [n, d] : roms)
    {
        const uint32_t nSamp = be (d, 0x60, 2), nWave = be (d, 0x62, 2), sTab = be (d, 0x80, 4), wTab = be (d, 0x84, 4);
        std::vector<RomSample> samples;
        for (uint32_t i = 0; i < nSamp; ++i)
        {
            const size_t o = sTab + 16 * i;
            samples.push_back ({ d[o], be (d, o + 1, 3), be (d, o + 6, 2) | (be (d, o + 4, 2) << 16), be (d, o + 8, 2), d[o + 10], d[o + 11], (uint16_t) be (d, o + 12, 2) });
        }
        for (uint32_t i = 0; i < nWave; ++i)
        {
            const size_t o = wTab + 60 * i;
            std::string name (d.begin() + (long) o, d.begin() + (long) o + 12);
            while (! name.empty() && name.back() == ' ') name.pop_back();
            Wave w;
            w.group = "JD-800 ROM";
            w.multi = true;
            for (int k = 0; k < 16; ++k)
            {
                const uint32_t idx = be (d, o + 28 + 2 * (size_t) k, 2);
                if (idx == 0xFFFF || idx >= samples.size()) continue;
                const auto& s = samples[idx];
                Wave::Zone z;
                z.upperKey = d[o + 12 + (size_t) k];
                z.data = decode (d, s.start, s.length);
                z.loop = s.flags != 2 && s.loopLen > 0 && s.loopLen < z.data.size();
                z.loopStart = (int) (z.data.size() - s.loopLen);
                z.gain = (float) s.level / 127.f;
                // intonazione naturale a 32 kHz: nota di base meno (4,5 + fine/976) semitoni, misurata sui campioni
                z.naturalHz = 440.0 * std::pow (2.0, ((double) s.root - 69.0 - 4.505 - (double) s.fine * 0.0010245) / 12.0);
                w.zones.push_back (std::move (z));
            }
            byName[norm (name)] = std::move (w);
        }
    }
    // due nomi nella ROM sono scritti per esteso: "Strat Sust" e "Strat Atk" sono le onde ufficiali "ST Sust" e "ST Atk"
    if (byName.count ("stratsust")) byName["stsust"] = byName["stratsust"];
    if (byName.count ("stratatk")) byName["statk"] = byName["stratatk"];
    int added = 0;
    for (int i = 0; i < 108; ++i)
    {
        auto it = byName.find (norm (officialNames[i]));
        if (it == byName.end() || it->second.zones.empty()) continue;
        Wave w = it->second;
        char num[8]; std::snprintf (num, sizeof num, "%03d", i + 1);
        w.name = std::string ("JD ") + num + " " + officialNames[i];
        out.push_back (std::move (w));
        ++added;
    }
    return "ROM JD-800: " + std::to_string (added) + " ONDE ORIGINALI";
}
}
