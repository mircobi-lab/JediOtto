#include "Engine.h"
#include "Waves.h"
#include <algorithm>
#include <cmath>

namespace jediotto
{
namespace
{
constexpr float pi = 3.14159265358979f;
const std::vector<const char*> fNames { "LPF", "BPF", "HPF", "OFF" };
const std::vector<const char*> lNames { "TRI", "SAW", "SQU", "S&H", "RND" };
const std::vector<const char*> spNames { "SPECTRUM 1", "SPECTRUM 2", "SPECTRUM 3", "SPECTRUM 4" };
const std::vector<const char*> dNames { "1/2", "1/4.", "1/4", "1/8.", "1/8", "1/8T", "1/16", "1/16T" };
const double dBeats[] = { 2, 1.5, 1, 0.75, 0.5, 1.0 / 3, 0.25, 1.0 / 6 };

float seconds (float v) { return 0.001f * std::pow (10000.f, std::clamp (v, 0.f, 1.f)); }   // da 1 ms a 10 s

// inviluppo a 4 tempi e 3 livelli: 0 -> L1 (T1) -> L2 (T2) -> L3 tenuto (T3), rilascio a 0 (T4)
struct Env
{
    int stage = 0; float value = 0, from = 0, t = 0, len = 1;
    void start() { stage = 1; from = value; t = 0; }
    // il rilascio vale da qualsiasi fase, tenuta compresa (prima la tenuta lo ignorava e le note restavano accese)
    void release (float rt) { if (stage != 0 && stage != 4 && stage != 5) { stage = 4; from = value; t = 0; len = seconds (rt); } }
    float run (float dt, float t1, float l1, float t2, float l2, float t3, float l3)
    {
        auto seg = [&] (float target, float timeV, int next)
        {
            len = seconds (timeV);
            t += dt;
            const float x = std::min (1.f, t / len);
            value = from + (target - from) * x;
            if (x >= 1.f) { stage = next; from = target; t = 0; }
        };
        switch (stage)
        {
            case 1: seg (l1, t1, 2); break;
            case 2: seg (l2, t2, 3); break;
            case 3: seg (l3, t3, 9); break;
            case 9: value = l3; if (l3 < 1e-5f) stage = 5; break;   // tenuta; a livello zero la voce e' finita
            case 4: { t += dt; const float x = std::min (1.f, t / len);
                      value = from * (1.f - x) * (1.f - x);   // coda curva verso lo zero
                      if (x >= 1.f) { stage = 5; value = 0; } break; }
            default: break;
        }
        return value;
    }
    bool done() const { return stage == 5 || stage == 0; }
};

// filtro a variabili di stato (TPT): LPF, BPF, HPF da 12 dB, o 24 dB in cascata
struct Svf
{
    float ic1 = 0, ic2 = 0;
    float run (float x, float g, float k, int type)
    {
        const float a1 = 1 / (1 + g * (g + k)), a2 = g * a1, a3 = g * a2;
        const float v3 = x - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2;
        if (type == 0) return v2;
        if (type == 1) return v1 * k;
        return x - k * v1 - v2;
    }
    void reset() { ic1 = ic2 = 0; }
};

struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    float run (float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void set (float nb0, float nb1, float nb2, float na0, float na1, float na2) { b0 = nb0 / na0; b1 = nb1 / na0; b2 = nb2 / na0; a1 = na1 / na0; a2 = na2 / na0; }
    void peak (float sr, float f, float q, float db)
    {
        const float A = std::pow (10.f, db / 40.f), w = 2 * pi * std::min (f, sr * 0.45f) / sr, al = std::sin (w) / (2 * q), c = std::cos (w);
        set (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
    }
    void shelf (float sr, float f, float db, bool high)
    {
        const float A = std::pow (10.f, db / 40.f), w = 2 * pi * std::min (f, sr * 0.45f) / sr, c = std::cos (w), s = std::sin (w);
        const float sa = 2 * std::sqrt (A) * s / 2 * std::sqrt (2.f);
        if (high) set (A * ((A + 1) + (A - 1) * c + sa), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - sa),
                       (A + 1) - (A - 1) * c + sa, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - sa);
        else      set (A * ((A + 1) - (A - 1) * c + sa), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - sa),
                       (A + 1) + (A - 1) * c + sa, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - sa);
    }
    void highpass (float sr, float f)
    {
        const float w = 2 * pi * f / sr, al = std::sin (w) / (2 * 0.707f), c = std::cos (w);
        set ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al);
    }
};

