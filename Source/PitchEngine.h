// Re-Tune — real-time pitch correction engine
// Pure C++ (no JUCE dependency) so it can be unit-tested on its own.
//
//   1. PitchDetector : YIN pitch tracking on a decimated mono signal
//   2. PsolaShifter  : pitch-synchronous overlap-add shifter (keeps formants)
//   3. PitchEngine   : glues them together with scale snapping, retune
//                      speed, humanize, transpose and dry/wet mix.

#pragma once

#include <vector>
#include <cmath>
#include <cstdint>
#include <algorithm>
#include <atomic>

namespace retune
{

//==============================================================================
// Small helpers

inline double freqToMidi (double f)  { return 69.0 + 12.0 * std::log2 (f / 440.0); }
inline double midiToFreq (double m)  { return 440.0 * std::pow (2.0, (m - 69.0) / 12.0); }

struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    double z1 = 0, z2 = 0;

    void setLowpass (double fs, double fc, double q = 0.7071)
    {
        const double w0 = 2.0 * M_PI * fc / fs;
        const double alpha = std::sin (w0) / (2.0 * q);
        const double c = std::cos (w0);
        const double a0 = 1.0 + alpha;
        b0 = (1.0 - c) * 0.5 / a0;
        b1 = (1.0 - c) / a0;
        b2 = b0;
        a1 = -2.0 * c / a0;
        a2 = (1.0 - alpha) / a0;
    }

    void reset() { z1 = z2 = 0; }

    double process (double x)
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
};

//==============================================================================
// Scales: 12-bit masks, bit 0 = root.

enum class Scale
{
    Chromatic = 0, Major, NaturalMinor, HarmonicMinor,
    MajorPentatonic, MinorPentatonic, Blues, Dorian, Mixolydian,
    NumScales
};

inline const char* scaleName (int i)
{
    static const char* names[] = { "Chromatic", "Major", "Minor", "Harmonic Minor",
                                   "Major Pentatonic", "Minor Pentatonic", "Blues",
                                   "Dorian", "Mixolydian" };
    return names[std::clamp (i, 0, (int) Scale::NumScales - 1)];
}

inline uint16_t scaleMask (Scale s)
{
    auto m = [] (std::initializer_list<int> degrees)
    {
        uint16_t mask = 0;
        for (int d : degrees) mask |= (uint16_t) (1u << d);
        return mask;
    };

    switch (s)
    {
        case Scale::Chromatic:       return 0x0FFF;
        case Scale::Major:           return m ({ 0, 2, 4, 5, 7, 9, 11 });
        case Scale::NaturalMinor:    return m ({ 0, 2, 3, 5, 7, 8, 10 });
        case Scale::HarmonicMinor:   return m ({ 0, 2, 3, 5, 7, 8, 11 });
        case Scale::MajorPentatonic: return m ({ 0, 2, 4, 7, 9 });
        case Scale::MinorPentatonic: return m ({ 0, 3, 5, 7, 10 });
        case Scale::Blues:           return m ({ 0, 3, 5, 6, 7, 10 });
        case Scale::Dorian:          return m ({ 0, 2, 3, 5, 7, 9, 10 });
        case Scale::Mixolydian:      return m ({ 0, 2, 4, 5, 7, 9, 10 });
        case Scale::NumScales:
        default:                     return 0x0FFF;
    }
}

// Nearest MIDI note (integer) whose pitch class is in the scale.
inline int nearestScaleNote (double midi, int key, uint16_t mask)
{
    const int base = (int) std::floor (midi);
    int best = base;
    double bestDist = 1e9;

    for (int n = base - 6; n <= base + 7; ++n)
    {
        const int pc = ((n - key) % 12 + 12) % 12;
        if (! (mask & (1u << pc))) continue;
        const double d = std::abs (midi - n);
        if (d < bestDist) { bestDist = d; best = n; }
    }
    return best;
}

//==============================================================================
// YIN pitch detector working on a decimated (~16 kHz) mono stream.

