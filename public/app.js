import {
  BUILTIN_MAQAMAT,
  NOTE_NAMES,
  NOTE_INDEX_MAP,
  CELL_OFF,
  CELL_SCALE,
  CELL_BYPASS,
  createGridFromIntervals,
  freqToCents,
  formatPitchLabel
} from './maqamat.js';
import { ArabTuneEngine } from './dsp-core.js';

const STORAGE_CUSTOM_KEY = 'arabTune_myMaqamat_v1';
const STORAGE_MOD_KEY = 'arabTune_modifiedBuiltins_v1';

// Application State
const state = {
  bypass: false,
  lowLatency: false,
  correctionPct: 80,
  vibratoPct: 0,
  retuneMs: 12,
  flexTunePct: 0,
  transposeSt: 0,
  formantOn: false,
  throatPct: 100,
  tuningHz: 440,
  rootIndex: 4, // E
  halfFlat: true,
  inputType: 'Alto-Tenor',
  selectedScaleId: 'sikah',
  cellStates: new Uint8Array(24),
  centOffsets: new Int8Array(24),
  customMaqamat: loadJson(STORAGE_CUSTOM_KEY, {}),
  modifiedBuiltins: loadJson(STORAGE_MOD_KEY, {})
};

function loadJson(key, fallback) {
  try {
    const raw = localStorage.getItem(key);
    return raw ? JSON.parse(raw) : fallback;
  } catch {
    return fallback;
  }
}

function saveJson(key, obj) {
  try {
    localStorage.setItem(key, JSON.stringify(obj));
  } catch { /* ignore storage quota */ }
}

// Audio Graph State
let audioCtx = null;
let workletNode = null;
let micStream = null;
let micSource = null;
let monitorGain = null;
let loadedBuffer = null;
let fileSource = null;
let isPlayingFile = false;
let testOsc = null;
let testOscGain = null;
let testTimer = null;
let fineTuneCellIdx = -1;

// DOM Elements
const $ = (id) => document.getElementById(id);

function initUI() {
  // Populate Root Note dropdown
  const selRoot = $('selRoot');
  NOTE_NAMES.forEach((n, idx) => {
    const opt = document.createElement('option');
    opt.value = String(idx);
    opt.textContent = n;
    selRoot.appendChild(opt);
  });

  buildMiniKeyboard();
  buildCentsGrid();
  initKnobs();
  rebuildScaleDropdown();
  loadMaqamById('sikah');
  bindEvents();
}

function buildMiniKeyboard() {
  const kb = $('miniKeyboard');
  kb.innerHTML = '';
  NOTE_NAMES.forEach((name, idx) => {
    const key = document.createElement('div');
    key.className = 'kb-key' + (name.includes('#') ? ' sharp' : '');
    key.dataset.noteIdx = String(idx);
    key.textContent = name;
    kb.appendChild(key);
  });
}

function buildCentsGrid() {
  const hdr = $('gridHeaderRow');
  const bypassRow = $('bypassRow');
  const scaleRow = $('scaleRow');

  for (let i = 0; i < 24; i++) {
    const h = document.createElement('span');
    h.className = 'cell-hdr';
    h.textContent = i % 2 === 0 ? `${i * 50}` : '½';
    hdr.appendChild(h);

    const bCell = document.createElement('button');
    bCell.type = 'button';
    bCell.className = 'cell';
    bCell.dataset.idx = String(i);
    bCell.title = `Bypass +${i * 50} cents`;
    bCell.addEventListener('click', () => toggleCell(i, CELL_BYPASS));
    bypassRow.appendChild(bCell);

    const sCell = document.createElement('button');
    sCell.type = 'button';
    sCell.className = 'cell';
    sCell.dataset.idx = String(i);
    sCell.title = `Scale +${i * 50} cents (انقر بالزر الأيمن لضبط الدرجة)`;
    sCell.addEventListener('click', () => toggleCell(i, CELL_SCALE));
    sCell.addEventListener('contextmenu', (e) => {
      e.preventDefault();
      openFineTunePopover(i, e.clientX, e.clientY);
    });
    scaleRow.appendChild(sCell);
  }
}

