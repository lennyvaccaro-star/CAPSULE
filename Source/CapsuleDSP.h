#pragma once
// CAPSULE - moteur audio. Aucune latence : uniquement des filtres IIR (phase minimale)
// et des saturations sans memoire anti-aliasees par ADAA (aucun sur-echantillonnage).
// Volontairement independant de JUCE pour pouvoir etre teste seul.

#include "MicData.h"
#include <cmath>
#include <complex>
#include <algorithm>
#include <vector>

namespace capsule
{
constexpr double kPi = 3.14159265358979323846;
constexpr double kSpeedOfSound = 343.0;
constexpr double kReferenceDistance = 1.0;   // les courbes publiees sont mesurees ~1 m
constexpr double kSimpleTakeDistanceCm = 15.0; // mode SIMPLE : ta prise est supposee a 15 cm

enum Preamp { PreClean = 0, PreTube, PreBrit, PreUS, NumPreamps };

struct Settings
{
    int source = 0, target = 0, pattern = Cardioid;
    bool pro = false;
    float distCm = 15, yourCm = 15, micCm = 15;
    int preamp = PreClean;
    float drive = 0;      // 0..10
    float lowcutHz = 20;  // <= 21 : off
    float outDb = 0;
    bool b = false;       // A/B : false = A (CAPSULE), true = B (micro brut, meme volume)
};

// ------------------------------------------------------------------ biquads
struct Coeffs
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;

    std::complex<double> response (double freq, double fs) const
    {
        const double w = 2 * kPi * freq / fs;
        const std::complex<double> z1 = std::polar (1.0, -w), z2 = z1 * z1;
        return (b0 + b1 * z1 + b2 * z2) / (1.0 + a1 * z1 + a2 * z2);
    }
};

inline Coeffs normalise (double b0, double b1, double b2, double a0, double a1, double a2)
{
    return { b0 / a0, b1 / a0, b2 / a0, a1 / a0, a2 / a0 };
}

inline Coeffs makeBand (BandType t, double f, double gainDb, double q, double fs)
{
    f = std::min (f, fs * 0.45);
    const double A = std::pow (10.0, gainDb / 40.0);
    const double w0 = 2 * kPi * f / fs, cw = std::cos (w0), sw = std::sin (w0);
    const double alpha = sw / (2 * q);
    switch (t)
    {
        case BandType::Peak:
            return normalise (1 + alpha * A, -2 * cw, 1 - alpha * A, 1 + alpha / A, -2 * cw, 1 - alpha / A);
        case BandType::LowShelf:
        {
            const double s = 2 * std::sqrt (A) * alpha;
            return normalise (A * ((A + 1) - (A - 1) * cw + s), 2 * A * ((A - 1) - (A + 1) * cw), A * ((A + 1) - (A - 1) * cw - s),
                              (A + 1) + (A - 1) * cw + s, -2 * ((A - 1) + (A + 1) * cw), (A + 1) + (A - 1) * cw - s);
        }
        case BandType::HighShelf:
        default:
        {
            const double s = 2 * std::sqrt (A) * alpha;
            return normalise (A * ((A + 1) + (A - 1) * cw + s), -2 * A * ((A - 1) + (A + 1) * cw), A * ((A + 1) + (A - 1) * cw - s),
                              (A + 1) - (A - 1) * cw + s, 2 * ((A - 1) - (A + 1) * cw), (A + 1) - (A - 1) * cw - s);
        }
    }
}

inline Coeffs makeHighPass (double f, double q, double fs)
{
    const double w0 = 2 * kPi * f / fs, cw = std::cos (w0), alpha = std::sin (w0) / (2 * q);
    return normalise ((1 + cw) / 2, -(1 + cw), (1 + cw) / 2, 1 + alpha, -2 * cw, 1 - alpha);
}

