/* ==========================================================================
   M.O.R.I.A. — Real-Time Web Audio API Procedural Soundscape Demo
   Mirrors the acoustic architecture of fireplace_synth.h & audio_engine.h:
   - Rumble-free 4-layer Fireplace (220-550 Hz bed, chaotic flames, dry oak crackles)
   - 3-Mode Rain (Car Interior, Light Rain, Storm)
   - 3 Alarm Melodies (Mithril Bell, Elven Harp, Khazad-dûm Horn)
   ========================================================================== */

(function () {
  'use strict';

  class MoriaWebAudio {
    constructor() {
      this.ctx = null;
      this.master = null;
      this.analyser = null;
      this.freqData = null;

      this.fireOn = false;
      this.fireVol = 0.75;
      this.rainOn = false;
      this.rainVol = 0.65;
      this.rainMode = 'car'; // 'car' | 'light' | 'storm'

      this.fireBus = null;
      this.rainBus = null;
      this.rainLp = null;
      this.rainHp = null;
      this.pinkBuf = null;
      this.whiteBuf = null;

      this.schedulerId = null;
      this.isRunning = false;
    }

    ensureContext() {
      if (this.ctx) {
        if (this.ctx.state === 'suspended') this.ctx.resume();
        return;
      }
      const AC = window.AudioContext || window.webkitAudioContext;
      this.ctx = new AC();
      const sr = this.ctx.sampleRate;

      // Master chain with soft limiter (Compressor) + Analyser
      this.master = this.ctx.createGain();
      this.master.gain.value = 0.85;

      const comp = this.ctx.createDynamicsCompressor();
      comp.threshold.value = -14;
      comp.knee.value = 18;
      comp.ratio.value = 6;
      comp.attack.value = 0.002;
      comp.release.value = 0.08;

      this.analyser = this.ctx.createAnalyser();
      this.analyser.fftSize = 128;
      this.analyser.smoothingTimeConstant = 0.82;
      this.freqData = new Uint8Array(this.analyser.frequencyBinCount);

      this.master.connect(comp);
      comp.connect(this.analyser);
      this.analyser.connect(this.ctx.destination);

      // Generate seamless 4-second Pink & White noise buffers
      const len = sr * 4;
      this.pinkBuf = this.ctx.createBuffer(2, len, sr);
      this.whiteBuf = this.ctx.createBuffer(2, len, sr);
      for (let ch = 0; ch < 2; ch++) {
        const pd = this.pinkBuf.getChannelData(ch);
        const wd = this.whiteBuf.getChannelData(ch);
        let b0 = 0, b1 = 0, b2 = 0, b3 = 0, b4 = 0, b5 = 0, b6 = 0;
        for (let i = 0; i < len; i++) {
          const w = Math.random() * 2 - 1;
          wd[i] = w;
          b0 = 0.99886 * b0 + w * 0.0555179;
          b1 = 0.99332 * b1 + w * 0.0750759;
          b2 = 0.96900 * b2 + w * 0.1538520;
          b3 = 0.86650 * b3 + w * 0.3104856;
          b4 = 0.55000 * b4 + w * 0.5329522;
          b5 = -0.7616 * b5 - w * 0.0168980;
          pd[i] = (b0 + b1 + b2 + b3 + b4 + b5 + b6 + w * 0.5362) * 0.11;
          b6 = w * 0.115926;
        }
      }

      // === FIREPLACE BUS (4th-order 185 Hz Rumble Shield -> zero uğultu) ===
      this.fireBus = this.ctx.createGain();
      this.fireBus.gain.value = 0;
      const fHp1 = this.ctx.createBiquadFilter(); fHp1.type = 'highpass'; fHp1.frequency.value = 185; fHp1.Q.value = 0.54;
      const fHp2 = this.ctx.createBiquadFilter(); fHp2.type = 'highpass'; fHp2.frequency.value = 185; fHp2.Q.value = 1.30;
      this.fireBus.connect(fHp1);
      fHp1.connect(fHp2);
      fHp2.connect(this.master);

      // Layer 1: Warm hearth bed (220-550 Hz)
      const bedSrc = this.ctx.createBufferSource();
      bedSrc.buffer = this.pinkBuf;
      bedSrc.loop = true;
      const bedHp = this.ctx.createBiquadFilter(); bedHp.type = 'highpass'; bedHp.frequency.value = 225;
      const bedLp = this.ctx.createBiquadFilter(); bedLp.type = 'lowpass'; bedLp.frequency.value = 560; bedLp.Q.value = 0.6;
      const bedGain = this.ctx.createGain(); bedGain.gain.value = 0.24;
      bedSrc.connect(bedHp); bedHp.connect(bedLp); bedLp.connect(bedGain); bedGain.connect(this.fireBus);
      bedSrc.start();

      // === RAIN BUS ===
      this.rainBus = this.ctx.createGain();
      this.rainBus.gain.value = 0;
      this.rainHp = this.ctx.createBiquadFilter(); this.rainHp.type = 'highpass'; this.rainHp.frequency.value = 160;
      this.rainLp = this.ctx.createBiquadFilter(); this.rainLp.type = 'lowpass'; this.rainLp.frequency.value = 1450; this.rainLp.Q.value = 0.65;
      const rainSrc = this.ctx.createBufferSource();
      rainSrc.buffer = this.pinkBuf;
      rainSrc.loop = true;
      const rainBedGain = this.ctx.createGain(); rainBedGain.gain.value = 0.34;
      rainSrc.connect(this.rainHp); this.rainHp.connect(this.rainLp); this.rainLp.connect(rainBedGain);
      rainBedGain.connect(this.rainBus);
      this.rainBus.connect(this.master);
      rainSrc.start();

      this.applyRainModeFilter();
      this.startScheduler();
    }

    applyRainModeFilter() {
      if (!this.ctx || !this.rainLp) return;
      const t = this.ctx.currentTime;
      if (this.rainMode === 'car') {
        this.rainHp.frequency.setTargetAtTime(150, t, 0.08);
        this.rainLp.frequency.setTargetAtTime(1350, t, 0.08);
      } else if (this.rainMode === 'light') {
        this.rainHp.frequency.setTargetAtTime(420, t, 0.08);
        this.rainLp.frequency.setTargetAtTime(3600, t, 0.08);
      } else {
        this.rainHp.frequency.setTargetAtTime(110, t, 0.08);
        this.rainLp.frequency.setTargetAtTime(2400, t, 0.08);
      }
    }

    updateGains() {
      if (!this.ctx) return;
      const t = this.ctx.currentTime;
      const fg = this.fireOn ? this.fireVol * (0.35 + 0.65 * this.fireVol) * 0.62 : 0;
      const rg = this.rainOn ? this.rainVol * (0.35 + 0.65 * this.rainVol) * 0.45 : 0;
      this.fireBus.gain.setTargetAtTime(fg, t, 0.06);
      this.rainBus.gain.setTargetAtTime(rg, t, 0.06);
      this.isRunning = this.fireOn || this.rainOn;
    }

    // Spawn chaotic flame tongue (350-1060 Hz)
    spawnFlameTongue() {
      const t = this.ctx.currentTime;
      const dur = 0.12 + Math.random() * 0.16;
      const src = this.ctx.createBufferSource();
      src.buffer = this.pinkBuf;
      src.loop = true;

      const bp = this.ctx.createBiquadFilter();
      bp.type = 'bandpass';
      bp.frequency.value = 360 + Math.random() * 680;
      bp.Q.value = 0.58;

      const env = this.ctx.createGain();
      const amp = 0.10 + Math.random() * 0.12;
      env.gain.setValueAtTime(0.0001, t);
      env.gain.linearRampToValueAtTime(amp, t + dur * 0.32);
      env.gain.exponentialRampToValueAtTime(0.0001, t + dur);

      const pan = this.ctx.createStereoPanner();
      pan.pan.value = (Math.random() - 0.5) * 0.9;

      src.connect(bp); bp.connect(env); env.connect(pan); pan.connect(this.fireBus);
      src.start(t, Math.random() * 3.2, dur + 0.02);
    }

    // Spawn multi-fiber dry oak crackle cluster (zero popping, crisp woody body)
    spawnOakCrackle(large) {
      const t0 = this.ctx.currentTime;
      const fibers = large ? (3 + Math.floor(Math.random() * 4)) : (1 + Math.floor(Math.random() * 3));
      const basePan = (Math.random() - 0.5) * 1.1;
      let offset = 0;

      for (let i = 0; i < fibers; i++) {
        const t = t0 + offset;
        const dur = large ? (0.004 + Math.random() * 0.006) : (0.002 + Math.random() * 0.004);
        const src = this.ctx.createBufferSource();
        src.buffer = this.whiteBuf;

        const bp = this.ctx.createBiquadFilter();
        bp.type = 'bandpass';
        bp.frequency.value = large ? (820 + Math.random() * 1400) : (1300 + Math.random() * 2400);
        bp.Q.value = 0.65;

        const env = this.ctx.createGain();
        const amp = (large ? 0.22 : 0.11) * Math.pow(0.72, i) * (0.7 + Math.random() * 0.45);
        env.gain.setValueAtTime(amp, t);
        env.gain.exponentialRampToValueAtTime(0.0001, t + dur);

        const pan = this.ctx.createStereoPanner();
        pan.pan.value = Math.max(-0.85, Math.min(0.85, basePan + (Math.random() - 0.5) * 0.1));

        src.connect(bp); bp.connect(env); env.connect(pan); pan.connect(this.fireBus);
        src.start(t, Math.random() * 3.5, dur + 0.01);
        offset += 0.0018 + Math.random() * 0.008;
      }
    }

    // Spawn rain droplet impact (car cabin roof/glass vs light vs storm)
    spawnRainDrop() {
      const t = this.ctx.currentTime;
      const src = this.ctx.createBufferSource();
      src.buffer = this.whiteBuf;

      const bp = this.ctx.createBiquadFilter();
      bp.type = 'bandpass';
      let dur, amp;
      if (this.rainMode === 'car') {
        const isRoof = Math.random() < 0.55;
        bp.frequency.value = isRoof ? (260 + Math.random() * 320) : (1150 + Math.random() * 1950);
        bp.Q.value = isRoof ? 1.15 : 0.85;
        dur = isRoof ? 0.018 : 0.009;
        amp = isRoof ? (0.14 + Math.random() * 0.12) : (0.09 + Math.random() * 0.09);
      } else if (this.rainMode === 'light') {
        bp.frequency.value = 1400 + Math.random() * 2800;
        bp.Q.value = 1.4;
        dur = 0.012;
        amp = 0.08 + Math.random() * 0.08;
      } else {
        bp.frequency.value = 450 + Math.random() * 2200;
        bp.Q.value = 0.75;
        dur = 0.014;
        amp = 0.16 + Math.random() * 0.16;
      }

      const env = this.ctx.createGain();
      env.gain.setValueAtTime(0.0001, t);
      env.gain.linearRampToValueAtTime(amp, t + 0.0015);
      env.gain.exponentialRampToValueAtTime(0.0001, t + dur);

      const pan = this.ctx.createStereoPanner();
      pan.pan.value = (Math.random() - 0.5) * 1.4;

      src.connect(bp); bp.connect(env); env.connect(pan); pan.connect(this.rainBus);
      src.start(t, Math.random() * 3.5, dur + 0.01);
    }

    startScheduler() {
      if (this.schedulerId) return;
      this.schedulerId = window.setInterval(() => {
        if (!this.ctx || this.ctx.state !== 'running') return;
        if (this.fireOn && this.fireVol > 0.01) {
          this.spawnFlameTongue();
          if (Math.random() < 0.65) this.spawnOakCrackle(false);
          if (Math.random() < 0.08) this.spawnOakCrackle(true);
        }
        if (this.rainOn && this.rainVol > 0.01) {
          const drops = this.rainMode === 'storm' ? 4 : (this.rainMode === 'car' ? 3 : 2);
          for (let i = 0; i < drops; i++) {
            if (Math.random() < 0.75) this.spawnRainDrop();
          }
        }
      }, 72);
    }

    // Play a short procedural preview of the 3 M.O.R.I.A. alarm melodies
    playMelody(kind) {
      this.ensureContext();
      const t0 = this.ctx.currentTime + 0.02;
      if (kind === 'bell') {
        // Mithril Bell (D Dorian crystalline bells)
        const notes = [587.33, 659.25, 880.0, 1046.5, 880.0];
        notes.forEach((f, idx) => {
          const t = t0 + idx * 0.34;
          const osc = this.ctx.createOscillator();
          const over = this.ctx.createOscillator();
          const g = this.ctx.createGain();
          osc.type = 'sine'; osc.frequency.value = f;
          over.type = 'triangle'; over.frequency.value = f * 2.756;
          const og = this.ctx.createGain(); og.gain.value = 0.14;
          g.gain.setValueAtTime(0.0001, t);
          g.gain.linearRampToValueAtTime(0.16, t + 0.015);
          g.gain.exponentialRampToValueAtTime(0.0001, t + 1.4);
          osc.connect(g); over.connect(og); og.connect(g); g.connect(this.master);
          osc.start(t); over.start(t);
          osc.stop(t + 1.45); over.stop(t + 1.45);
        });
      } else if (kind === 'harp') {
        // Elven Harp arpeggio
        const notes = [293.66, 349.23, 440.0, 523.25, 587.33, 659.25, 880.0];
        notes.forEach((f, idx) => {
          const t = t0 + idx * 0.16;
          const osc = this.ctx.createOscillator();
          const lp = this.ctx.createBiquadFilter(); lp.type = 'lowpass'; lp.frequency.value = 2600;
          const g = this.ctx.createGain();
          osc.type = 'triangle'; osc.frequency.value = f;
          g.gain.setValueAtTime(0.0001, t);
          g.gain.linearRampToValueAtTime(0.15, t + 0.01);
          g.gain.exponentialRampToValueAtTime(0.0001, t + 1.35);
          osc.connect(lp); lp.connect(g); g.connect(this.master);
          osc.start(t); osc.stop(t + 1.4);
        });
      } else {
        // Khazad-dûm Horn (warm resonant fifths)
        const freqs = [146.83, 220.0, 293.66];
        freqs.forEach((f, idx) => {
          const osc = this.ctx.createOscillator();
          const lp = this.ctx.createBiquadFilter(); lp.type = 'lowpass';
          lp.frequency.setValueAtTime(420, t0);
          lp.frequency.linearRampToValueAtTime(980, t0 + 0.55);
          lp.frequency.linearRampToValueAtTime(380, t0 + 2.2);
          const g = this.ctx.createGain();
          osc.type = 'sawtooth'; osc.frequency.value = f;
          const peak = idx === 0 ? 0.10 : (idx === 1 ? 0.08 : 0.05);
          g.gain.setValueAtTime(0.0001, t0);
          g.gain.linearRampToValueAtTime(peak, t0 + 0.45);
          g.gain.exponentialRampToValueAtTime(0.0001, t0 + 2.35);
          osc.connect(lp); lp.connect(g); g.connect(this.master);
          osc.start(t0); osc.stop(t0 + 2.4);
        });
      }
    }

    setFire(on, vol) {
      if (on) this.ensureContext();
      this.fireOn = on;
      if (vol !== undefined) this.fireVol = vol;
      this.updateGains();
    }

    setRain(on, vol, mode) {
      if (on) this.ensureContext();
      this.rainOn = on;
      if (vol !== undefined) this.rainVol = vol;
      if (mode) { this.rainMode = mode; this.applyRainModeFilter(); }
      this.updateGains();
    }

    muteAll() {
      this.fireOn = false;
      this.rainOn = false;
      this.updateGains();
    }

    getSpectrum() {
      if (!this.analyser || !this.freqData) return null;
      this.analyser.getByteFrequencyData(this.freqData);
      return this.freqData;
    }
  }

  window.MoriaAudioDemo = new MoriaWebAudio();
})();
