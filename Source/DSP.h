#pragma once
#include <cmath>
#include <algorithm>
#include <cstdint>

namespace psy
{
constexpr float kPi    = 3.14159265358979f;
constexpr float kTwoPi = 6.28318530717959f;

//==============================================================================
// Roll patterns: '-' = rest (kick slot), 'x' = note, 'o' = note +1 octave
struct Pattern { const char* name; int stepsPerBeat; int length; const char* steps; };

inline const Pattern kPatterns[] = {
    { "Full-On  -xxx",        4, 16, "-xxx-xxx-xxx-xxx" },
    { "Prog Offbeat  --x-",   4, 16, "--x---x---x---x-" },
    { "Gallop  -xx-",         4, 16, "-xx--xx--xx--xx-" },
    { "Straight 16th  xxxx",  4, 16, "xxxxxxxxxxxxxxxx" },
    { "Octave Jump  -xxo",    4, 16, "-xxo-xxo-xxo-xxo" },
    { "Triplet  -xx",         3, 12, "-xx-xx-xx-xx" },
    { "Fill Bar  -xxx..-xox", 4, 16, "-xxx-xxx-xxx-xox" },
    { "Bounce  -xox",         4, 16, "-xox-xox-xox-xox" },
};
constexpr int kNumPatterns = (int) (sizeof (kPatterns) / sizeof (kPatterns[0]));

//==============================================================================
inline float warpPhase (float p, float warp)
{
    const float b = 0.5f - 0.47f * warp;               // bend point
    return p < b ? 0.5f * p / b : 0.5f + 0.5f * (p - b) / (1.0f - b);
}

inline float basicWave (int k, float p)
{
    switch (k)
    {
        case 0:  return std::sin (kTwoPi * p);                                   // sine
        case 1:  return (2.0f / kPi) * std::asin (std::sin (kTwoPi * p));        // triangle
        case 2:  { float q = p + 0.5f; q -= std::floor (q); return 2.0f * q - 1.0f; } // saw
        default: return p < 0.5f ? 1.0f : -1.0f;                                 // square
    }
}

// shape 0..1 morphs sine -> triangle -> saw -> square (wavetable-style position)
inline float morphWave (float phase, float shape, float warp)
{
    const float p   = warpPhase (phase, warp);
    const float pos = std::clamp (shape, 0.0f, 1.0f) * 3.0f;
    const int   i   = std::min ((int) pos, 2);
    const float f   = pos - (float) i;
    return basicWave (i, p) * (1.0f - f) + basicWave (i + 1, p) * f;
}

//==============================================================================
struct Envelope
{
    enum Stage { Idle, Attack, Decay, Sustain, Release };
    Stage stage = Idle;
    float level = 0.0f, sus = 0.0f, aInc = 1.0f, dCoef = 0.0f, rCoef = 0.0f;
    double sr = 44100.0;

    void setSampleRate (double s) { sr = s; }
    float coef (float sec) const { return std::exp (-4.6f / std::max (1.0f, (float) (sec * sr))); }

    void set (float aSec, float dSec, float s, float rSec)
    {
        aInc  = 1.0f / std::max (1.0f, (float) (aSec * sr));
        dCoef = coef (dSec);
        sus   = s;
        rCoef = coef (rSec);
    }
    void noteOn()  { stage = Attack; }
    void noteOff() { if (stage != Idle) stage = Release; }
    bool isActive() const { return stage != Idle; }

    float next()
    {
        switch (stage)
        {
            case Attack:  level += aInc; if (level >= 1.0f) { level = 1.0f; stage = Decay; } break;
            case Decay:   level = sus + (level - sus) * dCoef; if (level - sus < 1.0e-4f) { level = sus; stage = Sustain; } break;
            case Sustain: level = sus; break;
            case Release: level *= rCoef; if (level < 1.0e-5f) { level = 0.0f; stage = Idle; } break;
            default: break;
        }
        return level;
    }
};

//==============================================================================
// 4-pole zero-delay-feedback ladder low-pass with input saturation
struct Ladder
{
    float s[4] {};
    double sr = 44100.0;

    void reset() { for (auto& v : s) v = 0.0f; }

