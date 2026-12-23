/**
 * Authoritative Arabic Maqamat (24-TET quarter-tone grid) & Scale Snapping Engine
 * Matches Arab-Tune v1.7 specification.
 */

export const NOTE_NAMES = ['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B'];

export const NOTE_INDEX_MAP = {
  'C': 0, 'C#': 1, 'Db': 1,
  'D': 2, 'D#': 3, 'Eb': 3,
  'E': 4, 'Fb': 4,
  'F': 5, 'F#': 6, 'Gb': 6,
  'G': 7, 'G#': 8, 'Ab': 8,
  'A': 9, 'A#': 10, 'Bb': 10,
  'B': 11, 'Cb': 11
};

export const CELL_OFF = 0;
export const CELL_SCALE = 1;
export const CELL_BYPASS = 2;

export const BUILTIN_MAQAMAT = [
  { id: 'sikah',        ar: 'سيكاه',       en: 'Sikah',            root: 'E',  halfFlat: true,  intervals: [0, 3, 7, 11, 14, 17, 21] },
  { id: 'rast',         ar: 'راست',        en: 'Rast',             root: 'C',  halfFlat: false, intervals: [0, 4, 7, 10, 14, 18, 21] },
  { id: 'bayati',       ar: 'بياتي',       en: 'Bayati',           root: 'D',  halfFlat: false, intervals: [0, 3, 6, 10, 14, 16, 20] },
  { id: 'saba',         ar: 'صبا',         en: 'Saba',             root: 'D',  halfFlat: false, intervals: [0, 3, 6, 8, 14, 16, 20, 22] },
  { id: 'huzam',        ar: 'هُزام',       en: 'Huzam',            root: 'E',  halfFlat: true,  intervals: [0, 3, 7, 9, 15, 17, 21] },
  { id: 'hijaz',        ar: 'حجاز',        en: 'Hijaz',            root: 'D',  halfFlat: false, intervals: [0, 2, 8, 10, 14, 17, 20] },
  { id: 'nahawand',     ar: 'نهاوند',      en: 'Nahawand',         root: 'C',  halfFlat: false, intervals: [0, 4, 6, 10, 14, 16, 22] },
  { id: 'kurd',         ar: 'كرد',         en: 'Kurd',             root: 'D',  halfFlat: false, intervals: [0, 2, 6, 10, 14, 16, 20] },
  { id: 'ajam',         ar: 'عجم',         en: 'Ajam',             root: 'A#', halfFlat: false, intervals: [0, 4, 8, 10, 14, 18, 22] },
  { id: 'iraq',         ar: 'عراق',        en: 'Iraq',             root: 'B',  halfFlat: true,  intervals: [0, 3, 7, 10, 13, 17, 21] },
  { id: 'ajamUshairan', ar: 'عجم عشيران',  en: 'Ajam Ushairan',    root: 'A#', halfFlat: false, intervals: [0, 4, 8, 10, 14, 18, 22] },
  { id: 'hijazKar',     ar: 'حجاز كار',    en: 'Hijaz Kar',        root: 'C',  halfFlat: false, intervals: [0, 2, 8, 10, 14, 16, 22] },
  { id: 'nawaAthar',    ar: 'نوا أثر',     en: 'Nawa Athar',       root: 'C',  halfFlat: false, intervals: [0, 4, 6, 12, 14, 16, 22] },
  { id: 'atharKurd',    ar: 'أثر كرد',     en: 'Athar Kurd',       root: 'C',  halfFlat: false, intervals: [0, 2, 6, 12, 14, 16, 22] },
  { id: 'bastanikar',   ar: 'بسته نكار',   en: 'Bastanikar',       root: 'B',  halfFlat: true,  intervals: [0, 3, 7, 10, 13, 15, 21, 23] },
  { id: 'jiharkah',     ar: 'جهاركاه',     en: 'Jiharkah',         root: 'F',  halfFlat: false, intervals: [0, 4, 8, 10, 14, 18, 21] },
  { id: 'shuri',        ar: 'شوري',        en: 'Bayati Shuri',     root: 'D',  halfFlat: false, intervals: [0, 3, 6, 10, 12, 18, 20] },
  { id: 'muhayyar',     ar: 'محير',        en: 'Muhayyar',         root: 'D',  halfFlat: false, intervals: [0, 3, 6, 10, 14, 17, 20] },
  { id: 'chromatic12',  ar: 'كروماتيك 12', en: 'Chromatic 12-TET', root: 'C',  halfFlat: false, intervals: [0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22] },
  { id: 'chromatic24',  ar: 'كروماتيك 24', en: 'Chromatic 24-TET', root: 'C',  halfFlat: false, intervals: Array.from({ length: 24 }, (_, i) => i) }
];