function toggleCell(idx, targetMode) {
  state.cellStates[idx] = state.cellStates[idx] === targetMode ? CELL_OFF : targetMode;
  renderGrid();
  renderMiniKeyboard();
  syncWorkletParams();
}

function renderGrid(liveHitCell = -1) {
  const bCells = $('bypassRow').querySelectorAll('.cell');
  const sCells = $('scaleRow').querySelectorAll('.cell');
  for (let i = 0; i < 24; i++) {
    const st = state.cellStates[i];
    bCells[i].classList.toggle('b', st === CELL_BYPASS);
    sCells[i].classList.toggle('s', st === CELL_SCALE);
    sCells[i].classList.toggle('live-hit', st === CELL_SCALE && i === liveHitCell);

    const off = state.centOffsets[i];
    sCells[i].textContent = st === CELL_SCALE && off !== 0 ? (off > 0 ? `+${off}` : `${off}`) : '';
  }
}

function renderMiniKeyboard() {
  const keys = $('miniKeyboard').querySelectorAll('.kb-key');
  keys.forEach((k) => {
    k.classList.remove('active', 'quarter');
  });

  const baseSemitone = state.rootIndex;
  const halfShift = state.halfFlat ? -1 : 0;

  for (let i = 0; i < 24; i++) {
    if (state.cellStates[i] !== CELL_SCALE) continue;
    const totalQuarters = ((baseSemitone * 2 + halfShift + i) % 24 + 24) % 24;
    const semitone = Math.floor(totalQuarters / 2);
    const isQuarter = totalQuarters % 2 === 1;
    keys[semitone].classList.add('active');
    if (isQuarter) keys[semitone].classList.add('quarter');
  }
}

function rebuildScaleDropdown() {
  const sel = $('selScale');
  sel.innerHTML = '';

  const grpBuiltin = document.createElement('optgroup');
  grpBuiltin.label = 'المقامات الأساسية';
  BUILTIN_MAQAMAT.forEach((m) => {
    const opt = document.createElement('option');
    opt.value = m.id;
    const isMod = Boolean(state.modifiedBuiltins[m.id]);
    opt.textContent = isMod ? `${m.ar} (${m.en}) *` : `${m.ar} (${m.en})`;
    grpBuiltin.appendChild(opt);
  });
  sel.appendChild(grpBuiltin);

  const customKeys = Object.keys(state.customMaqamat);
  if (customKeys.length > 0) {
    const grpCustom = document.createElement('optgroup');
    grpCustom.label = 'مقاماتي';
    customKeys.forEach((name) => {
      const opt = document.createElement('option');
      opt.value = `custom:${name}`;
      opt.textContent = `★ ${name}`;
      grpCustom.appendChild(opt);
    });
    sel.appendChild(grpCustom);
  }

  sel.value = state.selectedScaleId;
  updateMaqamActionButtons();
}

function updateMaqamActionButtons() {
  const isCustom = state.selectedScaleId.startsWith('custom:');
  const isModifiedBuiltin = !isCustom && Boolean(state.modifiedBuiltins[state.selectedScaleId]);

  $('btnSaveBuiltinMod').hidden = isCustom;
  $('btnRestoreBuiltin').hidden = !isModifiedBuiltin;
  $('btnDeleteMyMaqam').hidden = !isCustom;
}