    float process (float x, float cutoff, float res)
    {
        const float fc = std::clamp (cutoff, 10.0f, (float) (sr * 0.45));
        const float g  = std::tan (kPi * fc / (float) sr);
        const float G  = g / (1.0f + g);
        const float beta = 1.0f / (1.0f + g);
        const float k  = res * 3.95f;
        const float G2 = G * G, G3 = G2 * G, G4 = G3 * G;
        const float S  = beta * (G3 * s[0] + G2 * s[1] + G * s[2] + s[3]);
        const float y4 = (G4 * x + S) / (1.0f + k * G4);
        float u = std::tanh (x - k * y4);

        for (int i = 0; i < 4; ++i)
        {
            const float v = (u - s[i]) * G;
            const float y = v + s[i];
            s[i] = y + v;
            u = y;
        }
        return u * (1.0f + k * 0.35f);  // keep level when resonance is up
    }
};

//==============================================================================
// 2-pole state-variable high-pass (output low cut)
struct HighPass
{
    float ic1 = 0.0f, ic2 = 0.0f;
    float process (float x, float cutoff, double sr)
    {
        const float g = std::tan (kPi * cutoff / (float) sr);
        const float k = 1.4142f;
        const float a1 = 1.0f / (1.0f + g * (g + k));
        const float a2 = g * a1;
        const float a3 = g * a2;
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        return x - k * v1 - v2;
    }
};

//==============================================================================
inline float distort (float x, int type)
{
    switch (type)
    {
        case 0:  return std::tanh (x);                                  // soft
        case 1:  return std::clamp (x, -1.0f, 1.0f);                    // hard
        case 2:  return std::sin (x * 1.5707963f);                      // wavefold
        default: return x >= 0.0f ? std::tanh (x) : std::tanh (0.6f * x) / 0.6f * 0.7f; // tube (asymmetric)
    }
}

//==============================================================================
struct VoiceParams
{
    float shape = 0.67f, warp = 0.0f;
    float pitchOffset = 0.0f;            // octave*12 + semi
    float oscLevel = 0.8f, sub = 0.3f, click = 0.15f;
    float pitchAmt = 12.0f, pitchDecaySec = 0.008f;
    float cutoff = 180.0f, reso = 0.25f, envAmt = 0.55f, filterDrive = 0.2f, keyTrack = 0.5f;
    int   distType = 0; float driveGain = 2.0f, distMix = 1.0f;
    float glideSec = 0.0f;
};

struct Voice
{
    double sr = 176400.0;                 // oversampled rate
    VoiceParams p;
    Envelope amp, fenv;
    Ladder filter;
    float phase = 0.0f, subPhase = 0.0f;
    float curNote = 36.0f, targetNote = 36.0f;
    float pitchEnv = 0.0f, pitchCoef = 0.0f, clickEnv = 0.0f, clickCoef = 0.0f, glideCoef = 1.0f;
    float cutoffSmoothed = 180.0f, cutoffCoef = 0.0f;
    uint32_t rng = 22222u;

    void prepare (double oversampledRate)
    {
        sr = oversampledRate;
        amp.setSampleRate (sr);
        fenv.setSampleRate (sr);
        filter.sr = sr;
        filter.reset();
        clickCoef  = std::exp (-1.0f / (float) (0.0015 * sr));
        cutoffCoef = std::exp (-1.0f / (float) (0.005 * sr));
    }

    void setParams (const VoiceParams& np)
    {
        p = np;
        pitchCoef = std::exp (-4.6f / std::max (1.0f, (float) (p.pitchDecaySec * sr)));
        glideCoef = p.glideSec <= 0.0005f ? 1.0f : 1.0f - std::exp (-1.0f / (float) (p.glideSec * sr));
    }

    void trigger (int note, bool resetPhase)
    {
        targetNote = (float) note;
        if (glideCoef >= 1.0f || ! amp.isActive()) curNote = targetNote;
        if (resetPhase) { phase = 0.0f; subPhase = 0.0f; }
        pitchEnv = 1.0f;
        clickEnv = 1.0f;
        amp.noteOn();
        fenv.noteOn();
    }

    void glideTo (int note) { targetNote = (float) note; }
    void release() { amp.noteOff(); fenv.noteOff(); }
    bool isActive() const { return amp.isActive(); }

    float noise()
    {
        rng = rng * 1664525u + 1013904223u;
        return (float) (rng >> 8) * (2.0f / 16777216.0f) - 1.0f;
    }

    float render()
    {
        if (! amp.isActive()) { filter.process (0.0f, cutoffSmoothed, p.reso); return 0.0f; }

        curNote += (targetNote - curNote) * glideCoef;
        pitchEnv *= pitchCoef;
        clickEnv *= clickCoef;

        const float note = curNote + p.pitchOffset + p.pitchAmt * pitchEnv;
        const float freq = 440.0f * std::exp2 ((note - 69.0f) / 12.0f);
        const float inc  = std::min (freq / (float) sr, 0.49f);

        phase += inc;          if (phase >= 1.0f) phase -= 1.0f;
        subPhase += inc * 0.5f; if (subPhase >= 1.0f) subPhase -= 1.0f;

        float x = morphWave (phase, p.shape, p.warp) * p.oscLevel
                + std::sin (kTwoPi * subPhase) * p.sub
                + noise() * clickEnv * p.click * 1.5f;

        // filter
        const float fe = fenv.next();
        cutoffSmoothed = p.cutoff + (cutoffSmoothed - p.cutoff) * cutoffCoef;
        const float kt = p.keyTrack * (curNote + p.pitchOffset - 48.0f) / 12.0f;
        const float cutoff = cutoffSmoothed * std::exp2 (p.envAmt * 8.0f * fe + kt);
        const float pre = 1.0f + p.filterDrive * 3.0f;
        float y = filter.process (x * pre * 0.5f, cutoff, p.reso) / (0.5f + p.filterDrive * 0.6f);

        // distortion
        const float d = distort (y * p.driveGain, p.distType) / std::sqrt (p.driveGain);
        y = y + (d - y) * p.distMix;

        return y * amp.next();
    }
};

} // namespace psy
