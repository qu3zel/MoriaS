/* ==========================================================================
   M.O.R.I.A. — Procedural Doors of Durin & Durin Particle Canvas Engine
   Faithful web reconstruction of src/door_art.h & src/particles.h
   ========================================================================== */

(function () {
  'use strict';

  const reducedMotion = window.matchMedia('(prefers-reduced-motion: reduce)').matches;

  // Color interpolation helper (Telperion Cyan <-> Laurelin Gold)
  const SLEEP_RGB = { aura: [56, 175, 235], mid: [120, 222, 255], core: [232, 252, 255] };
  const ALARM_RGB = { aura: [220, 155, 48], mid: [245, 201, 107], core: [255, 245, 214] };

  function lerp(a, b, t) { return a + (b - a) * t; }
  function mixColor(c1, c2, t, alpha) {
    const r = Math.round(lerp(c1[0], c2[0], t));
    const g = Math.round(lerp(c1[1], c2[1], t));
    const b = Math.round(lerp(c1[2], c2[2], t));
    return `rgba(${r},${g},${b},${alpha})`;
  }

  // Stylized Elven rune glyphs drawn procedurally along the outer arch perimeter
  function drawElvenRune(ctx, idx, size) {
    const s = size * 0.48;
    ctx.beginPath();
    switch (idx % 12) {
      case 0: // Tengwa stem + arch
        ctx.moveTo(-s * 0.5, -s); ctx.lineTo(-s * 0.5, s);
        ctx.moveTo(-s * 0.5, -s * 0.15); ctx.quadraticCurveTo(s * 0.7, -s * 0.5, s * 0.5, s * 0.5);
        break;
      case 1: // Double bow
        ctx.moveTo(-s * 0.6, s * 0.9); ctx.lineTo(-s * 0.6, -s * 0.8);
        ctx.quadraticCurveTo(0, -s * 0.1, 0, s * 0.6);
        ctx.moveTo(0, -s * 0.1); ctx.quadraticCurveTo(s * 0.7, -s * 0.3, s * 0.6, s * 0.65);
        break;
      case 2: // Silme curl
        ctx.moveTo(s * 0.5, -s * 0.9); ctx.bezierCurveTo(-s * 0.7, -s * 0.4, s * 0.8, s * 0.3, -s * 0.5, s * 0.9);
        break;
      case 3: // Descender + loop
        ctx.moveTo(s * 0.4, -s * 0.9); ctx.lineTo(s * 0.4, s * 0.9);
        ctx.moveTo(s * 0.4, -s * 0.2); ctx.quadraticCurveTo(-s * 0.8, -s * 0.2, -s * 0.5, s * 0.5);
        break;
      case 4: // Lambe flourish
        ctx.moveTo(-s * 0.7, -s * 0.4); ctx.quadraticCurveTo(0, -s, s * 0.7, -s * 0.4);
        ctx.moveTo(0, -s * 0.65); ctx.quadraticCurveTo(-s * 0.3, s * 0.3, s * 0.4, s * 0.85);
        break;
      case 5: // Calma
        ctx.moveTo(s * 0.45, -s); ctx.lineTo(s * 0.45, s * 0.6);
        ctx.moveTo(s * 0.45, 0); ctx.quadraticCurveTo(-s * 0.7, -s * 0.6, -s * 0.55, s * 0.5);
        break;
      case 6: // Star dot + arc
        ctx.moveTo(-s * 0.6, s * 0.6); ctx.quadraticCurveTo(0, -s * 0.9, s * 0.6, s * 0.6);
        ctx.moveTo(-s * 0.1, -s * 0.9); ctx.lineTo(s * 0.1, -s * 0.9);
        break;
      case 7: // Vertical + twin strokes
        ctx.moveTo(0, -s); ctx.lineTo(0, s);
        ctx.moveTo(-s * 0.6, -s * 0.2); ctx.lineTo(s * 0.5, -s * 0.5);
        ctx.moveTo(-s * 0.5, s * 0.4); ctx.lineTo(s * 0.6, s * 0.15);
        break;
      case 8: // Crescent & tail
        ctx.moveTo(-s * 0.5, -s * 0.7); ctx.quadraticCurveTo(s * 0.6, 0, -s * 0.4, s * 0.85);
        ctx.moveTo(-s * 0.1, -s * 0.2); ctx.lineTo(s * 0.6, -s * 0.55);
        break;
      case 9: // High arch + serif
        ctx.moveTo(-s * 0.55, s * 0.8); ctx.lineTo(-s * 0.55, -s * 0.3);
        ctx.quadraticCurveTo(0, -s, s * 0.55, -s * 0.3); ctx.lineTo(s * 0.55, s * 0.8);
        break;
      case 10: // Vala wave
        ctx.moveTo(-s * 0.65, -s * 0.2); ctx.quadraticCurveTo(-s * 0.2, -s * 0.9, s * 0.1, 0);
        ctx.quadraticCurveTo(s * 0.35, s * 0.85, s * 0.65, s * 0.2);
        break;
      default: // Diamond rune
        ctx.moveTo(0, -s * 0.85); ctx.lineTo(s * 0.5, 0); ctx.lineTo(0, s * 0.85); ctx.lineTo(-s * 0.5, 0); ctx.closePath();
        break;
    }
    ctx.stroke();
  }

  // Draw 3-layer Ithildin glowing stroke
  function strokeIthildin(ctx, drawFn, coreW, modeT, glow) {
    ctx.lineCap = 'round';
    ctx.lineJoin = 'round';

    ctx.strokeStyle = mixColor(SLEEP_RGB.aura, ALARM_RGB.aura, modeT, 0.22 * glow);
    ctx.lineWidth = coreW + 5.2;
    ctx.beginPath(); drawFn(); ctx.stroke();

    ctx.strokeStyle = mixColor(SLEEP_RGB.mid, ALARM_RGB.mid, modeT, 0.48 * glow);
    ctx.lineWidth = coreW + 2.0;
    ctx.beginPath(); drawFn(); ctx.stroke();

    ctx.strokeStyle = mixColor(SLEEP_RGB.core, ALARM_RGB.core, modeT, 0.92 * glow);
    ctx.lineWidth = coreW;
    ctx.beginPath(); drawFn(); ctx.stroke();
  }

  function drawStar(ctx, cx, cy, rOut, rIn, points, rot) {
    ctx.beginPath();
    for (let i = 0; i < points * 2; i++) {
      const a = rot + (i * Math.PI) / points;
      const r = i % 2 === 0 ? rOut : rIn;
      const x = cx + Math.cos(a) * r;
      const y = cy + Math.sin(a) * r;
      if (i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
    }
    ctx.closePath();
  }

  // Renders full Doors of Durin into a canvas of size W x H
  function renderDurinDoor(ctx, W, H, timeSec, modeT, unlockSurge, isFullscreen) {
    ctx.clearRect(0, 0, W, H);
    const s = Math.min(W / 416, H / 576);
    const ox = (W - 416 * s) * 0.5;
    const oy = (H - 576 * s) * 0.5;

    ctx.save();
    ctx.translate(ox, oy);
    ctx.scale(s, s);

    const cx = 208;
    const archR = 194;
    const archY = 208;
    const bottomY = 562;

    // 1. Dark Moria Stone Backdrop + Moonlight Vignette
    const bgGrad = ctx.createRadialGradient(cx, 188, 24, cx, 290, 340);
    bgGrad.addColorStop(0, mixColor([18, 34, 48], [38, 30, 16], modeT, 0.98));
    bgGrad.addColorStop(0.55, '#091018');
    bgGrad.addColorStop(1, '#04070b');
    ctx.fillStyle = bgGrad;
    if (isFullscreen) {
      ctx.beginPath();
      ctx.moveTo(cx - archR, bottomY);
      ctx.lineTo(cx - archR, archY);
      ctx.arc(cx, archY, archR, Math.PI, 0, false);
      ctx.lineTo(cx + archR, bottomY);
      ctx.closePath();
      ctx.fill();
    } else {
      ctx.fillRect(0, 0, 416, 576);
    }

    // Center stone seam (glows softly on 'mellon' unlock!)
    const seamAlpha = 0.08 + unlockSurge * 0.82;
    const seamGrad = ctx.createLinearGradient(cx, 28, cx, bottomY);
    seamGrad.addColorStop(0, 'rgba(135,225,255,0)');
    seamGrad.addColorStop(0.3, mixColor(SLEEP_RGB.mid, ALARM_RGB.mid, modeT, seamAlpha));
    seamGrad.addColorStop(0.7, mixColor(SLEEP_RGB.core, ALARM_RGB.core, modeT, seamAlpha * 1.1));
    seamGrad.addColorStop(1, 'rgba(135,225,255,0)');
    ctx.strokeStyle = seamGrad;
    ctx.lineWidth = 1 + unlockSurge * 4.5;
    ctx.beginPath();
    ctx.moveTo(cx, 30);
    ctx.lineTo(cx, bottomY);
    ctx.stroke();

    const pulse = 0.86 + 0.14 * Math.sin(timeSec * 1.65) + unlockSurge * 0.45;

    // 2. Outer Archway & Inner Archway (Ithildin glow)
    strokeIthildin(ctx, () => {
      ctx.moveTo(cx - archR, bottomY);
      ctx.lineTo(cx - archR, archY);
      ctx.arc(cx, archY, archR, Math.PI, 0, false);
      ctx.lineTo(cx + archR, bottomY);
      ctx.lineTo(cx - archR, bottomY);
    }, 1.35, modeT, pulse);

    const innerR = 166;
    strokeIthildin(ctx, () => {
      ctx.moveTo(cx - innerR, bottomY - 8);
      ctx.lineTo(cx - innerR, archY);
      ctx.arc(cx, archY, innerR, Math.PI, 0, false);
      ctx.lineTo(cx + innerR, bottomY - 8);
    }, 0.95, modeT, pulse * 0.78);

    // 3. Clockwise-Flowing Outer Tengwar Rune Corridor
    const runeR = (archR + innerR) * 0.5;
    const leftLen = bottomY - archY - 12;
    const arcLen = Math.PI * runeR;
    const rightLen = leftLen;
    const totalLen = leftLen + arcLen + rightLen;
    const numRunes = 44;
    const travel = reducedMotion ? 0 : (timeSec * 18) % totalLen;

    ctx.save();
    ctx.lineCap = 'round';
    ctx.lineJoin = 'round';
    for (let i = 0; i < numRunes; i++) {
      let d = ((i / numRunes) * totalLen + travel) % totalLen;
      let rx, ry, rot;
      if (d < leftLen) {
        rx = cx - runeR;
        ry = bottomY - 10 - d;
        rot = -Math.PI * 0.5;
      } else if (d < leftLen + arcLen) {
        const a = Math.PI + ((d - leftLen) / arcLen) * Math.PI;
        rx = cx + Math.cos(a) * runeR;
        ry = archY + Math.sin(a) * runeR;
        rot = a + Math.PI * 0.5;
      } else {
        const rd = d - leftLen - arcLen;
        rx = cx + runeR;
        ry = archY + rd;
        rot = Math.PI * 0.5;
      }
      const shimmer = 0.5 + 0.5 * Math.sin(timeSec * 2.2 + i * 0.55);
      const alpha = (0.45 + 0.42 * shimmer) * Math.min(1.2, pulse);
      ctx.save();
      ctx.translate(rx, ry);
      ctx.rotate(rot);
      ctx.strokeStyle = mixColor(SLEEP_RGB.mid, ALARM_RGB.mid, modeT, alpha * 0.45);
      ctx.lineWidth = 2.6;
      drawElvenRune(ctx, i, 12);
      ctx.strokeStyle = mixColor(SLEEP_RGB.core, ALARM_RGB.core, modeT, alpha * 0.92);
      ctx.lineWidth = 1.05;
      drawElvenRune(ctx, i, 12);
      ctx.restore();
    }
    ctx.restore();

    // 4. Seven Twinkling Stars of Durin
    const starAngles = [-2.42, -2.14, -1.86, -1.57, -1.28, -1.00, -0.72];
    const starR = 128;
    for (let i = 0; i < starAngles.length; i++) {
      const a = starAngles[i];
      const sx = cx + Math.cos(a) * starR;
      const sy = archY + Math.sin(a) * starR - 10;
      const tw = reducedMotion ? 0.9 : (0.65 + 0.35 * Math.sin(timeSec * 2.8 + i * 1.15));
      ctx.save();
      drawStar(ctx, sx, sy, 8.2 * tw, 2.0, 8, Math.PI / 8);
      ctx.fillStyle = mixColor(SLEEP_RGB.aura, ALARM_RGB.aura, modeT, 0.38 * tw);
      ctx.fill();
      drawStar(ctx, sx, sy, 5.4 * tw, 1.2, 8, Math.PI / 8);
      ctx.fillStyle = mixColor(SLEEP_RGB.core, ALARM_RGB.core, modeT, 0.96 * tw);
      ctx.fill();
      ctx.restore();
    }

    // 5. Crown of Durin + Hammer & Anvil (center crest at top)
    strokeIthildin(ctx, () => {
      // Faceted Crown
      ctx.moveTo(cx - 18, 108);
      ctx.lineTo(cx - 24, 92);
      ctx.lineTo(cx - 11, 98);
      ctx.lineTo(cx, 84);
      ctx.lineTo(cx + 11, 98);
      ctx.lineTo(cx + 24, 92);
      ctx.lineTo(cx + 18, 108);
      ctx.closePath();
      // Anvil beneath crown
      ctx.moveTo(cx - 16, 114);
      ctx.lineTo(cx + 16, 114);
      ctx.lineTo(cx + 10, 121);
      ctx.lineTo(cx + 14, 126);
      ctx.lineTo(cx - 14, 126);
      ctx.lineTo(cx - 10, 121);
      ctx.closePath();
    }, 1.05, modeT, pulse * 0.95);

    // 6. Pillars & Two Trees of Valinor (Left & Right)
    for (const side of [-1, 1]) {
      const px = cx + side * 144;
      // Pillar shaft & capital
      strokeIthildin(ctx, () => {
        ctx.moveTo(px - 6, 226); ctx.lineTo(px - 6, bottomY - 10);
        ctx.moveTo(px + 6, 226); ctx.lineTo(px + 6, bottomY - 10);
        // Capital bar
        ctx.moveTo(px - 14, 218); ctx.lineTo(px + 14, 218);
        ctx.moveTo(px - 12, 225); ctx.lineTo(px + 12, 225);
      }, 0.85, modeT, pulse * 0.72);

      // Lyre-curved glowing tree vines wrapping the pillar
      strokeIthildin(ctx, () => {
        // Main S-trunk
        ctx.moveTo(px, bottomY - 14);
        ctx.bezierCurveTo(px - side * 16, 460, px + side * 18, 355, px - side * 12, 250);
        // Upper curling boughs framing the UI
        ctx.moveTo(px - side * 8, 300);
        ctx.quadraticCurveTo(px - side * 34, 255, px - side * 18, 198);
        ctx.moveTo(px - side * 6, 368);
        ctx.quadraticCurveTo(px - side * 28, 336, px - side * 14, 294);
        ctx.moveTo(px + side * 4, 424);
        ctx.quadraticCurveTo(px - side * 24, 396, px - side * 10, 356);
        // Crown blossom arc
        ctx.moveTo(px - side * 14, 214);
        ctx.quadraticCurveTo(px - side * 32, 182, px - side * 6, 166);
      }, 1.0, modeT, pulse * 0.86);
    }

    // 7. Eight-Pointed Star of Fëanor behind the Minute Medallion
    const starCy = isFullscreen ? 335 : 408;
    const feanorR = isFullscreen ? 54 : 38;
    ctx.save();
    drawStar(ctx, cx, starCy, feanorR, feanorR * 0.34, 8, (reducedMotion ? 0 : timeSec * 0.06));
    ctx.strokeStyle = mixColor(SLEEP_RGB.mid, ALARM_RGB.mid, modeT, 0.34 * pulse);
    ctx.lineWidth = 1.1;
    ctx.stroke();
    drawStar(ctx, cx, starCy, feanorR * 0.68, feanorR * 0.22, 8, Math.PI / 8 - (reducedMotion ? 0 : timeSec * 0.04));
    ctx.fillStyle = mixColor(SLEEP_RGB.aura, ALARM_RGB.aura, modeT, 0.14 * pulse);
    ctx.fill();
    ctx.restore();

    // 8. Bottom Maker's Mark (Celebrimbor / Narvi)
    strokeIthildin(ctx, () => {
      ctx.moveTo(cx - 10, bottomY - 12);
      ctx.quadraticCurveTo(cx, bottomY - 26, cx + 10, bottomY - 12);
      ctx.moveTo(cx, bottomY - 24);
      ctx.lineTo(cx, bottomY - 8);
    }, 0.9, modeT, pulse * 0.72);

    ctx.restore();
  }

  // Particle System (Ithildin motes, embers, rain streaks)
  class ParticleField {
    constructor(count) {
      this.motes = [];
      for (let i = 0; i < count; i++) {
        this.motes.push(this.spawnMote(Math.random()));
      }
      this.embers = [];
      for (let i = 0; i < 28; i++) {
        this.embers.push({
          x: Math.random(),
          y: Math.random(),
          vy: 0.04 + Math.random() * 0.08,
          vx: (Math.random() - 0.5) * 0.025,
          r: 1.0 + Math.random() * 2.0,
          phase: Math.random() * Math.PI * 2
        });
      }
      this.rain = [];
      for (let i = 0; i < 42; i++) {
        this.rain.push({
          x: Math.random(),
          y: Math.random(),
          len: 14 + Math.random() * 24,
          vy: 0.45 + Math.random() * 0.45,
          alpha: 0.14 + Math.random() * 0.22
        });
      }
    }

    spawnMote(yInit) {
      return {
        x: Math.random(),
        y: yInit !== undefined ? yInit : 1.04,
        vy: 0.008 + Math.random() * 0.018,
        vx: (Math.random() - 0.5) * 0.006,
        r: 0.8 + Math.random() * 1.9,
        phase: Math.random() * Math.PI * 2,
        star: Math.random() < 0.22
      };
    }

    stepAndDraw(ctx, W, H, dt, timeSec, modeT, fireLevel, rainLevel) {
      ctx.clearRect(0, 0, W, H);

      // Ithildin motes
      for (const m of this.motes) {
        if (!reducedMotion) {
          m.y -= m.vy * dt;
          m.x += (m.vx + Math.sin(timeSec * 0.6 + m.phase) * 0.004) * dt;
          if (m.y < -0.04) Object.assign(m, this.spawnMote(1.04));
          if (m.x < -0.02) m.x = 1.02;
          if (m.x > 1.02) m.x = -0.02;
        }
        const tw = 0.35 + 0.65 * Math.sin(timeSec * 1.8 + m.phase);
        const x = m.x * W;
        const y = m.y * H;
        if (m.star) {
          ctx.strokeStyle = mixColor(SLEEP_RGB.core, ALARM_RGB.core, modeT, 0.38 * tw);
          ctx.lineWidth = 0.9;
          const sz = m.r * 3.0;
          ctx.beginPath();
          ctx.moveTo(x - sz, y); ctx.lineTo(x + sz, y);
          ctx.moveTo(x, y - sz); ctx.lineTo(x, y + sz);
          ctx.stroke();
        } else {
          ctx.fillStyle = mixColor(SLEEP_RGB.mid, ALARM_RGB.mid, modeT, 0.34 * tw);
          ctx.beginPath();
          ctx.arc(x, y, m.r, 0, Math.PI * 2);
          ctx.fill();
        }
      }

      // Warm fireplace embers (only when fireplace audio active)
      if (fireLevel > 0.02) {
        for (const e of this.embers) {
          if (!reducedMotion) {
            e.y -= e.vy * dt * (0.6 + fireLevel * 0.7);
            e.x += (e.vx + Math.sin(timeSec * 2.1 + e.phase) * 0.018) * dt;
            if (e.y < -0.05) { e.y = 1.05; e.x = 0.15 + Math.random() * 0.7; }
          }
          const glow = (0.4 + 0.6 * Math.sin(timeSec * 5 + e.phase)) * fireLevel * 0.7;
          ctx.fillStyle = `rgba(255, 148, 72, ${glow.toFixed(3)})`;
          ctx.beginPath();
          ctx.arc(e.x * W, e.y * H, e.r, 0, Math.PI * 2);
          ctx.fill();
        }
      }

      // Rain streaks (only when rain audio active)
      if (rainLevel > 0.02) {
        ctx.strokeStyle = `rgba(155, 220, 255, ${(0.28 * rainLevel).toFixed(3)})`;
        ctx.lineWidth = 1;
        ctx.beginPath();
        for (const r of this.rain) {
          if (!reducedMotion) {
            r.y += r.vy * dt * (0.7 + rainLevel * 0.6);
            r.x -= 0.06 * dt;
            if (r.y > 1.08) { r.y = -0.08; r.x = Math.random(); }
          }
          const x = r.x * W;
          const y = r.y * H;
          ctx.moveTo(x, y);
          ctx.lineTo(x - 3, y + r.len);
        }
        ctx.stroke();
      }
    }
  }

  // Export clean controller for app.js
  window.MoriaCanvas = {
    modeTarget: 0, // 0 = sleep, 1 = alarm
    modeCur: 0,
    unlockSurge: 0,
    fireLevel: 0,
    rainLevel: 0,
    sanctuaryOpen: false,

    triggerUnlock() {
      this.unlockSurge = 1.0;
    },

    init() {
      const bgCanvas = document.getElementById('ambient-bg-canvas');
      const doorCanvas = document.getElementById('door-art-canvas');
      const sancCanvas = document.getElementById('sanctuary-canvas');
      if (!bgCanvas || !doorCanvas) return;

      const bgCtx = bgCanvas.getContext('2d');
      const doorCtx = doorCanvas.getContext('2d');
      const sancCtx = sancCanvas ? sancCanvas.getContext('2d') : null;

      const bgParticles = new ParticleField(46);
      const sancParticles = new ParticleField(62);

      function resizeCanvas(c) {
        if (!c) return;
        const dpr = Math.min(window.devicePixelRatio || 1, 2);
        const rect = c.getBoundingClientRect();
        if (rect.width === 0 || rect.height === 0) return;
        const w = Math.round(rect.width * dpr);
        const h = Math.round(rect.height * dpr);
        if (c.width !== w || c.height !== h) {
          c.width = w;
          c.height = h;
        }
      }

      const resizeAll = () => {
        resizeCanvas(bgCanvas);
        resizeCanvas(doorCanvas);
        if (this.sanctuaryOpen) resizeCanvas(sancCanvas);
      };
      this.resizeSanctuary = () => resizeCanvas(sancCanvas);

      window.addEventListener('resize', resizeAll, { passive: true });
      resizeAll();

      let lastTs = performance.now();
      const tick = (now) => {
        const dt = Math.min((now - lastTs) / 1000, 0.05);
        lastTs = now;
        const timeSec = now * 0.001;

        if (!document.hidden) {
          // Exponential smooth theme transition
          this.modeCur += (this.modeTarget - this.modeCur) * (1 - Math.exp(-5.5 * dt));
          if (this.unlockSurge > 0.002) {
            this.unlockSurge *= Math.exp(-1.5 * dt);
          } else {
            this.unlockSurge = 0;
          }

          // Background particles
          bgParticles.stepAndDraw(bgCtx, bgCanvas.width, bgCanvas.height, dt, timeSec, this.modeCur, this.fireLevel, this.rainLevel);

          // Hero Door of Durin
          if (doorCanvas.width > 0 && doorCanvas.height > 0) {
            renderDurinDoor(doorCtx, doorCanvas.width, doorCanvas.height, timeSec, this.modeCur, this.unlockSurge, false);
          }

          // Fullscreen Sanctuary Door + Particles
          if (this.sanctuaryOpen && sancCtx && sancCanvas.width > 0 && sancCanvas.height > 0) {
            sancParticles.stepAndDraw(sancCtx, sancCanvas.width, sancCanvas.height, dt, timeSec, this.modeCur, this.fireLevel, this.rainLevel);
            sancCtx.save();
            sancCtx.globalCompositeOperation = 'screen';
            renderDurinDoor(sancCtx, sancCanvas.width, sancCanvas.height, timeSec, this.modeCur, this.unlockSurge, true);
            sancCtx.restore();
          }
        }

        if (!reducedMotion) {
          requestAnimationFrame(tick);
        }
      };

      // Render immediately; keep animating unless reducedMotion
      tick(performance.now());
      this.redrawStatic = () => {
        if (reducedMotion) {
          this.modeCur = this.modeTarget;
          tick(performance.now());
        }
      };
    }
  };
})();