struct DelayLine
{
    std::vector<float> buf; int pos = 0;
    void init (int n) { buf.assign ((size_t) std::max (4, n), 0.f); pos = 0; }
    void push (float x) { buf[(size_t) pos] = x; pos = (pos + 1) % (int) buf.size(); }
    float read (float d) const      // d in campioni, interpolato
    {
        const int n = (int) buf.size();
        float p = (float) pos - 1.f - d;
        while (p < 0) p += (float) n;
        const int i0 = (int) p; const float f = p - (float) i0;
        return buf[(size_t) (i0 % n)] * (1 - f) + buf[(size_t) ((i0 + 1) % n)] * f;
    }
};
}

const std::vector<const char*>& filterNames() { return fNames; }
const std::vector<const char*>& lfoWaveNames() { return lNames; }
const std::vector<const char*>& spectrumNames() { return spNames; }
const std::vector<const char*>& delayDivNames() { return dNames; }

struct Engine::Impl
{
    double sr = 48000;
    const WaveBank& bank = WaveBank::get();
    std::minstd_rand rng { 800 };
    std::uniform_real_distribution<float> uni { -1.f, 1.f };

    struct ToneState
    {
        double phase = 0, pos = 0; bool finished = false; int zone = 0;
        Env fEnv, aEnv; float pTime = 0;
        Svf f1, f2;
        std::array<float, 2> lPhase {}, lTime {}, lHeld {};
        float randomSemis = 0;
    };
    struct Voice
    {
        int note = -1; float vel = 1; bool gate = false, sustained = false; uint32_t age = 0; bool active = false;
        std::array<ToneState, numTones> t;
    };
    std::array<Voice, maxVoices> v;
    uint32_t counter = 0;
    bool sustainDown = false;
    std::array<std::array<float, 2>, numTones> freeLfo {};     // LFO non sincronizzati: corrono sempre

    // effetti
    std::array<Biquad, 2> eqL, eqM, eqH;      // indice = canale
    std::array<std::array<float, 4>, 2> apState {}; float phPhase = 0, phFb[2] {};
    std::array<std::array<Biquad, 6>, 2> spec;
    std::array<Biquad, 2> enHp; std::array<float, 2> distLp {};
    DelayLine chL, chR, dlL, dlR; float chPhase = 0;
    std::array<DelayLine, 8> rv; std::array<float, 8> rvLp {}; std::array<int, 8> rvLen {};
    DelayLine pre;

    void prepare (double rate)
    {
        sr = rate;
        chL.init ((int) (sr * 0.05)); chR.init ((int) (sr * 0.05));
        dlL.init ((int) (sr * 2.1)); dlR.init ((int) (sr * 2.1));
        const int base[8] = { 1557, 1617, 1491, 1422, 1277, 1356, 1188, 1116 };   // lunghezze a 44,1 kHz, primi fra loro
        for (int i = 0; i < 8; ++i) { rvLen[(size_t) i] = (int) (base[i] * sr / 44100.0 * 1.6); rv[(size_t) i].init (rvLen[(size_t) i] + 2); }
        pre.init ((int) (sr * 0.03));
        for (auto& b : enHp) b.highpass ((float) sr, 3000.f);
        reset();
    }
    void reset()
    {
        for (auto& x : v) x = Voice {};
        for (auto* d : { &chL, &chR, &dlL, &dlR, &pre }) std::fill (d->buf.begin(), d->buf.end(), 0.f);
        for (auto& d : rv) std::fill (d.buf.begin(), d.buf.end(), 0.f);
        rvLp.fill (0); apState = {}; phFb[0] = phFb[1] = 0; distLp = {};
        sustainDown = false;
    }

