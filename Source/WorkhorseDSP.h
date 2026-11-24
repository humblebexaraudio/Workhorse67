// Workhorse 67 — variable-mu limiter core (Humble Bexar Audio)
//
// Plain C++ (no JUCE dependency) so it can be unit tested on its own.
//
// Signal flow per channel (runs at the oversampled rate):
//
//   input gain -> input transformer (LF saturation)
//     -> variable-mu gain cell  <--- feedback side-chain (full-wave rectifier,
//                                    attack / release RC network, DC bias)
//     -> gain-cell colour (push-pull: mostly 3rd harmonic, a little 2nd)
//   [Lat/Vert decode]
//   -> output stage (soft shoulder) -> HF roll-off -> DC block -> trim -> mix
//
// The side-chain is a FEEDBACK design: it listens to the gain cell's output,
// like the original hardware. The loop is solved implicitly every sample
// (Newton iteration on the cap-voltage equation), so it is a zero-delay loop
// that is unconditionally stable at any setting and sample rate.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace workhorse
{

enum class Character : int { Normal = 0, Optical, FET, Insane };
enum class AgcMode   : int { LeftRight = 0, LatVert };

constexpr int kNumTimeConstants = 6;
constexpr int kMaxSlowCaps      = 2;

//==============================================================================
// Tuning tables
//==============================================================================
struct SlowCap
{
    double chargeMs  = 0.0;   // 0 = unused
    double releaseMs = 0.0;
    double weight    = 1.0;   // the cap charges towards weight * fast cap
};

struct TimeConstant
{
    double attackMs;
    double releaseMs;
    std::array<SlowCap, kMaxSlowCaps> slow;
};

enum class Law { Exp, Power };

struct CharacterSpec
{
    Law    law;
    double K;              // gain-law steepness
    double power;          // exponent for Law::Power
    double knee;           // knee width (in units of the threshold voltage)
    double thresholdOffsetDb;
    double feedForward;    // extra feed-forward reduction (over-compression), 0 = off
    std::array<TimeConstant, kNumTimeConstants> tc;

    // Colour
    double inXfmr;         // input transformer LF saturation, 0..1
    double even;           // 2nd harmonic from push-pull imbalance
    double oddStatic;      // 3rd harmonic always present
    double oddGR;          // extra 3rd harmonic that grows with gain reduction
    double driveDb;        // drive into the output stage
    double hfCornerHz;     // output transformer / stage HF roll-off
};

// Normal: the variable-mu limiter. Time constants 1–6 follow the published
// figures for the original unit. 5 and 6 are program dependent: brief peaks
// recover on the fast network, sustained limiting charges the slow caps.
inline const CharacterSpec& characterSpec (Character c)
{
    static const CharacterSpec normal {
        Law::Exp, 1.25, 1.0, 0.55, 0.0, 0.0,
        {{ { 0.2,   300.0, {{ {}, {} }} },
           { 0.2,   800.0, {{ {}, {} }} },
           { 0.4,  2000.0, {{ {}, {} }} },
           { 0.8,  5000.0, {{ {}, {} }} },
           { 0.4,  2000.0, {{ { 600.0, 10000.0, 1.0 }, {} }} },
           { 0.4,   300.0, {{ { 400.0, 10000.0, 1.0 }, { 3000.0, 25000.0, 1.0 } }} } }},
        0.35, 0.010, 0.012, 0.060, 0.0, 40000.0 };

    // Optical: electro-optical cell. Slower attack, quick first release to
    // about half, then a slow tail that remembers how hard it has worked.
    static const CharacterSpec optical {
        Law::Power, 1.0, 2.0, 0.9, -2.0, 0.0,
        {{ {  5.0,  60.0, {{ {  300.0,   500.0, 0.60 }, {} }} },
           {  8.0,  60.0, {{ {  400.0,  1000.0, 0.60 }, {} }} },
           { 10.0,  80.0, {{ {  500.0,  2000.0, 0.65 }, {} }} },
           { 15.0, 100.0, {{ {  700.0,  4000.0, 0.70 }, {} }} },
           { 10.0,  60.0, {{ {  300.0,  1500.0, 0.60 }, { 3000.0,  8000.0, 0.40 } }} },
           { 20.0, 120.0, {{ {  500.0,  3000.0, 0.70 }, { 4000.0, 15000.0, 0.50 } }} } }},
        0.20, 0.040, 0.005, 0.012, 0.0, 30000.0 };

    // FET: very fast, firm ratio, harder knee, brighter and grittier.
    static const CharacterSpec fet {
        Law::Power, 1.0, 7.0, 0.12, 0.0, 0.0,
        {{ { 0.02,   50.0, {{ {}, {} }} },
           { 0.05,  100.0, {{ {}, {} }} },
           { 0.10,  200.0, {{ {}, {} }} },
           { 0.30,  400.0, {{ {}, {} }} },
           { 0.50,  700.0, {{ {}, {} }} },
           { 0.80, 1100.0, {{ {}, {} }} } }},
        0.15, 0.010, 0.030, 0.050, 0.0, 60000.0 };

    // Insane: everything at once. Steep law plus feed-forward over-compression
    // (loud peaks come out quieter than soft ones), hot drive, heavy colour.
    static const CharacterSpec insane {
        Law::Exp, 4.0, 1.0, 0.25, -6.0, 0.35,
        {{ { 0.02,   30.0, {{ {}, {} }} },
           { 0.02,   60.0, {{ {}, {} }} },
           { 0.02,  120.0, {{ {}, {} }} },
           { 0.02,  250.0, {{ {}, {} }} },
           { 0.02,  500.0, {{ {}, {} }} },
           { 0.02, 1000.0, {{ {}, {} }} } }},
        0.70, 0.060, 0.050, 0.150, 9.0, 25000.0 };

    switch (c)
    {
        case Character::Optical: return optical;
        case Character::FET:     return fet;
        case Character::Insane:  return insane;
        case Character::Normal:
        default:                 return normal;
    }
}

//==============================================================================
// Parameters (plain values as the user sees them)
//==============================================================================
struct Params
{
    double    inputDb[2]   { 0.0, 0.0 };    // -20 .. +20 dB
    double    threshold[2] { 5.0, 5.0 };    // 0 .. 10 (more = more limiting)
    double    bias[2]      { 5.0, 5.0 };    // DC threshold 0 .. 10
    int       timeConst[2] { 0, 0 };        // 0 .. 5  (shown as 1 .. 6)
    Character character    { Character::Normal };
    AgcMode   agc          { AgcMode::LeftRight };
    bool      link         { false };
    double    outputDb     { 0.0 };         // -24 .. +24 dB
    double    mix          { 1.0 };         // 0 .. 1
    bool      power        { true };
};

// Threshold knob -> level (dBFS at the gain cell) where limiting begins.
inline double thresholdDb (double knob, double bias, Character c)
{
    return 2.0 - 3.2 * knob + 0.6 * (5.0 - bias) + characterSpec (c).thresholdOffsetDb;
}

inline double dbToGain (double db) { return std::pow (10.0, db / 20.0); }
inline double gainToDb (double g)  { return 20.0 * std::log10 (std::max (g, 1.0e-12)); }

//==============================================================================
// Small helpers
//==============================================================================
struct OnePole
{
    double a = 0.0, z = 0.0;
    void setCutoff (double hz, double fs) { a = std::exp (-2.0 * 3.14159265358979323846 * hz / fs); }
    double lp (double x) { z = x + a * (z - x); return z; }
    void reset() { z = 0.0; }
};

struct DcBlock
{
    double r = 0.9995, x1 = 0.0, y1 = 0.0;
    void prepare (double fs) { r = std::exp (-2.0 * 3.14159265358979323846 * 5.0 / fs); }
    double process (double x) { const double y = x - x1 + r * y1; x1 = x; y1 = y; return y; }
    void reset() { x1 = y1 = 0.0; }
};

struct Smoother
{
    double cur = 0.0, target = 0.0, a = 0.0;
    void prepare (double fs, double ms) { a = std::exp (-1.0 / (0.001 * ms * fs)); }
    void snap (double v) { cur = target = v; }
    double next() { cur = target + a * (cur - target); return cur; }
};

inline double coeff (double ms, double fs)
{
    return 1.0 - std::exp (-1.0 / (std::max (ms, 1.0e-4) * 0.001 * fs));
}

// Output stage: linear up to the shoulder, then rounds off smoothly.
inline double shoulder (double y)
{
    constexpr double t = 0.8;
    const double a = std::abs (y);
    if (a <= t) return y;
    const double s = t + (1.0 - t) * std::tanh ((a - t) / (1.0 - t));
    return y < 0.0 ? -s : s;
}

//==============================================================================
// One side-chain + gain cell
//==============================================================================
class GainCell
{
public:
    void reset()
    {
        U = 0.0; E = 0.0;
        S.fill (0.0);
        gain = 1.0;
    }

    // Derived per-block settings
    struct Coeffs
    {
        Law    law = Law::Exp;
        double K = 1.0, power = 1.0, knee = 0.5, kneeOffset = 0.0;
        double invOn = 1.0;       // 1 / threshold amplitude
        double aAtt = 1.0, aRel = 0.0;
        std::array<double, kMaxSlowCaps> aCharge {}, aSlowRel {}, weight {};
        int    numSlow = 0;
        double feedForward = 0.0;
    };

    static Coeffs makeCoeffs (Character c, int tc, double thrKnob, double biasKnob, double fs)
    {
        const auto& spec = characterSpec (c);
        const auto& t    = spec.tc[(size_t) std::clamp (tc, 0, kNumTimeConstants - 1)];
        Coeffs k;
        const double biasScale = std::pow (2.0, (biasKnob - 5.0) / 5.0);
        k.law   = spec.law;
        k.K     = spec.K * biasScale;
        k.power = spec.power;
        k.knee  = spec.knee / biasScale;
        k.kneeOffset = 0.5 * (-1.0 + std::sqrt (1.0 + k.knee * k.knee));
        k.invOn = 1.0 / dbToGain (thresholdDb (thrKnob, biasKnob, c));
        k.aAtt  = coeff (t.attackMs, fs);
        k.aRel  = coeff (t.releaseMs, fs);
        k.numSlow = 0;
        for (const auto& s : t.slow)
        {
            if (s.chargeMs <= 0.0) continue;
            k.aCharge [(size_t) k.numSlow] = coeff (s.chargeMs, fs);
            k.aSlowRel[(size_t) k.numSlow] = coeff (s.releaseMs, fs);
            k.weight  [(size_t) k.numSlow] = s.weight;
            ++k.numSlow;
        }
        k.feedForward = spec.feedForward;
        return k;
    }

    // Gain law g(u) and dg/du, u = normalised cap voltage (1 = threshold).
    static inline void law (const Coeffs& k, double u, double& g, double& dg)
    {
        const double z  = u - 1.0;
        const double r  = std::sqrt (z * z + k.knee * k.knee);
        double kv       = 0.5 * (z + r) - k.kneeOffset;
        double dkv      = 0.5 * (1.0 + z / r);
        if (kv <= 0.0) { kv = 0.0; dkv = 0.0; }

        if (k.law == Law::Exp)
        {
            g  = std::exp (-k.K * kv);
            dg = -k.K * g * dkv;
        }
        else
        {
            const double base = 1.0 + k.K * kv;
            g  = std::pow (base, -k.power);
            dg = -k.power * k.K * g / base * dkv;
        }
    }

    // Returns the gain to apply to sample with magnitude ax (feedback solved).
    inline double process (const Coeffs& k, double ax)
    {
        // Feed-forward envelope (Insane only)
        double gff = 1.0;
        if (k.feedForward > 0.0)
        {
            const double e = ax * k.invOn;
            E += (e > E ? k.aAtt : k.aRel) * (e - E);
            if (E > 1.0) gff = std::pow (E, -k.feedForward);
        }

        double sMax = 0.0;
        for (int i = 0; i < k.numSlow; ++i) sMax = std::max (sMax, S[(size_t) i]);

        // Feed-forward reduction is applied after the cell, outside the loop,
        // so the feedback side-chain cannot cancel it.
        const double A = ax;
        double g0, dg0;
        law (k, std::max (U, sMax), g0, dg0);
        const double m0 = A * g0;

        if (m0 * k.invOn > U)
        {
            // Attack: cap charges towards the rectified output. Solve
            //   m = A * g( max(U + aAtt * (m/on - U), S) )
            const double ka = k.aAtt * k.invOn;
            const double Uat0 = U + k.aAtt * (m0 * k.invOn - U);
            double m;
            if (Uat0 <= sMax)
            {
                m = m0;                       // slow caps dominate: gain fixed
            }
            else
            {
                double lo = U / k.invOn, hi = m0;
                m = lo;
                for (int it = 0; it < 24; ++it)
                {
                    const double Un = U + ka * m - k.aAtt * U;
                    double g, dg;
                    double d;
                    if (Un < sMax) { law (k, sMax, g, dg); d = 1.0; }
                    else           { law (k, Un, g, dg);   d = 1.0 - A * dg * ka; }
                    const double h = m - A * g;
                    if (h > 0.0) hi = m; else lo = m;
                    double mn = m - h / d;
                    if (! (mn > lo && mn < hi)) mn = 0.5 * (lo + hi);
                    if (std::abs (mn - m) <= 1.0e-12 + 1.0e-10 * m) { m = mn; break; }
                    m = mn;
                }
            }
            U = U + k.aAtt * (m * k.invOn - U);
            gain = ((ax > 1.0e-20) ? m / ax : g0) * gff;
        }
        else
        {
            U -= k.aRel * U;
            double g, dg;
            law (k, std::max (U, sMax), g, dg);
            gain = g * gff;
        }

        // Program-dependent slow networks
        for (int i = 0; i < k.numSlow; ++i)
        {
            const double target = k.weight[(size_t) i] * U;
            double& s = S[(size_t) i];
            if (target > s) s += k.aCharge[(size_t) i] * (target - s);
            else            s -= k.aSlowRel[(size_t) i] * s;
        }
        return gain;
    }

    // Shared cap for linked operation
    double U = 0.0, E = 0.0;
    std::array<double, kMaxSlowCaps> S {};
    double gain = 1.0;
};

//==============================================================================
// Stereo processor
//==============================================================================
class Core
{
public:
    void prepare (double sampleRate)
    {
        fs = sampleRate;
        for (auto& s : inGain)  s.prepare (fs, 20.0);
        outGain.prepare (fs, 20.0);
        mixS.prepare (fs, 20.0);
        powerS.prepare (fs, 15.0);
        for (int c = 0; c < 2; ++c)
        {
            xfmrLP[c].setCutoff (70.0, fs);
            dc[c].prepare (fs);
        }
        dirty = true;
        reset();
    }

    void reset()
    {
        for (int c = 0; c < 2; ++c)
        {
            cell[c].reset(); xfmrLP[c].reset(); hf[c].reset(); dc[c].reset();
            grPeak[c] = 0.0;
        }
        for (int c = 0; c < 2; ++c) inGain[c].snap (dbToGain (p.inputDb[c]));
        outGain.snap (dbToGain (p.outputDb));
        mixS.snap (p.mix);
        powerS.snap (p.power ? 1.0 : 0.0);
    }

    void setParams (const Params& np)
    {
        const bool changed =
               np.threshold[0] != p.threshold[0] || np.threshold[1] != p.threshold[1]
            || np.bias[0] != p.bias[0] || np.bias[1] != p.bias[1]
            || np.timeConst[0] != p.timeConst[0] || np.timeConst[1] != p.timeConst[1]
            || np.character != p.character;
        p = np;
        dirty = dirty || changed;
        for (int c = 0; c < 2; ++c) inGain[c].target = dbToGain (p.inputDb[c]);
        outGain.target = dbToGain (p.outputDb);
        mixS.target    = std::clamp (p.mix, 0.0, 1.0);
        powerS.target  = p.power ? 1.0 : 0.0;
    }

    const Params& params() const { return p; }

    // Process in place. Both pointers must be valid (pass the same data
    // twice for mono, then use only L).
    template <typename Sample>
    void process (Sample* L, Sample* R, int n)
    {
        if (dirty) updateCoeffs();
        const auto& spec = characterSpec (p.character);
        const bool latVert = p.agc == AgcMode::LatVert;
        const double drive = dbToGain (spec.driveDb);
        const double driveComp = spec.driveDb > 0.0 ? 1.0 / dbToGain (spec.driveDb * 0.78) : 1.0;

        for (int i = 0; i < n; ++i)
        {
            const double dryL = (double) L[i], dryR = (double) R[i];
            double a = dryL, b = dryR;
            if (latVert) { const double m = 0.5 * (a + b), s = 0.5 * (a - b); a = m; b = s; }

            double ch[2] { a * inGain[0].next(), b * inGain[1].next() };

            // Input transformer: low frequencies saturate first
            for (int c = 0; c < 2; ++c)
            {
                const double lp = xfmrLP[c].lp (ch[c]);
                constexpr double kd = 1.6;
                ch[c] += spec.inXfmr * (std::tanh (lp * kd) / kd - lp);
            }

            // Gain cells (feedback side-chain)
            double g[2];
            if (p.link)
            {
                // Linked: sum the side-chains into one control voltage
                const double g0 = cell[0].process (coeffs[0], std::abs (ch[0]));
                const double g1 = cell[1].process (coeffs[1], std::abs (ch[1]));
                const double gl = std::min (g0, g1);
                const int lead = g0 <= g1 ? 0 : 1;
                cell[1 - lead].U = cell[lead].U;
                cell[1 - lead].S = cell[lead].S;
                cell[1 - lead].E = cell[lead].E;
                g[0] = g[1] = gl;
            }
            else
            {
                g[0] = cell[0].process (coeffs[0], std::abs (ch[0]));
                g[1] = cell[1].process (coeffs[1], std::abs (ch[1]));
            }

            for (int c = 0; c < 2; ++c)
            {
                double y = ch[c] * g[c];
                const double grDb = -gainToDb (g[c]);
                grPeak[c] = std::max (grPeak[c], grDb);
                // Push-pull colour: odd harmonics grow as the tubes are biased
                // further towards cut-off; a little 2nd from imbalance.
                const double grN = std::min (grDb / 20.0, 1.0);
                const double odd = spec.oddStatic + spec.oddGR * grN;
                const double yc = std::clamp (y, -1.5, 1.5);
                y = y - odd * yc * yc * yc + spec.even * (1.0 + grN) * yc * std::abs (yc);
                ch[c] = y;
            }

            if (latVert) { const double l = ch[0] + ch[1], r = ch[0] - ch[1]; ch[0] = l; ch[1] = r; }

            const double og = outGain.next(), mx = mixS.next(), pw = powerS.next();
            const double outs[2] { dryL, dryR };
            for (int c = 0; c < 2; ++c)
            {
                double y = ch[c];
                if (spec.driveDb > 0.0) y = std::tanh (y * drive) * driveComp;
                else                    y = shoulder (y);
                y = hf[c].lp (y);
                y = dc[c].process (y);
                const double wet = y * og;
                const double out = outs[c] + mx * (wet - outs[c]);
                ch[c] = outs[c] + pw * (out - outs[c]);
            }
            L[i] = (Sample) ch[0];
            R[i] = (Sample) ch[1];
        }
    }

    // Peak gain reduction (dB) since the last call, per channel.
    double takeGrPeak (int c) { const double v = grPeak[c]; grPeak[c] = 0.0; return v; }
    double currentGain (int c) const { return cell[c].gain; }

private:
    void updateCoeffs()
    {
        const auto& spec = characterSpec (p.character);
        for (int c = 0; c < 2; ++c)
        {
            coeffs[c] = GainCell::makeCoeffs (p.character, p.timeConst[c], p.threshold[c], p.bias[c], fs);
            hf[c].setCutoff (std::min (spec.hfCornerHz, 0.45 * fs), fs);
        }
        // a one-pole "matched" LP at fc: convert to a gentle roll-off
        dirty = false;
    }

    double fs = 96000.0;
    Params p;
    bool dirty = true;
    GainCell cell[2];
    GainCell::Coeffs coeffs[2];
    OnePole xfmrLP[2], hf[2];
    DcBlock dc[2];
    Smoother inGain[2], outGain, mixS, powerS;
    double grPeak[2] { 0.0, 0.0 };
};

} // namespace workhorse
