/**
 * Arab-Tune v1.7 Real-Time DSP Core
 * - YIN + CMNDF Pitch Detector with parabolic interpolation & octave continuity
 * - Flex Tune, Retune Speed, Correction Amount, Vibrato, Transpose
 * - Phase-Locked TD-PSOLA Pitch Shifter with Formant Preservation & Throat Length
 * Zero heap allocations inside processSample() / processBlock().
 */

import { freqToCents, findNearestScaleTarget } from './maqamat.js';

export const INPUT_TYPE_PRESETS = {
  'Soprano':         { fMin: 190, fMax: 1200, wInt: 768 },
  'Alto-Tenor':      { fMin: 95,  fMax: 800,  wInt: 1536 },
  'Low Male':        { fMin: 55,  fMax: 450,  wInt: 2048 },
  'Instrument':      { fMin: 80,  fMax: 1600, wInt: 1448 },
  'Bass Instrument': { fMin: 30,  fMax: 400,  wInt: 2496 }
};

const RING_SIZE = 16384;
const RING_MASK = RING_SIZE - 1;
const MAX_W_BUF = 4096;
const MAX_GRAINS = 12;

export class YinPitchDetector {
  constructor(sampleRate = 48000) {
    this.sampleRate = sampleRate;
    this.winBuf = new Float32Array(MAX_W_BUF);
    this.cmndf = new Float32Array(2048);
    this.inputType = 'Alto-Tenor';
    this.isVoiced = false;
    this.prevTau = 0;
    this.voicedFrames = 0;
    this.onsetLog2 = new Float32Array(3);
    this.updatePreset('Alto-Tenor');
  }

  updatePreset(inputType) {
    const preset = INPUT_TYPE_PRESETS[inputType] || INPUT_TYPE_PRESETS['Alto-Tenor'];
    this.inputType = inputType;
    this.fMin = preset.fMin;
    this.fMax = preset.fMax;
    this.tauMin = Math.max(2, Math.floor(this.sampleRate / this.fMax));
    this.tauMax = Math.min(1800, Math.ceil(this.sampleRate / this.fMin));
    this.wInt = Math.min(preset.wInt, MAX_W_BUF - this.tauMax - 1);
    this.wBuf = this.wInt + this.tauMax;
  }