class PitchDetector
{
public:
    static constexpr double minFreq = 70.0;
    static constexpr double maxFreq = 1100.0;

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        decim = std::max (1, (int) std::lround (fs / 16000.0));
        dfs = fs / decim;

        aa1.setLowpass (fs, std::min (0.4 * dfs, 0.45 * fs));   // anti-alias before decimating
        aa2 = aa1;

        tauMax = (int) std::ceil (dfs / minFreq) + 2;
        tauMin = std::max (2, (int) std::floor (dfs / maxFreq));
        window = tauMax;                       // integration window
        bufLen = 1;
        while (bufLen < (window + tauMax) * 2) bufLen <<= 1;
        buf.assign ((size_t) bufLen, 0.0f);
        diff.assign ((size_t) tauMax + 2, 0.0f);

        hop = std::max (32, (int) (dfs * 0.006));   // ~6 ms between estimates
        reset();
    }

    void reset()
    {
        std::fill (buf.begin(), buf.end(), 0.0f);
        aa1.reset(); aa2.reset();
        writePos = 0; decimCounter = 0; hopCounter = 0;
        voiced = false; freq = 0.0; confidence = 0.0;
        level = 0.0;
    }

    // Feed one full-rate mono sample. Returns true when a new estimate is ready.
    bool push (float x)
    {
        const double y = aa2.process (aa1.process ((double) x));
        if (++decimCounter < decim) return false;
        decimCounter = 0;

        buf[(size_t) (writePos & (bufLen - 1))] = (float) y;
        ++writePos;

        if (++hopCounter < hop) return false;
        hopCounter = 0;
        analyse();
        return true;
    }

    bool   isVoiced() const      { return voiced; }
    double getFrequency() const  { return freq; }
    double getLevelDb() const    { return 20.0 * std::log10 (level + 1e-12); }

    // Gate below which the input is treated as silence (dBFS).
    double gateDb = -55.0;

private:
    void analyse()
    {
        const int N = window + tauMax;
        if (writePos < N) { voiced = false; return; }

        // Gather the latest N samples into a linear frame.
        frame.resize ((size_t) N);
        const int64_t start = writePos - N;
        double energy = 0;
        for (int i = 0; i < N; ++i)
        {
            const float v = buf[(size_t) ((start + i) & (bufLen - 1))];
            frame[(size_t) i] = v;
            energy += (double) v * v;
        }
        level = std::sqrt (energy / N);

        if (getLevelDb() < gateDb) { voiced = false; return; }

        // YIN difference function
        const float* x = frame.data();
        for (int tau = 0; tau <= tauMax; ++tau)
        {
            double s = 0;
            for (int j = 0; j < window; ++j)
            {
                const double d = (double) x[j] - (double) x[j + tau];
                s += d * d;
            }
            diff[(size_t) tau] = (float) s;
        }

        // Cumulative mean normalised difference
        diff[0] = 1.0f;
        double running = 0;
        for (int tau = 1; tau <= tauMax; ++tau)
        {
            running += diff[(size_t) tau];
            diff[(size_t) tau] = running > 0 ? (float) (diff[(size_t) tau] * tau / running) : 1.0f;
        }

        // Absolute threshold: first dip below threshold, then walk to its minimum.
        const float threshold = 0.15f;
        int tauEst = -1;
        for (int tau = tauMin; tau < tauMax; ++tau)
        {
            if (diff[(size_t) tau] < threshold)
            {
                while (tau + 1 < tauMax && diff[(size_t) tau + 1] < diff[(size_t) tau]) ++tau;
                tauEst = tau;
                break;
            }
        }

        // No clear dip: accept the global minimum only if it is reasonably periodic.
        if (tauEst < 0)
        {
            int best = tauMin;
            for (int tau = tauMin; tau < tauMax; ++tau)
                if (diff[(size_t) tau] < diff[(size_t) best]) best = tau;
            if (diff[(size_t) best] < 0.30f) tauEst = best;
        }

        if (tauEst < 0) { voiced = false; return; }

        confidence = 1.0 - diff[(size_t) tauEst];

        // Parabolic interpolation for sub-sample accuracy
        double betterTau = tauEst;
        if (tauEst > 1 && tauEst < tauMax)
        {
            const double s0 = diff[(size_t) tauEst - 1], s1 = diff[(size_t) tauEst], s2 = diff[(size_t) tauEst + 1];
            const double denom = 2.0 * (2.0 * s1 - s2 - s0);
            if (std::abs (denom) > 1e-12) betterTau = tauEst + (s2 - s0) / denom;
        }

        const double f = dfs / betterTau;
        if (f < minFreq || f > maxFreq) { voiced = false; return; }

        freq = f;
        voiced = true;
    }

    double fs = 44100, dfs = 16000;
    int decim = 1, tauMin = 2, tauMax = 256, window = 256, hop = 96;
    int bufLen = 1024;
    std::vector<float> buf, diff, frame;
    int64_t writePos = 0;
    int decimCounter = 0, hopCounter = 0;
    Biquad aa1, aa2;

    bool voiced = false;
    double freq = 0, confidence = 0, level = 0;
};