function loadMaqamById(id) {
  state.selectedScaleId = id;

  if (id.startsWith('custom:')) {
    const name = id.slice(7);
    const item = state.customMaqamat[name];
    if (!item) return;
    state.rootIndex = item.rootIndex;
    state.halfFlat = !!item.halfFlat;
    state.cellStates = new Uint8Array(item.cellStates);
    state.centOffsets = new Int8Array(item.centOffsets);
  } else {
    const mod = state.modifiedBuiltins[id];
    const base = BUILTIN_MAQAMAT.find((m) => m.id === id) || BUILTIN_MAQAMAT[0];
    if (mod) {
      state.rootIndex = mod.rootIndex;
      state.halfFlat = !!mod.halfFlat;
      state.cellStates = new Uint8Array(mod.cellStates);
      state.centOffsets = new Int8Array(mod.centOffsets);
    } else {
      state.rootIndex = NOTE_INDEX_MAP[base.root] ?? 0;
      state.halfFlat = !!base.halfFlat;
      const grid = createGridFromIntervals(base.intervals);
      state.cellStates = grid.cellStates;
      state.centOffsets = grid.centOffsets;
    }
  }

  $('selRoot').value = String(state.rootIndex);
  $('btnHalfFlat').classList.toggle('active', state.halfFlat);
  $('selScale').value = state.selectedScaleId;

  updateMaqamActionButtons();
  renderGrid();
  renderMiniKeyboard();
  syncWorkletParams();
}

/* Rotary Knob Interaction */
function initKnobs() {
  document.querySelectorAll('.knob-wrap').forEach((wrap) => {
    const param = wrap.dataset.param;
    const min = Number(wrap.dataset.min);
    const max = Number(wrap.dataset.max);
    const def = Number(wrap.dataset.default);
    const step = Number(wrap.dataset.step);
    const unit = wrap.dataset.unit || '';

    const updateVisual = (val) => {
      const norm = (val - min) / (max - min);
      const deg = -135 + norm * 270;
      const rad = ((deg - 90) * Math.PI) / 180;
      const x2 = 23 + Math.cos(rad) * 14;
      const y2 = 23 + Math.sin(rad) * 14;
      const ptr = wrap.querySelector('.knob-ptr');
      ptr.setAttribute('x2', x2.toFixed(2));
      ptr.setAttribute('y2', y2.toFixed(2));

      // Arc path
      const startDeg = -135;
      const startRad = ((startDeg - 90) * Math.PI) / 180;
      const r = 19.5;
      const sx = 23 + Math.cos(startRad) * r;
      const sy = 23 + Math.sin(startRad) * r;
      const ex = 23 + Math.cos(rad) * r;
      const ey = 23 + Math.sin(rad) * r;
      const largeArc = deg - startDeg > 180 ? 1 : 0;
      const arc = wrap.querySelector('.knob-arc');
      if (norm <= 0.005) {
        arc.setAttribute('d', '');
      } else {
        arc.setAttribute('d', `M ${sx.toFixed(2)} ${sy.toFixed(2)} A ${r} ${r} 0 ${largeArc} 1 ${ex.toFixed(2)} ${ey.toFixed(2)}`);
      }

      const valEl = wrap.parentElement.querySelector('.sec-val');
      if (valEl) valEl.textContent = `${val}${unit}`;
    };

    updateVisual(state[param]);

    let dragging = false;
    let startY = 0;
    let startVal = state[param];

    wrap.addEventListener('pointerdown', (e) => {
      if (wrap.classList.contains('disabled')) return;
      dragging = true;
      startY = e.clientY;
      startVal = state[param];
      wrap.setPointerCapture(e.pointerId);
    });

    wrap.addEventListener('pointermove', (e) => {
      if (!dragging) return;
      const dy = startY - e.clientY;
      const range = max - min;
      const raw = startVal + (dy / 140) * range;
      const clamped = Math.max(min, Math.min(max, Math.round(raw / step) * step));
      if (clamped !== state[param]) {
        state[param] = clamped;
        updateVisual(clamped);
        syncWorkletParams();
      }
    });

    wrap.addEventListener('pointerup', () => { dragging = false; });
    wrap.addEventListener('dblclick', () => {
      if (wrap.classList.contains('disabled')) return;
      state[param] = def;
      updateVisual(def);
      syncWorkletParams();
    });
  });
}