  /**
   * Detect fundamental frequency from the most recent wBuf samples in ringBuf.
   * Returns { voiced, freqHz, confidence, tau }.
   */
  detectFromRing(ringBuf, writePtr) {
    const wInt = this.wInt;
    const tauMin = this.tauMin;
    const tauMax = this.tauMax;
    const wBuf = this.wBuf;

    // Copy most recent wBuf samples into winBuf
    const startIdx = (writePtr - wBuf + RING_SIZE) & RING_MASK;
    let sumSq = 0;
    for (let i = 0; i < wBuf; i++) {
      const s = ringBuf[(startIdx + i) & RING_MASK];
      this.winBuf[i] = s;
      if (i < wInt) sumSq += s * s;
    }

    // Silence / Noise Gate (-55 dBFS)
    const rms = Math.sqrt(sumSq / wInt);
    const dbfs = 20 * Math.log10(rms + 1e-12);
    if (dbfs < -55) {
      this.isVoiced = false;
      this.voicedFrames = 0;
      return { voiced: false, freqHz: 0, confidence: 0, tau: 0 };
    }

    // Step 1 & 2: Squared Difference Function + CMNDF
    const cmndf = this.cmndf;
    cmndf[0] = 1;
    let runningSum = 0;

    for (let tau = 1; tau <= tauMax; tau++) {
      let diff = 0;
      for (let j = 0; j < wInt; j++) {
        const d = this.winBuf[j] - this.winBuf[j + tau];
        diff += d * d;
      }
      runningSum += diff;
      if (runningSum < 1e-12) {
        cmndf[tau] = 1;
      } else {
        cmndf[tau] = (diff * tau) / runningSum;
      }
    }

    // Step 3: Absolute threshold + first-dip selection
    const threshold = 0.15;
    let tauStar = -1;
    for (let tau = tauMin; tau <= tauMax; tau++) {
      if (cmndf[tau] < threshold) {
        while (tau + 1 <= tauMax && cmndf[tau + 1] < cmndf[tau]) {
          tau++;
        }
        tauStar = tau;
        break;
      }
    }

    // Fallback to global minimum if no dip below 0.15
    if (tauStar === -1) {
      let minVal = Infinity;
      for (let tau = tauMin; tau <= tauMax; tau++) {
        if (cmndf[tau] < minVal) {
          minVal = cmndf[tau];
          tauStar = tau;
        }
      }
    }

    // Continuity check for octave-error prevention
    if (this.isVoiced && this.prevTau > 0 && tauStar > 0) {
      const candidates = [Math.round(tauStar / 2), Math.round(tauStar * 2)];
      for (let cIdx = 0; cIdx < 2; cIdx++) {
        const tauOct = candidates[cIdx];
        if (tauOct >= tauMin && tauOct <= tauMax) {
          if (cmndf[tauOct] < cmndf[tauStar] + 0.08 &&
              Math.abs(Math.log2(tauOct / this.prevTau)) < Math.abs(Math.log2(tauStar / this.prevTau))) {
            tauStar = tauOct;
          }
        }
      }
    }

    const bestVal = cmndf[tauStar];
    const confidence = Math.max(0, Math.min(1, 1 - bestVal));

    // Voicing hysteresis
    if (this.isVoiced) {
      if (confidence < 0.45) {
        this.isVoiced = false;
        this.voicedFrames = 0;
        return { voiced: false, freqHz: 0, confidence, tau: 0 };
      }
    } else {
      if (confidence <= 0.65) {
        return { voiced: false, freqHz: 0, confidence, tau: 0 };
      }
      this.isVoiced = true;
      this.voicedFrames = 0;
    }

    // Step 4: Parabolic interpolation
    let tauHat = tauStar;
    if (tauStar > tauMin && tauStar < tauMax) {
      const s0 = cmndf[tauStar - 1];
      const s1 = cmndf[tauStar];
      const s2 = cmndf[tauStar + 1];
      const denom = s0 - 2 * s1 + s2;
      if (Math.abs(denom) > 1e-12) {
        const delta = Math.max(-0.5, Math.min(0.5, (s0 - s2) / (2 * denom)));
        tauHat = tauStar + delta;
      }
    }

    let freqHz = this.sampleRate / tauHat;

    // 3-frame median filter on onset to reject transient octave spikes
    if (this.voicedFrames < 3) {
      this.onsetLog2[this.voicedFrames] = Math.log2(freqHz);
      this.voicedFrames++;
      if (this.voicedFrames === 3) {
        const a = this.onsetLog2[0], b = this.onsetLog2[1], c = this.onsetLog2[2];
        const med = Math.max(Math.min(a, b), Math.min(Math.max(a, b), c));
        freqHz = Math.pow(2, med);
        tauHat = this.sampleRate / freqHz;
      }
    }

    this.prevTau = tauHat;
    return { voiced: true, freqHz, confidence, tau: tauHat };
  }
}

export function computeFlexGain(absDeltaCents, flexTunePct) {
  const f = Math.max(0, Math.min(1, flexTunePct / 100));
  if (f <= 0) return 1.0;
  const thetaHi = 20 + 200 * Math.pow(1 - f, 1.5);
  const thetaLo = 0.5 * thetaHi;
  if (absDeltaCents <= thetaLo) return 1.0;
  if (absDeltaCents >= thetaHi) return 0.0;
  const u = (absDeltaCents - thetaLo) / (thetaHi - thetaLo);
  return 1 - u * u * (3 - 2 * u);
}

/**
 * Full Arab-Tune DSP Engine (Analysis + Pitch Shifting + Formant/Throat)
 */
export class ArabTuneEngine {
  constructor(sampleRate = 48000) {
    this.sampleRate = sampleRate;
    this.inRing = new Float32Array(RING_SIZE);
    this.writePtr = 0;

    this.detector = new YinPitchDetector(sampleRate);
    this.lowLatency = false;
    this.hopSize = 256;
    this.hopCounter = 0;

    // Parameters
    this.bypass = false;
    this.correctionPct = 80;
    this.vibratoPct = 0;
    this.retuneMs = 12;
    this.flexTunePct = 0;
    this.transposeSt = 0;
    this.formantOn = false;
    this.throatPct = 100;
    this.tuningHz = 440;
    this.rootIndex = 4; // E
    this.halfFlat = true;
    this.cellStates = new Uint8Array(24);
    this.centOffsets = new Int8Array(24);

    // State
    this.rTarget = 1.0;
    this.rSmooth = 1.0;
    this.lfoPhase = 0;
    this.voicedGain = 0;
    this.wetGain = 0;
    this.lastDetection = { voiced: false, freqHz: 0, confidence: 0, tau: 0 };
    this.lastSnap = { deltaCents: 0, targetCents: 0, nearestCell: -1, isBypassed: true };

    // TD-PSOLA Grain Pool (pre-allocated, zero GC)
    this.grains = Array.from({ length: MAX_GRAINS }, () => ({
      active: false,
      pos: 0,
      length: 0,
      centerRead: 0,
      rho: 1.0
    }));
    this.synPhase = 0;
    this.currentT0 = Math.round(sampleRate / 220);
  }

