import test from 'node:test';
import assert from 'node:assert/strict';
import {
  BUILTIN_MAQAMAT,
  NOTE_INDEX_MAP,
  CELL_BYPASS,
  createGridFromIntervals,
  freqToCents,
  centsToFreq,
  findNearestScaleTarget
} from '../public/maqamat.js';
import {
  YinPitchDetector,
  ArabTuneEngine,
  computeFlexGain
} from '../public/dsp-core.js';

function genHarmonicSignal(freqHz, sampleRate, numSamples, amp = 0.4) {
  const buf = new Float32Array(numSamples);
  for (let i = 0; i < numSamples; i++) {
    const t = i / sampleRate;
    buf[i] = amp * (
      0.65 * Math.sin(2 * Math.PI * freqHz * t) +
      0.25 * Math.sin(4 * Math.PI * freqHz * t) +
      0.10 * Math.sin(6 * Math.PI * freqHz * t)
    );
  }
  return buf;
}

test('All 20 Maqamat have valid intervals, roots, and halfFlat flags', () => {
  assert.equal(BUILTIN_MAQAMAT.length, 20);
  const sikah = BUILTIN_MAQAMAT.find((m) => m.id === 'sikah');
  assert.equal(sikah.root, 'E');
  assert.equal(sikah.halfFlat, true);
  assert.deepEqual(sikah.intervals, [0, 3, 7, 11, 14, 17, 21]);

  for (const m of BUILTIN_MAQAMAT) {
    assert.ok(m.root in NOTE_INDEX_MAP, `Invalid root for ${m.id}`);
    assert.ok(m.intervals.length >= 7, `Too few intervals for ${m.id}`);
    for (const idx of m.intervals) {
      assert.ok(idx >= 0 && idx < 24, `Out of range interval ${idx} in ${m.id}`);
    }
  }
});

test('Quarter-tone snapping, centOffset, and Bypass row work accurately', () => {
  const bayati = BUILTIN_MAQAMAT.find((m) => m.id === 'bayati');
  const { cellStates, centOffsets } = createGridFromIntervals(bayati.intervals);
  const rootD = NOTE_INDEX_MAP['D']; // 2

  // E half-flat above D4 is +150 cents from D4 (6200 + 150 = 6350 cents)
  // Test input at 6362 cents (+12c sharp) -> should snap -12c to 6350c
  const snap1 = findNearestScaleTarget(6362, rootD, false, cellStates, centOffsets);
  assert.equal(snap1.isBypassed, false);
  assert.equal(snap1.nearestCell, 3);
  assert.ok(Math.abs(snap1.deltaCents - (-12)) < 1e-6);

  // Apply -25 cents (eighth-tone) on cell 3 -> target becomes 6325c, so delta from 6362c is -37c
  centOffsets[3] = -25;
  const snap2 = findNearestScaleTarget(6362, rootD, false, cellStates, centOffsets);
  assert.ok(Math.abs(snap2.deltaCents - (-37)) < 1e-6);

  // Mark cell 3 as BYPASS -> deltaCents must be 0
  cellStates[3] = CELL_BYPASS;
  const snap3 = findNearestScaleTarget(6362, rootD, false, cellStates, centOffsets);
  assert.equal(snap3.isBypassed, true);
  assert.equal(snap3.deltaCents, 0);
});

test('YIN pitch detector accurately detects all 5 Input Type presets', () => {
  const sr = 48000;
  const cases = [
    { preset: 'Soprano', freq: 523.25 },
    { preset: 'Alto-Tenor', freq: 293.66 },
    { preset: 'Low Male', freq: 98.0 },
    { preset: 'Instrument', freq: 880.0 },
    { preset: 'Bass Instrument', freq: 55.0 }
  ];

  for (const c of cases) {
    const det = new YinPitchDetector(sr);
    det.updatePreset(c.preset);
    const sig = genHarmonicSignal(c.freq, sr, 8192);
    const ring = new Float32Array(16384);
    ring.set(sig, 0);
    const res = det.detectFromRing(ring, 8192);
    assert.equal(res.voiced, true, `${c.preset} should be voiced`);
    const centsErr = Math.abs(1200 * Math.log2(res.freqHz / c.freq));
    assert.ok(centsErr < 4, `${c.preset} error ${centsErr.toFixed(2)}c too high (got ${res.freqHz})`);
  }

  // Silence gate
  const detSilent = new YinPitchDetector(sr);
  const emptyRing = new Float32Array(16384);
  const resSilent = detSilent.detectFromRing(emptyRing, 4096);
  assert.equal(resSilent.voiced, false);
});

