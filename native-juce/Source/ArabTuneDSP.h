#pragma once
#include "Maqamat.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>

namespace arabtune {

struct InputPreset {
    double fMin;
    double fMax;
    int wInt;
};

inline InputPreset getInputPreset(int idx) {
    switch (idx) {
        case 0: return { 190.0, 1200.0, 768 };   // Soprano
        case 2: return { 55.0,  450.0,  2048 };  // Low Male
        case 3: return { 80.0,  1600.0, 1448 };  // Instrument
        case 4: return { 30.0,  400.0,  2496 };  // Bass Instrument
        case 1:
        default: return { 95.0, 800.0, 1536 };   // Alto-Tenor
    }
}

class YinDetector {
public:
    static constexpr int RING_SIZE = 16384;
    static constexpr int RING_MASK = RING_SIZE - 1;
    static constexpr int MAX_W_BUF = 4096;

    void prepare(double sr) {
        sampleRate = sr > 0.0 ? sr : 48000.0;
        detSampleRate = sampleRate * 0.5; // 2x decimated YIN for ~4x lower CPU
        winBuf.assign(MAX_W_BUF, 0.0f);
        cmndf.assign(2048, 1.0f);
        setInputType(inputType);
    }

    void setInputType(int typeIdx) {
        inputType = typeIdx;
        const auto p = getInputPreset(typeIdx);
        tauMin = std::max(2, static_cast<int>(std::floor(detSampleRate / p.fMax)));
        tauMax = std::min(450, static_cast<int>(std::ceil(detSampleRate / p.fMin)));
        wInt = std::min(512, std::min(p.wInt / 2, MAX_W_BUF - tauMax - 1));
        wBuf = wInt + tauMax;
    }

    int getTauMax() const { return tauMax * 2; }

    bool detect(const std::vector<float>& ring, int writePtr, double& outFreqHz) {
        const int startIdx = (writePtr - wBuf * 2 + RING_SIZE) & RING_MASK;
        double sumSq = 0.0;
        for (int i = 0; i < wBuf; ++i) {
            const int idx0 = (startIdx + i * 2) & RING_MASK;
            const int idx1 = (idx0 + 1) & RING_MASK;
            const float s = 0.5f * (ring[idx0] + ring[idx1]);
            winBuf[i] = s;
            if (i < wInt) sumSq += static_cast<double>(s) * s;
        }

        const double rms = std::sqrt(sumSq / std::max(1, wInt));
        const double dbfs = 20.0 * std::log10(rms + 1e-12);
        if (dbfs < -52.0) {
            isVoiced = false;
            return false;
        }

        cmndf[0] = 1.0f;
        float runningSum = 0.0f;
        for (int tau = 1; tau <= tauMax; ++tau) {
            float diff = 0.0f;
            for (int j = 0; j < wInt; ++j) {
                const float d = winBuf[j] - winBuf[j + tau];
                diff += d * d;
            }
            runningSum += diff;
            cmndf[tau] = (runningSum < 1e-9f) ? 1.0f : ((diff * static_cast<float>(tau)) / runningSum);
        }

        int tauStar = -1;
        for (int tau = tauMin; tau <= tauMax; ++tau) {
            if (cmndf[tau] < 0.15f) {
                while (tau + 1 <= tauMax && cmndf[tau + 1] < cmndf[tau]) ++tau;
                tauStar = tau;
                break;
            }
        }
        if (tauStar < 0) {
            float minVal = 1e9f;
            for (int tau = tauMin; tau <= tauMax; ++tau) {
                if (cmndf[tau] < minVal) { minVal = cmndf[tau]; tauStar = tau; }
            }
        }

        const float conf = std::max(0.0f, std::min(1.0f, 1.0f - cmndf[tauStar]));
        if (isVoiced) {
            if (conf < 0.50f) { isVoiced = false; return false; }
        } else {
            if (conf <= 0.72f) return false;
            isVoiced = true;
        }

        double tauHat = tauStar;
        if (tauStar > tauMin && tauStar < tauMax) {
            const double s0 = cmndf[tauStar - 1];
            const double s1 = cmndf[tauStar];
            const double s2 = cmndf[tauStar + 1];
            const double denom = s0 - 2.0 * s1 + s2;
            if (std::abs(denom) > 1e-12) {
                const double d = std::max(-0.5, std::min(0.5, (s0 - s2) / (2.0 * denom)));
                tauHat = tauStar + d;
            }
        }

        outFreqHz = detSampleRate / tauHat;
        return true;
    }

private:
    double sampleRate = 48000.0;
    double detSampleRate = 24000.0;
    int inputType = 1;
    int tauMin = 60, tauMax = 506, wInt = 1536, wBuf = 2042;
    bool isVoiced = false;
    std::vector<float> winBuf, cmndf;
};

class ArabTuneDSP {
public:
    static constexpr int RING_SIZE = YinDetector::RING_SIZE;
    static constexpr int RING_MASK = YinDetector::RING_MASK;
    static constexpr int MAX_GRAINS = 24;

