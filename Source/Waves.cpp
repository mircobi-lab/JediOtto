#include "Waves.h"
#include "JdRom.h"
#include <algorithm>
#include <cmath>
#include <complex>
#include <functional>
#include <random>

namespace jediotto
{
namespace
{
constexpr double pi = 3.14159265358979323846;
using cplx = std::complex<double>;

// FFT radice 2 sul posto (inversa con inv = true)
void fft (std::vector<cplx>& a, bool inv)
{
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i)
    {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap (a[i], a[j]);
    }
    for (size_t len = 2; len <= n; len <<= 1)
    {
        const double ang = 2 * pi / (double) len * (inv ? 1 : -1);
        const cplx wl (std::cos (ang), std::sin (ang));
        for (size_t i = 0; i < n; i += len)
        {
            cplx w (1);
            for (size_t j = 0; j < len / 2; ++j)
            {
                const cplx u = a[i + j], v = a[i + j + len / 2] * w;
                a[i + j] = u + v; a[i + j + len / 2] = u - v;
                w *= wl;
            }
        }
    }
}

// spettro -> tabelle a banda limitata: bins[b] = ampiezza complessa del bin b (b = cicli nella tabella)
Wave fromBins (const std::string& name, const std::string& group, int cycles, int cycleLen, const std::vector<cplx>& bins)
{
    Wave w; w.name = name; w.group = group; w.cycles = cycles; w.cycleLen = cycleLen;
    const int N = cycles * cycleLen;
    float norm = 0;
    for (int k = 0; (cycleLen / 2 >> k) >= 1; ++k)
    {
        const int maxHarm = (cycleLen / 2) >> k;
        std::vector<cplx> a ((size_t) N);
        for (int b = 1; b < N / 2 && b < (int) bins.size(); ++b)
        {
            if ((double) b / cycles > maxHarm) break;
            a[(size_t) b] = bins[(size_t) b];
            a[(size_t) (N - b)] = std::conj (bins[(size_t) b]);
        }
        fft (a, true);
        std::vector<float> t ((size_t) N);
        for (int i = 0; i < N; ++i) t[(size_t) i] = (float) a[(size_t) i].real();
        // stessa intensita' per tutte le onde: valore efficace 0,4 (gli insiemi hanno picchi alti ma poca energia)
        if (k == 0) { double e = 0; for (float x : t) e += (double) x * x; norm = (float) (std::sqrt (e / N) / 0.4); }
        if (norm > 0) for (float& x : t) x /= norm;
        w.levels.push_back (std::move (t));
    }
    return w;
}

// onda a ciclo singolo da una funzione: ampiezza e fase dell'armonica h
Wave harmonic (const std::string& name, const std::string& group, std::function<cplx (int)> h)
{
    const int len = 2048;
    std::vector<cplx> bins ((size_t) len / 2);
    for (int i = 1; i < len / 2; ++i) bins[(size_t) i] = h (i);
    return fromBins (name, group, 1, len, bins);
}

cplx sine (double amp) { return cplx (0, -amp * 0.5); }          // armonica in seno
cplx polar (double amp, double ph) { return std::polar (amp * 0.5, ph); }

// risonanza di una formante (ampiezza a frequenza f)
double formant (double f, double fc, double bw) { const double x = (f - fc) / (bw * 0.5); return 1.0 / std::sqrt (1.0 + x * x); }
double vowel (double f, const double F[3]) { return formant (f, F[0], 90) + 0.6 * formant (f, F[1], 120) + 0.35 * formant (f, F[2], 160) + 0.02; }

// loop d'insieme: piu' oscillatori scordati, ognuno con un numero intero di cicli nella tabella (il loop si chiude da solo)
Wave ensemble (const std::string& name, int voices, const std::vector<int>& offsets, std::function<double (int)> harmAmp, double octaveMix = 0)
{
    const int cycles = 64, cycleLen = 512, N = cycles * cycleLen;
    std::vector<cplx> bins ((size_t) N / 2);
    std::mt19937 rng (7 + voices);
    std::uniform_real_distribution<double> ph (0, 2 * pi);
    for (int v = 0; v < voices; ++v)
    {
        const int c = cycles + offsets[(size_t) v];               // cicli di questa voce nella tabella
        for (int h = 1; h * c < N / 2; ++h) bins[(size_t) (h * c)] += polar (harmAmp (h), ph (rng));
        if (octaveMix > 0) for (int h = 1; h * 2 * c < N / 2; ++h) bins[(size_t) (h * 2 * c)] += polar (octaveMix * harmAmp (h), ph (rng));
    }
    return fromBins (name, "INSIEME", cycles, cycleLen, bins);
}

Wave oneShot (const std::string& name, std::vector<float> s, double root, bool loop = false, const std::string& group = "ATTACCO")
{
    Wave w; w.name = name; w.group = group; w.oneShot = true; w.loopSample = loop; w.rootHz = root;
    float pk = 0; for (float x : s) pk = std::max (pk, std::abs (x));
    if (pk > 0) for (float& x : s) x /= pk;
    w.sample = std::move (s);
    return w;
}
}