    void noteOn (const Patch& p, int note, int vel)
    {
        const int nv = std::clamp (p.common.voices, 4, maxVoices);
        Voice* best = nullptr;
        for (int i = 0; i < nv; ++i) if (! v[(size_t) i].active) { best = &v[(size_t) i]; break; }
        if (! best) { best = &v[0]; for (int i = 0; i < nv; ++i) if (v[(size_t) i].age < best->age) best = &v[(size_t) i]; }
        auto& x = *best;
        x = Voice {};
        x.note = note; x.vel = vel / 127.f; x.gate = true; x.active = true; x.age = ++counter;
        for (int k = 0; k < numTones; ++k)
        {
            auto& t = x.t[(size_t) k];
            const auto& tp = p.tone[(size_t) k];
            const auto& w = bank[tp.wave];
            t.phase = w.cycles > 1 ? (double) (rng() % 1000) / 1000.0 * w.cycles : 0.0;   // gli insiemi partono in punti diversi
            if (w.multi) t.zone = w.zoneFor (note);
            t.fEnv.start(); t.aEnv.start();
            t.randomSemis = uni (rng) * tp.random * 0.5f;
            for (int l = 0; l < 2; ++l) { t.lPhase[(size_t) l] = tp.lSync[(size_t) l] ? 0.f : freeLfo[(size_t) k][(size_t) l]; t.lTime[(size_t) l] = 0; t.lHeld[(size_t) l] = uni (rng); }
        }
    }
    void noteOff (const Patch& p, int note)
    {
        for (auto& x : v)
            if (x.active && x.note == note && x.gate)
            {
                if (sustainDown) { x.sustained = true; continue; }
                release (p, x);
            }
    }
    void release (const Patch& p, Voice& x)
    {
        x.gate = false;
        for (int k = 0; k < numTones; ++k) { x.t[(size_t) k].fEnv.release (p.tone[(size_t) k].fT4); x.t[(size_t) k].aEnv.release (p.tone[(size_t) k].aT4); }
    }

    float lfoValue (int shape, float ph, float& held, bool wrapped)
    {
        switch (shape)
        {
            case 1: return 1.f - 2.f * ph;
            case 2: return ph < 0.5f ? 1.f : -1.f;
            case 3: if (wrapped) held = uni (rng); return held;
            case 4: if (wrapped) held = uni (rng); return held * 0.5f + 0.5f * std::sin (2 * pi * ph) * held;
            default: return ph < 0.5f ? 4 * ph - 1 : 3 - 4 * ph;
        }
    }