// Premier ordre H(s) = (s + zero) / (s + pole), transformee bilineaire
inline Coeffs makeFirstOrder (double zero, double pole, double fs)
{
    const double K = 2 * fs;
    return normalise (K + zero, zero - K, 0, K + pole, pole - K, 0);
}

struct Biquad
{
    Coeffs c;
    double s1 = 0, s2 = 0;
    inline double process (double x)
    {
        const double y = c.b0 * x + s1;
        s1 = c.b1 * x - c.a1 * y + s2;
        s2 = c.b2 * x - c.a2 * y;
        return y;
    }
    void reset() { s1 = s2 = 0; }
};

// ------------------------------------------------------------------ chaine lineaire
constexpr int kMaxStages = 2 * kMaxBands + 3;

struct Chain
{
    Coeffs st[kMaxStages];
    int n = 0;
    double norm = 1;

    void add (const Coeffs& c) { if (n < kMaxStages) st[n++] = c; }

    double magnitude (double f, double fs) const
    {
        std::complex<double> h (1, 0);
        for (int i = 0; i < n; ++i) h *= st[i].response (f, fs);
        return std::abs (h);
    }
};

inline double patternGradient (int p) { return p == Omni ? 0.0 : (p == Figure8 ? 1.0 : 0.5); }

// Effet de proximite d'un micro a gradient de pression, relatif a la mesure a 1 m :
// H(s) = (s + g c / r) / (s + g c / r_ref)
inline double proxCorner (double g, double rMetres) { return g * kSpeedOfSound / std::max (0.01, rMetres); }

inline double voiceWeight (double f)
{
    return 1.0 / (1.0 + std::pow (150.0 / f, 4)) / (1.0 + std::pow (f / 5000.0, 2));
}

inline Chain designChain (const Settings& s, double fs)
{
    Chain c;
    const MicModel& src = kSources[std::clamp (s.source, 0, kNumSources - 1)];
    const MicModel& tgt = kTargets[std::clamp (s.target, 0, kNumTargets - 1)];

    // 1) on retire la couleur de ton micro (filtres exactement inverses : gain oppose)
    for (int i = 0; i < src.numBands; ++i)
        c.add (makeBand (src.bands[i].type, src.bands[i].freq, -src.bands[i].gainDb, src.bands[i].q, fs));

    // 2) on applique la couleur du micro cible
    for (int i = 0; i < tgt.numBands; ++i)
        c.add (makeBand (tgt.bands[i].type, tgt.bands[i].freq, tgt.bands[i].gainDb, tgt.bands[i].q, fs));

    // 3) proximite : on retire celle de ta prise, on ajoute celle du micro cible
    const double rSrc = (s.pro ? s.yourCm : kSimpleTakeDistanceCm) / 100.0;
    const double rTgt = (s.pro ? s.micCm : s.distCm) / 100.0;
    const double gSrc = patternGradient (Cardioid) * src.gradientScale;
    const double gTgt = patternGradient (effectivePattern (tgt, s.pattern)) * tgt.gradientScale;
    if (gSrc > 0) c.add (makeFirstOrder (proxCorner (gSrc, kReferenceDistance), proxCorner (gSrc, rSrc), fs));
    if (gTgt > 0) c.add (makeFirstOrder (proxCorner (gTgt, rTgt), proxCorner (gTgt, kReferenceDistance), fs));

    // 4) coupe-bas
    if (s.lowcutHz > 21.0f) c.add (makeHighPass (s.lowcutHz, 0.7071, fs));

    // Normalisation : meme volume percu quel que soit le micro choisi
    double num = 0, den = 0;
    for (int i = 0; i < 64; ++i)
    {
        const double f = 60.0 * std::pow (12000.0 / 60.0, i / 63.0);
        const double w = voiceWeight (f), m = c.magnitude (f, fs);
        num += w * m * m; den += w;
    }
    c.norm = 1.0 / std::sqrt (std::max (1e-9, num / den));
    return c;
}