    struct Grain {
        bool active = false;
        int pos = 0;
        int length = 0;
        double centerRead = 0.0;
        double rho = 1.0;
    };

    void prepare(double sr) {
        sampleRate = sr > 0.0 ? sr : 48000.0;
        inRing.assign(RING_SIZE, 0.0f);
        writePtr = 0;
        hopCounter = 0;
        detector.prepare(sampleRate);
        currentT0 = sampleRate / 220.0;
        for (auto& g : grains) g.active = false;

        // Default Sikah on E half-flat
        cellStates.fill(CELL_OFF);
        centOffsets.fill(0);
        for (int idx : getBuiltinMaqamat()[0].intervals) {
            cellStates[idx] = CELL_SCALE;
        }
    }

    void loadMaqam(int maqamIndex) {
        const auto& list = getBuiltinMaqamat();
        if (maqamIndex < 0 || maqamIndex >= static_cast<int>(list.size())) return;
        cellStates.fill(CELL_OFF);
        for (int idx : list[maqamIndex].intervals) {
            if (idx >= 0 && idx < 24) cellStates[idx] = CELL_SCALE;
        }
    }

    void setCellState(int idx, uint8_t state) {
        if (idx >= 0 && idx < 24) cellStates[static_cast<size_t>(idx)] = state;
    }

    uint8_t getCellState(int idx) const {
        return (idx >= 0 && idx < 24) ? cellStates[static_cast<size_t>(idx)] : CELL_OFF;
    }

    void setCentOffset(int idx, int8_t cents) {
        if (idx >= 0 && idx < 24) {
            centOffsets[static_cast<size_t>(idx)] = static_cast<int8_t>(std::max(-49, std::min(49, static_cast<int>(cents))));
        }
    }

    int8_t getCentOffset(int idx) const {
        return (idx >= 0 && idx < 24) ? centOffsets[static_cast<size_t>(idx)] : 0;
    }

    struct Telemetry {
        std::atomic<float> inputFreqHz{ 0.0f };
        std::atomic<float> targetFreqHz{ 0.0f };
        std::atomic<float> deltaCents{ 0.0f };
        std::atomic<float> inPeak{ 0.0f };
        std::atomic<float> outPeak{ 0.0f };
        std::atomic<bool> isVoiced{ false };
    };

    const Telemetry& getTelemetry() const { return telemetry; }

    struct Params {
        bool bypass = false;
        bool lowLatency = false;
        float correctionPct = 80.0f;
        float vibratoPct = 0.0f;
        float retuneMs = 12.0f;
        float flexTunePct = 0.0f;
        int transposeSt = 0;
        bool formantOn = false;
        float throatPct = 100.0f;
        float tuningHz = 440.0f;
        int rootIndex = 4;
        bool halfFlat = true;
        int inputType = 1;
    };

