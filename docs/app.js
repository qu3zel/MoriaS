/* ==========================================================================
   M.O.R.I.A. — Interactive Demo, Sanctuary Modal, Visualizer & EN/TR i18n
   ========================================================================== */

(function () {
  'use strict';

  // Bilingual Dictionary (English default, Turkish toggle)
  const I18N = {
    en: {
      skip: 'Skip to main content',
      nav_demo: 'Live Demo',
      nav_sound: 'Soundscape',
      nav_features: 'Features',
      nav_download: 'Download',
      eyebrow: 'v1.2.0 · Windows 7–11 · 728 KB · Zero Dependencies',
      hero_tagline: 'Speak, friend, and rest.',
      hero_desc: 'A lightweight Windows tray sanctuary drawn in pure C++17 & GDI+ at your monitor\'s native refresh rate — combining a Sleep timer, ambient Alarm, real-time 44.1 kHz Fireplace & 3-mode Rain DSP, and Fullscreen Doors of Durin.',
      cta_download: 'Download MoriaS.exe',
      cta_sanctuary: 'Preview Sanctuary',
      spec_dsp: 'Live Procedural DSP',
      spec_vsync: 'DwmFlush Native VSync',
      spec_exe: 'Single Portable .exe',
      door_sub_sleep: 'DOORS OF DURIN — SLEEP PROTOCOL',
      door_sub_alarm: 'DOORS OF DURIN — ALARM PROTOCOL',
      mode_sleep: 'Sleep',
      mode_alarm: 'Alarm',
      status_ready: 'System ready. Doors closed.',
      status_sleep_active: 'Doors closing in:',
      status_alarm_active: 'Alarm wakes in:',
      status_unlocked: 'Speak friend, and enter. (Doors unlocked)',
      status_cancelled: 'Protocol cancelled. Doors remain open.',
      status_ringing: 'The Mithril Bell rings… (Click to dismiss)',
      input_sleep: "Minutes (or 'mellon')",
      input_alarm: 'Minutes or HH:MM',
      action_start_sleep: 'Speak friend, and enter.<br>(Start Sleep)',
      action_start_alarm: 'Set the Watch.<br>(Start Alarm)',
      action_cancel: 'Cancel Protocol',
      action_dismiss: 'Dismiss Alarm',
      demo_hearth: 'Hearth Audio',
      demo_fullscreen: 'Sanctuary',
      demo_hint: 'Try switching <strong>Sleep / Alarm</strong>, scrolling on presets, or typing <code>mellon</code> + Enter.',
      sound_kicker: 'LIVE PROCEDURAL AUDIO',
      sound_title: 'Synthesized in real time. Zero audio files.',
      sound_lead: 'Audition M.O.R.I.A.\'s acoustic soundscapes right in your browser. Every flame flicker, dry oak crackle, cabin raindrop, and Mithril chime is computed mathematically — 0% CPU when silent.',
      audio_idle: 'Click a scene or toggle to listen',
      audio_active: 'Live Web Audio DSP active',
      audio_mute: 'Mute All',
      scene_nightcar: 'Night Car',
      scene_hearth: 'Hearth',
      scene_storm: 'Storm',
      lbl_fireplace: 'Fireplace',
      lbl_rain: 'Rain',
      rain_car: 'Car Interior',
      rain_light: 'Light Rain',
      rain_storm: 'Storm',
      alarm_preview: 'Alarm tones:',
      melody_bell: 'Mithril Bell',
      melody_harp: 'Elven Harp',
      melody_horn: 'Khazad-dûm Horn',
      dsp_1_t: '4-Layer Physical Fireplace',
      dsp_1_d: 'Rumble-free warm hearth bed (220–550 Hz), 24-voice chaotic-aperiodic flame tongues, 3-scale multi-fiber dry oak crackles, and localized ember sizzle.',
      dsp_2_t: 'Lookahead Soft-Knee Bus',
      dsp_2_d: '4th-order 185 Hz rumble shield + 64-sample stereo-linked lookahead limiter keeps crackles crisp with zero popping or clipping even at 100% volume.',
      dsp_3_t: 'Car Interior Cabin Rain',
      dsp_3_d: 'Granular Poisson micro-patter paired with 4-zone fluid-structure drops on felt-damped roof, laminated windshield, side glass, and hood.',
      dsp_4_t: 'Smart Sleep Fade & Ducking',
      dsp_4_d: 'Smooth quadratic fade-out over the final 3 minutes of sleep, automatic ambient ducking when an alarm chimes, and auto-pause media at completion.',
      feat_kicker: 'CRAFTED FOR WINDOWS',
      feat_title: 'Quiet precision in every pixel.',
      feat_lead: 'Built with native Win32, GDI+, DWM, and WinMM APIs — no Electron, no webview overhead, no background bloat.',
      f1_t: 'Sleep & Alarm Modes',
      f1_d: 'Switch seamlessly between Shutdown, Suspend, Hibernate, or Screen + Audio Off — or set a wall-clock HH:MM Alarm with +5m snooze and one-click +15m extend.',
      f2_t: 'Fullscreen Sleep Sanctuary',
      f2_d: 'Optional native-resolution Doors of Durin or custom image sanctuary with adjustable night dimmer (0–75%), multi-monitor dimming, and auto-hiding glass dock.',
      f3_t: 'Native-Hz DwmFlush VSync',
      f3_d: 'Locked directly to your monitor\'s VBlank (60 / 144 / 240 / 360+ Hz) with cached offscreen buffers, Durin particles, and 0% CPU when hidden in the tray.',
      f4_t: 'Custom Elven Tray & Dialogs',
      f4_d: 'Replaces stock Windows popups with chamfered crystal tray menus and confirmation dialogs, Per-Monitor DPI v2 crispness, and a global Ctrl+Alt+M shortcut.',
      f5_t: 'Reboot-Safe & Single Instance',
      f5_d: 'Active sleep countdowns survive app restarts using wall-clock math and boot-time checks, never triggering surprise shutdowns after a reboot.',
      f6_t: 'Portable & Open Source',
      f6_d: 'One 728 KB standalone executable. No installer, no admin privileges, no network calls, no telemetry — MIT licensed C++17 source code on GitHub.',
      dl_kicker: 'LATEST RELEASE',
      dl_title: 'Enter the Doors of Durin',
      dl_lead: 'Download the portable Windows binary directly from GitHub Releases or compile it yourself with CMake and MSVC / MinGW-w64.',
      cta_notes: 'Release Notes',
      font_title: 'Ringbearer Title Font (ringbearer.ttf)',
      font_desc: 'Due to third-party font licensing, <code>ringbearer.ttf</code> is not bundled in the release. Without it, the <code>M.O.R.I.A.</code> title falls back to <em>Georgia</em>.',
      font_step1: 'Download <strong>Ringbearer</strong> by Pete Klassen from DaFont.',
      font_step2: 'Extract <code>ringbearer.ttf</code> next to <code>MoriaS.exe</code> or install it in Windows.',
      font_cta: 'Download on dafont.com',
      footer_releases: 'Releases',
      footer_disclaimer: 'Unofficial, non-commercial fan project. Not affiliated with or endorsed by the Tolkien Estate or any rights holder of The Lord of the Rings. All artwork and audio are procedurally generated in code.',
      sanctuary_sub: 'DOORS OF DURIN — SLEEP SANCTUARY',
      dock_dim: 'Night Dim',
      dock_exit: 'Exit (Esc)'
    },
    tr: {
      skip: 'Ana içeriğe geç',
      nav_demo: 'Canlı Demo',
      nav_sound: 'Ses Motoru',
      nav_features: 'Özellikler',
      nav_download: 'İndir',
      eyebrow: 'v1.2.0 · Windows 7–11 · 728 KB · Sıfır Bağımlılık',
      hero_tagline: 'Söyle dost ve dinlen.',
      hero_desc: 'Monitörünün doğal yenileme hızında saf C++17 ve GDI+ ile çizilen hafif Windows tepsi sığınağı — Uyku zamanlayıcısı, ortam Alarmları, gerçek zamanlı 44.1 kHz Şömine + 3 Modlu Yağmur DSP ve Tam Ekran Durin Kapıları bir arada.',
      cta_download: 'MoriaS.exe İndir',
      cta_sanctuary: 'Sığınağı Önizle',
      spec_dsp: 'Canlı Prosedürel DSP',
      spec_vsync: 'DwmFlush Doğal VSync',
      spec_exe: 'Tek Taşınabilir .exe',
      door_sub_sleep: "DURİN'İN KAPILARI — UYKU PROTOKOLÜ",
      door_sub_alarm: "DURİN'İN KAPILARI — ALARM PROTOKOLÜ",
      mode_sleep: 'Uyku',
      mode_alarm: 'Alarm',
      status_ready: 'Sistem hazır. Kapılar kapalı.',
      status_sleep_active: 'Kapıların kapanmasına:',
      status_alarm_active: 'Alarmın çalmasına:',
      status_unlocked: 'Dost de ve gir. (Kapılar açıldı)',
      status_cancelled: 'Protokol iptal edildi. Kapılar açık.',
      status_ringing: 'Mithril Çanı çalıyor… (Susturmak için tıkla)',
      input_sleep: "Dakika (veya 'mellon')",
      input_alarm: 'Dakika veya SS:DD',
      action_start_sleep: 'Söyle dost ve öyle gir.<br>(Uykuyu Başlat)',
      action_start_alarm: 'Nöbeti Kur.<br>(Alarmı Başlat)',
      action_cancel: 'Protokolü İptal Et',
      action_dismiss: 'Alarmı Sustur',
      demo_hearth: 'Ocak Sesi',
      demo_fullscreen: 'Tam Ekran',
      demo_hint: '<strong>Uyku / Alarm</strong> geçişini dene, süre çiplerinde kaydır veya <code>mellon</code> yazıp Enter\'a bas.',
      sound_kicker: 'CANLI PROSEDÜREL SES',
      sound_title: 'Gerçek zamanlı sentez. Sıfır ses dosyası.',
      sound_lead: 'M.O.R.I.A.\'nın fiziksel ses ortamlarını doğrudan tarayıcıda dinle. Her alev yalazı, kuru meşe çıtırtısı, araç içi yağmur damlası ve Mithril çanı matematiksel olarak üretilir — sessizken %0 CPU.',
      audio_idle: 'Dinlemek için bir sahne veya kanal aç',
      audio_active: 'Canlı Web Audio DSP etkin',
      audio_mute: 'Tümünü Sustur',
      scene_nightcar: 'Gece Yolu',
      scene_hearth: 'Ocak',
      scene_storm: 'Fırtına',
      lbl_fireplace: 'Şömine',
      lbl_rain: 'Yağmur',
      rain_car: 'Araç İçi',
      rain_light: 'Hafif Yağmur',
      rain_storm: 'Fırtına',
      alarm_preview: 'Alarm melodileri:',
      melody_bell: 'Mithril Çan',
      melody_harp: 'Elf Arpı',
      melody_horn: 'Khazad-dûm Borusu',
      dsp_1_t: '4 Katmanlı Fiziksel Şömine',
      dsp_1_d: 'Uğultusuz sıcak ocak gövdesi (220–550 Hz), 24 sesli kaotik-aperiodik alev dilleri, 3 ölçekli çok-lifli kuru meşe çıtırtıları ve yerel köz cızırtısı.',
      dsp_2_t: 'İleri-Bakışlı Yumuşak Sınırlayıcı',
      dsp_2_d: '4. derece 185 Hz uğultu kalkanı + 64 örneklik stereo ileri-bakış sınırlayıcı; %100 seste bile sıfır patlama ve sıfır klipleme.',
      dsp_3_t: 'Araç İçi Kabin Yağmuru',
      dsp_3_d: 'Granüler Poisson mikro-tıpırtı yatağı ve keçe sönümlü tavan, lamine ön cam, yan camlar ve kaput için 4 bölgeli darbe fiziği.',
      dsp_4_t: 'Akıllı Uyku Sönümü ve Kısma',
      dsp_4_d: 'Son 3 dakikada pürüzsüz ses sönümlemesi, alarm çalarken ortam sesini otomatik kısma ve süre bitince medyayı duraklatma.',
      feat_kicker: 'WINDOWS İÇİN TASARLANDI',
      feat_title: 'Her pikselde sessiz hassasiyet.',
      feat_lead: 'Saf Win32, GDI+, DWM ve WinMM API\'leri ile geliştirildi — Electron yok, webview yükü yok, arka plan ağırlığı yok.',
      f1_t: 'Uyku ve Alarm Modları',
      f1_d: 'Kapat, Uyku, Hazırda Beklet veya Ekran+Ses Kapat arasında seç — ya da SS:DD hedefli Alarm, +5 dk erteleme ve tek tık +15 dk uzatma kullan.',
      f2_t: 'Tam Ekran Uyku Sığınağı',
      f2_d: 'Yerel çözünürlükte Durin\'in Kapıları veya özel görsel, gece karartması (%0–75), çoklu monitör karartma ve kendiliğinden gizlenen cam dock.',
      f3_t: 'Doğal Hz DwmFlush VSync',
      f3_d: 'Doğrudan monitör VBlank sinyaline kilitli (60 / 144 / 240 / 360+ Hz), önbellekli çizim, Durin partikülleri ve tepside gizliyken %0 CPU.',
      f4_t: 'Özel Elf Tepsi Menüsü ve Diyaloglar',
      f4_d: 'Standart Windows menüleri yerine pahlı kristal menü ve onay pencereleri, Per-Monitor DPI v2 keskinliği ve Ctrl+Alt+M küresel kısayolu.',
      f5_t: 'Yeniden Başlatma Güvenli ve Tek Örnek',
      f5_d: 'Aktif geri sayımlar duvar saati ve sistem açılış zamanı kontrolüyle uygulama yeniden açıldığında sürer; reboot sonrası sürpriz kapanma yapmaz.',
      f6_t: 'Taşınabilir ve Açık Kaynak',
      f6_d: 'Tek 728 KB bağımsız dosya. Kurulum yok, yönetici izni yok, ağ isteği veya telemetri yok — GitHub\'da MIT lisanslı C++17 kaynak kodu.',
      dl_kicker: 'SON SÜRÜM',
      dl_title: "Durin'in Kapılarından Gir",
      dl_lead: 'Taşınabilir Windows sürümünü doğrudan GitHub Releases\'tan indir veya CMake ve MSVC / MinGW-w64 ile kendin derle.',
      cta_notes: 'Sürüm Notları',
      font_title: 'Ringbearer Başlık Yazı Tipi (ringbearer.ttf)',
      font_desc: 'Yazı tipi lisansı nedeniyle <code>ringbearer.ttf</code> sürüme eklenmemiştir. İndirilmezse <code>M.O.R.I.A.</code> başlığı <em>Georgia</em> fontuna düşer.',
      font_step1: 'DaFont üzerinden Pete Klassen\'in <strong>Ringbearer</strong> fontunu indir.',
      font_step2: '<code>ringbearer.ttf</code> dosyasını <code>MoriaS.exe</code> yanına koy veya Windows\'a yükle.',
      font_cta: "dafont.com'dan İndir",
      footer_releases: 'Sürümler',
      footer_disclaimer: 'Resmî olmayan, ticari amaç taşımayan bir hayran projesidir; Tolkien Estate veya Yüzüklerin Efendisi hak sahipleriyle ilişkili değildir. Tüm görseller ve sesler kod ile prosedürel olarak üretilir.',
      sanctuary_sub: "DURİN'İN KAPILARI — UYKU SIĞINAĞI",
      dock_dim: 'Gece Karart',
      dock_exit: 'Çıkış (Esc)'
    }
  };

  let lang = 'en';
  let mode = 'sleep'; // 'sleep' | 'alarm'
  let isActive = false;
  let isRinging = false;
  let totalSec = 3600;
  let remainSec = 3600;
  let timerId = null;
  let statusKind = 'ready'; // 'ready' | 'active' | 'unlocked' | 'cancelled' | 'ringing'

  const $ = (id) => document.getElementById(id);

  function t(key) {
    return (I18N[lang] && I18N[lang][key]) || I18N.en[key] || key;
  }

  function formatHMS(sec) {
    const s = Math.max(0, Math.floor(sec));
    const h = Math.floor(s / 3600);
    const m = Math.floor((s % 3600) / 60);
    const r = s % 60;
    return [h, m, r].map((v) => String(v).padStart(2, '0')).join(':');
  }

  function spawnRipple(el, ev) {
    const rect = el.getBoundingClientRect();
    const d = Math.max(rect.width, rect.height);
    const span = document.createElement('span');
    span.className = 'ripple-circle';
    span.style.width = span.style.height = `${d}px`;
    const cx = ev && ev.clientX ? ev.clientX - rect.left : rect.width / 2;
    const cy = ev && ev.clientY ? ev.clientY - rect.top : rect.height / 2;
    span.style.left = `${cx - d / 2}px`;
    span.style.top = `${cy - d / 2}px`;
    el.appendChild(span);
    window.setTimeout(() => span.remove(), 560);
  }

  function updatePresetHalo(minutes) {
    const chips = document.querySelectorAll('.preset-chip');
    const halo = $('preset-halo');
    let matchIdx = -1;
    chips.forEach((btn, idx) => {
      const m = Number(btn.dataset.min);
      const isMatch = m === minutes;
      btn.setAttribute('aria-pressed', String(isMatch));
      if (isMatch) matchIdx = idx;
    });
    if (halo) {
      if (matchIdx >= 0) {
        halo.style.opacity = '1';
        halo.style.transform = `translateX(${matchIdx * 100}%)`;
      } else {
        halo.style.opacity = '0';
      }
    }
  }

  function updateDoorUI() {
    document.documentElement.dataset.mode = mode;
    if (window.MoriaCanvas) {
      window.MoriaCanvas.modeTarget = mode === 'alarm' ? 1 : 0;
      if (window.MoriaCanvas.redrawStatic) window.MoriaCanvas.redrawStatic();
    }

    $('btn-mode-sleep').setAttribute('aria-pressed', String(mode === 'sleep'));
    $('btn-mode-alarm').setAttribute('aria-pressed', String(mode === 'alarm'));
    $('door-subtitle').textContent = t(mode === 'sleep' ? 'door_sub_sleep' : 'door_sub_alarm');
    $('door-input-label').textContent = t(mode === 'sleep' ? 'input_sleep' : 'input_alarm');

    const clockStr = formatHMS(remainSec);
    $('door-clock').textContent = clockStr;
    const sancClock = $('sanctuary-clock');
    if (sancClock) sancClock.textContent = clockStr;

    const pct = isActive && totalSec > 0 ? Math.min(100, Math.max(0, ((totalSec - remainSec) / totalSec) * 100)) : 0;
    $('door-progress-fill').style.width = `${pct.toFixed(2)}%`;

    const statusEl = $('door-status');
    statusEl.className = 'door-status';
    if (statusKind === 'active') {
      statusEl.textContent = `${t(mode === 'sleep' ? 'status_sleep_active' : 'status_alarm_active')} ${clockStr}`;
    } else if (statusKind === 'unlocked') {
      statusEl.textContent = t('status_unlocked');
      statusEl.classList.add('is-unlocked');
    } else if (statusKind === 'cancelled') {
      statusEl.textContent = t('status_cancelled');
    } else if (statusKind === 'ringing') {
      statusEl.textContent = t('status_ringing');
      statusEl.classList.add('is-ringing');
    } else {
      statusEl.textContent = t('status_ready');
    }

    const actionBtn = $('door-action-btn');
    const actionText = $('door-action-text');
    const extendBtn = $('door-extend-btn');

    if (isRinging) {
      actionBtn.classList.add('is-active');
      actionText.innerHTML = t('action_dismiss');
      extendBtn.classList.remove('is-visible');
    } else if (isActive) {
      actionBtn.classList.add('is-active');
      actionText.innerHTML = t('action_cancel');
      extendBtn.classList.toggle('is-visible', mode === 'sleep');
    } else {
      actionBtn.classList.remove('is-active');
      actionText.innerHTML = t(mode === 'sleep' ? 'action_start_sleep' : 'action_start_alarm');
      extendBtn.classList.remove('is-visible');
    }
  }

  function parseInputSeconds(raw) {
    const val = raw.trim().toLowerCase();
    if (val === 'mellon') return { mellon: true };
    const hhmm = /^(\d{1,2}):(\d{2})$/.exec(val);
    if (hhmm && mode === 'alarm') {
      const h = parseInt(hhmm[1], 10);
      const m = parseInt(hhmm[2], 10);
      if (h >= 0 && h <= 23 && m >= 0 && m <= 59) {
        const now = new Date();
        const target = new Date(now);
        target.setHours(h, m, 0, 0);
        if (target <= now) target.setDate(target.getDate() + 1);
        return { sec: Math.max(60, Math.round((target - now) / 1000)) };
      }
    }
    const mins = parseInt(val, 10);
    if (!Number.isNaN(mins) && mins > 0) {
      const clamped = Math.min(43200, mins);
      return { sec: clamped * 60, minutes: clamped };
    }
    return { sec: 3600, minutes: 60 };
  }

  function stopTimer(nextStatus) {
    if (timerId) {
      clearInterval(timerId);
      timerId = null;
    }
    isActive = false;
    isRinging = false;
    statusKind = nextStatus || 'cancelled';
    updateDoorUI();
  }

  function startOrToggleProtocol(ev) {
    spawnRipple($('door-action-btn'), ev);

    if (isRinging) {
      stopTimer('ready');
      return;
    }
    if (isActive) {
      stopTimer('cancelled');
      return;
    }

    const parsed = parseInputSeconds($('door-input').value);
    if (parsed.mellon) {
      if (window.MoriaCanvas) window.MoriaCanvas.triggerUnlock();
      window.MoriaAudioDemo.playMelody('bell');
      $('door-input').value = '60';
      updatePresetHalo(60);
      statusKind = 'unlocked';
      updateDoorUI();
      return;
    }

    if (parsed.minutes) {
      $('door-input').value = String(parsed.minutes);
      updatePresetHalo(parsed.minutes);
    }
    totalSec = parsed.sec;
    remainSec = parsed.sec;
    isActive = true;
    statusKind = 'active';
    updateDoorUI();

    timerId = window.setInterval(() => {
      if (remainSec > 1) {
        remainSec--;
        updateDoorUI();
      } else {
        clearInterval(timerId);
        timerId = null;
        remainSec = 0;
        isActive = false;
        if (mode === 'alarm') {
          isRinging = true;
          statusKind = 'ringing';
          window.MoriaAudioDemo.playMelody('bell');
        } else {
          statusKind = 'ready';
        }
        updateDoorUI();
      }
    }, 1000);
  }

  function applyLanguage(newLang) {
    lang = newLang === 'tr' ? 'tr' : 'en';
    document.documentElement.lang = lang;
    document.querySelectorAll('.lang-btn').forEach((b) => {
      b.setAttribute('aria-pressed', String(b.dataset.lang === lang));
    });
    document.querySelectorAll('[data-i18n]').forEach((el) => {
      const key = el.getAttribute('data-i18n');
      if (I18N[lang][key] !== undefined) el.innerHTML = I18N[lang][key];
    });
    document.querySelectorAll('[data-i18n-html]').forEach((el) => {
      const key = el.getAttribute('data-i18n-html');
      if (I18N[lang][key] !== undefined) el.innerHTML = I18N[lang][key];
    });
    syncAudioUI();
    updateDoorUI();
  }

  // Sync audio UI + particle levels
  function syncAudioUI() {
    const a = window.MoriaAudioDemo;
    const anyOn = a.fireOn || a.rainOn;
    $('audio-dot').classList.toggle('is-playing', anyOn);
    $('audio-status-label').textContent = t(anyOn ? 'audio_active' : 'audio_idle');
    $('chk-fire').setAttribute('aria-pressed', String(a.fireOn));
    $('chk-rain').setAttribute('aria-pressed', String(a.rainOn));
    $('door-quick-audio').setAttribute('aria-pressed', String(a.fireOn));
    $('dock-fire').setAttribute('aria-pressed', String(a.fireOn));
    $('dock-rain').setAttribute('aria-pressed', String(a.rainOn));
    $('rng-fire').value = String(Math.round(a.fireVol * 100));
    $('rng-rain').value = String(Math.round(a.rainVol * 100));
    $('val-fire').textContent = `${Math.round(a.fireVol * 100)}%`;
    $('val-rain').textContent = `${Math.round(a.rainVol * 100)}%`;

    document.querySelectorAll('[data-rain-mode]').forEach((b) => {
      b.setAttribute('aria-pressed', String(b.dataset.rainMode === a.rainMode));
    });

    if (window.MoriaCanvas) {
      window.MoriaCanvas.fireLevel = a.fireOn ? a.fireVol : 0;
      window.MoriaCanvas.rainLevel = a.rainOn ? a.rainVol : 0;
    }
  }

  // Subtle Realtime Audio Visualizer
  function initVisualizer() {
    const c = $('audio-viz-canvas');
    if (!c) return;
    const ctx = c.getContext('2d');
    const reduced = window.matchMedia('(prefers-reduced-motion: reduce)').matches;

    function draw(now) {
      const dpr = Math.min(window.devicePixelRatio || 1, 2);
      const rect = c.getBoundingClientRect();
      if (rect.width > 0 && rect.height > 0) {
        const w = Math.round(rect.width * dpr);
        const h = Math.round(rect.height * dpr);
        if (c.width !== w || c.height !== h) { c.width = w; c.height = h; }

        ctx.clearRect(0, 0, w, h);
        const data = window.MoriaAudioDemo.getSpectrum();
        const bars = 42;
        const barW = (w - 24 * dpr) / bars;
        const midY = h * 0.5;
        const time = now * 0.002;
        const active = window.MoriaAudioDemo.isRunning;

        for (let i = 0; i < bars; i++) {
          let val = 0.06 + 0.04 * Math.sin(time + i * 0.35);
          if (data && active) {
            const idx = Math.min(data.length - 1, Math.floor((i / bars) * (data.length * 0.72)));
            val = Math.max(val, (data[idx] / 255) * 0.92);
          }
          const bh = Math.max(3 * dpr, val * h * 0.76);
          const x = 12 * dpr + i * barW + barW * 0.22;
          const bw = Math.max(2 * dpr, barW * 0.56);
          const isWarm = window.MoriaAudioDemo.fireOn && !window.MoriaAudioDemo.rainOn;
          ctx.fillStyle = isWarm
            ? `rgba(245, 198, 107, ${(0.22 + val * 0.65).toFixed(2)})`
            : `rgba(135, 225, 255, ${(0.22 + val * 0.65).toFixed(2)})`;
          ctx.beginPath();
          ctx.roundRect(x, midY - bh * 0.5, bw, bh, 2 * dpr);
          ctx.fill();
        }
      }
      if (!reduced) requestAnimationFrame(draw);
    }
    requestAnimationFrame(draw);
  }

  // Fullscreen Sanctuary Modal
  function initSanctuary() {
    const modal = $('sanctuary-modal');
    const dock = $('sanctuary-dock');
    const dimmer = $('sanctuary-dimmer');
    let idleTimer = null;
    let lastFocus = null;

    function resetIdle() {
      dock.classList.remove('is-idle');
      if (idleTimer) clearTimeout(idleTimer);
      idleTimer = window.setTimeout(() => dock.classList.add('is-idle'), 3200);
    }

    function openSanctuary() {
      lastFocus = document.activeElement;
      modal.classList.add('is-open');
      modal.setAttribute('aria-hidden', 'false');
      document.body.style.overflow = 'hidden';
      if (window.MoriaCanvas) {
        window.MoriaCanvas.sanctuaryOpen = true;
        if (window.MoriaCanvas.resizeSanctuary) window.MoriaCanvas.resizeSanctuary();
        if (window.MoriaCanvas.redrawStatic) window.MoriaCanvas.redrawStatic();
      }
      resetIdle();
      $('dock-close').focus();
    }

    function closeSanctuary() {
      if (!modal.classList.contains('is-open')) return;
      modal.classList.remove('is-open');
      modal.setAttribute('aria-hidden', 'true');
      document.body.style.overflow = '';
      if (window.MoriaCanvas) window.MoriaCanvas.sanctuaryOpen = false;
      if (idleTimer) clearTimeout(idleTimer);
      if (lastFocus && lastFocus.focus) lastFocus.focus();
    }

    $('btn-open-sanctuary-hero').addEventListener('click', openSanctuary);
    $('door-open-sanctuary').addEventListener('click', openSanctuary);
    $('dock-close').addEventListener('click', closeSanctuary);
    modal.addEventListener('dblclick', (e) => {
      if (!dock.contains(e.target)) closeSanctuary();
    });
    modal.addEventListener('mousemove', resetIdle, { passive: true });
    window.addEventListener('keydown', (e) => {
      if (e.key === 'Escape' && modal.classList.contains('is-open')) closeSanctuary();
    });

    $('dock-dim').addEventListener('input', (e) => {
      dimmer.style.opacity = String(Number(e.target.value) / 100);
    });
    $('dock-fire').addEventListener('click', () => {
      window.MoriaAudioDemo.setFire(!window.MoriaAudioDemo.fireOn);
      syncAudioUI();
    });
    $('dock-rain').addEventListener('click', () => {
      window.MoriaAudioDemo.setRain(!window.MoriaAudioDemo.rainOn);
      syncAudioUI();
    });
  }

  // Wire all DOM events
  document.addEventListener('DOMContentLoaded', () => {
    if (window.MoriaCanvas) window.MoriaCanvas.init();
    initVisualizer();
    initSanctuary();

    // Language switch
    document.querySelectorAll('.lang-btn').forEach((btn) => {
      btn.addEventListener('click', () => applyLanguage(btn.dataset.lang));
    });

    // Mode switch
    $('btn-mode-sleep').addEventListener('click', () => {
      if (mode === 'sleep') return;
      mode = 'sleep';
      if (!isActive) statusKind = 'ready';
      updateDoorUI();
    });
    $('btn-mode-alarm').addEventListener('click', () => {
      if (mode === 'alarm') return;
      mode = 'alarm';
      if (!isActive) statusKind = 'ready';
      updateDoorUI();
    });

    // Presets
    document.querySelectorAll('.preset-chip').forEach((chip) => {
      chip.addEventListener('click', () => {
        const m = Number(chip.dataset.min);
        $('door-input').value = String(m);
        updatePresetHalo(m);
        if (!isActive) {
          totalSec = m * 60;
          remainSec = m * 60;
          updateDoorUI();
        }
      });
    });

    // Mouse wheel nudging on preset rail & input (just like the real Windows app!)
    const nudgeMinutes = (e) => {
      e.preventDefault();
      const cur = parseInt($('door-input').value, 10) || 60;
      const step = e.shiftKey ? 1 : 5;
      const next = Math.max(1, Math.min(43200, cur + (e.deltaY < 0 ? step : -step)));
      $('door-input').value = String(next);
      updatePresetHalo(next);
      if (!isActive) {
        totalSec = next * 60;
        remainSec = next * 60;
        updateDoorUI();
      }
    };
    $('preset-rail').addEventListener('wheel', nudgeMinutes, { passive: false });
    $('door-input').addEventListener('wheel', nudgeMinutes, { passive: false });

    // Input typing updates live preview & triggers on Enter
    $('door-input').addEventListener('input', () => {
      const parsed = parseInputSeconds($('door-input').value);
      if (!parsed.mellon && !isActive) {
        totalSec = parsed.sec;
        remainSec = parsed.sec;
        updatePresetHalo(parsed.minutes || -1);
        updateDoorUI();
      }
    });
    $('door-input').addEventListener('keydown', (e) => {
      if (e.key === 'Enter') startOrToggleProtocol();
    });

    // Main action & +15m extend
    $('door-action-btn').addEventListener('click', startOrToggleProtocol);
    $('door-extend-btn').addEventListener('click', () => {
      if (!isActive) return;
      totalSec += 900;
      remainSec += 900;
      updateDoorUI();
    });

    // Quick Hearth Audio button inside Door
    $('door-quick-audio').addEventListener('click', () => {
      const a = window.MoriaAudioDemo;
      a.setFire(!a.fireOn, a.fireVol);
      syncAudioUI();
    });

    // Soundscape Console Scenes
    document.querySelectorAll('.scene-pill').forEach((pill) => {
      pill.addEventListener('click', () => {
        const sc = pill.dataset.scene;
        const a = window.MoriaAudioDemo;
        document.querySelectorAll('.scene-pill').forEach((p) => p.setAttribute('aria-pressed', String(p === pill)));
        if (sc === 'nightcar') {
          a.setFire(true, 0.45);
          a.setRain(true, 0.78, 'car');
        } else if (sc === 'hearth') {
          a.setFire(true, 0.85);
          a.setRain(false, 0.40, 'car');
        } else if (sc === 'storm') {
          a.setFire(true, 0.55);
          a.setRain(true, 0.82, 'storm');
        }
        syncAudioUI();
      });
    });

    $('chk-fire').addEventListener('click', () => {
      window.MoriaAudioDemo.setFire(!window.MoriaAudioDemo.fireOn);
      syncAudioUI();
    });
    $('chk-rain').addEventListener('click', () => {
      window.MoriaAudioDemo.setRain(!window.MoriaAudioDemo.rainOn);
      syncAudioUI();
    });
    $('rng-fire').addEventListener('input', (e) => {
      const v = Number(e.target.value) / 100;
      window.MoriaAudioDemo.setFire(v > 0 ? true : false, v);
      syncAudioUI();
    });
    $('rng-rain').addEventListener('input', (e) => {
      const v = Number(e.target.value) / 100;
      window.MoriaAudioDemo.setRain(v > 0 ? true : false, v);
      syncAudioUI();
    });
    document.querySelectorAll('[data-rain-mode]').forEach((b) => {
      b.addEventListener('click', () => {
        window.MoriaAudioDemo.setRain(true, window.MoriaAudioDemo.rainVol, b.dataset.rainMode);
        syncAudioUI();
      });
    });
    $('btn-audio-stop').addEventListener('click', () => {
      window.MoriaAudioDemo.muteAll();
      document.querySelectorAll('.scene-pill').forEach((p) => p.setAttribute('aria-pressed', 'false'));
      syncAudioUI();
    });
    document.querySelectorAll('[data-melody]').forEach((b) => {
      b.addEventListener('click', () => window.MoriaAudioDemo.playMelody(b.dataset.melody));
    });

    // Subtle Scroll Reveal Observer (triggers early so fast scrolling never shows faint sections)
    const reveals = document.querySelectorAll('.reveal');
    if ('IntersectionObserver' in window && !window.matchMedia('(prefers-reduced-motion: reduce)').matches) {
      const io = new IntersectionObserver((entries) => {
        entries.forEach((entry) => {
          if (entry.isIntersecting) {
            entry.target.classList.add('is-visible');
            io.unobserve(entry.target);
          }
        });
      }, { threshold: 0.02, rootMargin: '0px 0px 60px 0px' });
      reveals.forEach((el) => io.observe(el));
    } else {
      reveals.forEach((el) => el.classList.add('is-visible'));
    }

    // Initial UI sync
    updatePresetHalo(60);
    applyLanguage('en');
  });
})();
