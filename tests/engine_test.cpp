// Offline tests for the Re-Tune pitch engine using synthetic "voices".
// Build: g++ -O2 -std=c++17 -I../Source engine_test.cpp -o engine_test
#include "PitchEngine.h"
#include <cstdio>
#include <chrono>
#include <random>

using namespace retune;

// Glottal-pulse-ish source through three formant resonators: vowel-like.
static std::vector<float> makeVoice (double fs, double seconds, double (*f0) (double t), uint32_t seed = 1)
{
    const int N = (int) (fs * seconds);
    std::vector<float> y ((size_t) N);
    Biquad f1, f2, f3;
    auto bp = [&] (Biquad& b, double fc, double q)
    {
        const double w0 = 2 * M_PI * fc / fs, al = std::sin (w0) / (2 * q), c = std::cos (w0), a0 = 1 + al;
        b.b0 = al / a0; b.b1 = 0; b.b2 = -al / a0; b.a1 = -2 * c / a0; b.a2 = (1 - al) / a0;
    };
    bp (f1, 700, 6); bp (f2, 1200, 8); bp (f3, 2600, 10);
    std::mt19937 rng (seed);
    std::normal_distribution<double> noise (0, 0.01);
    double phase = 0;
    for (int i = 0; i < N; ++i)
    {
        const double t = i / fs;
        phase += f0 (t) / fs;
        if (phase >= 1) phase -= 1;
        // Rosenberg-like pulse
        double g = phase < 0.4 ? 0.5 * (1 - std::cos (M_PI * phase / 0.4)) : (phase < 0.6 ? std::cos (M_PI * (phase - 0.4) / 0.4) : 0);
        double src = g + noise (rng);
        double v = f1.process (src) + 0.6 * f2.process (src) + 0.3 * f3.process (src);
        y[(size_t) i] = (float) (0.5 * v);
    }
    // normalise to -6 dBFS peak
    float pk = 1e-9f;
    for (float v : y) pk = std::max (pk, std::abs (v));
    for (float& v : y) v *= 0.5f / pk;
    return y;
}

// Independent reference pitch measure: fine-resolution normalized autocorrelation.
static double measurePitch (const std::vector<float>& x, int start, int len, double fs)
{
    const int tMin = (int) (fs / 1000), tMax = (int) (fs / 60);
    double best = -1; int bestT = tMin;
    std::vector<double> r ((size_t) tMax + 2, 0.0);
    for (int T = tMin; T <= tMax + 1; ++T)
    {
        double s = 0, e1 = 0, e2 = 0;
        for (int i = start; i < start + len; ++i)
        {
            s += (double) x[(size_t) i] * x[(size_t) (i + T)];
            e1 += (double) x[(size_t) i] * x[(size_t) i];
            e2 += (double) x[(size_t) (i + T)] * x[(size_t) (i + T)];
        }
        r[(size_t) T] = s / std::sqrt (e1 * e2 + 1e-20);
    }
    // first peak above 0.8 of max (avoids picking sub-octaves)
    double mx = 0; for (int T = tMin; T <= tMax; ++T) mx = std::max (mx, r[(size_t) T]);
    for (int T = tMin + 1; T <= tMax; ++T)
        if (r[(size_t) T] > 0.85 * mx && r[(size_t) T] >= r[(size_t) T - 1] && r[(size_t) T] >= r[(size_t) T + 1]) { bestT = T; best = r[(size_t) T]; break; }
    // parabolic refine
    double a = r[(size_t) bestT - 1], b = r[(size_t) bestT], c = r[(size_t) bestT + 1];
    double d = (a - 2 * b + c);
    double Tf = bestT + (std::abs (d) > 1e-12 ? 0.5 * (a - c) / d : 0);
    (void) best;
    return fs / Tf;
}

static std::vector<float> run (std::vector<float> x, double fs, const EngineParams& p, PitchEngine& e, int block = 256)
{
    e.prepare (fs, 1);
    for (size_t i = 0; i < x.size(); i += (size_t) block)
    {
        float* ch[1] = { x.data() + i };
        e.process (ch, 1, (int) std::min ((size_t) block, x.size() - i), p);
    }
    return x;
}