//==============================================================================
// Real-time TD-PSOLA shifter, up to 2 channels sharing the same pitch marks.
//
// Grains of two periods (Hann-windowed) are cut from the input around analysis
// marks spaced one input period apart, and re-laid at synthesis marks spaced
// period/ratio apart. Formants stay put because each grain keeps its shape.

class PsolaShifter
{
public:
    static constexpr int maxChannels = 2;

    void prepare (double sampleRate, int numChannels)
    {
        fs = sampleRate;
        channels = std::clamp (numChannels, 1, maxChannels);

        maxPeriod = (int) std::ceil (fs / PitchDetector::minFreq);
        unvoicedPeriod = fs / 180.0;

        inputDelay   = maxPeriod + 2;      // input look-ahead needed for a grain
        outputDelay  = maxPeriod + 2;      // time until an output sample is final
        latency      = inputDelay + outputDelay;

        size = 1;
        while (size < latency * 4 + 16) size <<= 1;
        mask = size - 1;

        for (int c = 0; c < maxChannels; ++c)
        {
            in[c].assign ((size_t) size, 0.0f);
            out[c].assign ((size_t) size, 0.0f);
        }
        wsum.assign ((size_t) size, 0.0f);
        reset();
    }

    void reset()
    {
        for (int c = 0; c < maxChannels; ++c)
        {
            std::fill (in[c].begin(), in[c].end(), 0.0f);
            std::fill (out[c].begin(), out[c].end(), 0.0f);
        }
        std::fill (wsum.begin(), wsum.end(), 0.0f);
        n = 0;
        synthMark = 0.0;
        analysisMark = 0.0;
    }

    int getLatency() const { return latency; }