// ------------------------------------------------------------------ saturations ADAA
// Anti-aliasing par antiderivee du premier ordre : pas de sur-echantillonnage, donc pas de latence.
struct ADAA
{
    double x1 = 0;
    template <typename F, typename AF>
    inline double process (double x, F f, AF af)
    {
        const double dx = x - x1;
        double y;
        if (std::abs (dx) < 1e-6) y = f (0.5 * (x + x1));
        else y = (af (x) - af (x1)) / dx;
        x1 = x;
        return y;
    }
    void reset() { x1 = 0; }
};

inline double logCosh (double x)
{
    const double a = std::abs (x);
    return a + std::log1p (std::exp (-2 * a)) - std::log (2.0);
}

// Lampe : courbe asymetrique (harmoniques paires)
struct TubeShaper
{
    double bias = 0.25;
    ADAA adaa;
    inline double process (double x)
    {
        const double tb = std::tanh (bias), b = bias;
        return adaa.process (x,
            [=] (double v) { return std::tanh (v + b) - tb; },
            [=] (double v) { return logCosh (v + b) - tb * v; });
    }
    double slope() const { const double t = std::tanh (bias); return 1 - t * t; }
};

struct TanhShaper
{
    ADAA adaa;
    inline double process (double x)
    {
        return adaa.process (x, [] (double v) { return std::tanh (v); }, [] (double v) { return logCosh (v); });
    }
};

// Ecretage plus franc (type preampli americain)
struct PunchShaper
{
    ADAA adaa;
    inline double process (double x)
    {
        return adaa.process (x,
            [] (double v) { return v / (1 + std::abs (v)); },
            [] (double v) { const double a = std::abs (v); return a - std::log1p (a); });
    }
};

struct DcBlocker
{
    double x1 = 0, y1 = 0, R = 0.9995;
    void prepare (double fs) { R = std::exp (-2 * kPi * 5.0 / fs); }
    inline double process (double x) { const double y = x - x1 + R * y1; x1 = x; y1 = y; return y; }
    void reset() { x1 = y1 = 0; }
};

// ------------------------------------------------------------------ un trajet complet (par canal)
struct ChannelPath
{
    Biquad lin[kMaxStages];
    int nLin = 0;
    TubeShaper micTube;          // couleur interne des micros a lampe
    DcBlocker micDc;
    TubeShaper preTube;
    TanhShaper preBrit;
    PunchShaper preUS;
    Biquad preEq[2], postEq[3];
    DcBlocker preDc;

    void reset()
    {
        for (auto& b : lin) b.reset();
        for (auto& b : preEq) b.reset();
        for (auto& b : postEq) b.reset();
        micTube.adaa.reset(); preTube.adaa.reset(); preBrit.adaa.reset(); preUS.adaa.reset();
        micDc.reset(); preDc.reset();
    }
};

class Engine
{
public:
    void prepare (double sampleRate, int numChannels)
    {
        fs = sampleRate;
        nch = std::max (1, numChannels);
        for (auto& p : paths) { p.assign (nch, ChannelPath{}); for (auto& c : p) { c.micDc.prepare (fs); c.preDc.prepare (fs); } }
        const Coeffs hp = makeHighPass (80, 0.7071, fs), sh = makeBand (BandType::HighShelf, 1500, 4, 0.7071, fs);
        mA.assign (nch, {}); mD.assign (nch, {});
        for (auto* v : { &mA, &mD }) for (auto& m : *v) { m.hp.c = hp; m.shelf.c = sh; }
        powCoef = 1 - std::exp (-1.0 / (0.4 * fs));
        matchCoef = 1 - std::exp (-1.0 / (0.3 * fs));
        gainCoef = 1 - std::exp (-1.0 / (0.02 * fs));
        abStep = 1.0 / (0.025 * fs);
        hasSettings = false; fading = false;
        powA = powD = 1e-9; matchGain = 1;
    }