static int failures = 0;
static void check (const char* name, double got, double want, double tolCents)
{
    const double cents = 1200 * std::log2 (got / want);
    const bool ok = std::abs (cents) <= tolCents;
    std::printf ("%-46s got %8.2f Hz  want %8.2f Hz  (%+6.1f cents)  %s\n", name, got, want, cents, ok ? "PASS" : "FAIL");
    if (! ok) ++failures;
}

static double rms (const std::vector<float>& x, int s, int len)
{
    double e = 0; for (int i = s; i < s + len; ++i) e += (double) x[(size_t) i] * x[(size_t) i];
    return std::sqrt (e / len);
}

int main()
{
    for (double fs : { 44100.0, 48000.0, 96000.0 })
    {
        std::printf ("\n=== Sample rate %.0f Hz ===\n", fs);
        PitchEngine e;
        e.prepare (fs, 1);
        std::printf ("latency: %d samples (%.1f ms)\n", e.getLatency(), 1000.0 * e.getLatency() / fs);

        const int win = (int) (0.15 * fs), at = (int) (1.2 * fs);

        // 1. Hard tune: 225 Hz (A3 +39c) -> A3 220 Hz
        {
            auto x = makeVoice (fs, 2.0, [] (double) { return 225.0; });
            EngineParams p; p.retuneMs = 0;
            auto y = run (x, fs, p, e);
            check ("hard tune 225 Hz -> A3 (chromatic)", measurePitch (y, at, win, fs), 220.0, 8);
            std::printf ("   level in %.3f out %.3f\n", rms (x, at, win), rms (y, at, win));
        }
        // 2. Key/scale: 285 Hz (~C#4 -38c) in C major -> nearest is D4 (293.66) vs C4 (261.6)
        {
            auto x = makeVoice (fs, 2.0, [] (double) { return 285.0; });
            EngineParams p; p.retuneMs = 0; p.key = 0; p.scale = (int) Scale::Major;
            auto y = run (x, fs, p, e);
            check ("285 Hz in C major -> D4", measurePitch (y, at, win, fs), 293.66, 8);
        }
        // 3. Low male voice 104 Hz -> G#2 103.83 with +12 shift
        {
            auto x = makeVoice (fs, 2.0, [] (double) { return 100.0; });
            EngineParams p; p.retuneMs = 0; p.shiftSemis = 12;
            auto y = run (x, fs, p, e);
            check ("100 Hz -> G2 then +12 st", measurePitch (y, at, win, fs), 196.00, 10);
        }
        // 4. Transpose down an octave
        {
            auto x = makeVoice (fs, 2.0, [] (double) { return 330.0; });
            EngineParams p; p.retuneMs = 0; p.shiftSemis = -12;
            auto y = run (x, fs, p, e);
            check ("330 Hz -> E4 then -12 st", measurePitch (y, at, win, fs), 164.81, 10);
        }
        // 5. Fifth up + fine cents
        {
            auto x = makeVoice (fs, 2.0, [] (double) { return 220.0; });
            EngineParams p; p.retuneMs = 0; p.shiftSemis = 7; p.fineCents = 30;
            auto y = run (x, fs, p, e);
            check ("220 Hz +7 st +30 cents", measurePitch (y, at, win, fs), 220.0 * std::pow (2.0, 7.3 / 12), 10);
        }
        // 6. High female voice
        {
            auto x = makeVoice (fs, 2.0, [] (double) { return 600.0; });
            EngineParams p; p.retuneMs = 0;
            auto y = run (x, fs, p, e);
            check ("600 Hz -> D5", measurePitch (y, at, win, fs), 587.33, 10);
        }
        // 7. Slow retune: after 1.2 s a 100 ms retune should have converged
        {
            auto x = makeVoice (fs, 2.0, [] (double) { return 223.5; });
            EngineParams p; p.retuneMs = 100;
            auto y = run (x, fs, p, e);
            check ("223.5 Hz, retune 100 ms, converged", measurePitch (y, at, win, fs), 220.0, 10);
            // and early on it should still be partly uncorrected
            const double early = measurePitch (y, (int) (0.05 * fs) + e.getLatency(), (int) (0.04 * fs), fs);
            std::printf ("   early (first ~50 ms) output %.1f Hz (should be between 220 and 223.5)\n", early);
        }
        // 8. Mix 0 = dry passthrough (delayed by latency)
        {
            auto x = makeVoice (fs, 1.0, [] (double) { return 231.0; });
            EngineParams p; p.mix = 0;
            auto y = run (x, fs, p, e);
            const int L = e.getLatency();
            double err = 0;
            for (int i = L; i < (int) x.size(); ++i) err = std::max (err, (double) std::abs (y[(size_t) i] - x[(size_t) (i - L)]));
            std::printf ("%-46s max error %.2e  %s\n", "mix 0 == delayed dry", err, err < 1e-5 ? "PASS" : "FAIL");
            if (err >= 1e-5) ++failures;
        }
        // 9. Correct note & shift 0: output pitch unchanged, level preserved
        {
            auto x = makeVoice (fs, 2.0, [] (double) { return 261.63; });
            EngineParams p; p.retuneMs = 0;
            auto y = run (x, fs, p, e);
            check ("in-tune C4 stays C4", measurePitch (y, at, win, fs), 261.63, 5);
            const double ratio = rms (y, at, win) / rms (x, at, win);
            std::printf ("   level ratio %.2f  %s\n", ratio, (ratio > 0.8 && ratio < 1.25) ? "PASS" : "FAIL");
            if (! (ratio > 0.8 && ratio < 1.25)) ++failures;
        }
        // 10. Silence & noise stay sane (no NaN, no blow-up)
        {
            std::vector<float> x ((size_t) fs, 0.0f);
            std::mt19937 rng (3); std::uniform_real_distribution<float> u (-0.3f, 0.3f);
            for (size_t i = x.size() / 2; i < x.size(); ++i) x[i] = u (rng);
            EngineParams p; p.retuneMs = 0; p.shiftSemis = 5;
            auto y = run (x, fs, p, e);
            float pk = 0; bool nan = false;
            for (float v : y) { pk = std::max (pk, std::abs (v)); nan |= ! std::isfinite (v); }
            std::printf ("%-46s peak %.2f nan=%d  %s\n", "silence + white noise", pk, (int) nan, (! nan && pk < 1.0f) ? "PASS" : "FAIL");
            if (nan || pk >= 1.0f) ++failures;
        }
        // 11. Vibrato glide: hard tune should flatten a vibrato around A3
        {
            auto x = makeVoice (fs, 2.0, [] (double t) { return 220.0 * std::pow (2.0, 0.3 * std::sin (2 * M_PI * 5.5 * t) / 12.0); });
            EngineParams p; p.retuneMs = 0;
            auto y = run (x, fs, p, e);
            double worst = 0;
            for (double t = 0.6; t < 1.8; t += 0.05)
            {
                const double f = measurePitch (y, (int) (t * fs), (int) (0.03 * fs), fs);
                worst = std::max (worst, std::abs (1200 * std::log2 (f / 220.0)));
            }
            std::printf ("%-46s worst deviation %.1f cents (input swings 30)  %s\n", "vibrato flattened by hard tune", worst, worst < 12 ? "PASS" : "FAIL");
            if (worst >= 12) ++failures;
        }

        // CPU
        {
            auto x = makeVoice (fs, 10.0, [] (double) { return 200.0; });
            std::vector<float> x2 = x;
            PitchEngine e2; e2.prepare (fs, 2);
            EngineParams p; p.shiftSemis = 3;
            auto t0 = std::chrono::steady_clock::now();
            for (size_t i = 0; i < x.size(); i += 256)
            {
                float* ch[2] = { x.data() + i, x2.data() + i };
                e2.process (ch, 2, (int) std::min ((size_t) 256, x.size() - i), p);
            }
            const double secs = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
            std::printf ("CPU: 10 s of stereo audio in %.3f s  (%.1f%% of one core)\n", secs, 100 * secs / 10.0);
        }
    }

    std::printf ("\n%s (%d failures)\n", failures ? "SOME TESTS FAILED" : "ALL TESTS PASSED", failures);
    return failures ? 1 : 0;
}