WaveBank::WaveBank()
{
    auto& v = waves;
    // ---- ANALOGICHE
    v.push_back (harmonic ("SAW", "ANALOG", [] (int h) { return sine (1.0 / h); }));
    v.push_back (harmonic ("SQUARE", "ANALOG", [] (int h) { return h % 2 ? sine (1.0 / h) : cplx(); }));
    auto pulse = [] (double w) { return [w] (int h) { return sine (2.0 / (pi * h) * std::sin (pi * h * w) * pi / 2); }; };
    v.push_back (harmonic ("PULSE 25", "ANALOG", pulse (0.25)));
    v.push_back (harmonic ("PULSE 12", "ANALOG", pulse (0.125)));
    v.push_back (harmonic ("TRIANGLE", "ANALOG", [] (int h) { return h % 2 ? sine ((((h - 1) / 2) % 2 ? -1.0 : 1.0) / (h * h)) : cplx(); }));
    v.push_back (harmonic ("SINE", "ANALOG", [] (int h) { return h == 1 ? sine (1) : cplx(); }));
    v.push_back (harmonic ("SYNC SAW", "ANALOG", [] (int h) { return sine ((1.0 / h) * (1.0 + 1.6 * formant (h, 7, 5))); }));
    v.push_back (harmonic ("RESO SAW", "ANALOG", [] (int h) { return sine ((1.0 / h) * (0.6 + 3.0 * formant (h, 12, 3))); }));
    v.push_back (harmonic ("SOFT SAW", "ANALOG", [] (int h) { return sine (1.0 / h / (1.0 + h * h / 40.0)); }));
    v.push_back (harmonic ("FAT SQUARE", "ANALOG", [] (int h) { return h % 2 ? sine (1.0 / h) : sine (0.18 / h); }));

    // ---- DIGITALI (spettri additivi)
    auto drawbar = [] (std::vector<std::pair<int, double>> bars) { return [bars] (int h) { for (auto& [k, a] : bars) if (k == h) return sine (a); return cplx(); }; };
    v.push_back (harmonic ("ORGAN 1", "DIGITAL", drawbar ({ { 1, 1 }, { 2, .8 }, { 3, .6 }, { 4, .5 }, { 6, .3 }, { 8, .3 } })));
    v.push_back (harmonic ("ORGAN 2", "DIGITAL", drawbar ({ { 1, .7 }, { 2, 1 }, { 4, .7 }, { 5, .3 }, { 6, .4 }, { 8, .5 }, { 10, .2 }, { 12, .2 }, { 16, .15 } })));
    const double ah[3] = { 730, 1090, 2440 }, oo[3] = { 300, 870, 2240 }, ee[3] = { 270, 2290, 3010 };
    v.push_back (harmonic ("VOX AH", "DIGITAL", [ah] (int h) { return sine (vowel (130.0 * h, ah) / std::sqrt ((double) h)); }));
    v.push_back (harmonic ("VOX OO", "DIGITAL", [oo] (int h) { return sine (vowel (130.0 * h, oo) / std::sqrt ((double) h)); }));
    v.push_back (harmonic ("VOX EE", "DIGITAL", [ee] (int h) { return sine (vowel (130.0 * h, ee) / std::sqrt ((double) h)); }));
    v.push_back (harmonic ("BELL TONE", "DIGITAL", drawbar ({ { 1, 1 }, { 2, .25 }, { 5, .6 }, { 7, .45 }, { 9, .5 }, { 13, .3 }, { 17, .2 }, { 23, .15 } })));
    v.push_back (harmonic ("GLASS", "DIGITAL", drawbar ({ { 1, .6 }, { 4, .5 }, { 9, .7 }, { 16, .45 }, { 25, .3 }, { 36, .2 } })));
    v.push_back (harmonic ("E.PIANO", "DIGITAL", [] (int h) { return sine (h == 1 ? 1.0 : (h == 2 ? .3 : (h == 7 ? .25 : (h == 14 ? .12 : 0.0)))); }));
    v.push_back (harmonic ("CLAV", "DIGITAL", [] (int h) { return sine (std::abs (std::sin (pi * h * 0.18)) / h * (1 + 0.5 * formant (h, 9, 6))); }));
    v.push_back (harmonic ("BRASS", "DIGITAL", [] (int h) { return sine (1.0 / std::pow (h, 0.75) * formant (h * 110.0, 1200, 1800)); }));
    v.push_back (harmonic ("REED", "DIGITAL", [] (int h) { return sine ((h % 2 ? 1.0 : 0.35) / h * (1 + 1.5 * formant (h, 5, 3))); }));
    v.push_back (harmonic ("FLUTE", "DIGITAL", drawbar ({ { 1, 1 }, { 2, .2 }, { 3, .08 }, { 4, .03 } })));
    v.push_back (harmonic ("STRINGS", "DIGITAL", [] (int h) { return sine (1.0 / h * (0.5 + formant (h * 150.0, 2800, 1800))); }));
    v.push_back (harmonic ("BASS DEEP", "DIGITAL", [] (int h) { return sine (h <= 6 ? 1.0 / (h * h * 0.6 + 0.4) : 0.0); }));
    v.push_back (harmonic ("HOLLOW", "DIGITAL", [] (int h) { return h % 2 ? sine (1.0 / std::pow (h, 1.3)) : cplx(); }));
    v.push_back (harmonic ("METAL", "DIGITAL", [] (int h) { const int p[] = { 1, 3, 4, 11, 17, 19, 29, 37 }; for (int k : p) if (k == h) return sine (1.0 / std::sqrt ((double) h)); return cplx(); }));
    for (int d = 1; d <= 4; ++d)
    {
        // spettri "digitali": armoniche scelte a caso ma sempre uguali (seme fisso)
        std::mt19937 rng ((unsigned) (91 + d));
        std::uniform_real_distribution<double> u (0, 1);
        std::vector<double> amp (64);
        for (int h = 1; h < 64; ++h) amp[(size_t) h] = u (rng) < (0.35 + 0.1 * d) ? std::pow (u (rng), 1.5) / std::pow (h, 0.4) : 0.0;
        amp[1] = 1;
        v.push_back (harmonic ("DIGI " + std::to_string (d), "DIGITAL", [amp] (int h) { return h < 64 ? sine (amp[(size_t) h]) : cplx(); }));
    }

    // ---- INSIEMI (loop lunghi, voci scordate)
    v.push_back (ensemble ("SUPER SAW", 7, { 0, -3, 3, -6, 6, -9, 9 }, [] (int h) { return 1.0 / h; }));
    v.push_back (ensemble ("STRING ENS", 5, { 0, -2, 2, -4, 5 }, [] (int h) { return 1.0 / h * (0.4 + formant (h * 150.0, 2600, 2000)); }));
    v.push_back (ensemble ("CHOIR ENS", 6, { 0, -2, 2, -3, 3, 4 }, [ah] (int h) { return vowel (130.0 * h, ah) / std::sqrt ((double) h); }));
    v.push_back (ensemble ("SQUARE ENS", 4, { 0, -2, 3, -5 }, [] (int h) { return h % 2 ? 1.0 / h : 0.0; }));
    v.push_back (ensemble ("ORGAN ENS", 3, { 0, -1, 1 }, [] (int h) { return h == 1 ? 1 : (h == 2 ? .7 : (h == 4 ? .5 : (h == 8 ? .3 : 0.0))); }));
    v.push_back (ensemble ("SHIMMER PAD", 4, { 0, -2, 2, 5 }, [] (int h) { return 1.0 / (h * h) + (h == 3 ? .3 : 0); }, 0.6));

    // ---- ATTACCHI (suoni brevi, generati qui: rumore e risonatori)
    const double sr = 48000;
    std::mt19937 rng (2024);
    std::normal_distribution<float> g (0.f, 1.f);
    auto make = [&] (double seconds, std::function<float (double t, float n)> f)
    {
        std::vector<float> s ((size_t) (seconds * sr));
        for (size_t i = 0; i < s.size(); ++i) s[i] = f ((double) i / sr, g (rng));
        return s;
    };
    // corda pizzicata (Karplus-Strong) a 261,63 Hz
    {
        const int L = (int) std::lround (sr / 261.63);
        std::vector<float> line ((size_t) L); for (auto& x : line) x = g (rng) * 0.5f;
        std::vector<float> s ((size_t) (sr * 1.2)); float prev = 0;
        for (size_t i = 0; i < s.size(); ++i) { const float y = line[i % (size_t) L]; const float n = 0.996f * 0.5f * (y + prev); prev = y; line[i % (size_t) L] = n; s[i] = y; }
        v.push_back (oneShot ("PLUCK", s, 261.63));
    }
    auto resonators = [&] (std::vector<std::pair<double, double>> modes, double len, double decay)
    {
        return make (len, [modes, decay] (double t, float) { double y = 0; for (auto& [f, a] : modes) y += a * std::sin (2 * pi * f * t) * std::exp (-t * decay * (1 + f / 2000.0)); return (float) y; });
    };
    v.push_back (oneShot ("MALLET HIT", resonators ({ { 261.63, 1 }, { 261.63 * 3.93, .5 }, { 261.63 * 9.54, .25 } }, 0.8, 6), 261.63));
    v.push_back (oneShot ("METAL HIT", resonators ({ { 261.63, 1 }, { 261.63 * 2.76, .7 }, { 261.63 * 5.40, .6 }, { 261.63 * 8.93, .4 }, { 261.63 * 13.34, .3 } }, 1.5, 2.5), 261.63));
    v.push_back (oneShot ("KEY CLICK", make (0.03, [] (double t, float n) { return (float) (n * std::exp (-t * 300) + std::sin (2 * pi * 2000 * t) * std::exp (-t * 200)); }), 261.63));
    {
        // fiato d'attacco: rumore filtrato che sale e scende
        float lp = 0, bp = 0;
        v.push_back (oneShot ("BREATH ATTACK", make (0.35, [&lp, &bp] (double t, float n) { lp += 0.25f * (n - lp); bp += 0.1f * (lp - bp); return (float) ((lp - bp) * std::sin (pi * std::min (1.0, t / 0.35))); }), 261.63));
    }
    {
        float lp = 0;
        v.push_back (oneShot ("BOW NOISE", make (0.25, [&lp] (double t, float n) { lp += 0.08f * (n - lp); return (float) (lp * 3 * std::exp (-t * 10) * (1 + std::sin (2 * pi * 261.63 * t))); }), 261.63));
    }
    // ---- RUMORI (in loop)
    v.push_back (oneShot ("WHITE NOISE", make (2.0, [] (double, float n) { return n; }), 261.63, true, "RUMORE"));
    {
        float b0 = 0, b1 = 0, b2 = 0;
        v.push_back (oneShot ("PINK NOISE", make (2.0, [&] (double, float n) { b0 = 0.99765f * b0 + n * 0.099046f; b1 = 0.963f * b1 + n * 0.2965164f; b2 = 0.57f * b2 + n * 1.0526913f; return b0 + b1 + b2 + n * 0.1848f; }), 261.63, true, "RUMORE"));
    }
    {
        float a = 0, b = 0;
        v.push_back (oneShot ("AIR NOISE", make (2.0, [&] (double, float n) { a += 0.6f * (n - a); b += 0.25f * (a - b); return a - b; }), 261.63, true, "RUMORE"));
    }
    {
        float a = 0;
        v.push_back (oneShot ("RUMBLE", make (2.0, [&] (double, float n) { a += 0.01f * (n - a); return a; }), 261.63, true, "RUMORE"));
    }
    numBuiltIn = (int) v.size();
    // onde originali del JD-800, se le ROM sono nella cartella (uso personale; non fanno parte del progetto)
    romMsg = loadJdRoms (defaultRomFolder(), v);
}

const WaveBank& WaveBank::get()
{
    static const WaveBank bank;   // costruita al primo uso; resta fino all'uscita (non usa JUCE)
    return bank;
}

std::vector<std::string> WaveBank::names() const
{
    std::vector<std::string> n;
    for (auto& w : waves) n.push_back (w.name);
    return n;
}
}
