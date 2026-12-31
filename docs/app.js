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
      eyebrow: 'v1.2.0 · Windows 7–11 · Portable',
      hero_tagline: 'Speak, friend, and rest.',
      hero_desc: 'A lightweight Windows tray sanctuary with a Sleep timer, ambient Alarm, cozy Fireplace & Rain sounds, and Fullscreen Doors of Durin.',
      cta_download: 'Download MoriaS.exe',
      cta_sanctuary: 'Preview Sanctuary',
      spec_exe: 'Single Portable .exe',
      spec_idle: 'When Hidden in Tray',
      spec_noinstall_val: 'No Install',
      spec_noinstall_lbl: 'Windows 7–11',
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
      sound_kicker: 'AMBIENT SOUNDSCAPE',
      sound_title: 'Cozy fire & rain. Zero audio files.',
      sound_lead: 'Try M.O.R.I.A.\'s built-in ambient sounds right in your browser — warm crackling hearth, three rain atmospheres, and gentle wake-up tones.',
      audio_idle: 'Click a scene or toggle to listen',
      audio_active: 'Playing live preview',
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
      dsp_1_t: 'Warm Fireplace',
      dsp_1_tag: 'Hearth',
      dsp_1_d: 'Soft burning flames, natural dry oak crackles, and gentle glowing embers — balanced for rest with no harsh rumble or sudden pops.',
      dsp_2_t: 'Car Interior Rain',
      dsp_2_tag: 'Default',
      dsp_2_d: 'Soft raindrops tapping on a car roof, windshield, and side windows — cozy, sheltered cabin acoustics.',
      dsp_3_t: 'Light Rain & Storm',
      dsp_3_tag: '3 Modes',
      dsp_3_d: 'Switch smoothly between sheltered Car Interior, gentle outdoor Light Rain, or a deep Storm with distant thunder.',
      dsp_4_t: 'Sleep Fade & Alarm Tones',
      dsp_4_tag: '3 min Fade',
      dsp_4_d: 'Gently fades ambient sound over the final 3 minutes of sleep, pauses open media automatically, and wakes you with Mithril Bell, Elven Harp, or Khazad-dûm Horn.',
      feat_kicker: 'CRAFTED FOR WINDOWS',
      feat_title: 'Quiet precision in every pixel.',
      feat_lead: 'Built natively for Windows — lightweight, fast, and stays out of your way.',
      f1_t: 'Sleep & Alarm Modes',
      f1_d: 'Shutdown, Sleep, Hibernate, or Screen + Audio Off — plus an HH:MM Alarm with +5m snooze and one-click +15m extend.',
      f2_t: 'Fullscreen Sleep Sanctuary',
      f2_d: 'Optional fullscreen Doors of Durin or your own custom wallpaper with night dimmer (0–75%), multi-monitor dimming, and an auto-hiding dock.',
      f3_t: 'Fluid, Low-Impact Motion',
      f3_d: 'Silky animations and drifting Durin particles that stay smooth on any display, using 0% CPU when hidden in the tray.',
      f4_t: 'Custom Moria Tray & Menus',
      f4_d: 'Matching crystal tray right-click menu and dialogs, sharp scaling on any screen, and a global Ctrl+Alt+M shortcut.',
      f5_t: 'Safe Restarts & Timers',
      f5_d: 'Active timers stay accurate even if the app restarts, and never trigger surprise shutdowns after a reboot.',
      f6_t: 'Portable & Open Source',
      f6_d: 'One 728 KB standalone file. No installer, no admin rights, no tracking — free and open source under the MIT License.',
      craft_kicker: 'LIGHTWEIGHT BY DESIGN',
      craft_title: 'Native footprint, zero background bloat.',
      led_col_metric: 'Metric',
      led_col_other: 'Web / Electron Apps',
      led_r1_k: 'File size',
      led_r1_o: '80–200 MB installer',
      led_r2_k: 'Idle in tray',
      led_r2_m: '0% CPU',
      led_r2_o: 'Background timers',
      led_r3_k: 'Audio files',
      led_r3_m: '0 KB (live audio)',
      led_r3_o: 'Looped MP3 seams',
      led_r4_k: 'Refresh sync',
      led_r4_o: 'Fixed 60 Hz',
      led_r5_k: 'Privacy',
      led_r5_m: '100% offline',
      led_r5_o: 'Update / telemetry pings',
      keys_kicker: 'QUICK CONTROLS',
      keys_title: 'Built for effortless night-time control.',
      key_scroll: 'Scroll',
      key_1: 'Summon panel or exit Sanctuary from anywhere',
      key_2: 'Nudge timer by 5 min (or 1 min with Shift)',
      key_3: 'Unlock Doors & cancel any pending shutdown',
      key_4: 'Extend active Sleep from panel, dock, or tray',
      key_5: 'Exit Fullscreen Sanctuary or dismiss Alarm',
      tab_portable: 'Portable .exe',
      portable_note: 'Run <code>MoriaS.exe</code> directly from any folder — no admin rights or config files written. Save open work before starting a <strong>Shutdown</strong> timer (or pick <em>Sleep</em> / <em>Screen Off</em>).',
      btn_copy: 'Copy',
      btn_copied: 'Copied',
      dl_kicker: 'LATEST RELEASE',
      dl_title: 'Enter the Doors of Durin',
      dl_lead: 'Download the portable Windows app from GitHub Releases and run it right away — no installation required.',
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
      nav_sound: 'Ortam Sesleri',
      nav_features: 'Özellikler',
      nav_download: 'İndir',
      eyebrow: 'v1.2.0 · Windows 7–11 · Taşınabilir',
      hero_tagline: 'Söyle dost ve dinlen.',
      hero_desc: 'Uyku zamanlayıcısı, ortam alarmı, sıcak Şömine ve Yağmur sesleri ile Tam Ekran Durin\'in Kapıları\'nı bir araya getiren hafif Windows tepsi uygulaması.',
      cta_download: 'MoriaS.exe İndir',
      cta_sanctuary: 'Sığınağı Önizle',
      spec_exe: 'Tek Taşınabilir .exe',
      spec_idle: 'Tepside Gizliyken',
      spec_noinstall_val: 'Kurulumsuz',
      spec_noinstall_lbl: 'Windows 7–11',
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
      sound_kicker: 'ORTAM SESLERİ',
      sound_title: 'Sıcak ateş ve yağmur. Sıfır ses dosyası.',
      sound_lead: 'M.O.R.I.A.\'nın dahili ortam seslerini doğrudan tarayıcıda dene — sıcak çıtırdayan şömine, üç farklı yağmur atmosferi ve yumuşak uyanış melodileri.',
      audio_idle: 'Dinlemek için bir sahne veya kanal aç',
      audio_active: 'Canlı önizleme çalıyor',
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
      dsp_1_t: 'Sıcak Şömine',
      dsp_1_tag: 'Ocak',
      dsp_1_d: 'Yumuşak yanan alevler, doğal kuru meşe çıtırtıları ve hafif köz cızırtısı — uğultusuz ve patlamasız, dinlendirici bir denge.',
      dsp_2_t: 'Araç İçi Yağmur',
      dsp_2_tag: 'Varsayılan',
      dsp_2_d: 'Araba tavanına, ön cama ve yan camlara vuran yumuşak yağmur damlaları — sıcak ve korunaklı kabin hissi.',
      dsp_3_t: 'Hafif Yağmur ve Fırtına',
      dsp_3_tag: '3 Mod',
      dsp_3_d: 'Araç İçi, hafif açık hava yağmuru veya uzak gök gürültülü Fırtına arasında tek tıkla pürüzsüz geçiş.',
      dsp_4_t: 'Uyku Sönümü ve Alarm',
      dsp_4_tag: '3 dk Sönüm',
      dsp_4_d: 'Uykunun son 3 dakikasında ortam sesini yumuşakça kısar, açık medyayı otomatik duraklatır ve Mithril Çan, Elf Arpı veya Khazad-dûm Borusu ile uyandırır.',
      feat_kicker: 'WINDOWS İÇİN TASARLANDI',
      feat_title: 'Her pikselde sessiz hassasiyet.',
      feat_lead: 'Doğrudan Windows için tasarlandı — hafif, hızlı ve arka planda hiç yük oluşturmaz.',
      f1_t: 'Uyku ve Alarm Modları',
      f1_d: 'Kapat, Uyku, Hazırda Beklet veya Ekran+Ses Kapat — ayrıca SS:DD hedefli Alarm, +5 dk erteleme ve tek tık +15 dk uzatma.',
      f2_t: 'Tam Ekran Uyku Sığınağı',
      f2_d: 'İsteğe bağlı tam ekran Durin\'in Kapıları veya kendi duvar kağıdın, gece karartması (%0–75), çoklu ekran karartma ve gizlenen dock.',
      f3_t: 'Akıcı ve Hafif Animasyonlar',
      f3_d: 'Her ekranda pürüzsüz çalışan animasyonlar ve uçuşan Durin partikülleri; tepside gizliyken %0 CPU tüketimi.',
      f4_t: 'Özel Moria Tepsi Menüsü',
      f4_d: 'Uygulamayla uyumlu kristal sağ tık menüsü ve diyaloglar, her ekranda keskin görünüm ve Ctrl+Alt+M kısayolu.',
      f5_t: 'Güvenli Geri Sayım',
      f5_d: 'Aktif zamanlayıcılar uygulama yeniden açılsa bile doğru şekilde sürer; yeniden başlatma sonrası sürpriz kapanma yapmaz.',
      f6_t: 'Taşınabilir ve Açık Kaynak',
      f6_d: 'Tek 728 KB bağımsız dosya. Kurulum yok, yönetici izni yok, izleme yok — MIT lisansıyla özgür ve açık kaynak.',
      craft_kicker: 'HAFİF MİMARİ',
      craft_title: 'Saf yerel performans, sıfır arka plan yükü.',
      led_col_metric: 'Ölçüt',
      led_col_other: 'Web / Electron Araçları',
      led_r1_k: 'Dosya boyutu',
      led_r1_o: '80–200 MB kurulum',
      led_r2_k: 'Tepside boşta',
      led_r2_m: '%0 CPU',
      led_r2_o: 'Arka plan zamanlayıcıları',
      led_r3_k: 'Ses dosyaları',
      led_r3_m: '0 KB (canlı sentez)',
      led_r3_o: 'Ek yerli MP3 döngüleri',
      led_r4_k: 'Yenileme hızı',
      led_r4_o: 'Sabit 60 Hz',
      led_r5_k: 'Gizlilik',
      led_r5_m: '%100 çevrimdışı',
      led_r5_o: 'Telemetri / güncelleme',
      keys_kicker: 'HIZLI KONTROLLER',
      keys_title: 'Gece zahmetsiz kullanım için kısayollar.',
      key_scroll: 'Tekerlek',
      key_1: 'Her yerden paneli aç/kapat veya Sığınaktan çık',
      key_2: 'Süreyi 5 dk adımla (Shift ile 1 dk)',
      key_3: 'Kapıları aç ve bekleyen kapatmayı iptal et',
      key_4: 'Aktif uykuyu panel, dock veya tepsiden uzat',
      key_5: 'Tam Ekran Sığınaktan çık veya Alarmı sustur',
      tab_portable: 'Taşınabilir .exe',
      portable_note: '<code>MoriaS.exe</code> dosyasını herhangi bir klasörden kurulumsuz çalıştır — diske ayar dosyası yazmaz. <strong>Kapat</strong> zamanlayıcısı öncesi işlerini kaydet (veya <em>Uyku</em> / <em>Ekran Kapat</em> seç).',
      btn_copy: 'Kopyala',
      btn_copied: 'Kopyalandı',
      dl_kicker: 'SON SÜRÜM',
      dl_title: "Durin'in Kapılarından Gir",
      dl_lead: 'Taşınabilir Windows uygulamasını GitHub Releases\'tan indirip kurulum yapmadan hemen çalıştır.',
      cta_notes: 'Sürüm Notları',
      font_title: 'Ringbearer Başlık Yazı Tipi (ringbearer.ttf)',
      font_desc: 'Yazı tipi lisansı nedeniyle <code>ringbearer.ttf</code> sürüme eklenmemiştir. İndirilmezse <code>M.O.R.I.A.</code> başlığı <em>Georgia</em> fontuna düşer.',
      font_step1: 'DaFont üzerinden Pete Klassen\'in <strong>Ringbearer</strong> fontunu indir.',
      font_step2: '<code>ringbearer.ttf</code> dosyasını <code>MoriaS.exe</code> yanına koy veya Windows\'a yükle.',
      font_cta: "dafont.com'dan İndir",
      footer_releases: 'Sürümler',
      footer_disclaimer: 'Resmî olmayan, ticari amaç taşımayan bir hayran projesidir; Tolkien Estate veya Yüzüklerin Efendisi hak sahipleriyle ilişkili değildir. Tüm görseller ve sesler kod ile üretilir.',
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

    // Accessible Install/Build Tabs (click + Left/Right keyboard arrows)
    const tabBtns = Array.from(document.querySelectorAll('.tab-btn'));
    const activateTab = (target) => {
      tabBtns.forEach((btn) => {
        const isSel = btn === target;
        btn.setAttribute('aria-selected', String(isSel));
        btn.tabIndex = isSel ? 0 : -1;
        const panel = $(btn.getAttribute('aria-controls'));
        if (panel) panel.hidden = !isSel;
      });
    };
    tabBtns.forEach((btn, idx) => {
      btn.addEventListener('click', () => activateTab(btn));
      btn.addEventListener('keydown', (e) => {
        if (e.key === 'ArrowRight' || e.key === 'ArrowLeft') {
          e.preventDefault();
          const next = tabBtns[(idx + (e.key === 'ArrowRight' ? 1 : tabBtns.length - 1)) % tabBtns.length];
          activateTab(next);
          next.focus();
        }
      });
    });

    // Copy buttons for build commands
    document.querySelectorAll('.copy-btn').forEach((btn) => {
      btn.addEventListener('click', () => {
        const text = btn.getAttribute('data-copy') || '';
        if (navigator.clipboard && navigator.clipboard.writeText) {
          navigator.clipboard.writeText(text).catch(() => {});
        }
        btn.classList.add('is-copied');
        btn.textContent = t('btn_copied');
        window.setTimeout(() => {
          btn.classList.remove('is-copied');
          btn.textContent = t('btn_copy');
        }, 1600);
      });
    });

    // Initial UI sync
    updatePresetHalo(60);
    applyLanguage('en');
  });
})();
