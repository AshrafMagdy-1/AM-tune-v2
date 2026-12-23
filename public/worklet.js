import { ArabTuneEngine } from './dsp-core.js';

class ArabTuneProcessor extends AudioWorkletProcessor {
  constructor() {
    super();
    this.engine = new ArabTuneEngine(sampleRate);
    this.telemetryCounter = 0;

    this.port.onmessage = (e) => {
      const msg = e.data;
      if (!msg) return;
      if (msg.type === 'params') {
        this.engine.setParameters(msg.payload);
      }
    };
  }

  process(inputs, outputs) {
    const input = inputs[0];
    const output = outputs[0];
    if (!input || input.length === 0 || !output || output.length === 0) {
      return true;
    }

    const inCh = input[0];
    const outCh0 = output[0];
    if (!inCh || !outCh0) return true;

    this.engine.processBlock(inCh, outCh0);

    // Copy mono corrected signal to remaining output channels
    for (let c = 1; c < output.length; c++) {
      output[c].set(outCh0);
    }

    // Send UI telemetry ~30 times/sec (every 12 blocks of 128 samples)
    if (++this.telemetryCounter >= 12) {
      this.telemetryCounter = 0;
      let peakIn = 0;
      let peakOut = 0;
      for (let i = 0; i < inCh.length; i++) {
        const aIn = Math.abs(inCh[i]);
        const aOut = Math.abs(outCh0[i]);
        if (aIn > peakIn) peakIn = aIn;
        if (aOut > peakOut) peakOut = aOut;
      }

      this.port.postMessage({
        type: 'telemetry',
        voiced: this.engine.lastDetection.voiced,
        freqHz: this.engine.lastDetection.freqHz,
        confidence: this.engine.lastDetection.confidence,
        deltaCents: this.engine.lastSnap.deltaCents,
        nearestCell: this.engine.lastSnap.nearestCell,
        isBypassed: this.engine.lastSnap.isBypassed,
        peakIn,
        peakOut
      });
    }

    return true;
  }
}

registerProcessor('arab-tune-processor', ArabTuneProcessor);