    // Appele au debut de chaque bloc audio
    void setSettings (const Settings& s)
    {
        if (! hasSettings)
        {
            cur = s; hasSettings = true;
            abFade = s.b ? 1.0 : 0.0;
            outGain = dbToGain (s.outDb);
            active = 0; smoothed[0] = s; rebuild (0);
            normSm = chainNorm[0];
            return;
        }
        const bool discrete = s.source != cur.source || s.target != cur.target || s.pattern != cur.pattern
                           || s.pro != cur.pro || s.preamp != cur.preamp;
        cur = s;
        if (discrete)
        {
            // fondu de 40 ms entre l'ancien et le nouveau reglage : aucun clic
            const int next = 1 - active;
            Settings ns = cur;
            const Settings& live = smoothed[active];
            ns.distCm = live.distCm; ns.yourCm = live.yourCm; ns.micCm = live.micCm;
            ns.lowcutHz = live.lowcutHz; ns.drive = live.drive;
            smoothed[next] = ns;
            for (auto& c : paths[next]) c.reset();
            rebuild (next);
            fading = true; fadePos = 0; fadeFrom = active; active = next;
        }
    }

    // Courbe affichee (ce que CAPSULE change au son, normalisation comprise)
    static double displayMagnitude (const Settings& s, double sampleRate, double f)
    {
        const Chain c = designChain (s, sampleRate);
        return c.magnitude (f, sampleRate) * c.norm;
    }

    void process (float* const* ch, int numChannels, int numSamples)
    {
        if (! hasSettings) return;
        const int nc = std::min (numChannels, nch);
        constexpr int sub = 32;
        for (int start = 0; start < numSamples; start += sub)
        {
            const int n = std::min (sub, numSamples - start);
            advanceSmoothing (n);
            const double outTarget = dbToGain (cur.outDb), xfTarget = cur.b ? 1.0 : 0.0;
            for (int i = 0; i < n; ++i)
            {
                abFade += std::clamp (xfTarget - abFade, -abStep, abStep);
                outGain += (outTarget - outGain) * gainCoef;
                normSm += (chainNorm[active] - normSm) * gainCoef;

                double fNew = 1, fOld = 0;
                if (fading)
                {
                    fadePos = std::min (1.0, fadePos + 1.0 / (0.040 * fs));
                    fNew = std::sin (0.5 * kPi * fadePos); fOld = std::cos (0.5 * kPi * fadePos);
                }

                double sumA = 0, sumD = 0;
                for (int c = 0; c < nc; ++c)
                {
                    const double dry = ch[c][start + i];
                    double wet = runPath (paths[active][c], smoothed[active], dry) * normSm;
                    if (fading) wet = wet * fNew + runPath (paths[fadeFrom][c], smoothed[fadeFrom], dry) * chainNorm[fadeFrom] * fOld;

                    // mesure de volume (ponderee facon LUFS) pour l'A/B a volume egal
                    const double ma = mA[c].shelf.process (mA[c].hp.process (wet));
                    const double md = mD[c].shelf.process (mD[c].hp.process (dry));
                    sumA += ma * ma; sumD += md * md;

                    const double out = (1 - abFade) * wet + abFade * dry * matchGain;
                    ch[c][start + i] = (float) (out * outGain);
                }
                if (fading && fadePos >= 1.0) fading = false;

                // ~400 ms, gele pendant les silences
                const double lvl = sumD / nc;
                if (lvl > 1e-7)
                {
                    powA += (sumA / nc - powA) * powCoef;
                    powD += (lvl - powD) * powCoef;
                    const double target = std::clamp (std::sqrt (powA / std::max (1e-12, powD)), 0.0631, 15.85);
                    matchGain += (target - matchGain) * matchCoef;
                }
            }
        }
    }

    double getMatchGain() const { return matchGain; }

private:
    static double dbToGain (double db) { return std::pow (10.0, db / 20.0); }