    // una voce, un blocco: somma dei 4 tones in stereo
    void renderVoice (const Patch& p, Voice& x, float* L, float* R, int n, float bend, float wheel, float after, std::array<float, numTones>& act)
    {
        bool anyAlive = false;
        const float dt = 1.f / (float) sr;
        for (int k = 0; k < numTones; ++k)
        {
            const auto& tp = p.tone[(size_t) k];
            auto& t = x.t[(size_t) k];
            if (! tp.on) { t.aEnv.run ((float) n * dt, tp.aT1, tp.aL1, tp.aT2, tp.aL2, tp.aT3, tp.aL3); continue; }   // un tone spento non tiene viva la voce
            const auto& w = bank[tp.wave];
            // parametri a frequenza di controllo (una volta per blocco)
            const float blockT = (float) n * dt;
            std::array<float, 2> lfo {};
            for (int l = 0; l < 2; ++l)
            {
                const float hz = 0.05f * std::pow (400.f, tp.lRate[(size_t) l]);
                float ph = t.lPhase[(size_t) l] + hz * blockT;
                const bool wrapped = ph >= 1.f;
                ph -= std::floor (ph);
                t.lPhase[(size_t) l] = ph;
                t.lTime[(size_t) l] += blockT;
                const float del = seconds (tp.lDelay[(size_t) l]) - 0.001f, fade = seconds (tp.lFade[(size_t) l]) - 0.001f;
                const float amt = t.lTime[(size_t) l] < del ? 0.f : std::min (1.f, (t.lTime[(size_t) l] - del) / std::max (0.001f, fade));
                lfo[(size_t) l] = lfoValue (tp.lWave[(size_t) l], ph, t.lHeld[(size_t) l], wrapped) * amt;
            }
            // intonazione
            t.pTime += blockT;
            const float t1 = seconds (tp.pT1), t2 = seconds (tp.pT2);
            float penv;
            if (t.pTime < t1) penv = tp.pL0 + (tp.pL1 - tp.pL0) * (t.pTime / t1);
            else penv = tp.pL1 * std::max (0.f, 1.f - (t.pTime - t1) / t2);
            const float semis = (float) (x.note - 60) * tp.keyFollow + (float) tp.coarse + tp.fine / 100.f + t.randomSemis + penv * tp.pDepth
                                + lfo[0] * (tp.lPitch[0] * tp.lPitch[0] * 12.f * (tp.lPitch[0] < 0 ? -1.f : 1.f) + wheel * 0.5f + after * p.common.atPitch)
                                + lfo[1] * tp.lPitch[1] * std::abs (tp.lPitch[1]) * 12.f + bend * p.common.bendRange;
            const double hz = 261.63 * std::pow (2.0, semis / 12.0);
            // TVF
            const float fe = t.fEnv.run (blockT, tp.fT1, tp.fL1, tp.fT2, tp.fL2, tp.fT3, tp.fL3);
            const float octs = tp.cutoff * 10.f + fe * tp.fEnv * 8.f + (float) (x.note - 60) / 12.f * tp.fKey
                               + (x.vel - 0.7f) * tp.fVel * 4.f + lfo[0] * tp.lTvf[0] * 3.f + lfo[1] * tp.lTvf[1] * 3.f + after * p.common.atCutoff * 3.f;
            const float fc = std::clamp (20.f * std::pow (2.f, octs), 20.f, (float) sr * 0.45f);
            const float g = std::tan (pi * fc / (float) sr);
            const float kq = 2.f - 1.96f * tp.res;
            // TVA
            const float ae = t.aEnv.run (blockT, tp.aT1, tp.aL1, tp.aT2, tp.aL2, tp.aT3, tp.aL3);
            if (! t.aEnv.done()) anyAlive = true;
            const float velGain = 1.f - tp.aVel * (1.f - x.vel);
            float amp = ae * tp.level * tp.level * velGain * (1.f + lfo[0] * tp.lTva[0] * 0.5f + lfo[1] * tp.lTva[1] * 0.5f);
            amp = std::max (0.f, amp);
            const float panL = std::cos ((tp.pan + 1.f) * pi / 4.f), panR = std::sin ((tp.pan + 1.f) * pi / 4.f);
            act[(size_t) k] = std::max (act[(size_t) k], ae * tp.level);
            if (amp < 1e-6f && t.aEnv.stage != 1) continue;

            // generatore d'onda
            const double inc = hz / sr;
            if (w.multi)
            {
                // campione della ROM: velocita' di lettura secondo la nota, loop o fine
                const auto& z = w.zones[(size_t) std::clamp (t.zone, 0, (int) w.zones.size() - 1)];
                const double rateZ = hz / z.naturalHz * 32000.0 / sr;
                const int len = (int) z.data.size();
                for (int i = 0; i < n; ++i)
                {
                    float s = 0;
                    if (! t.finished && len > 1)
                    {
                        const int i0 = (int) t.pos; const float fr = (float) (t.pos - i0);
                        const int i1 = i0 + 1 < len ? i0 + 1 : (z.loop ? z.loopStart : i0);
                        s = (z.data[(size_t) i0] * (1 - fr) + z.data[(size_t) i1] * fr) * z.gain;
                        t.pos += rateZ;
                        if (t.pos >= len) { if (z.loop) { while (t.pos >= len) t.pos -= (len - z.loopStart); } else t.finished = true; }
                    }
                    if (tp.fType < 3)
                    {
                        s = t.f1.run (s, g, kq, tp.fType);
                        if (tp.slope24) s = t.f2.run (s, g, kq, tp.fType);
                    }
                    s *= amp;
                    L[i] += s * panL; R[i] += s * panR;
                }
                continue;
            }
            int lvl = 0;
            if (! w.oneShot)
            {
                const double maxH = 0.5 / std::max (1e-9, inc);
                while (lvl + 1 < (int) w.levels.size() && ((w.cycleLen / 2) >> lvl) > maxH) ++lvl;
            }
            const auto* tab = w.oneShot ? nullptr : &w.levels[(size_t) lvl];
            const int N = w.oneShot ? 0 : (int) tab->size();
            const double rate = w.oneShot ? hz / w.rootHz * w.sampleRate / sr : 0.0;
            for (int i = 0; i < n; ++i)
            {
                float s;
                if (! w.oneShot)
                {
                    const double idx = t.phase / w.cycles * N;
                    const int i0 = (int) idx; const float fr = (float) (idx - i0);
                    s = (*tab)[(size_t) (i0 % N)] * (1 - fr) + (*tab)[(size_t) ((i0 + 1) % N)] * fr;
                    t.phase += inc;
                    if (t.phase >= w.cycles) t.phase -= w.cycles;
                }
                else
                {
                    if (t.finished) { s = 0; }
                    else
                    {
                        const int i0 = (int) t.pos; const float fr = (float) (t.pos - i0);
                        const int len = (int) w.sample.size();
                        s = i0 + 1 < len ? w.sample[(size_t) i0] * (1 - fr) + w.sample[(size_t) i0 + 1] * fr : 0.f;
                        t.pos += rate;
                        if (t.pos >= len - 1) { if (w.loopSample) t.pos = 0; else t.finished = true; }
                    }
                }
                if (tp.fType < 3)
                {
                    s = t.f1.run (s, g, kq, tp.fType);
                    if (tp.slope24) s = t.f2.run (s, g, kq, tp.fType);
                }
                s *= amp;
                L[i] += s * panL; R[i] += s * panR;
            }
        }
        if (! anyAlive) x.active = false;
    }

