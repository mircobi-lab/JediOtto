// JediOtto - prova del motore senza JUCE: suona ogni onda e alcune patch, controlla livelli e intonazione.
#include "Engine.h"
#include "Waves.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
using namespace jediotto;
static const int SR = 48000;

static void writeWav (const std::string& path, const std::vector<float>& L, const std::vector<float>& R)
{
    FILE* f = std::fopen (path.c_str(), "wb"); if (! f) return;
    auto u32 = [&] (uint32_t v) { std::fwrite (&v, 4, 1, f); };
    auto u16 = [&] (uint16_t v) { std::fwrite (&v, 2, 1, f); };
    const uint32_t n = (uint32_t) L.size();
    std::fwrite ("RIFF", 1, 4, f); u32 (36 + n * 4); std::fwrite ("WAVEfmt ", 1, 8, f);
    u32 (16); u16 (1); u16 (2); u32 (SR); u32 (SR * 4); u16 (4); u16 (16);
    std::fwrite ("data", 1, 4, f); u32 (n * 4);
    for (uint32_t i = 0; i < n; ++i) for (float x : { L[i], R[i] }) u16 ((uint16_t) (int16_t) std::lround (std::fmax (-1.f, std::fmin (1.f, x)) * 32767.f));
    std::fclose (f);
}

static void run (const std::string& file, const Patch& p, std::vector<int> notes, double len, float* peakOut = nullptr)
{
    Engine e; e.prepare (SR, 512); e.setPatch (p);
    std::vector<float> L ((size_t) (len * SR)), R (L.size());
    for (int n : notes) e.noteOn (n, 100);
    bool off = false; bool bad = false; float pk = 0;
    for (size_t i = 0; i < L.size(); i += 512)
    {
        if (! off && i > (size_t) (len * 0.6 * SR)) { for (int n : notes) e.noteOff (n); off = true; }
        e.render (&L[i], &R[i], (int) std::min<size_t> (512, L.size() - i));
    }
    for (float x : L) { if (! std::isfinite (x)) bad = true; pk = std::max (pk, std::abs (x)); }
    if (bad) std::printf ("NAN in %s\n", file.c_str());
    if (peakOut) *peakOut = pk;
    if (! file.empty()) writeWav (file, L, R);
}

int main (int argc, char** argv)
{
    const std::string dir = argc > 1 ? argv[1] : ".";
    auto t0 = std::chrono::steady_clock::now();
    const auto& bank = WaveBank::get();
    std::printf ("%d onde in %.0f ms\n", bank.size(), std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count());
    // ogni onda da sola, filtro aperto, nota DO4
    std::vector<float> all;
    for (int w = 0; w < bank.size(); ++w)
    {
        Patch p; p.common.chOn = p.common.rvOn = false;
        p.tone[0].on = true; p.tone[0].wave = w; p.tone[0].fType = 3; p.tone[0].aT4 = 0.1f;
        float pk = 0;
        run ("", p, { 60 }, 0.6, &pk);
        std::printf ("%2d %-14s %-8s picco %.2f\n", w, bank[w].name.c_str(), bank[w].group.c_str(), pk);
    }
    // intonazione: SAW su LA4
    {
        Patch p; p.common.chOn = p.common.rvOn = false; p.tone[0].on = true; p.tone[0].fType = 3; p.tone[0].wave = 5;   // SINE
        Engine e; e.prepare (SR, 512); e.setPatch (p); e.noteOn (69, 100);
        std::vector<float> L (SR), R (SR); e.render (L.data(), R.data(), SR);
        int zc = 0; for (int i = SR / 2 + 1; i < SR; ++i) if (L[(size_t) i - 1] < 0 && L[(size_t) i] >= 0) ++zc;
        std::printf ("SINE su LA4: %.0f Hz\n", zc * 2.0);
    }
    // una patch a 4 tones con tutti gli effetti, accordo pieno
    Patch big;
    for (int k = 0; k < 4; ++k) { big.tone[(size_t) k].on = true; big.tone[(size_t) k].wave = 33 + k; big.tone[(size_t) k].cutoff = 0.7f; big.tone[(size_t) k].res = 0.3f; big.tone[(size_t) k].pan = -0.6f + 0.4f * k; big.tone[(size_t) k].aT1 = 0.3f; big.tone[(size_t) k].aT4 = 0.5f; }
    big.common.distOn = big.common.phOn = big.common.spOn = big.common.enOn = big.common.dlOn = true;
    float pk;
    auto t1 = std::chrono::steady_clock::now();
    run (dir + "/quattro_tones.wav", big, { 48, 55, 60, 64, 67, 72, 76, 79 }, 4, &pk);
    const double ms = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t1).count();
    std::printf ("4 tones x 8 note con tutti gli effetti: picco %.2f, %.0f ms per 4 s di audio (%.1f%% di un core)\n", pk, ms, ms / 40.0);
    return 0;
}