    // period: input period in samples (or <= 0 if unvoiced), ratio: pitch ratio.
    // samples: one input sample per channel; result written back in place.
    void processSample (float* samples, double period, double ratio)
    {
        // 1. store input
        for (int c = 0; c < channels; ++c)
            in[c][(size_t) (n & mask)] = samples[c];

        const double T = (period > 0) ? std::min (period, (double) maxPeriod) : unvoicedPeriod;
        ratio = std::clamp (ratio, 0.45, 2.2);

        // 2. the "centre" time lags the input so whole grains are available
        const int64_t centre = n - inputDelay;

        if (centre >= 0)
        {
            while (synthMark <= (double) centre)
            {
                // Pick the latest analysis mark at or before the synthesis mark
                while (analysisMark + T <= synthMark) analysisMark += T;
                if (analysisMark > synthMark) analysisMark = synthMark;   // after a jump in T

                addGrain (analysisMark, synthMark, T);
                synthMark += T / ratio;
            }
        }

        // 3. read the finished output sample
        const int64_t o = centre - outputDelay;
        const size_t oi = (size_t) (o & mask);
        const float norm = 1.0f / std::max (1.0f, wsum[oi]);
        for (int c = 0; c < channels; ++c)
        {
            samples[c] = (o >= 0) ? out[c][oi] * norm : 0.0f;
            out[c][oi] = 0.0f;
        }
        wsum[oi] = 0.0f;

        ++n;
    }

private:
    void addGrain (double aCentre, double sCentre, double T)
    {
        const int H = std::max (2, (int) std::lround (T));       // half grain length
        const int64_t sBase = (int64_t) std::lround (sCentre);
        const double aBase = aCentre + ((double) sBase - sCentre);   // keep alignment sub-sample exact
        const double invLen = 1.0 / (2.0 * H);

        for (int k = -H; k < H; ++k)
        {
            const float w = (float) (0.5 - 0.5 * std::cos (2.0 * M_PI * (k + H) * invLen));
            const int64_t si = sBase + k;
            const size_t sIdx = (size_t) (si & mask);

            const double ap = aBase + k;
            const int64_t a0 = (int64_t) std::floor (ap);
            const float frac = (float) (ap - (double) a0);

            for (int c = 0; c < channels; ++c)
            {
                const float x0 = in[c][(size_t) (a0 & mask)];
                const float x1 = in[c][(size_t) ((a0 + 1) & mask)];
                out[c][sIdx] += w * (x0 + frac * (x1 - x0));
            }
            wsum[sIdx] += w;
        }
    }

    double fs = 44100;
    int channels = 1, maxPeriod = 600, inputDelay = 600, outputDelay = 600, latency = 1200;
    double unvoicedPeriod = 245;
    int size = 4096, mask = 4095;
    std::vector<float> in[maxChannels], out[maxChannels], wsum;
    int64_t n = 0;
    double synthMark = 0, analysisMark = 0;
};

//==============================================================================

struct EngineParams
{
    int    key = 0;               // 0 = C ... 11 = B
    int    scale = 0;             // Scale enum
    double retuneMs = 20.0;       // 0 = instant (robotic)
    double humanize = 0.0;        // 0..1
    double shiftSemis = 0.0;      // -12..12
    double fineCents = 0.0;       // -100..100
    double mix = 1.0;             // 0..1
};

class PitchEngine
{
public:
    void prepare (double sampleRate, int numChannels)
    {
        fs = sampleRate;
        channels = std::clamp (numChannels, 1, PsolaShifter::maxChannels);
        detector.prepare (fs);
        shifter.prepare (fs, channels);

        dryLen = 1;
        while (dryLen < shifter.getLatency() + 8) dryLen <<= 1;
        for (auto& d : dry) d.assign ((size_t) dryLen, 0.0f);
        reset();
    }

    void reset()
    {
        detector.reset();
        shifter.reset();
        for (auto& d : dry) std::fill (d.begin(), d.end(), 0.0f);
        dryPos = 0;
        correction = 0; targetNote = -1; noteHeldSamples = 0;
        smoothedPeriod = 0;
        mixSmoothed = -1;
        displayVoiced.store (false);
    }

    int getLatency() const { return shifter.getLatency(); }

