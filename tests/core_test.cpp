// Workhorse 67 DSP tests. Build: cmake -B build-tests -DWORKHORSE_TESTS_ONLY=ON && cmake --build build-tests
#include "../Source/WorkhorseDSP.h"

#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>
#include <vector>

using namespace workhorse;

static int failures = 0;
static void check (bool ok, const std::string& what)
{
    std::printf ("  [%s] %s\n", ok ? "PASS" : "FAIL", what.c_str());
    if (! ok) ++failures;
}

static const char* charName (Character c)
{
    switch (c) { case Character::Normal: return "Normal"; case Character::Optical: return "Optical";
                 case Character::FET: return "FET"; default: return "Insane"; }
}

constexpr double kPi = 3.14159265358979323846;

// Runs a sine through a fresh core and returns steady-state output RMS (dB) over the tail.
static double sineOutDb (Params p, double levelDb, double fs = 96000.0, double hz = 1000.0, double secs = 1.5)
{
    Core core; core.setParams (p); core.prepare (fs); core.setParams (p);
    const int n = (int) (secs * fs);
    std::vector<double> L ((size_t) n), R ((size_t) n);
    const double a = dbToGain (levelDb) * std::sqrt (2.0); // RMS level
    for (int i = 0; i < n; ++i) L[(size_t) i] = R[(size_t) i] = a * std::sin (2.0 * kPi * hz * i / fs);
    core.process (L.data(), R.data(), n);
    double s = 0.0; int cnt = 0;
    for (int i = n - (int) (0.25 * fs); i < n; ++i) { s += L[(size_t) i] * L[(size_t) i]; ++cnt; }
    return 10.0 * std::log10 (s / cnt + 1e-30);
}

// THD (%) of a 1 kHz sine via single-bin DFT on harmonics 2..7.
static double thd (Params p, double levelDb, double fs = 96000.0)
{
    Core core; core.setParams (p); core.prepare (fs); core.setParams (p);
    const double hz = 1000.0;
    const int n = (int) (2.0 * fs);
    std::vector<double> L ((size_t) n), R ((size_t) n);
    const double a = dbToGain (levelDb);
    for (int i = 0; i < n; ++i) L[(size_t) i] = R[(size_t) i] = a * std::sin (2.0 * kPi * hz * i / fs);
    core.process (L.data(), R.data(), n);
    const int N = (int) fs; // last second, integer number of cycles
    auto bin = [&] (int h)
    {
        double re = 0, im = 0;
        for (int i = n - N; i < n; ++i)
        {
            const double ph = 2.0 * kPi * hz * h * i / fs;
            re += L[(size_t) i] * std::cos (ph); im += L[(size_t) i] * std::sin (ph);
        }
        return std::sqrt (re * re + im * im);
    };
    const double f = bin (1);
    double hs = 0; for (int h = 2; h <= 7; ++h) { const double b = bin (h); hs += b * b; }
    return 100.0 * std::sqrt (hs) / f;
}

// Gain reduction trace: loud tone for onSecs, then quiet tone; returns secs for GR to fall below thrDb.
static double recoveryTime (Params p, double onSecs, double grBelowDb = 1.0, double amp = 1.0, double fs = 48000.0)
{
    Core core; core.setParams (p); core.prepare (fs); core.setParams (p);
    const int on = (int) (onSecs * fs), total = on + (int) (40.0 * fs);
    double l = 0, r = 0;
    for (int i = 0; i < total; ++i)
    {
        const double a = i < on ? amp : 0.001;
        l = r = a * std::sin (2.0 * kPi * 200.0 * i / fs);
        core.process (&l, &r, 1);
        if (i >= on && -gainToDb (core.currentGain (0)) < grBelowDb) return (i - on) / fs;
    }
    return 40.0;
}

static double attackTime (Params p, double fs = 192000.0)
{
    // time to reach 63 % of the final GR on a step of a 5 kHz tone
    Core core; core.setParams (p); core.prepare (fs); core.setParams (p);
    const int n = (int) (0.05 * fs);
    std::vector<double> gr ((size_t) n);
    for (int i = 0; i < n; ++i)
    {
        double l = std::sin (2.0 * kPi * 5000.0 * i / fs), r = l;
        core.process (&l, &r, 1);
        gr[(size_t) i] = -gainToDb (core.currentGain (0));
    }
    const double fin = gr[(size_t) n - 1];
    for (int i = 0; i < n; ++i) if (gr[(size_t) i] >= 0.63 * fin) return 1000.0 * i / fs;
    return 1e9;
}