    void effects (const CommonParams& c, float* L, float* R, int n)
    {
        const float fsr = (float) sr;
        for (int ch = 0; ch < 2; ++ch)
        {
            eqL[(size_t) ch].shelf (fsr, 200.f, c.eqLow, false);
            eqM[(size_t) ch].peak (fsr, 200.f * std::pow (40.f, c.eqMidFreq), 1.f, c.eqMid);
            eqH[(size_t) ch].shelf (fsr, 6000.f, c.eqHigh, true);
        }
        if (c.spOn)
        {
            static const float freqs[6] = { 250, 500, 1000, 2000, 4000, 8000 };
            static const float pat[4][6] = { { 1, -1, 1, -1, 1, -1 }, { -1, 1, -1, 1, -1, 1 }, { 1, 0, -1, 0, 1, 0 }, { -1, -0.5f, 0, 0.5f, 1, 0.5f } };
            for (int ch = 0; ch < 2; ++ch) for (int b = 0; b < 6; ++b) spec[(size_t) ch][(size_t) b].peak (fsr, freqs[b], 2.f, pat[std::clamp (c.spStyle, 0, 3)][b] * c.spAmount * 12.f);
        }
        const float drive = 1.f + c.distDrive * c.distDrive * 60.f;
        const float phHz = 0.05f * std::pow (160.f, c.phRate);
        const float chHz = 0.1f * std::pow (60.f, c.chRate);
        float dlTime = 0.01f + c.dlTime * 1.2f;
        if (c.dlSync) dlTime = (float) (60.0 / c.bpm * dBeats[std::clamp (c.dlDiv, 0, 7)]);
        dlTime = std::min (dlTime, 2.f);
        const float rvFb = 0.7f + 0.28f * c.rvSize, rvDampC = 0.05f + 0.9f * (1.f - c.rvDamp);
        for (int i = 0; i < n; ++i)
        {
            float s[2] = { L[i], R[i] };
            for (int ch = 0; ch < 2; ++ch) s[ch] = eqH[(size_t) ch].run (eqM[(size_t) ch].run (eqL[(size_t) ch].run (s[ch])));
            // GRUPPO A
            if (c.distOn) for (int ch = 0; ch < 2; ++ch)
            {
                float y = std::tanh (s[ch] * drive) / std::sqrt (drive) * 1.5f;
                distLp[(size_t) ch] += (y - distLp[(size_t) ch]) * 0.45f;
                s[ch] = distLp[(size_t) ch] * c.distLevel * 1.4f;
            }
            if (c.phOn)
            {
                phPhase += phHz / fsr; if (phPhase >= 1) phPhase -= 1;
                for (int ch = 0; ch < 2; ++ch)
                {
                    const float m = 0.5f + 0.5f * std::sin (2 * pi * (phPhase + ch * 0.25f));
                    const float fc = 300.f * std::pow (2.f, m * 4.f * c.phDepth);
                    const float tn = std::tan (pi * fc / fsr), a = (tn - 1) / (tn + 1);
                    float x = s[ch] + phFb[ch] * c.phRes * 0.85f;
                    for (auto& z : apState[(size_t) ch]) { const float y = a * x + z; z = x - a * y; x = y; }
                    phFb[ch] = x;
                    s[ch] = s[ch] * (1 - c.phMix * 0.5f) + x * c.phMix * 0.5f;
                }
            }
            if (c.spOn) for (int ch = 0; ch < 2; ++ch) for (auto& b : spec[(size_t) ch]) s[ch] = b.run (s[ch]);
            if (c.enOn) for (int ch = 0; ch < 2; ++ch)
            {
                const float h = enHp[(size_t) ch].run (s[ch]);
                s[ch] += std::tanh (h * 4.f) * 0.25f * c.enAmount;
            }
            // GRUPPO B
            if (c.chOn)
            {
                chPhase += chHz / fsr; if (chPhase >= 1) chPhase -= 1;
                const float m = std::sin (2 * pi * chPhase);
                const float d = 0.007f + 0.004f * c.chDepth;
                chL.push (s[0]); chR.push (s[1]);
                const float wl = chL.read ((d + 0.003f * c.chDepth * m) * fsr), wr = chR.read ((d - 0.003f * c.chDepth * m) * fsr);
                s[0] = s[0] * (1 - c.chMix * 0.5f) + wl * c.chMix;
                s[1] = s[1] * (1 - c.chMix * 0.5f) + wr * c.chMix;
            }
            if (c.dlOn)
            {
                // ping-pong: ogni ripetizione passa dall'altra parte
                const float a = dlL.read (dlTime * fsr), b = dlR.read (dlTime * fsr);
                dlL.push (s[0] * 0.7f + b * c.dlFeedback);
                dlR.push (s[1] * 0.7f + a * c.dlFeedback);
                s[0] += a * c.dlMix; s[1] += b * c.dlMix;
            }
            if (c.rvOn)
            {
                // riverbero a 8 linee con matrice di Hadamard
                pre.push ((s[0] + s[1]) * 0.5f);
                const float in = pre.read (0.02f * fsr);
                std::array<float, 8> o {};
                for (int k = 0; k < 8; ++k) o[(size_t) k] = rv[(size_t) k].read ((float) rvLen[(size_t) k] * (0.6f + 0.4f * c.rvSize));
                std::array<float, 8> mix = o;
                for (int h = 1; h < 8; h <<= 1)
                    for (int a = 0; a < 8; a += h * 2) for (int b = a; b < a + h; ++b)
                    { const float x = mix[(size_t) b], y = mix[(size_t) (b + h)]; mix[(size_t) b] = x + y; mix[(size_t) (b + h)] = x - y; }
                for (int k = 0; k < 8; ++k)
                {
                    float y = mix[(size_t) k] * 0.35355f * rvFb;
                    rvLp[(size_t) k] += (y - rvLp[(size_t) k]) * rvDampC;
                    rv[(size_t) k].push (rvLp[(size_t) k] + in * 0.4f);
                }
                const float wl = (o[0] + o[2] + o[4] + o[6]) * 0.3f, wr = (o[1] + o[3] + o[5] + o[7]) * 0.3f;
                s[0] = s[0] * (1 - c.rvMix * 0.4f) + wl * c.rvMix;
                s[1] = s[1] * (1 - c.rvMix * 0.4f) + wr * c.rvMix;
            }
            const float lv = c.level * c.level * 1.5f;
            L[i] = std::tanh (s[0] * lv); R[i] = std::tanh (s[1] * lv);
        }
    }
};