test('Flex Tune preserves ornaments at 100% and snaps at 0%', () => {
  assert.equal(computeFlexGain(80, 0), 1.0);
  assert.equal(computeFlexGain(80, 100), 0.0);
  assert.ok(computeFlexGain(15, 100) > 0.4);
});

test('ArabTuneEngine shifts pitch cleanly with Formant, Throat, and Vibrato without NaNs', () => {
  const sr = 48000;
  const engine = new ArabTuneEngine(sr);
  const sikah = BUILTIN_MAQAMAT.find((m) => m.id === 'sikah');
  const { cellStates, centOffsets } = createGridFromIntervals(sikah.intervals);

  engine.setParameters({
    correctionPct: 100,
    retuneMs: 5,
    vibratoPct: 0,
    flexTunePct: 0,
    transposeSt: 0,
    formantOn: false,
    throatPct: 100,
    tuningHz: 440,
    rootIndex: NOTE_INDEX_MAP['E'],
    halfFlat: true,
    inputType: 'Alto-Tenor',
    cellStates,
    centOffsets
  });

  // Feed 0.5s of 326 Hz (+31c sharp relative to E4½♭ ≈ 320.24 Hz)
  const totalSamples = 24000;
  const input = genHarmonicSignal(326, sr, totalSamples, 0.35);
  const output = new Float32Array(totalSamples);
  for (let i = 0; i < totalSamples; i += 128) {
    engine.processBlock(input.subarray(i, i + 128), output.subarray(i, i + 128));
  }

  // Verify no NaNs/Infs and bounded output
  let maxAbs = 0;
  for (let i = 0; i < output.length; i++) {
    assert.ok(Number.isFinite(output[i]), `Non-finite sample at ${i}`);
    if (Math.abs(output[i]) > maxAbs) maxAbs = Math.abs(output[i]);
  }
  assert.ok(maxAbs > 0.05 && maxAbs < 1.5, `Unexpected output peak ${maxAbs}`);

  // Verify pitch in tail of output moved close to E4½♭ (~320.24 Hz)
  const tailDet = new YinPitchDetector(sr);
  const tailRing = new Float32Array(16384);
  tailRing.set(output.subarray(totalSamples - 4096), 0);
  const res = tailDet.detectFromRing(tailRing, 4096);
  assert.equal(res.voiced, true);
  const expectedHz = centsToFreq(freqToCents(329.6276, 440) - 50, 440); // E4 - 50c = 320.24 Hz
  const errCents = Math.abs(1200 * Math.log2(res.freqHz / expectedHz));
  assert.ok(errCents < 15, `Expected near ${expectedHz.toFixed(2)} Hz, got ${res.freqHz.toFixed(2)} Hz (${errCents.toFixed(1)}c)`);

  // Also verify Formant ON + Throat 120%, Transpose -5, Vibrato 40%, LowLatency ON remain finite and bounded
  engine.setParameters({ formantOn: true, throatPct: 120, transposeSt: -5, vibratoPct: 40, lowLatency: true });
  assert.equal(engine.hopSize, 128);
  const out2 = new Float32Array(4096);
  for (let i = 0; i < 4096; i += 128) {
    engine.processBlock(input.subarray(i, i + 128), out2.subarray(i, i + 128));
  }
  for (let i = 0; i < out2.length; i++) {
    assert.ok(Number.isFinite(out2[i]) && Math.abs(out2[i]) < 1.5);
  }
});
