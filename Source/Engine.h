// MBStudio91 JediOtto - motore: patch di 4 tones (A, B, C, D) come nel JD-800, scritto da zero, senza JUCE.
// Ogni tone: onda (WG), inviluppo d'intonazione, filtro TVF (LPF, BPF, HPF), amplificatore TVA, due LFO.
// In comune: EQ, effetti gruppo A (distorsione, phaser, spectrum, enhancer) e gruppo B (chorus, delay, riverbero).
#pragma once
#include <array>
#include <cstdint>
#include <memory>
#include <random>
#include <vector>

namespace jediotto
{
constexpr int numTones = 4;

struct ToneParams
{
    bool on = false;
    int wave = 0, coarse = 0; float fine = 0, random = 0, keyFollow = 1;
    // inviluppo d'intonazione: parte da depth*L0, va a depth*L1 in T1, a 0 in T2
    float pDepth = 0, pL0 = 1, pT1 = 0.2f, pL1 = 0, pT2 = 0.3f;
    // TVF
    int fType = 0; bool slope24 = false;
    float cutoff = 1, res = 0, fKey = 0.5f, fEnv = 0, fVel = 0;
    float fT1 = 0, fL1 = 1, fT2 = 0.4f, fL2 = 0.6f, fT3 = 0.4f, fL3 = 0.5f, fT4 = 0.3f;
    // TVA
    float level = 0.8f, pan = 0, aVel = 0.5f;
    float aT1 = 0, aL1 = 1, aT2 = 0.3f, aL2 = 1, aT3 = 0.3f, aL3 = 1, aT4 = 0.3f;
    // LFO 1 e 2
    std::array<float, 2> lRate { 0.5f, 0.3f }, lDelay { 0, 0 }, lFade { 0, 0 };
    std::array<int, 2> lWave { 0, 0 }; std::array<bool, 2> lSync { false, false };
    std::array<float, 2> lPitch { 0, 0 }, lTvf { 0, 0 }, lTva { 0, 0 };
};

struct CommonParams
{
    float level = 0.8f, bendRange = 2, atPitch = 0, atCutoff = 0;
    int voices = 24;
    // EQ
    float eqLow = 0, eqMid = 0, eqMidFreq = 0.5f, eqHigh = 0;
    // gruppo A
    bool distOn = false; float distDrive = 0.4f, distLevel = 0.7f;
    bool phOn = false; float phRate = 0.3f, phDepth = 0.6f, phRes = 0.4f, phMix = 0.5f;
    bool spOn = false; int spStyle = 0; float spAmount = 0.5f;
    bool enOn = false; float enAmount = 0.4f;
    // gruppo B
    bool chOn = true; float chRate = 0.3f, chDepth = 0.5f, chMix = 0.4f;
    bool dlOn = false; float dlTime = 0.4f, dlFeedback = 0.35f, dlMix = 0.25f; bool dlSync = false; int dlDiv = 3;
    bool rvOn = true; float rvSize = 0.6f, rvDamp = 0.5f, rvMix = 0.22f;
    double bpm = 120;
};

struct Patch
{
    std::array<ToneParams, numTones> tone {};
    CommonParams common {};
};

class Engine
{
public:
    static constexpr int maxVoices = 32;
    Engine();
    ~Engine();
    void prepare (double sampleRate, int maxBlock);
    void setPatch (const Patch& p) { patch = p; }
    void noteOn (int note, int velocity);
    void noteOff (int note);
    void sustain (bool down);
    void pitchBend (float v) { bend = v; }          // -1..1
    void modWheel (float v) { wheel = v; }          // 0..1
    void aftertouch (float v) { after = v; }        // 0..1
    void panic();
    void render (float* left, float* right, int n);
    int activeVoices() const;
    std::array<float, numTones> toneActivity() const { return activity; }

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
    Patch patch;
    float bend = 0, wheel = 0, after = 0;
    std::array<float, numTones> activity {};
};

const std::vector<const char*>& filterNames();
const std::vector<const char*>& lfoWaveNames();
const std::vector<const char*>& spectrumNames();
const std::vector<const char*>& delayDivNames();
}