Engine::Engine() : impl (std::make_unique<Impl>()) {}
Engine::~Engine() = default;
void Engine::prepare (double sampleRate, int) { impl->prepare (sampleRate); }
void Engine::noteOn (int note, int velocity) { impl->noteOn (patch, note, velocity); }
void Engine::noteOff (int note) { impl->noteOff (patch, note); }
void Engine::sustain (bool down)
{
    impl->sustainDown = down;
    if (! down) for (auto& x : impl->v) if (x.active && x.sustained) { x.sustained = false; impl->release (patch, x); }
}
void Engine::panic() { impl->reset(); bend = wheel = after = 0; }
int Engine::activeVoices() const { int n = 0; for (auto& x : impl->v) if (x.active) ++n; return n; }

void Engine::render (float* left, float* right, int n)
{
    std::fill (left, left + n, 0.f); std::fill (right, right + n, 0.f);
    activity.fill (0);
    // LFO liberi dei tones (per le voci non sincronizzate)
    for (int k = 0; k < numTones; ++k) for (int l = 0; l < 2; ++l)
    {
        auto& ph = impl->freeLfo[(size_t) k][(size_t) l];
        ph += 0.05f * std::pow (400.f, patch.tone[(size_t) k].lRate[(size_t) l]) * (float) n / (float) impl->sr;
        ph -= std::floor (ph);
    }
    for (int start = 0; start < n; start += 32)        // controlli ogni 32 campioni
    {
        const int len = std::min (32, n - start);
        for (auto& x : impl->v) if (x.active) impl->renderVoice (patch, x, left + start, right + start, len, bend, wheel, after, activity);
    }
    for (int i = 0; i < n; ++i) { left[i] *= 0.45f; right[i] *= 0.45f; }
    impl->effects (patch.common, left, right, n);
}
}