/* Right-click Fine Tune Popover */
function openFineTunePopover(cellIdx, clientX, clientY) {
  if (state.cellStates[cellIdx] !== CELL_SCALE) {
    state.cellStates[cellIdx] = CELL_SCALE;
    renderGrid();
    renderMiniKeyboard();
  }
  fineTuneCellIdx = cellIdx;
  const pop = $('fineTunePopover');
  const val = state.centOffsets[cellIdx] || 0;
  $('popTitle').textContent = `ضبط الدرجة (+${cellIdx * 50} سنت)`;
  $('popSlider').value = String(val);
  $('popNumber').value = String(val);
  pop.hidden = false;
  pop.style.left = `${Math.min(window.innerWidth - 265, Math.max(10, clientX - 125))}px`;
  pop.style.top = `${Math.min(window.innerHeight - 140, Math.max(10, clientY - 120))}px`;
}

function setFineTuneValue(val) {
  if (fineTuneCellIdx < 0) return;
  const clamped = Math.max(-49, Math.min(49, Math.round(Number(val) || 0)));
  state.centOffsets[fineTuneCellIdx] = clamped;
  $('popSlider').value = String(clamped);
  $('popNumber').value = String(clamped);
  renderGrid();
  syncWorkletParams();
}

/* AudioWorklet & Audio I/O */
async function ensureAudioContext() {
  if (!audioCtx) {
    audioCtx = new (window.AudioContext || window.webkitAudioContext)({
      latencyHint: 'interactive'
    });
    await audioCtx.audioWorklet.addModule('./worklet.js');
    workletNode = new AudioWorkletNode(audioCtx, 'arab-tune-processor', {
      numberOfInputs: 1,
      numberOfOutputs: 1,
      outputChannelCount: [2]
    });
    monitorGain = audioCtx.createGain();
    monitorGain.gain.value = 1.0;
    workletNode.connect(monitorGain);
    monitorGain.connect(audioCtx.destination);

    workletNode.port.onmessage = (e) => {
      if (e.data?.type === 'telemetry') {
        updateTelemetryUI(e.data);
      }
    };
    syncWorkletParams();
  }
  if (audioCtx.state === 'suspended') {
    await audioCtx.resume();
  }
}

function syncWorkletParams() {
  if (!workletNode) return;
  workletNode.port.postMessage({
    type: 'params',
    payload: {
      bypass: state.bypass,
      lowLatency: state.lowLatency,
      correctionPct: state.correctionPct,
      vibratoPct: state.vibratoPct,
      retuneMs: state.retuneMs,
      flexTunePct: state.flexTunePct,
      transposeSt: state.transposeSt,
      formantOn: state.formantOn,
      throatPct: state.throatPct,
      tuningHz: state.tuningHz,
      rootIndex: state.rootIndex,
      halfFlat: state.halfFlat,
      inputType: state.inputType,
      cellStates: state.cellStates,
      centOffsets: state.centOffsets
    }
  });
}

function updateTelemetryUI(t) {
  const ind = $('pitchIndicator');
  const inPct = Math.min(100, Math.round(t.peakIn * 140));
  const outPct = Math.min(100, Math.round(t.peakOut * 140));
  $('meterIn').style.width = `${inPct}%`;
  $('meterOut').style.width = `${outPct}%`;

  if (!t.voiced || !(t.freqHz > 0)) {
    ind.classList.add('unvoiced');
    ind.classList.remove('locked');
    ind.style.left = '50%';
    $('lblInputNote').textContent = '--';
    $('lblTargetNote').textContent = '--';
    $('lblDeltaCents').textContent = '0 c';
    $('lblFreqHz').textContent = '-- Hz';
    renderGrid(-1);
    return;
  }

  ind.classList.remove('unvoiced');
  const inCents = freqToCents(t.freqHz, state.tuningHz);
  const inFmt = formatPitchLabel(inCents);
  const targetCents = inCents + (t.isBypassed ? 0 : t.deltaCents);
  const tgtFmt = formatPitchLabel(targetCents);

  $('lblInputNote').textContent = inFmt.label;
  $('lblTargetNote').textContent = t.isBypassed ? 'Bypass' : tgtFmt.label;
  $('lblFreqHz').textContent = `${t.freqHz.toFixed(1)} Hz`;

  const dev = Math.max(-100, Math.min(100, -t.deltaCents));
  const leftPct = 50 + (dev / 100) * 44;
  ind.style.left = `${leftPct.toFixed(1)}%`;
  ind.classList.toggle('locked', Math.abs(t.deltaCents) <= 12 && !t.isBypassed);
  $('lblDeltaCents').textContent = `${t.deltaCents >= 0 ? '+' : ''}${Math.round(t.deltaCents)} c`;

  renderGrid(t.nearestCell);
}

