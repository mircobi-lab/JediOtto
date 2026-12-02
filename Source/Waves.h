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
};

class WaveBank
{
public:
    static const WaveBank& get();                 // costruita una volta sola, alla prima richiesta
    int size() const { return (int) waves.size(); }
    const Wave& operator[] (int i) const { return waves[(size_t) (i < 0 ? 0 : (i >= size() ? size() - 1 : i))]; }
    std::vector<std::string> names() const;
private:
    WaveBank();
    std::vector<Wave> waves;
};
}