    static inline double runPath (ChannelPath& p, const Settings& s, double x)
    {
        for (int k = 0; k < p.nLin; ++k) x = p.lin[k].process (x);

        if (kTargets[s.target].family == Tube)
        {
            // legere couleur interne du micro a lampe (+3 dB dans la lampe, compense)
            const double g = 1.41;
            x = p.micDc.process (p.micTube.process (x * g) / (g * p.micTube.slope()));
        }

        if (s.preamp != PreClean)
        {
            const double g = std::pow (10.0, (s.drive * 2.4) / 20.0);
            switch (s.preamp)
            {
                case PreTube:
                    x = p.preDc.process (p.preTube.process (x * g) / (g * p.preTube.slope()));
                    break;
                case PreBrit:
                case PreUS:
                    x = p.preEq[0].process (x);
                    x = (s.preamp == PreBrit ? p.preBrit.process (x * g) : p.preUS.process (x * g)) / g;
                    x = p.postEq[0].process (x);
                    x = p.postEq[1].process (x);
                    break;
                default: break;
            }
        }
        return x;
    }

    void advanceSmoothing (int n)
    {
        // lissage des reglages continus (distances, coupe-bas, drive), puis recalcul des filtres
        const double a = 1 - std::exp (-n / (0.05 * fs));
        Settings& s = smoothed[active];
        bool changed = false;
        auto glide = [&] (float& v, float target, bool logDomain)
        {
            if (std::abs (v - target) < 1e-3f * std::max (1.0f, std::abs (target))) { if (v != target) { v = target; changed = true; } return; }
            if (logDomain) v = (float) std::exp (std::log (v) + (std::log (target) - std::log (v)) * a);
            else v += (float) ((target - v) * a);
            changed = true;
        };
        glide (s.distCm, cur.distCm, true);
        glide (s.yourCm, cur.yourCm, true);
        glide (s.micCm, cur.micCm, true);
        glide (s.lowcutHz, cur.lowcutHz, true);
        glide (s.drive, cur.drive, false);
        if (changed) rebuild (active);
    }

    void rebuild (int idx)
    {
        const Settings& s = smoothed[idx];
        const Chain c = designChain (s, fs);
        chainNorm[idx] = c.norm;
        for (auto& chp : paths[idx])
        {
            chp.nLin = c.n;
            for (int k = 0; k < c.n; ++k) chp.lin[k].c = c.st[k];
            if (s.preamp == PreBrit)
            {
                // transfo : plus de saturation dans le grave, un peu d'air
                chp.preEq[0].c = makeBand (BandType::LowShelf, 110, 4, 0.7071, fs);
                chp.postEq[0].c = makeBand (BandType::LowShelf, 110, -4, 0.7071, fs);
                chp.postEq[1].c = makeBand (BandType::HighShelf, 14000, 0.8, 0.7071, fs);
            }
            else if (s.preamp == PreUS)
            {
                // punch : on pousse les mediums dans l'etage de saturation
                chp.preEq[0].c = makeBand (BandType::Peak, 1600, 3, 0.8, fs);
                chp.postEq[0].c = makeBand (BandType::Peak, 1600, -2, 0.8, fs);
                chp.postEq[1].c = makeBand (BandType::LowShelf, 80, 1, 0.7071, fs);
            }
        }
    }

    struct Meter { Biquad hp, shelf; };

    double fs = 48000;
    int nch = 2;
    std::vector<ChannelPath> paths[2];
    Settings smoothed[2];
    double chainNorm[2] { 1, 1 };
    int active = 0, fadeFrom = 1;
    bool fading = false, hasSettings = false;
    double fadePos = 1;
    Settings cur;
    std::vector<Meter> mA, mD;
    double powA = 1e-9, powD = 1e-9, matchGain = 1, abFade = 0, outGain = 1, normSm = 1;
    double powCoef = 0, matchCoef = 0, gainCoef = 0, abStep = 0;
};
} // namespace capsule
