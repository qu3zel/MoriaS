<div align="center">

# M O R I A S

### *Doors of Durin — Sleep Timer, Ambient Alarm & Fullscreen Sanctuary*

*Speak, friend, and rest.*<br>
A lightweight Windows tray sanctuary drawn in pure C++17 &amp; GDI+ at your monitor's native refresh rate — combining a Sleep timer, ambient Alarm, real-time 44.1 kHz Fireplace &amp; 3-mode Rain DSP, and Fullscreen Doors of Durin.

<br>

[![Platform](https://img.shields.io/badge/platform-Windows%207--11-87E1FF?style=flat-square&labelColor=0D1520&logo=data%3Aimage%2Fsvg%2Bxml%3Bbase64%2CPHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCAyNCAyNCIgZmlsbD0ibm9uZSIgc3Ryb2tlPSIjODdFMUZGIiBzdHJva2Utd2lkdGg9IjIiIHN0cm9rZS1saW5lY2FwPSJyb3VuZCIgc3Ryb2tlLWxpbmVqb2luPSJyb3VuZCI%2BPHJlY3QgeD0iMiIgeT0iMyIgd2lkdGg9IjIwIiBoZWlnaHQ9IjE0IiByeD0iMiIvPjxwYXRoIGQ9Ik04IDIxaDhNMTIgMTd2NCIvPjwvc3ZnPg%3D%3D)](#-download--installation)
[![C++17](https://img.shields.io/badge/C%2B%2B-17%20%C2%B7%20Win32%2FGDI%2B-87E1FF?style=flat-square&labelColor=0D1520&logo=cplusplus&logoColor=87E1FF)](#-build-from-source)
[![License](https://img.shields.io/badge/license-MIT-87E1FF?style=flat-square&labelColor=0D1520&logo=opensourceinitiative&logoColor=87E1FF)](LICENSE)
[![Download](https://img.shields.io/badge/download-v1.2.0-F5C96B?style=flat-square&labelColor=0D1520&logo=github&logoColor=F5C96B)](https://github.com/qu3zel/MoriaS/releases/tag/v1.2.0)
[![Live Demo](https://img.shields.io/badge/live%20demo-web%20sanctuary-87E1FF?style=flat-square&labelColor=0D1520&logo=googlechrome&logoColor=87E1FF)](https://qu3zel.github.io/MoriaS/)
[![Build](https://img.shields.io/github/actions/workflow/status/qu3zel/MoriaS/build.yml?branch=main&style=flat-square&label=build&labelColor=0D1520&color=87E1FF&logo=githubactions&logoColor=87E1FF)](https://github.com/qu3zel/MoriaS/actions/workflows/build.yml)

<br>

**English** &nbsp;|&nbsp; [Türkçe](README.tr.md)

[Live Interactive Demo](https://qu3zel.github.io/MoriaS/) &nbsp;·&nbsp;
[Download v1.2.0](https://github.com/qu3zel/MoriaS/releases/tag/v1.2.0) &nbsp;·&nbsp;
[Features](#-features) &nbsp;·&nbsp;
[Audio DSP](#-real-time-441-khz-procedural-audio-dsp) &nbsp;·&nbsp;
[Controls](#-usage--shortcuts) &nbsp;·&nbsp;
[Build](#-build-from-source) &nbsp;·&nbsp;
[Architecture](#-architecture--project-layout)

<br>

<img src="res/preview.png" alt="M.O.R.I.A. Doors of Durin Tray Panel" width="380">

<sub><i>Pure procedural Win32 / GDI+ artwork — zero image assets, zero audio files, ~728 KB standalone executable.</i></sub>

</div>

---

> [!WARNING]
> ### ⚠️ IMPORTANT — `Ringbearer` Title Font Required for the Authentic `M.O.R.I.A.` Look
>
> Due to third-party font licensing, **`ringbearer.ttf` / `RINGM__.TTF` is NOT bundled** in the Windows release binary.
> **Without installing or placing `ringbearer.ttf` next to `MoriaS.exe`, the `M.O.R.I.A.` title font will fall back to *Georgia*.**
>
> **How to get the authentic look (10 seconds):**
> 1. Download **Ringbearer** (by Pete Klassen): [dafont.com/ringbearer.font](https://www.dafont.com/ringbearer.font)
> 2. Extract **`ringbearer.ttf`** (or **`RINGM__.TTF`**) and either **place it in the same folder as `MoriaS.exe`** or right-click → **Install** in Windows.

---

## Why M.O.R.I.A.?

Most sleep timers are either bare command-line wrappers or 150 MB Electron apps that burn RAM and CPU all night. **M.O.R.I.A.** takes the opposite path: every stone vein, glowing Elven rune, drifting Ithildin mote, oak fire crackle, and car-roof raindrop is computed directly in native C++17 using built-in Windows APIs.

| Aspect | M.O.R.I.A. (`v1.2.0`) | Typical Web / Electron Utility |
| :--- | :--- | :--- |
| **Executable Size** | **~728 KB** single portable `.exe` | 80 – 200 MB installer |
| **Runtime Dependencies** | **Zero** (built-in Win32, GDI+, DWM, WinMM) | Bundled Chromium + Node.js |
| **Idle / Tray CPU Usage** | **0%** (VSync & audio threads sleep completely) | Background renderer timers |
| **Animation Smoothness** | **Native Monitor Hz** (`DwmFlush` 60–360+ Hz) | Fixed 60 Hz or timer jitter |
| **Audio Assets** | **0 KB** (44.1 kHz live physical DSP synthesis) | Looped MP3/OGG samples with seams |
| **Privacy & Telemetry** | **100% Offline** (zero network calls, zero analytics) | Often pings update/telemetry endpoints |

---

## Features

### 1. Dual Protocol: Sleep ↔ Alarm
Switch smoothly between **Telperion Cyan** (**Sleep** mode) and **Laurelin Gold** (**Alarm** mode) inside the Doors of Durin tray flyout:

- **4 Power Actions (`Settings → Power`):**
  | Action | Behavior |
  | :--- | :--- |
  | **Shutdown** *(default)* | Schedules `%SystemRoot%\System32\shutdown.exe -s -t <sec>` cleanly via background worker queue (zero UI freeze). |
  | **Sleep (Suspend)** | Puts the PC into S3/Modern Standby via `powrprof.dll` (`SetSuspendState`). |
  | **Hibernate** | Hibernates safely with `SE_SHUTDOWN_NAME` privilege (gracefully falls back to Suspend if hibernation is disabled). |
  | **Screen + Audio Off** | Turns off displays (`SC_MONITORPOWER`) and silences ambient playback without powering down the PC. |
- **Smart Sleep Features:**
  - **Final 3-Minute Audio Fade-Out** *(optional, default ON)* — smoothly fades ambient soundscapes down along a quadratic curve over the last 3 minutes (scaled proportionally for shorter timers).
  - **Auto-Pause Media** *(optional, default ON)* — dispatches `VK_MEDIA_PLAY_PAUSE` when the timer completes to pause active videos or music.
  - **One-Click `+15m` Extend** — add 15 minutes to an active Sleep timer from the main Elven shield button, Fullscreen Sanctuary dock, or tray right-click menu.
- **Integrated Alarm Mode:**
  - Accepts either countdown minutes (`5 / 15 / 30 / 45 / 60m`) or a direct wall-clock target (`HH:MM`, DST-safe).
  - Mouse wheel and arrow keys step both minutes and `HH:MM` timestamps (`±5m` default, `±1m` with `Shift`).
  - Plays **3 procedural alarm melodies** with adjustable volume (`0–100%`), automatic ambient ducking (drops ambient to `15%`), pulsing UI glow, **Dismiss (`Esc`)**, and **+5 min Snooze**.
- **`mellon` Easter Egg:**
  - Type `mellon` in the Sleep input medallion and press **Enter** to unlock the Doors of Durin and immediately cancel any pending Windows shutdown (`shutdown.exe -a`).

### 2. Fullscreen Sleep Sanctuary & Durin Particles
Turn your monitor into a calm nocturnal sanctuary while falling asleep:
- **Procedural Doors of Durin** rendered at your monitor's exact native resolution — or load any **Custom Image** with a subtle cosmic scrim behind the clock for effortless legibility.
- **Night Dimmer (`0–75%`)** — pixel-accurate dark veil directly from the Settings drawer or Sanctuary dock.
- **Multi-Monitor Night Dimming** *(optional, default ON)* — dims all secondary displays simultaneously in sync with the Sanctuary (`Alt+Tab` and `Esc` aware).
- **Auto-Hiding Glass Dock** — fades out after 3.5 seconds of mouse inactivity; includes `+15m` extend, Fireplace/Rain controls, Night Dim slider, and instant Exit (`Esc`, double-click, or `Alt+F4`).
- **Native-Hz Durin Particles (`src/particles.h`)** — drifting Ithildin motes, 4-point star glints, warm rising fireplace embers, and outer rain streaks.

### 3. Native-Hz DWM VSync & Elven Crystal UI
- **True Monitor Refresh Rate (`DwmFlush`)**: Instead of Win32's coarse 10 ms `SetTimer`, a dedicated `DwmFlush()` VSync thread locks every animation step to your display's exact VBlank (`60 / 120 / 144 / 165 / 240 / 360+ Hz`) using delta-time (`dt`) physics.
- **Zero-Flicker Unified Canvas (`src/door_art.h`, `src/ui_widgets.h`)**: Cached 32-bit DIB offscreen buffers, chamfered octagonal medallions, winged Elven shield CTA with traveling specular sheen and radial click ripples, sliding spring-physics preset halos, and crystal diamond sliders.
- **Custom Themed Tray Menu & Dialogs (`src/tray_menu.h`, `src/moria_dialog.h`)**: Replaces stock Windows context menus and `MessageBoxW` dialogs with cohesive chamfered M.O.R.I.A. crystal popups supporting full keyboard navigation (`Tab / Arrows / Enter / Esc`) and **Per-Monitor DPI v2**.
- **Global Hotkey (`Ctrl+Alt+M`)** *(optional, default ON)*: Summon or dismiss the flyout from anywhere, or exit the Fullscreen Sanctuary instantly.

---

## Real-Time 44.1 kHz Procedural Audio DSP

M.O.R.I.A. bundles **zero `.wav`, `.mp3`, or `.ogg` files**. Every sound is generated sample-by-sample at **44.1 kHz 16-bit stereo** via triple-buffered WinMM `waveOut`, with automatic recovery on audio device changes and **0% CPU** when silent.

> Try a live Web Audio version of the soundscapes directly on the **[M.O.R.I.A. Interactive Website](https://qu3zel.github.io/MoriaS/#soundscape)**.

### 4-Layer Physical Fireplace (`src/fireplace_synth.h`)

Rebuilt from scratch in `v1.2.0` to completely eliminate wind howling, popping/clipping, keyboard-like clicks, and flat static hiss:

```mermaid
flowchart LR
    State["FireState\n(slow intensity ±8% + smooth flare)"] --> C["CrackleLayer\n3-scale multi-fiber dry oak\n310 Hz – 6.0 kHz"]
    C -- "Feed(amount, pan)" --> State
    State --> B["FireBedLayer\nWarm hearth glow\n220 – 550 Hz"]
    State --> F["FlameLayer\n24 chaotic-aperiodic tongues\n350 – 1060 Hz"]
    State --> E["EmberLayer\n8 localized resin sizzles\n1.35 – 3.1 kHz"]
    C --> Mix["Stereo Mix"]
    B --> Mix
    F --> Mix
    E --> Mix
    Mix --> Bus["FireMasterBus\nDC Blocker → 4th-Order 185 Hz HPF\n→ 1.45 ms Lookahead Soft-Knee Limiter"]
    Bus --> Out["WinMM 44.1 kHz Stereo Output"]
```

- **Zero Rumble (`<200 Hz = 2.4%`)**: 4th-order 185 Hz Butterworth high-pass shield + fixed non-sweeping filters eliminate chimney/wind howling.
- **Zero Popping (`0 Clips`, `Pop>26dB = 0.00/s`)**: 64-sample (~1.45 ms) stereo-linked lookahead soft-knee limiter keeps oak splits tactile and crisp even at 100% volume.
- **Organic Living Motion**: 2nd-order low-pass filtered white noise creates truly chaotic-aperiodic flame flicker (zero periodic sine/tremolo artifacts).

### 3-Mode Rain Engine & Alarm Melodies (`src/audio_engine.h`)

| Engine | Modes / Melodies | Acoustic Model |
| :--- | :--- | :--- |
| **Rain** | **Car Interior** *(default)* | Granular Poisson cabin micro-patter + 4-zone fluid-structure drops (felt-damped steel roof, PVB laminated windshield, side glass, hood) + 2.4 m³ sedan cabin early reflections. |
| **Rain** | **Light Rain** | Open-air foliage & sill patter with sparse Minnaert water-bubble resonance. |
| **Rain** | **Storm** | Stereo gusting downpour curtains, heavy impact bursts, and distant canyon-reverb thunder. |
| **Scenes** | **Night Car** · **Hearth** · **Storm** | One-click ambient mixes under *Settings → Sound* with 180 ms smooth crossfades. |
| **Alarm** | **Mithril Bell** *(default)* · **Elven Harp** · **Khazad-dûm Horn** | Zero-`sinf` complex-rotator harmonic synthesis with a gentle 4-second wake ramp and automatic ambient ducking. |

---

## Usage & Shortcuts

| Action | How |
| :--- | :--- |
| **Open / Toggle Panel** | Left-click the tray icon or press `Ctrl+Alt+M` (*Settings → General*) |
| **Switch Mode** | Click the **Sleep** / **Alarm** pill at the top of the Door |
| **Adjust Time Quickly** | Click a preset (`15 / 30 / 45 / 60 / 90m`) or scroll the mouse wheel (`±5m`, `Shift + Wheel` for `±1m`) |
| **Start Sleep / Alarm** | Enter minutes (or `HH:MM` in Alarm) → press **Enter** or click the Elven Crest button |
| **Extend Active Sleep** | Click **`+15m`** on the main panel, Fullscreen Sanctuary dock, or tray right-click menu |
| **Unlock / Abort Shutdown** | Type `mellon` in the Sleep input box and press **Enter** |
| **Power Actions & Alarm Tone** | Configure Shutdown/Suspend/Hibernate/Screen Off, 3m Fade-Out, Media Pause, Alarm Vol & Melody in *Settings → Power* |
| **Soundscapes & Scenes** | Toggle Fireplace, Rain modes, volume sliders, and one-click Scenes in *Settings → Sound* |
| **Fullscreen Sanctuary** | Enable auto-launch or click **Preview Fullscreen** in *Settings → Screen* (`Esc` / double-click / `Alt+F4` to exit) |
| **Dismiss Ringing Alarm** | Press `Esc`, press `Enter`, or click **Dismiss** (or **+5m Snooze**) |
| **Exit Application** | Right-click tray icon → **Exit** (prompts a M.O.R.I.A. confirmation dialog if a timer or alarm is active) |

> [!CAUTION]
> When **Power Action** is set to **Shutdown** *(default)*, Sleep mode executes `shutdown.exe -s -t <seconds>`. Windows closes open applications **without prompting to save** when the countdown reaches zero — save your work before starting a shutdown timer, or choose **Sleep (Suspend)** / **Screen + Audio Off** instead.

---

## Download & Installation

1. Grab the latest **`MoriaS.exe`** from **[GitHub Releases (v1.2.0)](https://github.com/qu3zel/MoriaS/releases/tag/v1.2.0)**.
2. *(Recommended)* Download **`ringbearer.ttf`** from [dafont.com/ringbearer.font](https://www.dafont.com/ringbearer.font) and place it next to `MoriaS.exe` (or install it in Windows).
3. Double-click `MoriaS.exe` — it starts quietly in your system tray with no installer and no admin rights required.

---

## Build from Source

### Requirements
- **Windows 7 / 8 / 10 / 11**
- **CMake ≥ 3.15**
- **Visual Studio 2019 / 2022 (MSVC)** *or* **MinGW-w64 (GCC 9+, C++17)**

### Option A — MSVC (x64)
```bat
cmake -S . -B build -A x64
cmake --build build --config Release
:: Output: build\Release\moria.exe
```

### Option B — MinGW-w64 (CMake)
```bash
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
# Output: build/moria.exe
```

### Option C — Direct MinGW-w64 Strict Single-Command Build
```powershell
windres res/moria.rc -O coff -o moria_res.o
g++ -std=c++17 -O2 -s -Wall -Wextra -Werror -Wshadow -Wundef -mwindows -static -static-libgcc -static-libstdc++ src/main.cpp moria_res.o -o MoriaS.exe -luser32 -lgdi32 -lshell32 -ladvapi32 -lole32 -lgdiplus -ldwmapi -lwinmm -lcomdlg32 -lshlwapi -lmsimg32 -lcomctl32
```

All source files are UTF-8; `CMakeLists.txt` passes `/utf-8` to MSVC automatically.

---

## Architecture & Project Layout

```text
MoriaS/
├── src/
│   ├── main.cpp              Application core: flyout window, Sleep/Alarm protocol, DWM VSync, tray
│   ├── door_art.h            Procedural Doors of Durin artwork (FBM rock texture, GDI+ Ithildin glow)
│   ├── ui_widgets.h          Chamfered Elven crystal buttons, halos, toggles, sliders & click ripples
│   ├── audio_engine.h        44.1 kHz stereo WinMM engine, 3-mode Rain DSP & 3 Alarm melody synths
│   ├── fireplace_synth.h     4-layer physical Fireplace synth (bed, flames, oak crackles, embers, limiter)
│   ├── particles.h           Native-Hz Durin particle system (Ithildin motes, stars, embers, rain)
│   ├── fullscreen_mode.h     Fullscreen Sleep Sanctuary, multi-monitor dimming & auto-hiding glass dock
│   ├── tray_menu.h           Custom M.O.R.I.A.-themed tray right-click context menu
│   └── moria_dialog.h        Custom M.O.R.I.A.-themed confirmation dialogs
├── res/
│   ├── moria.ico             Multi-resolution application & tray icon
│   ├── moria.manifest        Per-Monitor DPI v2 & Windows compatibility manifest
│   ├── moria.rc              Version info & embedded resources
│   └── preview.png           UI preview screenshot
├── docs/                     GitHub Pages interactive website & live Web Audio demo
├── tools/
│   └── make_icon.py          Regenerates res/moria.ico (requires Pillow)
├── .github/workflows/
│   └── build.yml             Automated MSVC x64 CI build & GitHub Release publishing
├── CMakeLists.txt            Cross-toolchain CMake build (MSVC & MinGW-w64)
└── CHANGELOG.md              Full release history
```

### Under the Hood
- **Wall-Clock Accuracy:** Countdowns calculate remaining time from the real system clock so sleep/wake or timer jitter can never cause drift.
- **Reboot-Safe Persistence:** Active timers and preferences live per-user in `HKCU\Software\MORIA` (no config files written to disk). Saved timers only resume if the system boot timestamp matches, preventing surprise shutdowns after a reboot.
- **Run at Startup:** Managed cleanly via `HKCU\Software\Microsoft\Windows\CurrentVersion\Run\MORIA` with properly quoted executable paths.
- **Single Instance & Explorer Recovery:** Enforces a single mutex instance (restoring the existing window on relaunch) and automatically re-registers its tray icon on `TaskbarCreated`.

---

## Privacy & Uninstall

- **Zero network requests, zero telemetry, zero background services.**
- **To uninstall:** Turn off *Run at Startup* in Settings, right-click the tray icon → **Exit**, and delete `MoriaS.exe`. Optionally delete the registry key `HKCU\Software\MORIA`.

---

## Contributing & Changelog

See [CHANGELOG.md](CHANGELOG.md) for the complete version history. Issues and pull requests are welcome — please keep the core Windows application dependency-free (built-in Win32 / GDI+ / DWM / WinMM APIs only) and warning-free under `-Wall -Wextra -Werror -Wshadow -Wundef`.

---

## License & Disclaimer

Code is released under the **[MIT License](LICENSE)**.

This is an unofficial, non-commercial fan project. It is not affiliated with or endorsed by the Tolkien Estate or any rights holder of *The Lord of the Rings*. Names such as *Moria*, *Doors of Durin*, *Ithildin*, *Telperion*, *Laurelin*, and *mellon* are used as homage; all application artwork and audio are original and generated procedurally in code.