export function createGridFromIntervals(intervals, centOffsets = null) {
  const cellStates = new Uint8Array(24);
  const offsets = new Int8Array(24);
  for (const idx of intervals) {
    if (idx >= 0 && idx < 24) {
      cellStates[idx] = CELL_SCALE;
    }
  }
  if (centOffsets) {
    for (let i = 0; i < 24; i++) {
      offsets[i] = Math.max(-49, Math.min(49, Math.round(centOffsets[i] || 0)));
    }
  }
  return { cellStates, centOffsets: offsets };
}

/**
 * Convert frequency in Hz to absolute cents (A4 = 6900 cents at tuningHz = 440).
 */
export function freqToCents(freqHz, tuningHz = 440) {
  if (!(freqHz > 0) || !(tuningHz > 0)) return 0;
  return 6900 + 1200 * Math.log2(freqHz / tuningHz);
}

/**
 * Convert absolute cents back to Hz.
 */
export function centsToFreq(cents, tuningHz = 440) {
  return tuningHz * Math.pow(2, (cents - 6900) / 1200);
}

/**
 * Format an absolute cent value to note name + quarter-tone indicator + cent deviation.
 */
export function formatPitchLabel(cents) {
  const nearestQuarter = Math.round(cents / 50);
  const quarterDev = cents - nearestQuarter * 50;
  const note24 = ((nearestQuarter % 24) + 24) % 24;
  const octave = Math.floor(nearestQuarter / 24) - 1;
  const isHalfSharp = note24 % 2 === 1;
  const semitoneIdx = Math.floor(note24 / 2);
  const baseName = NOTE_NAMES[semitoneIdx];
  const label = isHalfSharp ? `${baseName}½♯${octave}` : `${baseName}${octave}`;
  return { label, deviationCents: quarterDev, note24, octave };
}

/**
 * Find nearest active (SCALE or BYPASS) cell on the 24-TET grid.
 * Returns { deltaCents, targetCents, nearestCell, isBypassed }.
 */
export function findNearestScaleTarget(inputCents, rootIndex, halfFlat, cellStates, centOffsets) {
  const effectiveRootCents = rootIndex * 100 - (halfFlat ? 50 : 0);
  const relCents = inputCents - effectiveRootCents;
  const modCents = ((relCents % 1200) + 1200) % 1200;

  let bestIdx = -1;
  let bestAbsDist = Infinity;
  let bestDelta = 0;

  for (let i = 0; i < 24; i++) {
    const state = cellStates[i];
    if (state === CELL_OFF) continue;

    const cellCents = 50 * i + (centOffsets ? centOffsets[i] : 0);
    const delta = ((((cellCents - modCents + 600) % 1200) + 1200) % 1200) - 600;
    const absD = Math.abs(delta);
    if (absD < bestAbsDist) {
      bestAbsDist = absD;
      bestIdx = i;
      bestDelta = delta;
    }
  }

  if (bestIdx === -1) {
    return { deltaCents: 0, targetCents: inputCents, nearestCell: -1, isBypassed: true };
  }

  if (cellStates[bestIdx] === CELL_BYPASS) {
    return { deltaCents: 0, targetCents: inputCents, nearestCell: bestIdx, isBypassed: true };
  }

  return {
    deltaCents: bestDelta,
    targetCents: inputCents + bestDelta,
    nearestCell: bestIdx,
    isBypassed: false
  };
}
