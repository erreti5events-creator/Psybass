#pragma once
// PsyBass - motore DSP (header-only, nessuna dipendenza da JUCE)
#include <cmath>
#include <cstdint>
#include <algorithm>
#include <atomic>
#include "PsyBassParams.h"

namespace psy
{
constexpr float kPi    = 3.14159265358979f;
constexpr float kTwoPi = 6.28318530717959f;

inline float clampf (float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }

inline float fastTanh (float x)
{
    x = clampf (x, -3.0f, 3.0f);
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

inline float mtof (float note)      { return 440.0f * std::exp2 ((note - 69.0f) * (1.0f / 12.0f)); }
inline float dbToGain (float db)    { return std::pow (10.0f, db * 0.05f); }
inline float onePoleCoef (float ms, float sr)
{
    const float n = ms * 0.001f * sr;
    return n < 1.0f ? 0.0f : std::exp (-1.0f / n);
}

struct Rng
{
    uint32_t s = 0x1234567u;
    float bipolar()  { s = s * 1664525u + 1013904223u; return (float) (s >> 8) * (1.0f / 8388608.0f) - 1.0f; }
    float unipolar() { return 0.5f * (bipolar() + 1.0f); }
};

//==============================================================================
// Oscillatori band-limited (PolyBLEP)
inline float polyBlep (float t, float dt)
{
    if (t < dt)        { t /= dt;          return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}

enum OscWave { kSaw = 0, kSquare, kPulse, kTri, kSine };

inline float oscSample (int wave, float t, float dt, float pw)
{
    switch (wave)
    {
        case kSaw:
            return 2.0f * t - 1.0f - polyBlep (t, dt);
        case kSquare:
            pw = 0.5f;
            [[fallthrough]];
        case kPulse:
        {
            float v = t < pw ? 1.0f : -1.0f;
            v += polyBlep (t, dt);
            float t2 = t - pw;
            if (t2 < 0.0f) t2 += 1.0f;
            v -= polyBlep (t2, dt);
            return v - (2.0f * pw - 1.0f); // rimuove DC della pulse
        }
        case kTri:
            return 4.0f * std::fabs (t - 0.5f) - 1.0f;
        default:
            return std::sin (kTwoPi * t);
    }
}

struct UnisonOsc
{
    static constexpr int kMax = 8;
    float phase[kMax] {};
    float ratio[kMax] {};
    float gainL[kMax] {};
    float gainR[kMax] {};
    int   voices = 1;
    float norm = 1.0f;

    void configure (int nv, float detune, float width)
    {
        voices = std::clamp (nv, 1, kMax);
        for (int i = 0; i < voices; ++i)
        {
            const float pos  = voices == 1 ? 0.0f : 2.0f * (float) i / (float) (voices - 1) - 1.0f;
            ratio[i]         = std::exp2 (pos * detune * 60.0f / 1200.0f); // max +-60 cent
            const float pan  = voices == 1 ? 0.0f : pos * width;
            gainL[i]         = std::sqrt (1.0f - pan);
            gainR[i]         = std::sqrt (1.0f + pan);
        }
        norm = 1.0f / std::sqrt ((float) voices);
    }

    void retrigger()
    {
        for (int i = 0; i < kMax; ++i)
        {
            const float ph = (float) i * 0.618034f;
            phase[i] = ph - std::floor (ph);
        }
    }

    void process (int wave, float freq, float pw, float sr, float& l, float& r)
    {
        l = r = 0.0f;
        for (int i = 0; i < voices; ++i)
        {
            const float dt = std::min (freq * ratio[i] / sr, 0.45f);
            const float v  = oscSample (wave, phase[i], dt, pw);
            phase[i] += dt;
            if (phase[i] >= 1.0f) phase[i] -= 1.0f;
            l += v * gainL[i];
            r += v * gainR[i];
        }
        l *= norm;
        r *= norm;
    }
};

//==============================================================================
// Filtri zero-delay-feedback
struct SVF
{
    float ic1 = 0, ic2 = 0;
    void reset() { ic1 = ic2 = 0; }
    void process (float x, float g, float k, float& lp, float& bp, float& hp)
    {
        const float a1 = 1.0f / (1.0f + g * (g + k));
        const float a2 = g * a1;
        const float a3 = g * a2;
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        lp = v2; bp = v1; hp = x - k * v1 - v2;
    }
};

// Ladder 4 poli (stile Moog/Sylenth) con saturazione nel loop di feedback
struct Ladder
{
    float s[4] {};
    void reset() { s[0] = s[1] = s[2] = s[3] = 0; }
    float process (float x, float g, float k)
    {
        const float G  = g / (1.0f + g);
        const float G2 = G * G, G3 = G2 * G, G4 = G3 * G;
        const float S  = (G3 * s[0] + G2 * s[1] + G * s[2] + s[3]) / (1.0f + g);
        const float y4est = (G4 * x + S) / (1.0f + k * G4);
        float u = fastTanh (x * (1.0f + 0.7f * k) - k * y4est);
        for (int i = 0; i < 4; ++i)
        {
            const float v = (u - s[i]) * G;
            const float y = v + s[i];
            s[i] = y + v;
            u = y;
        }
        return u;
    }
};

//==============================================================================
// ADSR esponenziale (decay "punchy")
struct ADSR
{
    enum Stage { Idle, Att, Dec, Sus, Rel };
    Stage st = Idle;
    float v = 0, sr = 48000;
    float aC = 0, aB = 0, dC = 0, dB = 0, rC = 0, rB = 0, sus = 0;

    static float coef (float ms, float ratio, float sr)
    {
        const float n = ms * 0.001f * sr;
        return n < 1.0f ? 0.0f : std::exp (-std::log ((1.0f + ratio) / ratio) / n);
    }

    void set (float aMs, float dMs, float s, float rMs)
    {
        const float ra = 0.3f, rd = 0.0005f;
        aC = coef (aMs, ra, sr); aB = (1.0f + ra) * (1.0f - aC);
        dC = coef (dMs, rd, sr); dB = (s - rd) * (1.0f - dC);
        rC = coef (rMs, rd, sr); rB = -rd * (1.0f - rC);
        sus = s;
    }
    void on()  { st = Att; }
    void off() { if (st != Idle) st = Rel; }
    void kill() { st = Idle; v = 0; }
    bool idle() const { return st == Idle; }

    float next()
    {
        switch (st)
        {
            case Idle: break;
            case Att:  v = aB + v * aC; if (v >= 1.0f || aC == 0.0f) { v = 1.0f; st = Dec; } break;
            case Dec:  v = dB + v * dC; if (v <= sus  || dC == 0.0f) { v = sus;  st = Sus; } break;
            case Sus:  v = sus; break;
            case Rel:  v = rB + v * rC; if (v <= 0.0f || rC == 0.0f) { v = 0.0f; st = Idle; } break;
        }
        return v;
    }
};

//==============================================================================
// Corda Karplus-Strong in stile VB-1 (Pick position, Pickup position, Damper, Wave)
struct KarplusString
{
    static constexpr int kSize = 32768, kMask = kSize - 1;
    float buf[kSize] {};
    float scratch[kSize] {};
    int   w  = 0;
    float lp = 0.0f;

    void clear() { std::fill (buf, buf + kSize, 0.0f); lp = 0; w = 0; }

    float read (float delay) const
    {
        const float pos = (float) w - delay + (float) kSize;
        const int   i   = (int) pos;
        const float f   = pos - (float) i;
        const float xm1 = buf[(i - 1) & kMask], x0 = buf[i & kMask], x1 = buf[(i + 1) & kMask], x2 = buf[(i + 2) & kMask];
        const float c  = (x1 - xm1) * 0.5f;
        const float v  = x0 - x1;
        const float wv = c + v;
        const float a  = wv + v + (x2 - x0) * 0.5f;
        const float b  = wv + a;
        return (((a * f) - b) * f + c) * f + x0;
    }

    // forma iniziale della corda: triangolo con apice nel punto di plettrata
    void pluck (float period, float pickFrac, float bright, Rng& rng)
    {
        const int   N    = std::clamp ((int) std::lround (period), 4, kSize / 2 - 4);
        const float apex = std::max (1.0f, pickFrac * (float) N);
        const float rest = std::max (1.0f, (float) N - apex);
        for (int i = 0; i < N; ++i)
        {
            const float x = (float) i;
            scratch[i] = (x < apex ? x / apex : ((float) N - x) / rest) + bright * 0.12f * rng.bipolar();
        }
        // WAVE: da rotondo (quasi sinusoide) a brillante (quasi dente di sega)
        const float harm  = 1.0f + bright * bright * 80.0f;
        const float alpha = 1.0f - std::exp (-kTwoPi * harm / (float) N);
        for (int pass = 0; pass < 2; ++pass)
        {
            float y = scratch[N - 1];
            for (int i = 0; i < 2 * N; ++i)
            {
                const int k = i % N;
                y += alpha * (scratch[k] - y);
                if (i >= N) scratch[k] = y;
            }
        }
        float mean = 0.0f;
        for (int i = 0; i < N; ++i) mean += scratch[i];
        mean /= (float) N;
        float peak = 1.0e-6f;
        for (int i = 0; i < N; ++i) { scratch[i] -= mean; peak = std::max (peak, std::fabs (scratch[i])); }
        const float g = 0.9f / peak;
        for (int i = 0; i < 2 * N; ++i)
            buf[(w - 2 * N + i + kSize) & kMask] = scratch[i % N] * g;
        lp = 0.0f;
    }

    float process (float delay, float loopGain, float damp, float pickupDelay)
    {
        delay = clampf (delay, 3.0f, (float) kSize * 0.45f);
        const float y = read (delay);
        lp = y + damp * (lp - y);
        buf[w] = lp * loopGain;
        const float tap = read (delay + pickupDelay);
        w = (w + 1) & kMask;
        return y - tap;  // comb del pickup
    }
};

//==============================================================================
struct EngineParams
{
    float volumeDb = -6, glideMs = 0; bool legato = false, retrig = true; float velSens = 0.3f, width = 0.3f;
    float vbLevel = 0.85f; int vbOct = 0; float vbWave = 0.5f, vbPick = 0.25f, vbPickup = 0.3f, vbDamper = 0.5f;
    struct Osc { int wave = 0, oct = 0, semi = 0; float fine = 0, pw = 0.5f; int voices = 1; float detune = 0.2f, level = 0; };
    Osc oscA, oscB;
    int subWave = 0, subOct = -1; float subLevel = 0.3f; bool subThru = false;
    float noise = 0;
    int fType = 0; float cutoff = 8000, reso = 0.1f, fDrive = 0.1f, fEnv = 0, fKey = 0.5f, fVel = 0.2f;
    float fltA = 0.5f, fltD = 200, fltS = 0, fltR = 60;
    float ampA = 0.3f, ampD = 400, ampS = 1, ampR = 30;
    float pitchAmt = 0, pitchDec = 20;
    int lfoWave = 0; float lfoRate = 2; bool lfoSync = true; int lfoDiv = 6; float lfoCut = 0, lfoPitch = 0; bool lfoRetrig = false;
    int drvType = 0; float drvDb = 0, drvMix = 1;
    double bpm = 120.0, ppq = 0.0; bool playing = false;
};

class Engine
{
public:
    std::atomic<float> displayFreq { 0.0f };

    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;
        ampEnv.sr = fltEnv.sr = sr;
        ampEnv.kill(); fltEnv.kill();
        for (auto& s : strings) s.clear();
        strGain[0] = strGain[1] = 0.0f;
        ladL.reset(); ladR.reset(); svfL.reset(); svfR.reset();
        dcR      = 1.0f - kTwoPi * 5.0f / sr;
        smoothC  = onePoleCoef (8.0f, sr);
        fadeStep = 1.0f / (0.004f * sr);
        heldCount = 0;
        firstBlock = true;
        dcXL = dcYL = dcXR = dcYR = 0;
    }

    void setParams (const EngineParams& np)
    {
        p = np;
        ampEnv.set (p.ampA, p.ampD, p.ampS, p.ampR);
        fltEnv.set (p.fltA, p.fltD, p.fltS, p.fltR);
        oscA.configure (p.oscA.voices, p.oscA.detune, p.width);
        oscB.configure (p.oscB.voices, p.oscB.detune, p.width);
        glideC    = p.glideMs > 0.5f ? onePoleCoef (p.glideMs / 3.0f, sr) : 0.0f;
        pitchDecC = std::exp (std::log (0.01f) / std::max (1.0f, p.pitchDec * 0.001f * sr));

        const float beats = kLfoDivBeats[std::clamp (p.lfoDiv, 0, kNumLfoDivs - 1)];
        lfoInc = (p.lfoSync ? (float) (p.bpm / 60.0) / beats : p.lfoRate) / sr;
        if (p.lfoSync && p.playing && ! p.lfoRetrig)
        {
            const double ph = p.ppq / (double) beats;
            lfoPhase = (float) (ph - std::floor (ph));
        }

        cutTarget  = std::log2 (clampf (p.cutoff, 20.0f, 20000.0f));
        volTarget  = dbToGain (p.volumeDb);
        drvGain    = dbToGain (p.drvDb);
        fDriveGain = 1.0f + p.fDrive * 5.0f;
        fDriveNorm = 1.0f / fastTanh (fDriveGain);
        if (firstBlock) { cutS = cutTarget; volS = volTarget; firstBlock = false; }
    }

    void setBend (float semis) { bend = semis; }

    void noteOn (int note, float vel)
    {
        const bool wasHeld = heldCount > 0;
        removeHeld (note);
        if (heldCount < kMaxHeld) held[heldCount++] = note;
        targetNote = (float) note;
        const bool legatoMove = wasHeld && p.legato;
        const bool doGlide    = p.glideMs > 0.5f && (p.legato ? wasHeld : hasPlayed);
        if (! doGlide) curNote = targetNote;
        hasPlayed = true;
        if (! legatoMove) trigger (vel);
    }

    void noteOff (int note)
    {
        removeHeld (note);
        if (heldCount == 0) { ampEnv.off(); fltEnv.off(); return; }
        const float newTarget = (float) held[heldCount - 1];
        if (newTarget != targetNote)
        {
            targetNote = newTarget;
            if (p.glideMs <= 0.5f) curNote = targetNote;
            if (! p.legato) trigger (velocity);
        }
    }

    void allNotesOff() { heldCount = 0; ampEnv.off(); fltEnv.off(); }

    void render (float* outL, float* outR, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            cutS    = cutTarget + (cutS - cutTarget) * smoothC;
            volS    = volTarget + (volS - volTarget) * smoothC;
            curNote = targetNote + (curNote - targetNote) * glideC;
            const float penv = pitchEnv;
            pitchEnv *= pitchDecC;
            const float lfo  = lfoTick();
            const float aEnv = ampEnv.next();
            const float fEnv = fltEnv.next();

            if (ampEnv.idle())
            {
                outL[i] = outR[i] = 0.0f;
                dcXL = dcYL = dcXR = dcYR = 0.0f;
                continue;
            }

            const float basePitch = curNote + bend;
            const float pitch     = basePitch + p.pitchAmt * penv + lfo * p.lfoPitch;

            float l = 0.0f, r = 0.0f;
            if (p.oscA.level > 1.0e-4f)
            {
                float al, ar;
                oscA.process (p.oscA.wave, mtof (pitch + oscOffset (p.oscA)), p.oscA.pw, sr, al, ar);
                l += al * p.oscA.level; r += ar * p.oscA.level;
            }
            if (p.oscB.level > 1.0e-4f)
            {
                float bl, br;
                oscB.process (p.oscB.wave, mtof (pitch + oscOffset (p.oscB)), p.oscB.pw, sr, bl, br);
                l += bl * p.oscB.level; r += br * p.oscB.level;
            }
            {
                const float period = sr / mtof (pitch + (float) p.vbOct * 12.0f);
                const float vb = processStrings (period) * p.vbLevel;
                l += vb; r += vb;
            }
            if (p.noise > 1.0e-4f)
            {
                const float nz = rng.bipolar() * p.noise;
                l += nz; r += nz;
            }

            float sub = 0.0f;
            if (p.subLevel > 1.0e-4f)
            {
                static const int subMap[4] = { kSine, kTri, kSquare, kSaw };
                const float dt = std::min (mtof (pitch + (float) p.subOct * 12.0f) / sr, 0.45f);
                sub = oscSample (subMap[std::clamp (p.subWave, 0, 3)], subPhase, dt, 0.5f) * p.subLevel;
                subPhase += dt;
                if (subPhase >= 1.0f) subPhase -= 1.0f;
            }
            if (p.subThru) { l += sub; r += sub; }

            // --- filtro
            const float velF = 1.0f - p.fVel * (1.0f - velocity);
            const float oct  = cutS + p.fEnv * 7.0f * fEnv * velF
                             + p.fKey * (basePitch - 60.0f) / 12.0f
                             + lfo * p.lfoCut * 4.0f;
            const float fc = clampf (std::exp2 (oct), 16.0f, 0.45f * sr);
            const float g  = std::tan (kPi * fc / sr);
            const float xl = fastTanh (l * fDriveGain) * fDriveNorm;
            const float xr = fastTanh (r * fDriveGain) * fDriveNorm;
            float yl, yr;
            if (p.fType == 0)
            {
                const float k = p.reso * 4.1f;
                yl = ladL.process (xl, g, k);
                yr = ladR.process (xr, g, k);
            }
            else
            {
                const float k = 2.0f - 1.9f * p.reso;
                float lpL, bpL, hpL, lpR, bpR, hpR;
                svfL.process (xl, g, k, lpL, bpL, hpL);
                svfR.process (xr, g, k, lpR, bpR, hpR);
                if (p.fType == 1)      { yl = lpL; yr = lpR; }
                else if (p.fType == 2) { yl = bpL * (k + 0.15f); yr = bpR * (k + 0.15f); }
                else                   { yl = hpL; yr = hpR; }
            }

            // --- drive
            if (p.drvDb > 0.05f && p.drvMix > 0.001f)
            {
                yl += (shape (p.drvType, yl * drvGain) * 0.85f - yl) * p.drvMix;
                yr += (shape (p.drvType, yr * drvGain) * 0.85f - yr) * p.drvMix;
            }
            if (! p.subThru) { yl += sub; yr += sub; }

            const float amp = aEnv * (1.0f - p.velSens * (1.0f - velocity)) * volS;
            yl *= amp; yr *= amp;

            const float dl = yl - dcXL + dcR * dcYL; dcXL = yl; dcYL = dl;
            const float dr = yr - dcXR + dcR * dcYR; dcXR = yr; dcYR = dr;
            outL[i] = clampf (dl, -4.0f, 4.0f);
            outR[i] = clampf (dr, -4.0f, 4.0f);
        }
        displayFreq.store (ampEnv.idle() ? 0.0f : mtof (curNote + bend));
    }

private:
    static constexpr int kMaxHeld = 16;

    static float oscOffset (const EngineParams::Osc& o) { return (float) o.oct * 12.0f + (float) o.semi + o.fine * 0.01f; }

    static float shape (int type, float x)
    {
        switch (type)
        {
            case 1:  return clampf (x, -1.0f, 1.0f);                       // Hard
            case 2:  return std::sin (x);                                  // Fold
            case 3:  return fastTanh (x + 0.35f) - fastTanh (0.35f);       // Asym (armoniche pari)
            default: return fastTanh (x);                                  // Soft
        }
    }

    void removeHeld (int note)
    {
        int j = 0;
        for (int i = 0; i < heldCount; ++i)
            if (held[i] != note) held[j++] = held[i];
        heldCount = j;
    }

    float pickFrac() const { return 0.02f + 0.48f * p.vbPick; }

    void trigger (float vel)
    {
        velocity = vel;
        ampEnv.on();
        fltEnv.on();
        pitchEnv = 1.0f;
        if (p.retrig) { oscA.retrigger(); oscB.retrigger(); subPhase = 0.0f; }
        if (p.lfoRetrig) { lfoPhase = 0.0f; shValue = rng.bipolar(); }

        const int nxt = 1 - activeStr;
        const float startPitch = curNote + bend + (float) p.vbOct * 12.0f + p.pitchAmt;
        strings[nxt].pluck (sr / mtof (startPitch), pickFrac(), p.vbWave, rng);
        strGain[nxt] = 1.0f;
        activeStr = nxt;
    }

    float processStrings (float period)
    {
        const float d        = p.vbDamper;
        const float damp     = 0.05f + 0.6f * d;
        const float t60      = 5.0f * std::pow (0.012f, d);
        const float loopGain = std::pow (10.0f, -3.0f * period / (t60 * sr));
        const float delay    = period - damp / (1.0f - damp);
        const float pf       = 0.03f + 0.47f * p.vbPickup;
        const float makeup   = 1.0f / std::max (0.3f, 2.0f * std::sin (kPi * pf));
        float out = 0.0f;
        for (int s = 0; s < 2; ++s)
        {
            if (strGain[s] <= 0.0f) continue;
            out += strings[s].process (delay, loopGain, damp, pf * delay) * strGain[s];
            if (s != activeStr) strGain[s] = std::max (0.0f, strGain[s] - fadeStep);
        }
        return out * makeup;
    }

    float lfoTick()
    {
        float v;
        switch (p.lfoWave)
        {
            case 1:  v = 1.0f - 4.0f * std::fabs (lfoPhase - 0.5f); break;
            case 2:  v = 1.0f - 2.0f * lfoPhase; break;
            case 3:  v = lfoPhase < 0.5f ? 1.0f : -1.0f; break;
            case 4:  v = shValue; break;
            default: v = std::sin (kTwoPi * lfoPhase); break;
        }
        lfoPhase += lfoInc;
        if (lfoPhase >= 1.0f) { lfoPhase -= std::floor (lfoPhase); shValue = rng.bipolar(); }
        return v;
    }

    EngineParams p;
    float sr = 48000.0f;
    ADSR ampEnv, fltEnv;
    UnisonOsc oscA, oscB;
    KarplusString strings[2];
    float strGain[2] {};
    int activeStr = 0;
    float fadeStep = 0.005f;
    Ladder ladL, ladR;
    SVF svfL, svfR;
    Rng rng;

    int held[kMaxHeld] {};
    int heldCount = 0;
    bool hasPlayed = false, firstBlock = true;
    float targetNote = 40.0f, curNote = 40.0f, bend = 0.0f, velocity = 1.0f;
    float glideC = 0.0f, pitchEnv = 0.0f, pitchDecC = 0.0f;
    float subPhase = 0.0f;
    float lfoPhase = 0.0f, lfoInc = 0.0f, shValue = 0.0f;
    float cutTarget = 13.0f, cutS = 13.0f, volTarget = 0.5f, volS = 0.5f;
    float smoothC = 0.0f, drvGain = 1.0f, fDriveGain = 1.0f, fDriveNorm = 1.0f;
    float dcR = 0.999f, dcXL = 0, dcYL = 0, dcXR = 0, dcYR = 0;
};
} // namespace psy
