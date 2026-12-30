# M.O.R.I.A. — Doors of Durin Sleep Timer & Sanctuary

*Speak, friend, and enter.* · 🌐 **[Live Interactive Website & Demo](https://qu3zel.github.io/MoriaS/)** · 🇹🇷 [Türkçe README](README.tr.md)

![Moria Tray UI](res/preview.png)

A lightweight Windows tray app that combines a countdown shutdown timer (**Sleep** mode) with an integrated ambient **Alarm**, physical stereo DSP soundscapes (**Fireplace + 3-mode Rain**), Durin particles, and a **Fullscreen Sleep Sanctuary** — all drawn in pure Win32 / GDI+ code at your monitor's native refresh rate.

> **Status:** Windows 7 / 8 / 10 / 11. Single `.exe`, no installer, zero external runtime dependencies, no admin rights.

> [!WARNING]
> ### ⚠️ IMPORTANT — `Ringbearer` Title Font Required for the Authentic `M.O.R.I.A.` Look!
>
> Due to third-party font licensing, **`ringbearer.ttf` / `RINGM__.TTF` is NOT bundled** in this repository or in the GitHub Releases.
> **If you do not download and install/place `ringbearer.ttf` (or `RINGM__.TTF`), the `M.O.R.I.A.` title font will appear wrong** (it falls back to standard *Georgia*).
>
> **How to get the authentic look (takes 10 seconds):**
> 1. Download **Ringbearer** (by Pete Klassen): [dafont.com/ringbearer.font](https://www.dafont.com/ringbearer.font)
> 2. Extract **`ringbearer.ttf`** (or **`RINGM__.TTF`**) and either **place it in the same folder as `MoriaS.exe`** or right-click → **Install** in Windows.

## Features

- **Tray flyout & Modes (`Sleep` ↔ `Alarm`)** — opens at the tray icon (or via optional global hotkey `Ctrl+Alt+M`), smoothly transitions between *Telperion* cyan (**Sleep**) and *Laurelin* gold (**Alarm**), includes one-click **`+15m` extend** while active, and closes when you click elsewhere or press `Esc`.
- **Flexible Power Actions & Smart Sleep (`Settings → Power`)** — choose between **Shutdown** (*default*), **Sleep (Suspend)**, **Hibernate**, or **Screen + Audio Off**; plus optional **3-minute ambient audio fade-out** (*default: ON*) and **Auto-Pause Media** (`VK_MEDIA_PLAY_PAUSE`, *default: ON*).
- **Alarm Protocol** — accepts either countdown minutes or a target wall-clock time (`HH:MM`, mouse-wheel & arrow-key nudging supported), features **3 procedural melodies** (**Mithril Bell**, **Elven Harp**, **Khazad-dûm Horn**) with adjustable **Alarm Volume** (`0–100%`), automatic ambient ducking, **Dismiss (`Esc`)**, and **+5 min Snooze**.
- **Real-time 44.1 kHz Stereo Physical DSP Audio** — zero audio files bundled; synthesized live on demand (0% CPU when silent), plus one-click scene presets (**Night Car**, **Hearth**, **Storm**):
  - **Fireplace (`src/fireplace_synth.h`)**: 4-layer physical combustion synth — rumble-free warm hearth bed, 24-voice chaotic-aperiodic flame tongues, 3-scale multi-fiber dry oak crackles, localized resin/ember sizzle, and a 1.45 ms stereo lookahead soft-knee limiter (zero clipping, zero popping, zero rumble).
  - **Rain (3 modes)**: **Car Interior** (*default* — granular micro-patter, 4-zone felt-damped roof/windshield/side-glass/hood drops, 2.4 m³ cabin acoustics), **Light Rain** (leaf patter & sparse Minnaert bubbles), and **Storm** (gusting rain & distant canyon thunder).
- **Fullscreen Sleep Sanctuary & Multi-Monitor Night Dimming** — optional native-resolution fullscreen mode displaying procedural *Doors of Durin* or your custom image (with subtle cosmic legibility scrim), adjustable night dimmer (`0–75%`), optional **Dim Other Screens** (*default: ON*) for multi-monitor setups, and an auto-hiding glass dock with `+15m` extend, sound controls, and cancel. Exit anytime via `Esc`, double-click, `Alt+F4`, or dock button.
- **Native-Hz smooth animations & Durin particles** — DWM VSync-paced (`DwmFlush`) crystal widgets across 4 Settings tabs (`General | Power | Sound | Screen`), sliding selection halos, click ripples, drifting Ithildin motes, star glints, hearth embers, and outer rain streaks synced to 60–360+ Hz monitors.
- **Resilient & lightweight** — icon changes state, live tooltip countdown, quick tray start/extend/cancel/mute, survives app restarts (when boot timestamp matches), single instance, **Per-Monitor DPI v2** scaling, Explorer restart recovery, zero GDI handle leaks.

## Usage

| Action | How |
|---|---|
| Open / Toggle panel | Left-click the tray icon or press `Ctrl+Alt+M` (*Settings → General*) |
| Switch mode | Click **Sleep** / **Alarm** pill at the top |
| Start Sleep / Alarm | Enter minutes (or `HH:MM` in Alarm) → main button or `Enter` |
| Extend active Sleep | Click **`+15m`** on the main panel, fullscreen dock, or tray menu |
| Power action & Alarm tone | Configure Off/Sleep/Hibernate/Screen, 3m Fade-Out, Media Pause, Alarm Vol & Melody in *Settings → Power* |
| Cancel / Dismiss | Click main button while active, press `Esc` while ringing, or tray right-click menu |
| Cancel any pending shutdown | Type `mellon` in Sleep minutes box and press **Enter** / button |
| Fullscreen Sanctuary | Enable in *Settings → Screen* (includes *Dim Other Screens*), or click **Preview Fullscreen** (`Esc` to exit) |
| Sound controls & Scenes | Configure Fireplace, Rain modes, levels & quick scenes (*Night Car / Hearth / Storm*) in *Settings → Sound* or fullscreen dock |
| Exit | Right-click tray → *Exit* (prompts confirmation if Sleep or Alarm is active) |

> ⚠️ **Heads-up:** Sleep mode runs `shutdown.exe -s -t <seconds>`. Windows closes running applications
> when the time is up **without asking to save** — save your work before you start a sleep timer.

## Download / Build

Grab `MoriaS.exe` from the [Releases](../../releases) page or the latest CI artifact, or build it yourself.

### Requirements
- CMake ≥ 3.15
- Visual Studio 2019/2022 (MSVC) **or** MinGW-w64 (GCC 9+)

### MSVC
```bat
cmake -S . -B build -A x64
cmake --build build --config Release
:: -> build\Release\moria.exe
```

### MinGW-w64
```bash
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build
# -> build/moria.exe
```

Sources are UTF-8; the CMake file passes `/utf-8` to MSVC automatically. If you compile by hand with
MSVC, add `/utf-8`.

### Required title font (`ringbearer.ttf`)
> [!IMPORTANT]
> The `M.O.R.I.A.` title uses the **Ringbearer** font (by Pete Klassen). Because of its separate font license, it is **not** bundled with this repository or in Releases. **If `ringbearer.ttf` is not downloaded, the `M.O.R.I.A.` title font will look wrong** (it falls back to *Georgia*).
>
> Download from [dafont.com/ringbearer.font](https://www.dafont.com/ringbearer.font), extract `ringbearer.ttf`, and place it next to `MoriaS.exe` (or install it system-wide in Windows).

## How it works

- Starting a timer runs `%SystemRoot%\System32\shutdown.exe -a` followed by `-s -t <seconds>`; cancelling runs `-a`.
- The countdown on screen is computed from the wall clock, so it cannot drift.
- Settings and the running timer are stored per-user in `HKCU\Software\MORIA`; "start with Windows" is
  `HKCU\Software\Microsoft\Windows\CurrentVersion\Run\MORIA`. No files are written.
- A saved timer is resumed only if the system boot time matches, so a reboot never triggers a surprise shutdown.

## Uninstall
Turn off *Run at Startup* in the panel's settings, exit from the tray menu, delete `MoriaS.exe`.
Optionally remove `HKCU\Software\MORIA`.

## Project layout
```
src/main.cpp             application: flyout, modes, alarm/sleep protocol, DWM VSync, tray
src/door_art.h           procedural Doors-of-Durin drawing (GDI / GDI+)
src/ui_widgets.h         procedural Elven crystal buttons, toggles, sliders & animations
src/audio_engine.h       real-time 44.1 kHz stereo DSP (3-mode Rain, 3 Alarm Melodies, WinMM)
src/fireplace_synth.h    4-layer physical Fireplace synth (bed, flames, crackles, embers, limiter)
src/particles.h          Durin theme particles (Ithildin motes, star glints, embers, rain)
src/fullscreen_mode.h    Fullscreen Sleep Sanctuary & auto-hiding glass dock
src/tray_menu.h          M.O.R.I.A. themed Elven crystal tray right-click context menu
src/moria_dialog.h       M.O.R.I.A. themed Elven crystal confirmation dialogs
res/                     icon, manifest, version resource, preview image
tools/make_icon.py  regenerates res/moria.ico (needs Pillow)
```

## Contributing
Issues and pull requests are welcome. Please keep it dependency-free (built-in Windows Win32 + GDI / GDI+ / DWM APIs only).

## License & disclaimer
Code: [MIT](LICENSE).

This is an unofficial, non-commercial fan project. It is not affiliated with or endorsed by the
Tolkien Estate or any rights holder of *The Lord of the Rings*. Names such as *Moria*, *Doors of
Durin*, *ithildin* and *mellon* are used as homage; all artwork is original and drawn in code.
Fonts are not distributed with this repository.