  setParameters(params) {
    if (params.bypass !== undefined) this.bypass = !!params.bypass;
    if (params.lowLatency !== undefined) {
      this.lowLatency = !!params.lowLatency;
      this.hopSize = this.lowLatency ? 128 : 256;
    }
    if (params.correctionPct !== undefined) this.correctionPct = params.correctionPct;
    if (params.vibratoPct !== undefined) this.vibratoPct = params.vibratoPct;
    if (params.retuneMs !== undefined) this.retuneMs = params.retuneMs;
    if (params.flexTunePct !== undefined) this.flexTunePct = params.flexTunePct;
    if (params.transposeSt !== undefined) this.transposeSt = params.transposeSt;
    if (params.formantOn !== undefined) this.formantOn = !!params.formantOn;
    if (params.throatPct !== undefined) this.throatPct = Math.max(50, Math.min(150, params.throatPct));
    if (params.tuningHz !== undefined) this.tuningHz = params.tuningHz;
    if (params.rootIndex !== undefined) this.rootIndex = params.rootIndex;
    if (params.halfFlat !== undefined) this.halfFlat = !!params.halfFlat;
    if (params.inputType !== undefined && params.inputType !== this.detector.inputType) {
      this.detector.updatePreset(params.inputType);
    }
    if (params.cellStates) this.cellStates.set(params.cellStates);
    if (params.centOffsets) this.centOffsets.set(params.centOffsets);
  }

  _readCubic(ringIdxFloat) {
    const base = Math.floor(ringIdxFloat);
    const frac = ringIdxFloat - base;
    const x0 = this.inRing[(base - 1 + RING_SIZE) & RING_MASK];
    const x1 = this.inRing[(base + RING_SIZE) & RING_MASK];
    const x2 = this.inRing[(base + 1 + RING_SIZE) & RING_MASK];
    const x3 = this.inRing[(base + 2 + RING_SIZE) & RING_MASK];
    // Catmull-Rom cubic interpolation
    const c0 = x1;
    const c1 = 0.5 * (x2 - x0);
    const c2 = x0 - 2.5 * x1 + 2.0 * x2 - 0.5 * x3;
    const c3 = 0.5 * (x3 - x0) + 1.5 * (x1 - x2);
    return ((c3 * frac + c2) * frac + c1) * frac + c0;
  }

  _findNearestPeak(centerIdx, searchRadius) {
    let bestIdx = centerIdx;
    let bestVal = -Infinity;
    const r = Math.min(searchRadius, 400);
    for (let offset = -r; offset <= r; offset++) {
      const idx = (centerIdx + offset + RING_SIZE) & RING_MASK;
      const v = this.inRing[idx];
      if (v > bestVal) {
        bestVal = v;
        bestIdx = centerIdx + offset;
      }
    }
    return bestIdx;
  }

  _spawnGrain(t0, rho, safeDelay) {
    for (let g = 0; g < MAX_GRAINS; g++) {
      const grain = this.grains[g];
      if (!grain.active) {
        const nominalCenter = this.writePtr - safeDelay;
        const peakCenter = this.lastDetection.voiced
          ? this._findNearestPeak(nominalCenter, Math.floor(0.5 * t0))
          : nominalCenter;
        grain.active = true;
        grain.pos = 0;
        grain.length = Math.max(64, Math.min(4096, Math.round(2 * t0)));
        grain.centerRead = peakCenter;
        grain.rho = rho;
        return;
      }
    }
  }