    void process(const float* in, float* out, int numSamples, const Params& p) {
        detector.setInputType(p.inputType);
        const int hopSize = p.lowLatency ? 256 : 512;
        const int safeDelay = p.lowLatency
            ? static_cast<int>(std::ceil(2.6 * detector.getTauMax())) + 64
            : static_cast<int>(std::ceil(3.2 * detector.getTauMax())) + 128;

        const double dt = 1.0 / sampleRate;
        const double alphaRetune = (p.retuneMs <= 0.1f) ? 1.0 : 1.0 - std::exp(-dt / (p.retuneMs / 1000.0));
        const double alphaFade = 1.0 - std::exp(-dt / 0.008);
        const double lfoInc = (2.0 * 3.14159265358979323846 * 5.5) / sampleRate;
        const double beta = std::max(0.5, std::min(1.5, p.throatPct / 100.0));

        float blockInPeak = 0.0f;
        float blockOutPeak = 0.0f;

        for (int i = 0; i < numSamples; ++i) {
            inRing[writePtr] = in[i];
            blockInPeak = std::max(blockInPeak, std::abs(in[i]));

            if (++hopCounter >= hopSize) {
                hopCounter = 0;
                double rawFreqHz = 0.0;
                voiced = detector.detect(inRing, writePtr, rawFreqHz);
                telemetry.isVoiced.store(voiced, std::memory_order_relaxed);
                if (voiced && rawFreqHz > 0.0) {
                    // 3-frame median filter to eliminate single-frame octave glitches
                    freqHist[freqHistIdx] = rawFreqHz;
                    freqHistIdx = (freqHistIdx + 1) % 3;
                    double a = freqHist[0], b = freqHist[1], c = freqHist[2];
                    double freqHz = std::max(std::min(a, b), std::min(std::max(a, b), c));
                    if (freqHz <= 0.0) freqHz = rawFreqHz;

                    currentT0 = sampleRate / freqHz;
                    if (smoothT0 <= 1.0) smoothT0 = currentT0;
                    else smoothT0 += 0.35 * (currentT0 - smoothT0);
                    const double inCents = freqToCents(freqHz, p.tuningHz);
                    const auto snap = findNearestScaleTarget(inCents, p.rootIndex, p.halfFlat, cellStates, centOffsets);
                    telemetry.inputFreqHz.store(static_cast<float>(freqHz), std::memory_order_relaxed);
                    telemetry.deltaCents.store(static_cast<float>(snap.deltaCents), std::memory_order_relaxed);
                    telemetry.targetFreqHz.store(static_cast<float>(freqHz * std::pow(2.0, snap.deltaCents / 1200.0)), std::memory_order_relaxed);
                    if (snap.isBypassed) {
                        rTarget = 1.0;
                    } else {
                        const double f = std::max(0.0, std::min(1.0, p.flexTunePct / 100.0));
                        double flexGain = 1.0;
                        if (f > 0.0) {
                            const double hi = 20.0 + 200.0 * std::pow(1.0 - f, 1.5);
                            const double lo = 0.5 * hi;
                            const double d = std::abs(snap.deltaCents);
                            if (d >= hi) flexGain = 0.0;
                            else if (d > lo) {
                                const double u = (d - lo) / (hi - lo);
                                flexGain = 1.0 - u * u * (3.0 - 2.0 * u);
                            }
                        }
                        rTarget = std::pow(2.0, (flexGain * snap.deltaCents) / 1200.0);
                    }
                } else {
                    rTarget = 1.0;
                    telemetry.inputFreqHz.store(0.0f, std::memory_order_relaxed);
                    telemetry.targetFreqHz.store(0.0f, std::memory_order_relaxed);
                    telemetry.deltaCents.store(0.0f, std::memory_order_relaxed);
                }
            }

            rSmooth += alphaRetune * (rTarget - rSmooth);
            voicedGain += alphaFade * ((voiced ? 1.0 : 0.0) - voicedGain);
            const bool needWet = !p.bypass && (voiced || p.transposeSt != 0);
            wetGain += alphaFade * ((needWet ? 1.0 : 0.0) - wetGain);

            lfoPhase = std::fmod(lfoPhase + lfoInc, 2.0 * 3.14159265358979323846);
            const double vibCents = (p.vibratoPct / 100.0) * 50.0 * std::sin(lfoPhase) * voicedGain;
            const double corrCents = (p.correctionPct / 100.0) * 1200.0 * std::log2(rSmooth);
            const double totalCents = corrCents + p.transposeSt * 100.0 + vibCents;
            const double rTotal = std::max(0.25, std::min(4.0, std::pow(2.0, totalCents / 1200.0)));

            const double t0 = voiced ? smoothT0 : 0.015 * sampleRate;
            const double rEff = voiced ? rTotal : std::pow(2.0, (p.transposeSt * 100.0) / 1200.0);
            const double rho = p.formantOn ? (1.0 / beta) : (rEff / beta);

            synPhase += rEff / t0;
            if (synPhase >= 1.0) {
                synPhase -= 1.0;
                spawnGrain(t0, rho, safeDelay);
            }

            double outAcc = 0.0, normAcc = 0.0;
            for (auto& g : grains) {
                if (!g.active) continue;
                const double w = 0.5 * (1.0 - std::cos((2.0 * 3.14159265358979323846 * g.pos) / g.length));
                const double rIdx = g.centerRead + (g.pos - g.length * 0.5) * g.rho;
                outAcc += w * readCubic(rIdx);
                normAcc += w;
                if (++g.pos >= g.length) g.active = false;
            }

            const double yWet = (normAcc > 0.001) ? (outAcc / std::max(0.25, normAcc)) : 0.0;
            const double yDry = inRing[(writePtr - safeDelay + RING_SIZE) & RING_MASK];
            out[i] = static_cast<float>(wetGain * yWet + (1.0 - wetGain) * yDry);
            blockOutPeak = std::max(blockOutPeak, std::abs(out[i]));

            writePtr = (writePtr + 1) & RING_MASK;
        }

        telemetry.inPeak.store(blockInPeak, std::memory_order_relaxed);
        telemetry.outPeak.store(blockOutPeak, std::memory_order_relaxed);
    }

private:
    double readCubic(double idxF) const {
        const int base = static_cast<int>(std::floor(idxF));
        const double frac = idxF - base;
        const double x0 = inRing[(base - 1 + RING_SIZE) & RING_MASK];
        const double x1 = inRing[(base + RING_SIZE) & RING_MASK];
        const double x2 = inRing[(base + 1 + RING_SIZE) & RING_MASK];
        const double x3 = inRing[(base + 2 + RING_SIZE) & RING_MASK];
        const double c0 = x1;
        const double c1 = 0.5 * (x2 - x0);
        const double c2 = x0 - 2.5 * x1 + 2.0 * x2 - 0.5 * x3;
        const double c3 = 0.5 * (x3 - x0) + 1.5 * (x1 - x2);
        return ((c3 * frac + c2) * frac + c1) * frac + c0;
    }