int main()
{
    const Character chars[] { Character::Normal, Character::Optical, Character::FET, Character::Insane };

    std::printf ("Static curves (1 kHz sine, threshold 5, bias 5, TC 1). Output dB RMS / GR\n");
    for (auto c : chars)
    {
        Params p; p.character = c;
        std::printf ("  %-8s", charName (c));
        double prev = -1e9; bool mono = true; double grAtMinus40 = 0, grAt0 = 0;
        for (double lv = -40; lv <= 0.01; lv += 5)
        {
            const double o = sineOutDb (p, lv);
            std::printf (" %6.1f", o);
            if (o < prev - 0.05) mono = false;
            prev = o;
            if (lv == -40) grAtMinus40 = lv - o;
            if (lv == 0)   grAt0 = lv - o;
        }
        std::printf ("   (GR @0 dB: %.1f)\n", grAt0);
        if (c != Character::Insane)
        {
            check (mono, std::string (charName (c)) + ": output never falls as input rises");
            check (std::abs (grAtMinus40) < 0.6, std::string (charName (c)) + ": near-unity below threshold");
        }
        check (grAt0 > 6.0, std::string (charName (c)) + ": limits hard at 0 dBFS");
    }

    {
        Params p; p.character = Character::Insane;
        const double a = sineOutDb (p, -12), b = sineOutDb (p, 0);
        check (b < a, "Insane: over-compresses (0 dBFS comes out quieter than -12 dBFS)");
    }

    std::printf ("Threshold knob moves the onset\n");
    {
        Params p; p.threshold[0] = p.threshold[1] = 2.0;
        const double gLow = -20 - sineOutDb (p, -20);
        p.threshold[0] = p.threshold[1] = 8.0;
        const double gHigh = -20 - sineOutDb (p, -20);
        std::printf ("  GR at -20 dBFS: thr 2 = %.2f dB, thr 8 = %.2f dB\n", gLow, gHigh);
        check (gHigh > gLow + 3.0, "higher Threshold = more limiting");
    }

    std::printf ("Bias (DC threshold) changes the knee\n");
    {
        Params p; p.bias[0] = p.bias[1] = 1.0;
        const double soft = -sineOutDb (p, 0);
        p.bias[0] = p.bias[1] = 9.0;
        const double hard = -sineOutDb (p, 0);
        std::printf ("  GR at 0 dBFS: bias 1 = %.1f dB, bias 9 = %.1f dB\n", soft, hard);
        check (hard > soft, "higher Bias = harder limiting");
    }

    std::printf ("Attack times (ms to 63%% of final GR)\n");
    for (auto c : chars)
    {
        Params p; p.character = c; p.threshold[0] = p.threshold[1] = 8.0;
        p.timeConst[0] = p.timeConst[1] = 0;
        const double t = attackTime (p);
        std::printf ("  %-8s TC1: %.3f ms\n", charName (c), t);
        if (c == Character::Optical) check (t > 1.0 && t < 30.0, "Optical attacks in milliseconds");
        else check (t < 2.0, std::string (charName (c)) + ": attacks in under 2 ms");
    }

    std::printf ("Release grows with Time Constant 1 -> 4 (Normal)\n");
    {
        double prev = 0; bool ok = true;
        for (int tc = 0; tc < 4; ++tc)
        {
            Params p; p.timeConst[0] = p.timeConst[1] = tc; p.threshold[0] = p.threshold[1] = 6.0;
            const double t = recoveryTime (p, 1.0);
            std::printf ("  TC%d: GR back under 1 dB after %.2f s\n", tc + 1, t);
            if (t <= prev) ok = false;
            prev = t;
        }
        check (ok, "each step releases slower");
    }

    std::printf ("Program-dependent release (TC 5 and 6)\n");
    for (int tc : { 4, 5 })
    {
        Params p; p.timeConst[0] = p.timeConst[1] = tc; p.threshold[0] = p.threshold[1] = 6.0;
        const double shortHit = recoveryTime (p, 0.03, 1.0, 0.3);
        const double longHit  = recoveryTime (p, 5.0, 1.0, 0.3);
        std::printf ("  TC%d: after a 30 ms peak %.2f s, after 5 s of limiting %.2f s\n", tc + 1, shortHit, longHit);
        check (longHit > 2.0 * shortHit, "TC" + std::to_string (tc + 1) + ": sustained limiting recovers much slower");
    }

    std::printf ("Optical two-stage release\n");
    {
        Params p; p.character = Character::Optical; p.timeConst[0] = p.timeConst[1] = 3; p.threshold[0] = p.threshold[1] = 6.0;
        const double half  = recoveryTime (p, 3.0, 6.0);
        const double tail  = recoveryTime (p, 3.0, 0.5);
        std::printf ("  first half quick: %.2f s, tail to 0.5 dB: %.2f s\n", half, tail);
        check (tail > 4.0 * half, "quick first release, slow tail");
    }

    std::printf ("Colour\n");
    for (auto c : chars)
    {
        Params p; p.character = c;
        p.threshold[0] = p.threshold[1] = 0.0;      // no limiting
        const double quiet = thd (p, -30);
        p.threshold[0] = p.threshold[1] = 7.0;
        const double hot = thd (p, -6);
        std::printf ("  %-8s THD -30 dBFS no GR: %.3f %%   -6 dBFS limiting: %.2f %%\n", charName (c), quiet, hot);
        if (c != Character::Insane) check (quiet < 0.3, std::string (charName (c)) + ": clean at low level");
        check (hot > quiet, std::string (charName (c)) + ": more colour when limiting");
    }

    std::printf ("Mix, power, Lat/Vert and link\n");
    {
        std::mt19937 rng (1);
        std::normal_distribution<double> nd (0.0, 0.3);
        const int n = 48000;
        std::vector<double> L ((size_t) n), R ((size_t) n), L0, R0;
        for (int i = 0; i < n; ++i) { L[(size_t) i] = nd (rng); R[(size_t) i] = nd (rng); }
        L0 = L; R0 = R;

        Params p; p.mix = 0.0; p.threshold[0] = 9;
        { Core c; c.setParams (p); c.prepare (96000); c.setParams (p); auto a = L, b = R; c.process (a.data(), b.data(), n);
          check (a == L0 && b == R0, "Mix 0 passes the dry signal bit for bit"); }

        p = Params(); p.power = false; p.threshold[0] = 9;
        { Core c; c.setParams (p); c.prepare (96000); c.setParams (p); auto a = L, b = R; c.process (a.data(), b.data(), n);
          check (a == L0 && b == R0, "Power off passes the dry signal bit for bit"); }

        // Lat/Vert: a mono signal must stay mono, and nothing leaks into the side
        p = Params(); p.agc = AgcMode::LatVert; p.threshold[0] = 7;
        { Core c; c.setParams (p); c.prepare (96000); c.setParams (p); auto a = L, b = L; c.process (a.data(), b.data(), n);
          double d = 0; for (int i = 0; i < n; ++i) d = std::max (d, std::abs (a[(size_t) i] - b[(size_t) i]));
          check (d < 1e-12, "Lat/Vert keeps a mono signal mono"); }

        // Link: loud left must pull the right channel down too
        auto rightGr = [&] (bool link)
        {
            Params q; q.link = link; q.threshold[0] = q.threshold[1] = 6;
            Core c; c.setParams (q); c.prepare (96000); c.setParams (q);
            double grR = 0;
            for (int i = 0; i < 48000; ++i)
            {
                double l = 0.9 * std::sin (2 * kPi * 300 * i / 96000.0), r = 0.01 * std::sin (2 * kPi * 500 * i / 96000.0);
                c.process (&l, &r, 1);
                grR = -gainToDb (c.currentGain (1));
            }
            return grR;
        };
        const double un = rightGr (false), li = rightGr (true);
        std::printf ("  right-channel GR with loud left: unlinked %.2f dB, linked %.2f dB\n", un, li);
        check (un < 0.5 && li > 5.0, "Link shares the control voltage");
    }

    std::printf ("Stability at extreme settings\n");
    {
        bool ok = true;
        std::mt19937 rng (7);
        std::uniform_real_distribution<double> ud (-4.0, 4.0);
        for (double fs : { 88200.0, 96000.0, 192000.0, 384000.0 })
            for (auto c : chars)
                for (int tc = 0; tc < 6; ++tc)
                    for (double knob : { 0.0, 10.0 })
                    {
                        Params p; p.character = c; p.timeConst[0] = p.timeConst[1] = tc;
                        p.threshold[0] = p.threshold[1] = knob; p.bias[0] = p.bias[1] = 10.0 - knob;
                        p.inputDb[0] = p.inputDb[1] = 20; p.outputDb = 24; p.link = tc % 2; p.agc = (AgcMode) (tc % 2);
                        Core core; core.setParams (p); core.prepare (fs); core.setParams (p);
                        for (int blk = 0; blk < 40; ++blk)
                        {
                            double L[256], R[256];
                            for (int i = 0; i < 256; ++i) { L[i] = ud (rng) * (blk % 3 ? 1.0 : 1e-6); R[i] = ud (rng); }
                            core.process (L, R, 256);
                            for (int i = 0; i < 256; ++i)
                                if (! std::isfinite (L[i]) || ! std::isfinite (R[i]) || std::abs (L[i]) > 64.0 || std::abs (R[i]) > 64.0) ok = false;
                        }
                    }
        check (ok, "finite, bounded output: 4 characters x 6 TCs x 4 rates, +20 dB input of +12 dBFS noise");
    }

    std::printf (failures == 0 ? "\nAll tests passed.\n" : "\n%d test(s) FAILED.\n", failures);
    return failures == 0 ? 0 : 1;
}