/* Event Bindings */
function bindEvents() {
  $('selRoot').addEventListener('change', (e) => {
    state.rootIndex = Number(e.target.value);
    renderMiniKeyboard();
    syncWorkletParams();
  });

  $('btnHalfFlat').addEventListener('click', () => {
    state.halfFlat = !state.halfFlat;
    $('btnHalfFlat').classList.toggle('active', state.halfFlat);
    renderMiniKeyboard();
    syncWorkletParams();
  });

  $('inpTuning').addEventListener('change', (e) => {
    const val = Math.max(415, Math.min(465, Number(e.target.value) || 440));
    state.tuningHz = val;
    e.target.value = String(val);
    syncWorkletParams();
  });

  $('selScale').addEventListener('change', (e) => {
    loadMaqamById(e.target.value);
  });

  $('selInputType').addEventListener('change', (e) => {
    state.inputType = e.target.value;
    syncWorkletParams();
  });

  $('btnFormant').addEventListener('click', () => {
    state.formantOn = !state.formantOn;
    const btn = $('btnFormant');
    btn.classList.toggle('active', state.formantOn);
    btn.textContent = state.formantOn ? 'ON' : 'OFF';
    btn.setAttribute('aria-pressed', String(state.formantOn));
    $('lblFormantLat').hidden = !state.formantOn;
    $('throatSec').querySelector('.knob-wrap').classList.toggle('disabled', !state.formantOn);
    syncWorkletParams();
  });

  $('btnBypassGlobal').addEventListener('click', () => {
    state.bypass = !state.bypass;
    $('btnBypassGlobal').classList.toggle('active', state.bypass);
    syncWorkletParams();
  });

  $('btnLowLatency').addEventListener('click', () => {
    state.lowLatency = !state.lowLatency;
    const btn = $('btnLowLatency');
    const lbl = $('lblLatencyMode');
    btn.classList.toggle('active', state.lowLatency);
    btn.textContent = state.lowLatency ? 'ON' : 'OFF';
    btn.setAttribute('aria-pressed', String(state.lowLatency));
    lbl.textContent = state.lowLatency ? '~2.7 ms' : 'Normal';
    lbl.classList.toggle('active', state.lowLatency);
    syncWorkletParams();
  });

  // v1.7 Maqam Persistence Actions
  $('btnSaveMyMaqam').addEventListener('click', () => {
    const defaultName = state.selectedScaleId.startsWith('custom:')
      ? state.selectedScaleId.slice(7)
      : '';
    const name = prompt('اكتب اسم المقام لحفظه في «مقاماتي»:', defaultName);
    if (!name || !name.trim()) return;
    const clean = name.trim();
    state.customMaqamat[clean] = {
      rootIndex: state.rootIndex,
      halfFlat: state.halfFlat,
      cellStates: Array.from(state.cellStates),
      centOffsets: Array.from(state.centOffsets)
    };
    saveJson(STORAGE_CUSTOM_KEY, state.customMaqamat);
    state.selectedScaleId = `custom:${clean}`;
    rebuildScaleDropdown();
  });

  $('btnSaveBuiltinMod').addEventListener('click', () => {
    if (state.selectedScaleId.startsWith('custom:')) return;
    state.modifiedBuiltins[state.selectedScaleId] = {
      rootIndex: state.rootIndex,
      halfFlat: state.halfFlat,
      cellStates: Array.from(state.cellStates),
      centOffsets: Array.from(state.centOffsets)
    };
    saveJson(STORAGE_MOD_KEY, state.modifiedBuiltins);
    rebuildScaleDropdown();
  });

  $('btnRestoreBuiltin').addEventListener('click', () => {
    if (state.selectedScaleId.startsWith('custom:')) return;
    delete state.modifiedBuiltins[state.selectedScaleId];
    saveJson(STORAGE_MOD_KEY, state.modifiedBuiltins);
    rebuildScaleDropdown();
    loadMaqamById(state.selectedScaleId);
  });

  $('btnDeleteMyMaqam').addEventListener('click', () => {
    if (!state.selectedScaleId.startsWith('custom:')) return;
    const name = state.selectedScaleId.slice(7);
    delete state.customMaqamat[name];
    saveJson(STORAGE_CUSTOM_KEY, state.customMaqamat);
    loadMaqamById('sikah');
    rebuildScaleDropdown();
  });

  // Popover events
  $('popClose').addEventListener('click', () => { $('fineTunePopover').hidden = true; });
  $('popSlider').addEventListener('input', (e) => setFineTuneValue(e.target.value));
  $('popNumber').addEventListener('change', (e) => setFineTuneValue(e.target.value));
  $('popReset').addEventListener('click', () => setFineTuneValue(0));
  document.querySelectorAll('.pop-btn[data-delta]').forEach((btn) => {
    btn.addEventListener('click', () => {
      const cur = state.centOffsets[fineTuneCellIdx] || 0;
      setFineTuneValue(cur + Number(btn.dataset.delta));
    });
  });

  // Live Microphone
  $('btnMic').addEventListener('click', async () => {
    if (micStream) {
      micStream.getTracks().forEach((t) => t.stop());
      micSource?.disconnect();
      micStream = null;
      micSource = null;
      $('btnMic').classList.remove('active');
      return;
    }
    try {
      await ensureAudioContext();
      micStream = await navigator.mediaDevices.getUserMedia({
        audio: { echoCancellation: false, noiseSuppression: false, autoGainControl: false }
      });
      micSource = audioCtx.createMediaStreamSource(micStream);
      micSource.connect(workletNode);
      monitorGain.gain.value = $('chkMonitor').checked ? 1.0 : 0.0;
      $('btnMic').classList.add('active');
    } catch (err) {
      alert('تعذر الوصول إلى الميكروفون: ' + err.message);
    }
  });

  $('chkMonitor').addEventListener('change', (e) => {
    if (monitorGain && micStream) {
      monitorGain.gain.value = e.target.checked ? 1.0 : 0.0;
    }
  });

  // Audio File Loader & Playback
  $('fileInput').addEventListener('change', async (e) => {
    const file = e.target.files?.[0];
    if (!file) return;
    await ensureAudioContext();
    const buf = await file.arrayBuffer();
    loadedBuffer = await audioCtx.decodeAudioData(buf);
    $('btnPlayFile').disabled = false;
    $('btnExportWav').disabled = false;
  });

  $('btnPlayFile').addEventListener('click', async () => {
    if (!loadedBuffer) return;
    await ensureAudioContext();
    if (isPlayingFile && fileSource) {
      fileSource.stop();
      fileSource.disconnect();
      isPlayingFile = false;
      $('btnPlayFile').textContent = '▶ تشغيل';
      return;
    }
    monitorGain.gain.value = 1.0;
    fileSource = audioCtx.createBufferSource();
    fileSource.buffer = loadedBuffer;
    fileSource.loop = true;
    fileSource.connect(workletNode);
    fileSource.start();
    isPlayingFile = true;
    $('btnPlayFile').textContent = '⏹ إيقاف';
  });

  // Offline WAV Export using the exact same ArabTuneEngine!
  $('btnExportWav').addEventListener('click', () => {
    if (!loadedBuffer) return;
    const sr = loadedBuffer.sampleRate;
    const inMono = loadedBuffer.getChannelData(0);
    const outMono = new Float32Array(inMono.length);
    const engine = new ArabTuneEngine(sr);
    engine.setParameters({
      bypass: state.bypass,
      lowLatency: state.lowLatency,
      correctionPct: state.correctionPct,
      vibratoPct: state.vibratoPct,
      retuneMs: state.retuneMs,
      flexTunePct: state.flexTunePct,
      transposeSt: state.transposeSt,
      formantOn: state.formantOn,
      throatPct: state.throatPct,
      tuningHz: state.tuningHz,
      rootIndex: state.rootIndex,
      halfFlat: state.halfFlat,
      inputType: state.inputType,
      cellStates: state.cellStates,
      centOffsets: state.centOffsets
    });

    const block = 128;
    for (let i = 0; i < inMono.length; i += block) {
      const end = Math.min(inMono.length, i + block);
      engine.processBlock(inMono.subarray(i, end), outMono.subarray(i, end));
    }

    const wavBlob = encodeWavMono16(outMono, sr);
    const url = URL.createObjectURL(wavBlob);
    const a = document.createElement('a');
    a.href = url;
    a.download = `arab-tune-${state.selectedScaleId}.wav`;
    a.click();
    URL.revokeObjectURL(url);
  });

  // Built-in Test Synth (sawtooth vocal-like sweep across notes)
  $('btnTestSynth').addEventListener('click', async () => {
    await ensureAudioContext();
    if (testOsc) {
      clearInterval(testTimer);
      testOsc.stop();
      testOsc.disconnect();
      testOscGain.disconnect();
      testOsc = null;
      $('btnTestSynth').classList.remove('active');
      return;
    }
    monitorGain.gain.value = 1.0;
    testOsc = audioCtx.createOscillator();
    testOsc.type = 'sawtooth';
    testOscGain = audioCtx.createGain();
    testOscGain.gain.value = 0.2;
    const lpf = audioCtx.createBiquadFilter();
    lpf.type = 'lowpass';
    lpf.frequency.value = 1400;

    testOsc.connect(lpf);
    lpf.connect(testOscGain);
    testOscGain.connect(workletNode);

    const freqs = [293.66, 325.0, 349.23, 392.0, 440.0, 466.16, 523.25, 440.0];
    let step = 0;
    testOsc.frequency.value = freqs[0];
    testOsc.start();
    testTimer = setInterval(() => {
      step = (step + 1) % freqs.length;
      if (testOsc && audioCtx) {
        testOsc.frequency.setTargetAtTime(freqs[step], audioCtx.currentTime, 0.03);
      }
    }, 650);
    $('btnTestSynth').classList.add('active');
  });
}

function encodeWavMono16(samples, sampleRate) {
  const buffer = new ArrayBuffer(44 + samples.length * 2);
  const view = new DataView(buffer);
  const writeStr = (off, s) => { for (let i = 0; i < s.length; i++) view.setUint8(off + i, s.charCodeAt(i)); };
  writeStr(0, 'RIFF');
  view.setUint32(4, 36 + samples.length * 2, true);
  writeStr(8, 'WAVE');
  writeStr(12, 'fmt ');
  view.setUint32(16, 16, true);
  view.setUint16(20, 1, true);
  view.setUint16(22, 1, true);
  view.setUint32(24, sampleRate, true);
  view.setUint32(28, sampleRate * 2, true);
  view.setUint16(32, 2, true);
  view.setUint16(34, 16, true);
  writeStr(36, 'data');
  view.setUint32(40, samples.length * 2, true);
  let offset = 44;
  for (let i = 0; i < samples.length; i++) {
    const s = Math.max(-1, Math.min(1, samples[i]));
    view.setInt16(offset, s < 0 ? s * 0x8000 : s * 0x7fff, true);
    offset += 2;
  }
  return new Blob([buffer], { type: 'audio/wav' });
}

initUI();