    void process (float* const* channelData, int numChannels, int numSamples, const EngineParams& p)
    {
        const int nc = std::min (numChannels, channels);
        const uint16_t mask = scaleMask ((Scale) p.scale);
        const double transpose = p.shiftSemis + p.fineCents / 100.0;
        const int latency = shifter.getLatency();
        const double mixCoeff = std::exp (-1.0 / (0.02 * fs));
        if (mixSmoothed < 0) mixSmoothed = p.mix;

        for (int i = 0; i < numSamples; ++i)
        {
            float frame[PsolaShifter::maxChannels] = {};
            float mono = 0;
            for (int c = 0; c < nc; ++c) { frame[c] = channelData[c][i]; mono += frame[c]; }
            mono /= (float) nc;

            // --- dry path delayed to match the wet latency
            for (int c = 0; c < nc; ++c) dry[c][(size_t) (dryPos & (dryLen - 1))] = frame[c];

            // --- pitch detection (updates every ~6 ms)
            if (detector.push (mono))
                updateTarget (p, mask);

            // --- per-sample correction smoothing (retune speed + humanize)
            const bool voiced = detector.isVoiced();
            double desired = 0.0;
            double timeMs = p.retuneMs;

            if (voiced && targetNote >= 0)
            {
                desired = (double) targetNote - detectedMidi;
                noteHeldSamples++;
                // Humanize: once a note is sustained, relax the correction so
                // natural movement (vibrato, drift) comes through.
                const double heldMs = 1000.0 * noteHeldSamples / fs;
                if (heldMs > 120.0)
                    timeMs += p.humanize * std::min (1.0, (heldMs - 120.0) / 200.0) * 300.0;
            }
            else
            {
                timeMs = 30.0;   // drift back to neutral when unvoiced
            }

            if (timeMs <= 0.05)
                correction = desired;
            else
                correction += (desired - correction) * (1.0 - std::exp (-1.0 / (timeMs * 0.001 * fs)));

            const double semis = (voiced ? correction : 0.0) + transpose;
            const double ratio = std::pow (2.0, semis / 12.0);

            // period handed to the shifter (smoothed to avoid jitter)
            double period = 0;
            if (voiced)
            {
                const double rawPeriod = fs / detectedFreq;
                smoothedPeriod = (smoothedPeriod <= 0) ? rawPeriod : smoothedPeriod + 0.02 * (rawPeriod - smoothedPeriod);
                period = smoothedPeriod;
            }
            else
            {
                smoothedPeriod = 0;
            }

            shifter.processSample (frame, period, ratio);

            // --- dry/wet
            mixSmoothed = p.mix + (mixSmoothed - p.mix) * mixCoeff;
            const int64_t dIdx = dryPos - latency;
            for (int c = 0; c < nc; ++c)
            {
                const float d = (dIdx >= 0) ? dry[c][(size_t) (dIdx & (dryLen - 1))] : 0.0f;
                channelData[c][i] = (float) (mixSmoothed * frame[c] + (1.0 - mixSmoothed) * d);
            }
            ++dryPos;
        }

        // Info for the UI
        displayVoiced.store (detector.isVoiced() && targetNote >= 0);
        displayInputMidi.store ((float) detectedMidi);
        displayTargetMidi.store ((float) targetNote);
        displayOutputMidi.store ((float) (detectedMidi + correction + transpose));
    }

    // Read by the editor (any thread)
    std::atomic<bool>  displayVoiced { false };
    std::atomic<float> displayInputMidi { 0 }, displayTargetMidi { 0 }, displayOutputMidi { 0 };

private:
    void updateTarget (const EngineParams& p, uint16_t mask)
    {
        if (! detector.isVoiced())
        {
            targetNote = -1;
            noteHeldSamples = 0;
            return;
        }

        detectedFreq = detector.getFrequency();
        detectedMidi = freqToMidi (detectedFreq);

        const int candidate = nearestScaleNote (detectedMidi, p.key, mask);

        if (targetNote < 0)
        {
            targetNote = candidate;
            noteHeldSamples = 0;
        }
        else if (candidate != targetNote)
        {
            // Hysteresis: only switch once clearly closer to the new note,
            // which stops the output flickering between two notes.
            const double dOld = std::abs (detectedMidi - targetNote);
            const double dNew = std::abs (detectedMidi - candidate);
            if (dOld - dNew > 0.15 || dOld > 1.0)
            {
                targetNote = candidate;
                noteHeldSamples = 0;
            }
        }
    }

    double fs = 44100;
    int channels = 2;
    PitchDetector detector;
    PsolaShifter shifter;

    std::vector<float> dry[PsolaShifter::maxChannels];
    int dryLen = 4096;
    int64_t dryPos = 0;

    double detectedFreq = 220, detectedMidi = 57;
    double correction = 0, smoothedPeriod = 0, mixSmoothed = -1;
    int targetNote = -1;
    int64_t noteHeldSamples = 0;
};

} // namespace retune
