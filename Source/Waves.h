// MBStudio91 JediOtto - forme d'onda generate da zero in codice (nessun campione di altri).
// Tre tipi: ciclo singolo, loop d'insieme lungo piu' cicli (cori, archi), suoni brevi d'attacco.
// Ogni onda periodica ha una serie di versioni a banda limitata (mip-map) per non avere aliasing.
#pragma once
#include <string>
#include <vector>

namespace jediotto
{
struct Wave
{
    std::string name, group;
    int cycles = 1;                               // cicli contenuti in una tabella (1 = ciclo singolo)
    int cycleLen = 2048;                          // campioni per ciclo
    std::vector<std::vector<float>> levels;       // levels[k]: armoniche fino a (cycleLen/2) >> k
    bool oneShot = false;                         // suono d'attacco: suonato una volta
    std::vector<float> sample; double sampleRate = 48000, rootHz = 261.63;
    bool loopSample = false;                      // rumori: il campione ricomincia
    // onde multicampionate (ROM originali): una zona per fascia di tastiera
    struct Zone { int upperKey = 127; std::vector<float> data; bool loop = false; int loopStart = 0; float gain = 1; double naturalHz = 261.63; };
    bool multi = false;
    std::vector<Zone> zones;
    int zoneFor (int note) const { for (size_t i = 0; i < zones.size(); ++i) if (note <= zones[i].upperKey) return (int) i; return (int) zones.size() - 1; }
};

class WaveBank
{
public:
    static const WaveBank& get();                 // costruita una volta sola, alla prima richiesta
    int size() const { return (int) waves.size(); }
    const Wave& operator[] (int i) const { return waves[(size_t) (i < 0 ? 0 : (i >= size() ? size() - 1 : i))]; }
    std::vector<std::string> names() const;
    const std::string& romMessage() const { return romMsg; }
    int builtIn() const { return numBuiltIn; }
private:
    std::string romMsg; int numBuiltIn = 0;
    WaveBank();
    std::vector<Wave> waves;
};
}