  processBlock(input, output) {
    const fs = this.sampleRate;
    const dtSample = 1 / fs;
    const alphaRetune = this.retuneMs <= 0.1 ? 1.0 : 1 - Math.exp(-dtSample / (this.retuneMs / 1000));
    const alphaFade = 1 - Math.exp(-dtSample / 0.012);
    const lfoInc = (2 * Math.PI * 5.5) / fs;

    const beta = this.throatPct / 100;
    const corrFrac = this.correctionPct / 100;
    const vibDepthCents = (this.vibratoPct / 100) * 50;
    const transCents = this.transposeSt * 100;

    // Safe delay to prevent read-ahead under any throat/pitch rate
    const safeDelay = this.lowLatency
      ? Math.ceil(1.25 * this.detector.tauMax) + 32
      : Math.ceil(2.0 * this.detector.tauMax) + 64;

    for (let i = 0; i < input.length; i++) {
      const x = input[i];
      this.inRing[this.writePtr] = x;

      // Periodic pitch analysis every hopSize samples
      if (++this.hopCounter >= this.hopSize) {
        this.hopCounter = 0;
        const det = this.detector.detectFromRing(this.inRing, this.writePtr);
        this.lastDetection = det;

        if (det.voiced && det.freqHz > 0) {
          this.currentT0 = fs / det.freqHz;
          const inCents = freqToCents(det.freqHz, this.tuningHz);
          const snap = findNearestScaleTarget(
            inCents,
            this.rootIndex,
            this.halfFlat,
            this.cellStates,
            this.centOffsets
          );
          this.lastSnap = snap;

          if (snap.isBypassed) {
            this.rTarget = 1.0;
          } else {
            const flexGain = computeFlexGain(Math.abs(snap.deltaCents), this.flexTunePct);
            const deltaFlex = flexGain * snap.deltaCents;
            this.rTarget = Math.pow(2, deltaFlex / 1200);
          }
        } else {
          this.rTarget = 1.0;
          this.lastSnap = { deltaCents: 0, targetCents: 0, nearestCell: -1, isBypassed: true };
        }
      }

      // Smooth retune ratio
      this.rSmooth += alphaRetune * (this.rTarget - this.rSmooth);

      // Voicing & wet crossfade
      const targetVoiced = this.lastDetection.voiced ? 1.0 : 0.0;
      this.voicedGain += alphaFade * (targetVoiced - this.voicedGain);

      const needWet = !this.bypass && (
        this.lastDetection.voiced || Math.abs(this.transposeSt) > 0.01
      );
      this.wetGain += alphaFade * ((needWet ? 1.0 : 0.0) - this.wetGain);

      // Vibrato LFO
      this.lfoPhase = (this.lfoPhase + lfoInc) % (2 * Math.PI);
      const vibCents = vibDepthCents * Math.sin(this.lfoPhase) * this.voicedGain;

      // Total pitch shift ratio
      const corrCents = corrFrac * 1200 * Math.log2(this.rSmooth);
      const totalCents = corrCents + transCents + vibCents;
      const rTotal = Math.max(0.25, Math.min(4.0, Math.pow(2, totalCents / 1200)));

      // Grain synthesis rate & internal resampling rate (Formant + Throat)
      const t0 = this.lastDetection.voiced ? this.currentT0 : 0.015 * fs;
      const rEff = this.lastDetection.voiced ? rTotal : Math.pow(2, transCents / 1200);
      const rho = this.formantOn ? (1.0 / beta) : (rEff / beta);

      this.synPhase += rEff / t0;
      if (this.synPhase >= 1.0) {
        this.synPhase -= 1.0;
        this._spawnGrain(t0, rho, safeDelay);
      }

      // Overlap-add active grains
      let outAcc = 0;
      let normAcc = 0;
      for (let g = 0; g < MAX_GRAINS; g++) {
        const grain = this.grains[g];
        if (!grain.active) continue;

        const m = grain.pos;
        const lg = grain.length;
        const w = 0.5 * (1 - Math.cos((2 * Math.PI * m) / lg));
        const readIdx = grain.centerRead + (m - lg * 0.5) * grain.rho;
        outAcc += w * this._readCubic(readIdx);
        normAcc += w;

        grain.pos++;
        if (grain.pos >= lg) {
          grain.active = false;
        }
      }

      const yWet = normAcc > 0.05 ? outAcc / normAcc : 0;
      const yDry = this.inRing[(this.writePtr - safeDelay + RING_SIZE) & RING_MASK];
      output[i] = this.wetGain * yWet + (1 - this.wetGain) * yDry;

      this.writePtr = (this.writePtr + 1) & RING_MASK;
    }
  }
}