    void spawnGrain(double t0, double rho, int safeDelay) {
        for (auto& g : grains) {
            if (!g.active) {
                const int nom = writePtr - safeDelay;
                int peak = nom;
                if (voiced) {
                    const int r = std::min(400, static_cast<int>(std::floor(0.5 * t0)));
                    float bestV = -1e9f;
                    for (int off = -r; off <= r; ++off) {
                        const float v = inRing[(nom + off + RING_SIZE) & RING_MASK];
                        if (v > bestV) { bestV = v; peak = nom + off; }
                    }
                }
                g.active = true;
                g.pos = 0;
                g.length = std::max(64, std::min(4096, static_cast<int>(std::round(2.4 * t0))));
                g.centerRead = peak;
                g.rho = rho;
                return;
            }
        }
    }

    double sampleRate = 48000.0;
    std::vector<float> inRing;
    int writePtr = 0, hopCounter = 0;
    YinDetector detector;
    std::array<uint8_t, 24> cellStates{};
    std::array<int8_t, 24> centOffsets{};
    std::array<Grain, MAX_GRAINS> grains{};
    bool voiced = false;
    double currentT0 = 218.0, smoothT0 = 218.0, rTarget = 1.0, rSmooth = 1.0;
    double voicedGain = 0.0, wetGain = 0.0, lfoPhase = 0.0, synPhase = 0.0;
    std::array<double, 3> freqHist{};
    int freqHistIdx = 0;
    Telemetry telemetry;
};

} // namespace arabtune
