// M.O.R.I.A. - Doors of Durin  |  Sleep timer that lives in the system tray
// Kaynak dosyalar UTF-8'dir (MSVC için /utf-8 gerekir; CMakeLists.txt bunu ayarlar).
// Lisans: MIT. Ayrıntılar için README.md.

#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601          // Windows 7 ve üzeri
#endif
#ifndef WINVER
#define WINVER 0x0601
#endif
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <commdlg.h>
#include <dwmapi.h>
#include <mmsystem.h>
#include <shellapi.h>
#include <string>
#include <queue>
#include <stdio.h>
#include <stdlib.h>
#include <wctype.h>
#include <time.h>
#include <math.h>
#include <cmath>

// ---------------------------------------------------------------- Yerleşim (taban birimler, DPI ile çarpılır)
static const int W_BASE = 360;
static const int H_COL = 480;        // ayarlar kapalıyken yükseklik
static const int H_EXP = 682;        // ayarlar açıkken yükseklik (4 sekmeli 5 satırlı estetik çekmece)
static const int Y_TITLE = 110, Y_SUB = 148, Y_MODE = 167, Y_TIME = 190, Y_BAR = 239, Y_STATUS = 245;
static const int Y_CHIPS = 269, Y_LABEL = 299, Y_EDIT = 323, Y_ACTION = 365, Y_SETBTN = 419;
static const int Y_SEP = 452, Y_STAB = 458;
static const int Y_SET_R1 = 487, Y_SET_R2 = 518, Y_SET_R3 = 549, Y_SET_R4 = 580, Y_SET_R5 = 611;
static const int Y_OPLBL = 584, Y_OPSLIDER = 617;
static const int PRESETS_SLEEP[5] = { 15, 30, 45, 60, 90 };
static const int PRESETS_ALARM[5] = { 5, 15, 30, 45, 60 };

#include "door_art.h"
#include "ui_widgets.h"
#include "audio_engine.h"
#include "particles.h"
#include "fullscreen_mode.h"
#include "tray_menu.h"
#include "moria_dialog.h"

#ifdef _MSC_VER
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "advapi32.lib")
#endif

// ---------------------------------------------------------------- Renkler
#define COLOR_CHROMA   RGB(1, 2, 3)    // Donanımsal DWM şeffaf anahtar rengi (0ms gecikmeli maskeleme)
#define COLOR_BG       RGB(10, 16, 22)
#define COLOR_INPUT_BG RGB(12, 20, 29) // Giriş madalyonu iç cam rengiyle birebir uyumlu
#define COLOR_ITHILDIN RGB(135, 225, 255)
#define COLOR_GOLD     RGB(255, 206, 110)
#define COLOR_RED      RGB(255, 92, 82)
#define COLOR_AMBER    RGB(255, 150, 70)
#define COLOR_TEXT     RGB(220, 242, 255)
#define COLOR_MUTED    RGB(76, 114, 146)

// ---------------------------------------------------------------- Kimlikler
#define ID_INPUT 101
#define ID_TIMER 1001
#define ID_AUTOHIDE 1004
#define ID_ALARM_CHIME 1005
#define ID_HOTKEY_TOGGLE 3001

#ifndef WM_DPICHANGED
#define WM_DPICHANGED 0x02E0
#endif

#define WM_TRAYICON (WM_USER + 1)
#define WM_SHOWFLYOUT (WM_APP + 2)
#define WM_VSYNC_TICK (WM_APP + 3)
#define WM_APP_BROWSE_IMG (WM_APP + 5)
#define WM_APP_TRAY_CMD (WM_APP + 6)

#define IDM_OPEN 201
#define IDM_Q30 202
#define IDM_Q60 203
#define IDM_Q90 204
#define IDM_CANCEL 205
#define IDM_ALARM_CANCEL 207
#define IDM_ALARM_DISMISS 208
#define IDM_MUTE_AMBIENT 209
#define IDM_OPEN_FS 210
#define IDM_EXTEND15 211
#define IDM_EXIT 206

#define MAX_MINUTES 43200            // 30 gün

enum AppMode { MODE_SLEEP = 0, MODE_ALARM = 1 };
enum PowerAction { PWR_SHUTDOWN = 0, PWR_SLEEP = 1, PWR_HIBERNATE = 2, PWR_SCREEN_OFF = 3 };
enum SettingsTab { STAB_GENERAL = 0, STAB_POWER = 1, STAB_SOUND = 2, STAB_SCREEN = 3 };

// Birleşik Canvas Kontrol Kimlikleri (sıfır flicker, non-rectangular GDI+ butonlar)
enum CtrlId {
    CTRL_NONE = 0,
    CTRL_ACTION = 1,
    CTRL_SLEEP_EXTEND = 2,
    CTRL_SETTINGS = 3,
    CTRL_LANG = 4,
    CTRL_STARTUP = 5,
    CTRL_HOTKEY = 6,
    CTRL_CHIP0 = 7,
    CTRL_CHIP1 = 8,
    CTRL_CHIP2 = 9,
    CTRL_CHIP3 = 10,
    CTRL_CHIP4 = 11,
    CTRL_RING_DISMISS = 12,
    CTRL_RING_SNOOZE = 13,
    CTRL_FADEOUT = 14,
    CTRL_MEDIAPAUSE = 15,
    CTRL_AUDIO_PREVIEW = 16,
    CTRL_FS_TOGGLE = 17,
    CTRL_FS_MULTIMON = 18,
    CTRL_FS_BROWSE = 19,
    CTRL_FS_PREVIEW = 20,
    CTRL_SCENE0 = 21,
    CTRL_SCENE1 = 22,
    CTRL_SCENE2 = 23,
    CTRL_MODE_SLEEP = 24,
    CTRL_MODE_ALARM = 25,
    CTRL_STAB0 = 26,
    CTRL_STAB1 = 27,
    CTRL_STAB2 = 28,
    CTRL_STAB3 = 29,
    CTRL_PWR0 = 30,
    CTRL_PWR1 = 31,
    CTRL_PWR2 = 32,
    CTRL_PWR3 = 33,
    CTRL_MELODY0 = 34,
    CTRL_MELODY1 = 35,
    CTRL_MELODY2 = 36,
    CTRL_FIRE_TOGGLE = 37,
    CTRL_FIRE_SLIDER = 38,
    CTRL_RAIN_TOGGLE = 39,
    CTRL_RAIN_SLIDER = 40,
    CTRL_RAIN_M0 = 41,
    CTRL_RAIN_M1 = 42,
    CTRL_RAIN_M2 = 43,
    CTRL_FS_THEME0 = 44,
    CTRL_FS_THEME1 = 45,
    CTRL_ALARM_VOL_SLIDER = 46,
    CTRL_SLIDER = 47,
    CTRL_INPUT = 48,
    CTRL_COUNT = 49
};

// ---------------------------------------------------------------- Genel durum
HWND hMain = NULL, hInput = NULL;
HFONT hFontTitle = NULL, hFontSub = NULL, hFontTime = NULL, hFontTimeCompact = NULL, hFontMellon = NULL;
HFONT hFontEdit = NULL, hFontMed = NULL, hFontSmall = NULL, hFontChip = NULL, hFontBadge = NULL;
HICON hIconIdle = NULL, hIconActive = NULL, hIconAlarm = NULL, hIconBig = NULL;
NOTIFYICONDATAW nid = {};

static bool g_forceFullClear = true;

// ---------------------------------------------------------------- Önbellekli Statik Kapı + Kalıcı Arka Tampon
static HDC g_artCacheDC = NULL;
static HBITMAP g_artCacheBmp = NULL;
static HGDIOBJ g_artCacheOld = NULL;
static int g_artCacheW = 0, g_artCacheH = 0;
static float g_artCacheS = 0.0f;

static HDC g_backDC = NULL;
static HBITMAP g_backBmp = NULL;
static HGDIOBJ g_backOld = NULL;
static DWORD* g_backBits = NULL;
static int g_backW = 0, g_backH = 0;

static HRGN g_clipRgn = NULL;
static int g_clipW = 0, g_clipH = 0;

static HRGN g_titleClipRgn = NULL;
static float g_titleClipS = 0.0f;
static int g_titleTextX = 0, g_titleTextY = 0;

static void FreeTitleClipCache() {
    if (g_titleClipRgn) {
        DeleteObject(g_titleClipRgn);
        g_titleClipRgn = NULL;
    }
    g_titleClipS = 0.0f;
}

static void FreeArtCache() {
    if (g_artCacheDC) {
        if (g_artCacheOld) SelectObject(g_artCacheDC, g_artCacheOld);
        DeleteDC(g_artCacheDC);
        g_artCacheDC = NULL;
        g_artCacheOld = NULL;
    }
    if (g_artCacheBmp) {
        DeleteObject(g_artCacheBmp);
        g_artCacheBmp = NULL;
    }
    g_artCacheW = 0; g_artCacheH = 0; g_artCacheS = 0.0f;
}

static void FreeBackBuffer() {
    if (g_backDC) {
        if (g_backOld) SelectObject(g_backDC, g_backOld);
        DeleteDC(g_backDC);
        g_backDC = NULL;
        g_backOld = NULL;
    }
    if (g_backBmp) {
        DeleteObject(g_backBmp);
        g_backBmp = NULL;
    }
    g_backBits = NULL;
    g_backW = 0; g_backH = 0;
}

static void FreeClipCache() {
    if (g_clipRgn) {
        DeleteObject(g_clipRgn);
        g_clipRgn = NULL;
    }
    g_clipW = 0; g_clipH = 0;
}

// ---------------------------------------------------------------- Uygulama & Animasyon Durumu
int currentMode = MODE_SLEEP;        // MODE_SLEEP (ana mod) | MODE_ALARM
int currentStatus = 0;               // Uyku durumu: 0 hazır, 1 sayıyor, 2 mellon, 3 iptal, 4 kapanıyor
int alarmStatus = 0;                 // Alarm durumu: 0 hazır, 1 sayıyor, 2 çalıyor, 3 iptal
std::wstring statusText;
bool isEnglish = false, isStartupEnabled = false, showSettings = false, isTimerActive = false;
bool isAlarmActive = false, isAlarmRinging = false;
bool warnedOneMinute = false;
int remainingSeconds = 0, totalSeconds = 0, lastMinutes = 60;
int alarmRemainingSec = 0, alarmTotalSec = 0, lastAlarmMinutes = 30;
time_t endTime = 0, alarmEndTime = 0;
std::wstring sleepInputBuf = L"60", alarmInputBuf = L"30";
bool g_updatingEditText = false;
ULONGLONG g_alarmRingStartTick = 0;
int opacityVal = 92;
int g_dragSliderCtrl = CTRL_NONE;    // CTRL_SLIDER | CTRL_FIRE_SLIDER | CTRL_RAIN_SLIDER

// Ortam Sesi, Güç, Alarm & Tam Ekran Ayarları
static MoriaAudio::Engine g_audio;
bool audioFireEnabled = true;
int  audioFireVol = 55;              // 0..100
bool audioRainEnabled = true;
int  audioRainVol = 68;              // 0..100
int  audioRainMode = MoriaAudio::RAIN_CAR; // 0=Araç İçi (Varsayılan), 1=Hafif, 2=Fırtına
bool audioPreviewOn = false;
bool audioTimerMuted = false;

int  powerAction = PWR_SHUTDOWN;     // 0=Kapat (Varsayılan), 1=Uyku, 2=Hazırda Beklet, 3=Ekran+Ses Kapat
bool sleepFadeOutEnabled = true;     // Opsiyonel (Varsayılan: AÇIK) — son 3 dk yumuşak ses sönümü
bool mediaPauseEnabled = true;       // Opsiyonel (Varsayılan: AÇIK) — süre sonunda medyayı duraklat
bool globalHotkeyEnabled = true;     // Opsiyonel (Varsayılan: AÇIK) — Ctrl+Alt+M
bool g_hotkeyRegistered = false;
int  alarmMelody = MoriaAudio::MELODY_MITHRIL_BELL; // 0=Mithril, 1=Elf Arpı, 2=Khazad-dûm Borusu
int  alarmVol = 85;                  // 0..100 (Varsayılan: %85)

bool fullscreenSleepEnabled = true;
bool fullscreenDimOtherMonitors = true; // Opsiyonel (Varsayılan: AÇIK) — diğer monitörleri karart
bool fullscreenUseCustomImg = false;
std::wstring fullscreenCustomImgPath;
int  fullscreenDimmer = 12;          // 0..75 gece karartması %

int  settingsTab = STAB_GENERAL;
static float g_stabBlend = 0.0f;
static float g_pwrBlend = 0.0f;
static float g_fadeOutBlend = 1.0f;
static float g_mediaPauseBlend = 1.0f;
static float g_hotkeyBlend = 1.0f;
static float g_melodyBlend = 0.0f;
static float g_alarmVolHoverBlend = 0.0f;
static float g_fireBlend = 1.0f;
static float g_rainBlend = 1.0f;
static float g_rainModeBlend = 0.0f;
static float g_fsToggleBlend = 1.0f;
static float g_fsMultiMonBlend = 1.0f;
static float g_fsThemeBlend = 0.0f;
static bool  g_mediaPausedThisRun = false;
static MoriaParticles::System g_flyoutParticles;
static MoriaFullscreen::Sanctuary g_sanctuary;
static MoriaTrayMenu::Popup g_trayMenu;
static bool g_fsOpenedPreviewAudio = false;

float dpiScale = 1.0f, g_s = 1.0f;
float currentBaseH = (float)H_COL;   // yumuşak ayarlar açılış/kapanış yüksekliği
double expandStartMs = 0.0;
float expandFromH = (float)H_COL, expandToH = (float)H_COL;
bool isExpandingAnim = false;
double rippleStartMs = 0.0;          // "mellon" veya başlatma kapı ışık dalgası zamanı

// Birleşik Canvas Etkileşim & Delta-Time Animasyon Durumları
static MoriaUI::AnimButtonState g_btnAnim[CTRL_COUNT]; // indeks 1..CTRL_COUNT-1
static int g_hoverCtrl = CTRL_NONE;
static int g_pressedCtrl = CTRL_NONE;
static int g_focusedCtrl = CTRL_INPUT;
static bool g_showFocusRing = false;
static bool g_mouseTracked = false;
static bool g_inputHasFocus = false;
static int g_lastMouseX = -999, g_lastMouseY = -999;

static double g_lastFrameMs = 0.0;
static float g_modeBlend = 0.0f;         // 0 = Uyku (Telperion), 1 = Alarm (Laurelin)
static float g_modeHoverSleep = 0.0f;
static float g_modeHoverAlarm = 0.0f;
static float g_activeBlend = 0.0f;       // 0 = hazır, 1 = aktif iptal kızılı
static float g_chevronAngle = 0.0f;      // 0..180 derece dönen ayarlar oku
static float g_langBlend = 0.0f;         // 0 = TR, 1 = EN kayan rozet
static float g_startupBlend = 0.0f;      // 0 = KAPALI, 1 = AÇIK kayan toggle
static float g_inputFocusBlend = 0.0f;   // 0..1 odaklanma halosu
static float g_sliderHoverBlend = 0.0f;  // 0..1 opaklık kaydırıcı hover halosu
static float g_fireSliderHoverBlend = 0.0f;
static float g_rainSliderHoverBlend = 0.0f;
static float g_chipSelX = 72.0f;         // kayan çip seçim halosu X (taban birim)
static float g_chipSelAlpha = 0.0f;      // 0..1 (özel dakika yazıldığında yumuşakça sönümlenir)
static bool  g_chipSelInit = false;
static float g_displayProgress = 0.0f;   // yumuşak ilerleme çubuğu değeri
static float g_statusFade = 1.0f;        // durum yazısı değişiminde yumuşak belirme

// Panel Göster/Gizle Animasyon Durumu (tek döngüde senkronize)
POINT anchorPt = { 0, 0 };
bool flyoutVisible = false;
int g_flyoutAnimMode = 0;                // 0 = sabit, 1 = açılıyor, 2 = kapanıyor
double g_flyoutAnimStartMs = 0.0;
float g_flyoutAnimFromA = 0.0f;
float g_flyoutAlpha = 0.0f;
ULONGLONG lastDeactivateTick = 0;
int animTx = 0, animTy = 0, animOffX = 0, animOffY = 0;

#ifdef MORIA_ISOLATED_TEST
static const wchar_t* MORIA_MUTEX_NAME = L"Local\\MORIA.IsolatedTestInstance";
static const wchar_t* MORIA_REG_KEY    = L"Software\\MORIA_IsolatedTest";
static const wchar_t* MORIA_WND_CLASS  = L"MoriaFlyoutTestClass";
#define WM_TEST_TRIGGER_ALARM (WM_APP + 91)
#else
static const wchar_t* MORIA_MUTEX_NAME = L"Local\\MORIA.SingleInstance";
static const wchar_t* MORIA_REG_KEY    = L"Software\\MORIA";
static const wchar_t* MORIA_WND_CLASS  = L"MoriaFlyoutClass";
#endif

UINT g_msgTaskbarCreated = 0;
std::wstring fontPath, fontPathAlt;
bool haveRingbearer = false;
bool g_highResTimerActive = false;

// =====================================================================
//  ZAMANLAYICI & ÖLÇEK YARDIMCILARI
// =====================================================================
static double NowMs() {
    static LARGE_INTEGER freq = {};
    if (freq.QuadPart == 0) QueryPerformanceFrequency(&freq);
    LARGE_INTEGER cnt;
    QueryPerformanceCounter(&cnt);
    return (double)cnt.QuadPart * 1000.0 / (double)freq.QuadPart;
}

static void GetAnchorMonitorEx(MONITORINFOEXW* miOut) {
    HMONITOR mon = MonitorFromPoint(anchorPt, MONITOR_DEFAULTTONEAREST);
    MONITORINFOEXW mi = {};
    mi.cbSize = sizeof(mi);
    GetMonitorInfoW(mon, &mi);
    *miOut = mi;
}

// Aktif monitörün gerçek yenileme hızını (Hz) okur (60Hz / 120Hz / 144Hz / 165Hz / 240Hz / 360Hz+)
static double GetExactMonitorHz() {
    MONITORINFOEXW mi = {};
    GetAnchorMonitorEx(&mi);
    DEVMODEW dm = {};
    dm.dmSize = sizeof(dm);
    if (EnumDisplaySettingsW(mi.szDevice, ENUM_CURRENT_SETTINGS, &dm) && dm.dmDisplayFrequency > 20) {
        return (double)dm.dmDisplayFrequency;
    }
    DWM_TIMING_INFO dti = {};
    dti.cbSize = sizeof(dti);
    if (SUCCEEDED(DwmGetCompositionTimingInfo(NULL, &dti)) &&
        dti.rateRefresh.uiDenominator > 0 && dti.rateRefresh.uiNumerator > 0) {
        double dwmHz = (double)dti.rateRefresh.uiNumerator / (double)dti.rateRefresh.uiDenominator;
        if (dwmHz >= 24.0 && dwmHz <= 1000.0) return dwmHz;
    }
    if (EnumDisplaySettingsW(NULL, ENUM_CURRENT_SETTINGS, &dm) && dm.dmDisplayFrequency > 20) {
        return (double)dm.dmDisplayFrequency;
    }
    return 60.0;
}

// =====================================================================
//  GERÇEK NATIVE HZ VSYNC ZAMANLAYICI (DwmFlush + Yüksek Hassasiyetli Yedek)
// =====================================================================
// Win32 SetTimer Windows'ta USER_TIMER_MINIMUM (10ms) sınırına takıldığı için
// 144Hz/165Hz/240Hz/360Hz monitörlerde asla native hıza çıkamaz ve 1000Hz farede
// aç kalır. Bu özel VSync pacer iş parçacığı doğrudan DWM VBlank (DwmFlush)
// sinyaline kilitlenerek sıfır judder ile tam monitör Hz hızında kare üretir.
static HANDLE g_vsyncThread = NULL;
static HANDLE g_vsyncWakeEvent = NULL;
static volatile LONG g_vsyncActive = 0;
static volatile LONG g_vsyncStop = 0;
static volatile LONG g_framePending = 0;
static volatile LONG g_targetHz = 60;

static DWORD WINAPI VSyncPacerProc(LPVOID) {
    HANDLE hWaitTimer = CreateWaitableTimerW(NULL, TRUE, NULL);
    while (InterlockedCompareExchange(&g_vsyncStop, 0, 0) == 0) {
        if (InterlockedCompareExchange(&g_vsyncActive, 0, 0) == 0) {
            WaitForSingleObject(g_vsyncWakeEvent, INFINITE);
            continue;
        }

        double t0 = NowMs();
        BOOL dwmOn = FALSE;
        bool flushed = false;
        if (SUCCEEDED(DwmIsCompositionEnabled(&dwmOn)) && dwmOn) {
            if (SUCCEEDED(DwmFlush())) {
                flushed = true;
            }
        }
        double elapsed = NowMs() - t0;

        // DWM devre dışıysa veya ekran kapalı/RDP nedeniyle DwmFlush anında (<1.0ms) döndüyse
        // CPU %100 dönmesini önlemek için aktif monitörün tam native periyodu kadar uyu
        if (!flushed || elapsed < 1.0) {
            LONG hz = InterlockedCompareExchange(&g_targetHz, 0, 0);
            if (hz < 30) hz = 60;
            if (hz > 540) hz = 540;
            double periodMs = 1000.0 / (double)hz;
            double remMs = periodMs - elapsed;
            if (remMs > 0.5) {
                if (hWaitTimer) {
                    LARGE_INTEGER due;
                    due.QuadPart = -(LONGLONG)(remMs * 10000.0);
                    if (SetWaitableTimer(hWaitTimer, &due, 0, NULL, NULL, FALSE)) {
                        WaitForSingleObject(hWaitTimer, 50);
                    } else {
                        Sleep((DWORD)(remMs + 0.5));
                    }
                } else {
                    Sleep((DWORD)(remMs + 0.5));
                }
            }
        }

        if (InterlockedCompareExchange(&g_vsyncActive, 0, 0) != 0 &&
            InterlockedCompareExchange(&g_vsyncStop, 0, 0) == 0 && hMain) {
            if (InterlockedCompareExchange(&g_framePending, 1, 0) == 0) {
                PostMessageW(hMain, WM_VSYNC_TICK, 0, 0);
            }
        }
    }
    if (hWaitTimer) CloseHandle(hWaitTimer);
    return 0;
}

static void InitVSyncPacer() {
    if (g_vsyncThread) return;
    InterlockedExchange(&g_vsyncActive, 0);
    InterlockedExchange(&g_vsyncStop, 0);
    InterlockedExchange(&g_framePending, 0);
    g_vsyncWakeEvent = CreateEventW(NULL, FALSE, FALSE, NULL);
    if (!g_vsyncWakeEvent) return;
    g_vsyncThread = CreateThread(NULL, 0, VSyncPacerProc, NULL, 0, NULL);
    if (!g_vsyncThread) {
        CloseHandle(g_vsyncWakeEvent);
        g_vsyncWakeEvent = NULL;
    }
    // Normal öncelik: UI thread'in fare/klavye mesajlarını işlemesini asla baskılamaz
}

static void SetVSyncActive(bool active) {
    if (active) {
        InterlockedExchange(&g_targetHz, (LONG)(GetExactMonitorHz() + 0.5));
        InterlockedExchange(&g_framePending, 0);
        InterlockedExchange(&g_vsyncActive, 1);
        if (g_vsyncWakeEvent) SetEvent(g_vsyncWakeEvent);
    } else {
        InterlockedExchange(&g_vsyncActive, 0);
        InterlockedExchange(&g_framePending, 0);
    }
}

static void StopVSyncPacer() {
    InterlockedExchange(&g_vsyncActive, 0);
    InterlockedExchange(&g_vsyncStop, 1);
    if (g_vsyncWakeEvent) SetEvent(g_vsyncWakeEvent);
    if (g_vsyncThread) {
        DWORD wr = WaitForSingleObject(g_vsyncThread, 2000);
        if (wr == WAIT_OBJECT_0) {
            CloseHandle(g_vsyncThread);
            g_vsyncThread = NULL;
            if (g_vsyncWakeEvent) {
                CloseHandle(g_vsyncWakeEvent);
                g_vsyncWakeEvent = NULL;
            }
        }
    } else if (g_vsyncWakeEvent) {
        CloseHandle(g_vsyncWakeEvent);
        g_vsyncWakeEvent = NULL;
    }
}

static void SetHighResTimer(bool enable) {
    if (enable && !g_highResTimerActive) {
        timeBeginPeriod(1);
        g_highResTimerActive = true;
    } else if (!enable && g_highResTimerActive) {
        timeEndPeriod(1);
        g_highResTimerActive = false;
    }
}

static bool FontAvailable(const wchar_t* face) {
    HDC dc = GetDC(NULL);
    HFONT f = CreateFontW(20, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_OUTLINE_PRECIS,
                          CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, VARIABLE_PITCH, face);
    HGDIOBJ old = SelectObject(dc, f);
    wchar_t got[LF_FACESIZE] = {};
    GetTextFaceW(dc, LF_FACESIZE, got);
    SelectObject(dc, old);
    DeleteObject(f);
    ReleaseDC(NULL, dc);
    return _wcsicmp(got, face) == 0;
}

static inline int PX(float v) { return (int)(v * g_s + 0.5f); }
static inline float PXF(float v) { return v * g_s; }

// Statik kapı mimarisi katmanını önbelleğe çiz (sadece ilk açılışta / DPI değişiminde çalışır)
static void EnsureArtCache(HDC refDC, int w, int h, float s) {
    if (g_artCacheDC && g_artCacheW == w && g_artCacheH == h && fabsf(g_artCacheS - s) < 0.001f)
        return;

    FreeArtCache();
    g_artCacheDC = CreateCompatibleDC(refDC);
    g_artCacheBmp = CreateCompatibleBitmap(refDC, w, h);
    g_artCacheOld = SelectObject(g_artCacheDC, g_artCacheBmp);
    g_artCacheW = w; g_artCacheH = h; g_artCacheS = s;

    // 1. Prosedürel Moria Kaya Dokusu (32-bit DIB — taş damarları ve ay ışığı vinyeti)
    RenderRockTextureDIB(g_artCacheDC, w, h, s);

    // 2. Filmdeki Durin'in Kapıları Mimari Çizimi (Çok katmanlı GDI+ Ithildin ışıması — DOKUNULMADI)
    Gdiplus::Graphics g(g_artCacheDC);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
    DrawMovieAccurateMoriaDoor(g, s, w, h);
}

static void EnsureBackBuffer(HDC refDC, int w, int h) {
    if (g_backDC && g_backW == w && g_backH == h) return;
    FreeBackBuffer();
    g_backDC = CreateCompatibleDC(refDC);
    // 32-bit DIB Section: GDI+ doğrudan RAM piksellerine çizer (DDB kopyalama darbogazını ortadan kaldırır!)
    BITMAPINFO bmi = {};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = w;
    bmi.bmiHeader.biHeight = -h;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    void* bits = NULL;
    g_backBmp = CreateDIBSection(refDC, &bmi, DIB_RGB_COLORS, &bits, NULL, 0);
    g_backBits = (DWORD*)bits;
    if (!g_backBmp) {
        g_backBmp = CreateCompatibleBitmap(refDC, w, h);
        g_backBits = NULL;
    }
    g_backOld = SelectObject(g_backDC, g_backBmp);
    g_backW = w; g_backH = h;
    g_forceFullClear = true;
}

static HRGN EnsureDoorClip(int w, int h) {
    if (g_clipRgn && g_clipW == w && g_clipH == h) return g_clipRgn;
    FreeClipCache();
    HRGN a = CreateEllipticRgn(0, 0, w + 1, w + 1);
    HRGN b = CreateRectRgn(0, w / 2, w + 1, h + 1);
    CombineRgn(a, a, b, RGN_OR);
    DeleteObject(b);
    g_clipRgn = a;
    g_clipW = w;
    g_clipH = h;
    return g_clipRgn;
}

// =====================================================================
//  DİL / METİN
// =====================================================================
enum {
    S_SUB, S_SUB_ALARM, S_MODE_SLEEP, S_MODE_ALARM,
    S_START, S_CANCEL, S_ALARM_START, S_ALARM_CANCEL, S_RING_DISMISS, S_RING_SNOOZE,
    S_SETTINGS, S_LANG_LBL, S_STARTUP_LBL, S_MINLABEL, S_ALARM_MINLABEL,
    S_CLOSEAT, S_RINGAT, S_OPACITY, S_UNIT,
    S_M_OPEN, S_M_CANCEL, S_M_ALARM_CANCEL, S_M_ALARM_DISMISS, S_M_MUTE_AMB, S_M_EXIT,
    S_EXIT_Q, S_EXIT_ALARM_Q, S_READY, S_ALARM_READY, S_ALARM_RINGING, S_ALARM_CANCELLED,
    S_MELLON, S_CANCELLED, S_CLOSING, S_TIPREADY, S_TIPLEFT, S_TIPALARM,
    S_WARN_TITLE, S_WARN_MSG, S_ALARM_TIP_TITLE, S_ALARM_TIP_MSG,
    S_STAB_GEN, S_STAB_PWR, S_STAB_SND, S_STAB_SCR,
    S_PWR_OFF, S_PWR_SLEEP, S_PWR_HIB, S_PWR_SCREEN,
    S_FADEOUT_LBL, S_MEDIAPAUSE_LBL, S_HOTKEY_LBL,
    S_ALARM_VOL_LBL, S_MEL_MITHRIL, S_MEL_HARP, S_MEL_HORN,
    S_SCENE_ROAD, S_SCENE_HEARTH, S_SCENE_STORM,
    S_FS_MULTIMON, S_EXTEND15, S_M_EXTEND15,
    S_CLOSEAT_SLEEP, S_CLOSEAT_HIB, S_CLOSEAT_SCR,
    S_CLOSING_SLEEP, S_CLOSING_HIB, S_CLOSING_SCR,
    S_EXIT_NONSHUT_Q,
    S_FIRE_LBL, S_RAIN_LBL, S_RAIN_CAR, S_RAIN_LIGHT, S_RAIN_STORM,
    S_SND_PREVIEW, S_SND_STOP,
    S_FS_ENABLE, S_FS_DURIN, S_FS_CUSTOM, S_FS_BROWSE, S_FS_PREVIEW, S_M_OPEN_FS,
    S_COUNT
};

static const wchar_t* STR[S_COUNT][2] = {
    { L"DURİN'İN KAPILARI - UYKU PROTOKOLÜ", L"DOORS OF DURIN - SLEEP PROTOCOL" },
    { L"DURİN'İN KAPILARI - ALARM PROTOKOLÜ", L"DOORS OF DURIN - ALARM PROTOCOL" },
    { L"Uyku", L"Sleep" },
    { L"Alarm", L"Alarm" },
    { L"Söyle dost ve öyle gir.\n(Uykuyu başlat)", L"Speak friend, and enter.\n(Start Sleep)" },
    { L"Protokolü İptal Et", L"Cancel Protocol" },
    { L"Nöbet Çanını Kur\n(Alarmı başlat)", L"Set the Watch Bell\n(Start Alarm)" },
    { L"Alarmı İptal Et", L"Cancel Alarm" },
    { L"Sustur (Esc)", L"Dismiss (Esc)" },
    { L"+5 dk", L"+5 min" },
    { L"Ayarlar", L"Settings" },
    { L"Dil", L"Language" },
    { L"Windows ile Başla", L"Run at Startup" },
    { L"Dakika (veya 'mellon')", L"Minutes (or 'mellon')" },
    { L"Dakika (veya SS:DD)", L"Minutes (or HH:MM)" },
    { L"Kapılar şu saatte kapanır: ", L"The doors close at " },
    { L"Alarm şu saatte çalar: ", L"Alarm rings at " },
    { L"Ithildin Opaklığı: ", L"Ithildin Opacity: " },
    { L"dk", L"min" },
    { L"Kapıyı Aç", L"Open the Doors" },
    { L"Uyku Protokolünü İptal Et", L"Cancel Sleep Protocol" },
    { L"Alarmı İptal Et", L"Cancel Alarm" },
    { L"Alarmı Sustur", L"Dismiss Alarm" },
    { L"Ortam Sesini Sustur", L"Mute Ambient Sound" },
    { L"Çıkış", L"Exit" },
    { L"Zamanlayıcı hâlâ çalışıyor.\n\nEvet: Kapatmayı iptal et ve çık\nHayır: Zamanlayıcı kalsın, sadece çık\nİptal: Vazgeç",
      L"The timer is still running.\n\nYes: Cancel the shutdown and exit\nNo: Keep the timer, just exit\nCancel: Stay" },
    { L"Aktif bir alarm kurulmuş.\nUygulamadan çıkarsanız alarm çalmayacaktır.\n\nÇıkmak istiyor musunuz?",
      L"An alarm is still active.\nExiting now will cancel the alarm.\n\nDo you want to exit?" },
    { L"Sistem hazır. Kapılar kapalı.", L"System ready. Doors closed." },
    { L"Nöbet hazır. Alarm kurulmadı.", L"Watch ready. No alarm set." },
    { L"Süre doldu! Durin'in Çanı çalıyor.", L"Time is up! The Bell of Durin rings." },
    { L"Alarm iptal edildi.", L"Alarm cancelled." },
    { L"Dost de ve gir. (Protokoller iptal edildi)", L"Speak friend, and enter. (Doors unlocked)" },
    { L"Protokol iptal edildi. Kapılar açık.", L"Protocol cancelled. Doors remain open." },
    { L"Kapılar kapanıyor...", L"The doors are closing..." },
    { L"M.O.R.I.A. - Hazır", L"M.O.R.I.A. - Ready" },
    { L"Uyku: ", L"Sleep: " },
    { L"Alarm: ", L"Alarm: " },
    { L"M.O.R.I.A. - Durin'in Kapıları", L"M.O.R.I.A. - Doors of Durin" },
    { L"Kapıların kapanmasına 1 dakika kaldı.\nİptal etmek için simgeye tıklayın.",
      L"1 minute left until the doors close.\nClick the icon to cancel." },
    { L"M.O.R.I.A. - Alarm", L"M.O.R.I.A. - Alarm" },
    { L"Belirlediğiniz süre doldu!\nSusturmak için simgeye tıklayın.",
      L"Your alarm time is up!\nClick the icon to dismiss." },
    { L"Genel", L"General" },
    { L"Güç", L"Power" },
    { L"Ses", L"Sound" },
    { L"Ekran", L"Screen" },
    { L"Kapat", L"Off" },
    { L"Uyku", L"Sleep" },
    { L"Hazırda", L"Hib." },
    { L"Ekran", L"Screen" },
    { L"Son 3 dk Ses Sönümü", L"3m Audio Fade-Out" },
    { L"Medyayı Duraklat", L"Pause Media" },
    { L"Kısayol (Ctrl+Alt+M)", L"Hotkey (Ctrl+Alt+M)" },
    { L"Alarm Sesi", L"Alarm Vol" },
    { L"Mithril", L"Mithril" },
    { L"Elf Arpı", L"Harp" },
    { L"Boru", L"Horn" },
    { L"Gece Yolu", L"Night Car" },
    { L"Ocak", L"Hearth" },
    { L"Fırtına", L"Storm" },
    { L"Diğer Ekranları Karart", L"Dim Other Screens" },
    { L"+15 dk", L"+15m" },
    { L"Uyku Süresine +15 dk Ekle", L"Extend Sleep +15 min" },
    { L"Uyku moduna geçiş: ", L"System sleeps at " },
    { L"Hazırda bekletme: ", L"System hibernates at " },
    { L"Ekran kapanış saati: ", L"Screen turns off at " },
    { L"Uyku moduna geçiliyor...", L"Entering sleep mode..." },
    { L"Hazırda bekletiliyor...", L"Hibernating system..." },
    { L"Ekran ve ses kapatıldı.", L"Screen and audio turned off." },
    { L"Uyku sayacı hâlâ aktif.\nUygulamadan çıkarsanız zamanlanan işlem gerçekleşmeyecektir.\n\nÇıkmak istiyor musunuz?",
      L"The sleep timer is still active.\nExiting now will cancel the scheduled action.\n\nDo you want to exit?" },
    { L"Şömine", L"Fireplace" },
    { L"Yağmur", L"Rain" },
    { L"Araç İçi", L"Car" },
    { L"Hafif", L"Light" },
    { L"Fırtına", L"Storm" },
    { L"Ortam Sesini Dene", L"Preview Sound" },
    { L"Önizlemeyi Durdur", L"Stop Preview" },
    { L"Tam Ekran Uyku", L"Fullscreen Sleep" },
    { L"Durin Kapısı", L"Durin's Door" },
    { L"Özel Görsel", L"Custom Image" },
    { L"Görsel Seç...", L"Choose Image..." },
    { L"Tam Ekranı Önizle", L"Preview Fullscreen" },
    { L"Tam Ekran Sığınağı Aç", L"Open Fullscreen Sanctuary" }
};

static std::wstring Tr(int id) { return STR[id][isEnglish ? 1 : 0]; }
static std::wstring PercentText(int v) { return isEnglish ? (std::to_wstring(v) + L"%") : (L"%" + std::to_wstring(v)); }

static inline const int* ActivePresets() { return (currentMode == MODE_ALARM) ? PRESETS_ALARM : PRESETS_SLEEP; }
static inline bool IsCurrentModeLocked() {
    return (currentMode == MODE_ALARM) ? (isAlarmActive || isAlarmRinging) : isTimerActive;
}

static std::wstring FormatHMS(int totalSec) {
    if (totalSec < 0) totalSec = 0;
    wchar_t buf[64];
    _snwprintf(buf, 64, L"%02d:%02d:%02d", totalSec / 3600, (totalSec % 3600) / 60, totalSec % 60);
    return buf;
}

static std::wstring FormatShort(int totalSec) {
    if (totalSec < 0) totalSec = 0;
    wchar_t buf[64];
    if (totalSec >= 3600) _snwprintf(buf, 64, L"%d:%02d:%02d", totalSec / 3600, (totalSec % 3600) / 60, totalSec % 60);
    else _snwprintf(buf, 64, L"%02d:%02d", totalSec / 60, totalSec % 60);
    return buf;
}

static std::wstring FormatClock(time_t t) {
    struct tm lt = {};
#if defined(_MSC_VER)
    localtime_s(&lt, &t);
#else
    { struct tm* p = localtime(&t); if (p) lt = *p; }
#endif
    wchar_t buf[16];
    _snwprintf(buf, 16, L"%02d:%02d", lt.tm_hour, lt.tm_min);
    return buf;
}

static void UpdateStatusText(bool animate = true) {
    std::wstring next;
    if (currentMode == MODE_ALARM) {
        if (isAlarmRinging) next = Tr(S_ALARM_RINGING);
        else if (isAlarmActive) next = Tr(S_RINGAT) + FormatClock(alarmEndTime);
        else if (alarmStatus == 3) next = Tr(S_ALARM_CANCELLED);
        else next = Tr(S_ALARM_READY);
    } else {
        switch (currentStatus) {
            case 0: next = Tr(S_READY); break;
            case 1: {
                int cid = (powerAction == PWR_SLEEP) ? S_CLOSEAT_SLEEP :
                          (powerAction == PWR_HIBERNATE) ? S_CLOSEAT_HIB :
                          (powerAction == PWR_SCREEN_OFF) ? S_CLOSEAT_SCR : S_CLOSEAT;
                next = Tr(cid) + FormatClock(endTime);
                break;
            }
            case 2: next = Tr(S_MELLON); break;
            case 3: next = Tr(S_CANCELLED); break;
            case 4: {
                int cid = (powerAction == PWR_SLEEP) ? S_CLOSING_SLEEP :
                          (powerAction == PWR_HIBERNATE) ? S_CLOSING_HIB :
                          (powerAction == PWR_SCREEN_OFF) ? S_CLOSING_SCR : S_CLOSING;
                next = Tr(cid);
                break;
            }
        }
    }
    if (next != statusText) {
        statusText = next;
        if (animate) g_statusFade = 0.0f;
    }
}

static int ReadMinutesFromEdit(bool* isMellon, bool* isValidNum = NULL) {
    wchar_t buf[32] = {};
    if (hInput) GetWindowTextW(hInput, buf, 32);
    std::wstring t = buf;
    size_t b = t.find_first_not_of(L" \t");
    size_t e = t.find_last_not_of(L" \t");
    t = (b == std::wstring::npos) ? L"" : t.substr(b, e - b + 1);
    for (auto& c : t) c = (wchar_t)towlower(c);
    bool mel = (t == L"mellon");
    if (isMellon) *isMellon = mel;
    wchar_t* endp = NULL;
    long m = wcstol(t.c_str(), &endp, 10);
    bool valid = (!t.empty() && *endp == L'\0' && m > 0);
    if (isValidNum) *isValidNum = valid;
    if (!valid) m = (currentMode == MODE_ALARM) ? lastAlarmMinutes : 60;
    if (m > MAX_MINUTES) m = MAX_MINUTES;
    return (int)m;
}

// Alarm girdisi: dakika ("30") VEYA hedef saat ("07:30") ayrıştırıcı -> toplam saniye döndürür
static int ReadAlarmSecondsFromEdit(bool* isClockTarget = NULL, bool* isValidInput = NULL, int* outPresetMin = NULL) {
    if (isClockTarget) *isClockTarget = false;
    if (isValidInput) *isValidInput = false;
    if (outPresetMin) *outPresetMin = -1;

    wchar_t buf[32] = {};
    if (hInput) GetWindowTextW(hInput, buf, 32);
    std::wstring t = buf;
    size_t b = t.find_first_not_of(L" \t");
    size_t e = t.find_last_not_of(L" \t");
    t = (b == std::wstring::npos) ? L"" : t.substr(b, e - b + 1);

    size_t colon = t.find(L':');
    if (colon != std::wstring::npos) {
        std::wstring hs = t.substr(0, colon), ms = t.substr(colon + 1);
        auto allDigits = [](const std::wstring& s) -> bool {
            if (s.empty()) return false;
            for (wchar_t c : s) if (c < L'0' || c > L'9') return false;
            return true;
        };
        if (allDigits(hs) && hs.size() <= 2 && allDigits(ms) && ms.size() == 2) {
            int hh = _wtoi(hs.c_str());
            int mm = _wtoi(ms.c_str());
            if (hh >= 0 && hh <= 23 && mm >= 0 && mm <= 59) {
                time_t now = time(NULL);
                struct tm lt = {};
#if defined(_MSC_VER)
                localtime_s(&lt, &now);
#else
                { struct tm* p = localtime(&now); if (p) lt = *p; }
#endif
                lt.tm_hour = hh;
                lt.tm_min = mm;
                lt.tm_sec = 0;
                lt.tm_isdst = -1;
                time_t target = mktime(&lt);
                if (target == (time_t)-1) {
                    if (isValidInput) *isValidInput = false;
                    return lastAlarmMinutes * 60;
                }
                if (target <= now) {
                    lt.tm_mday += 1;
                    lt.tm_isdst = -1;
                    target = mktime(&lt);
                    if (target == (time_t)-1) {
                        if (isValidInput) *isValidInput = false;
                        return lastAlarmMinutes * 60;
                    }
                }
                int diff = (int)difftime(target, now);
                if (diff < 1) diff = 60;
                if (isClockTarget) *isClockTarget = true;
                if (isValidInput) *isValidInput = true;
                return diff;
            }
        }
    }

    wchar_t* endp = NULL;
    long m = wcstol(t.c_str(), &endp, 10);
    bool valid = (!t.empty() && *endp == L'\0' && m > 0);
    if (isValidInput) *isValidInput = valid;
    if (!valid) m = lastAlarmMinutes;
    if (m > MAX_MINUTES) m = MAX_MINUTES;
    if (valid && outPresetMin) *outPresetMin = (int)m;
    return (int)m * 60;
}

// =====================================================================
//  ARKA PLAN SIRALI SHUTDOWN KUYRUĞU (UI Donmasını %100 Engeller)
// =====================================================================
static CRITICAL_SECTION g_cmdLock;
static bool g_cmdLockInit = false;
static HANDLE g_cmdEvent = NULL;
static HANDLE g_cmdThread = NULL;
static bool g_cmdStop = false;
static std::queue<std::wstring> g_cmdQueue;

static void RunCommandSilentSync(const std::wstring& cmd) {
#ifdef MORIA_ISOLATED_TEST
    (void)cmd;
    return;
#else
    STARTUPINFOW si = {};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi = {};
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    std::wstring buf = cmd;
    if (CreateProcessW(NULL, &buf[0], NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
        WaitForSingleObject(pi.hProcess, 5000);
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
    }
#endif
}

static std::wstring BuildShutdownCmd(const std::wstring& args) {
    wchar_t sysDir[MAX_PATH] = {};
    UINT n = GetSystemDirectoryW(sysDir, MAX_PATH);
    std::wstring exe = (n > 0 && n < MAX_PATH) ? (std::wstring(sysDir) + L"\\shutdown.exe") : std::wstring(L"shutdown.exe");
    return L"\"" + exe + L"\" " + args;
}

static DWORD WINAPI ShutdownWorkerProc(LPVOID) {
    while (true) {
        WaitForSingleObject(g_cmdEvent, INFINITE);
        while (true) {
            std::wstring cmd;
            bool shouldStop = false;
            EnterCriticalSection(&g_cmdLock);
            if (!g_cmdQueue.empty()) {
                cmd = g_cmdQueue.front();
                g_cmdQueue.pop();
            } else {
                shouldStop = g_cmdStop;
            }
            LeaveCriticalSection(&g_cmdLock);

            if (!cmd.empty()) {
                RunCommandSilentSync(cmd);
            } else {
                if (shouldStop) return 0;
                break;
            }
        }
    }
}

static void InitShutdownWorker() {
    if (g_cmdLockInit) return;
    InitializeCriticalSection(&g_cmdLock);
    g_cmdLockInit = true;
    g_cmdStop = false;
    g_cmdEvent = CreateEventW(NULL, FALSE, FALSE, NULL);
    if (!g_cmdEvent) {
        DeleteCriticalSection(&g_cmdLock);
        g_cmdLockInit = false;
        return;
    }
    g_cmdThread = CreateThread(NULL, 0, ShutdownWorkerProc, NULL, 0, NULL);
    if (!g_cmdThread) {
        CloseHandle(g_cmdEvent);
        g_cmdEvent = NULL;
        DeleteCriticalSection(&g_cmdLock);
        g_cmdLockInit = false;
    }
}

static void EnqueueShutdown(const std::wstring& args) {
    std::wstring cmd = BuildShutdownCmd(args);
    if (!g_cmdLockInit || !g_cmdThread) {
        RunCommandSilentSync(cmd);
        return;
    }
    EnterCriticalSection(&g_cmdLock);
    g_cmdQueue.push(cmd);
    LeaveCriticalSection(&g_cmdLock);
    SetEvent(g_cmdEvent);
}

static void StopShutdownWorker(bool clearPendingAndCancel) {
    if (!g_cmdLockInit) return;
    EnterCriticalSection(&g_cmdLock);
    if (clearPendingAndCancel) {
        while (!g_cmdQueue.empty()) g_cmdQueue.pop();
    }
    g_cmdStop = true;
    LeaveCriticalSection(&g_cmdLock);
    if (g_cmdEvent) SetEvent(g_cmdEvent);
    if (g_cmdThread) {
        DWORD wr = WaitForSingleObject(g_cmdThread, 6000);
        if (wr == WAIT_OBJECT_0) {
            CloseHandle(g_cmdThread);
            g_cmdThread = NULL;
            if (g_cmdEvent) { CloseHandle(g_cmdEvent); g_cmdEvent = NULL; }
            DeleteCriticalSection(&g_cmdLock);
            g_cmdLockInit = false;
        }
    } else {
        if (g_cmdEvent) { CloseHandle(g_cmdEvent); g_cmdEvent = NULL; }
        DeleteCriticalSection(&g_cmdLock);
        g_cmdLockInit = false;
    }
    if (clearPendingAndCancel) {
        RunCommandSilentSync(BuildShutdownCmd(L"-a"));
    }
}

// =====================================================================
//  GÜÇ EYLEMLERİ, MEDYA DURAKLATMA, KÜRESEL KISAYOL & PER-MONITOR DPI V2
// =====================================================================
static void SendMediaPlayPause() {
#ifndef MORIA_ISOLATED_TEST
    INPUT inputs[2] = {};
    inputs[0].type = INPUT_KEYBOARD;
    inputs[0].ki.wVk = VK_MEDIA_PLAY_PAUSE;
    inputs[1].type = INPUT_KEYBOARD;
    inputs[1].ki.wVk = VK_MEDIA_PLAY_PAUSE;
    inputs[1].ki.dwFlags = KEYEVENTF_KEYUP;
    SendInput(2, inputs, sizeof(INPUT));
#endif
}

static void EnableShutdownPrivilege() {
#ifndef MORIA_ISOLATED_TEST
    HANDLE hTok = NULL;
    if (OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &hTok)) {
        LUID luid = {};
        if (LookupPrivilegeValueW(NULL, SE_SHUTDOWN_NAME, &luid)) {
            TOKEN_PRIVILEGES tp = {};
            tp.PrivilegeCount = 1;
            tp.Privileges[0].Luid = luid;
            tp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
            AdjustTokenPrivileges(hTok, FALSE, &tp, sizeof(tp), NULL, NULL);
        }
        CloseHandle(hTok);
    }
#endif
}

static void InvokePowerSuspend(bool hibernate) {
#ifdef MORIA_ISOLATED_TEST
    (void)hibernate;
    return;
#else
    EnableShutdownPrivilege();
    typedef BOOLEAN (WINAPI *SetSuspendStateFn)(BOOLEAN, BOOLEAN, BOOLEAN);
    HMODULE hPowr = LoadLibraryW(L"powrprof.dll");
    if (hPowr) {
        SetSuspendStateFn fn = (SetSuspendStateFn)(void*)GetProcAddress(hPowr, "SetSuspendState");
        if (fn) {
            if (!fn(hibernate ? TRUE : FALSE, FALSE, FALSE) && hibernate) {
                // Hazırda bekletme devre dışıysa normal uyku moduna düş
                fn(FALSE, FALSE, FALSE);
            }
        }
        FreeLibrary(hPowr);
    }
#endif
}

static void TurnOffMonitors() {
#ifndef MORIA_ISOLATED_TEST
    PostMessageW(HWND_BROADCAST, WM_SYSCOMMAND, SC_MONITORPOWER, (LPARAM)2);
#endif
}

static void SyncGlobalHotkey(HWND hwnd) {
    if (!hwnd) return;
#ifdef MORIA_ISOLATED_TEST
    g_hotkeyRegistered = globalHotkeyEnabled;
    return;
#else
    if (globalHotkeyEnabled) {
        if (!g_hotkeyRegistered) {
            UINT mods = MOD_CONTROL | MOD_ALT | 0x4000; // MOD_NOREPEAT
            g_hotkeyRegistered = (RegisterHotKey(hwnd, ID_HOTKEY_TOGGLE, mods, 'M') != 0);
        }
    } else if (g_hotkeyRegistered) {
        UnregisterHotKey(hwnd, ID_HOTKEY_TOGGLE);
        g_hotkeyRegistered = false;
    }
#endif
}

static float QueryMonitorDpiScale(HMONITOR mon, HWND hwnd) {
    // 1. Öncelik: Windows 8.1+ Shcore::GetDpiForMonitor (Per-Monitor DPI v2 doğruluğu)
    if (mon) {
        typedef HRESULT (WINAPI *GetDpiForMonitorFn)(HMONITOR, int, UINT*, UINT*);
        HMODULE hShcore = LoadLibraryW(L"shcore.dll");
        if (hShcore) {
            GetDpiForMonitorFn fn = (GetDpiForMonitorFn)(void*)GetProcAddress(hShcore, "GetDpiForMonitor");
            UINT dx = 96, dy = 96;
            if (fn && SUCCEEDED(fn(mon, 0 /* MDT_EFFECTIVE_DPI */, &dx, &dy)) && dx >= 96) {
                FreeLibrary(hShcore);
                return (float)dx / 96.0f;
            }
            FreeLibrary(hShcore);
        }
    }
    // 2. Öncelik: Windows 10 1607+ User32::GetDpiForWindow
    if (hwnd) {
        typedef UINT (WINAPI *GetDpiForWindowFn)(HWND);
        HMODULE hU32 = GetModuleHandleW(L"user32.dll");
        GetDpiForWindowFn fn = hU32 ? (GetDpiForWindowFn)(void*)GetProcAddress(hU32, "GetDpiForWindow") : NULL;
        if (fn) {
            UINT d = fn(hwnd);
            if (d >= 96) return (float)d / 96.0f;
        }
    }
    HDC hs = GetDC(NULL);
    float sc = GetDeviceCaps(hs, LOGPIXELSX) / 96.0f;
    ReleaseDC(NULL, hs);
    return (sc < 1.0f) ? 1.0f : sc;
}

// =====================================================================
//  KAYIT DEFTERİ (AYARLAR & OTURUM KORUMA)
// =====================================================================
static void MigrateLegacySettings() {
#ifdef MORIA_ISOLATED_TEST
    return;
#else
    HKEY hNew;
    DWORD disp = 0;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, MORIA_REG_KEY, 0, NULL, 0, KEY_READ | KEY_WRITE, NULL, &hNew, &disp) == ERROR_SUCCESS) {
        if (disp == REG_CREATED_NEW_KEY) {
            HKEY hOld;
            if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\FridayUyku", 0, KEY_READ, &hOld) == ERROR_SUCCESS) {
                const wchar_t* names[2] = { L"Opacity", L"Lang" };
                for (int i = 0; i < 2; i++) {
                    DWORD v = 0, sz = sizeof(v);
                    if (RegQueryValueExW(hOld, names[i], NULL, NULL, (BYTE*)&v, &sz) == ERROR_SUCCESS)
                        RegSetValueExW(hNew, names[i], 0, REG_DWORD, (const BYTE*)&v, sizeof(v));
                }
                RegCloseKey(hOld);
            }
        }
        RegCloseKey(hNew);
    }
    HKEY hRun;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_READ | KEY_SET_VALUE, &hRun) == ERROR_SUCCESS) {
        DWORD type = 0, size = 0;
        if (RegQueryValueExW(hRun, L"FridayUykuProtokolu", NULL, &type, NULL, &size) == ERROR_SUCCESS) {
            RegDeleteValueW(hRun, L"FridayUykuProtokolu");
            wchar_t path[MAX_PATH];
            GetModuleFileNameW(NULL, path, MAX_PATH);
            std::wstring cmd = L"\"" + std::wstring(path) + L"\" --tray";
            RegSetValueExW(hRun, L"MORIA", 0, REG_SZ, (const BYTE*)cmd.c_str(), (DWORD)((cmd.size() + 1) * sizeof(wchar_t)));
        }
        RegCloseKey(hRun);
    }
#endif
}

static void LoadSettings() {
    MigrateLegacySettings();
    isEnglish = (PRIMARYLANGID(GetUserDefaultUILanguage()) != LANG_TURKISH);
    HKEY hKey;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, MORIA_REG_KEY, 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        auto rd = [&](const wchar_t* name, int& dst) {
            DWORD val = 0, size = sizeof(DWORD);
            if (RegQueryValueExW(hKey, name, NULL, NULL, (BYTE*)&val, &size) == ERROR_SUCCESS) dst = (int)val;
        };
        int lang = isEnglish ? 1 : 0;
        int fireOn = audioFireEnabled ? 1 : 0;
        int rainOn = audioRainEnabled ? 1 : 0;
        int fsOn = fullscreenSleepEnabled ? 1 : 0;
        int fsMulti = fullscreenDimOtherMonitors ? 1 : 0;
        int fsCust = fullscreenUseCustomImg ? 1 : 0;
        int fadeOn = sleepFadeOutEnabled ? 1 : 0;
        int mediaOn = mediaPauseEnabled ? 1 : 0;
        int hotkeyOn = globalHotkeyEnabled ? 1 : 0;
        rd(L"Opacity", opacityVal);
        rd(L"Lang", lang);
        rd(L"LastMinutes", lastMinutes);
        rd(L"LastAlarmMinutes", lastAlarmMinutes);
        rd(L"PowerAction", powerAction);
        rd(L"SleepFadeOut", fadeOn);
        rd(L"MediaPause", mediaOn);
        rd(L"GlobalHotkey", hotkeyOn);
        rd(L"AlarmMelody", alarmMelody);
        rd(L"AlarmVol", alarmVol);
        rd(L"AudioFireOn", fireOn);
        rd(L"AudioFireVol", audioFireVol);
        rd(L"AudioRainOn", rainOn);
        rd(L"AudioRainVol", audioRainVol);
        rd(L"AudioRainMode", audioRainMode);
        rd(L"FullscreenOn", fsOn);
        rd(L"FullscreenDimOther", fsMulti);
        rd(L"FullscreenCustom", fsCust);
        rd(L"FullscreenDimmer", fullscreenDimmer);
        isEnglish = (lang != 0);
        audioFireEnabled = (fireOn != 0);
        audioRainEnabled = (rainOn != 0);
        fullscreenSleepEnabled = (fsOn != 0);
        fullscreenDimOtherMonitors = (fsMulti != 0);
        fullscreenUseCustomImg = (fsCust != 0);
        sleepFadeOutEnabled = (fadeOn != 0);
        mediaPauseEnabled = (mediaOn != 0);
        globalHotkeyEnabled = (hotkeyOn != 0);

        wchar_t imgBuf[MAX_PATH] = {};
        DWORD imgSz = sizeof(imgBuf), imgType = 0;
        if (RegQueryValueExW(hKey, L"FullscreenImage", NULL, &imgType, (BYTE*)imgBuf, &imgSz) == ERROR_SUCCESS && imgType == REG_SZ) {
            fullscreenCustomImgPath = imgBuf;
        }
        RegCloseKey(hKey);
    }
    if (opacityVal < 30) opacityVal = 30;
    if (opacityVal > 100) opacityVal = 100;
    if (lastMinutes < 1 || lastMinutes > MAX_MINUTES) lastMinutes = 60;
    if (lastAlarmMinutes < 1 || lastAlarmMinutes > MAX_MINUTES) lastAlarmMinutes = 30;
    if (powerAction < PWR_SHUTDOWN || powerAction > PWR_SCREEN_OFF) powerAction = PWR_SHUTDOWN;
    if (alarmMelody < 0 || alarmMelody > 2) alarmMelody = MoriaAudio::MELODY_MITHRIL_BELL;
    if (alarmVol < 0) alarmVol = 0;
    if (alarmVol > 100) alarmVol = 100;
    if (audioFireVol < 0) audioFireVol = 0;
    if (audioFireVol > 100) audioFireVol = 100;
    if (audioRainVol < 0) audioRainVol = 0;
    if (audioRainVol > 100) audioRainVol = 100;
    if (audioRainMode < 0 || audioRainMode > 2) audioRainMode = MoriaAudio::RAIN_CAR;
    if (fullscreenDimmer < 0) fullscreenDimmer = 0;
    if (fullscreenDimmer > 75) fullscreenDimmer = 75;
    sleepInputBuf = std::to_wstring(lastMinutes);
    alarmInputBuf = std::to_wstring(lastAlarmMinutes);

    isStartupEnabled = false;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        DWORD type = 0, size = 0;
        if (RegQueryValueExW(hKey, L"MORIA", NULL, &type, NULL, &size) == ERROR_SUCCESS) isStartupEnabled = true;
        RegCloseKey(hKey);
    }

    g_langBlend = isEnglish ? 1.0f : 0.0f;
    g_startupBlend = isStartupEnabled ? 1.0f : 0.0f;
    g_pwrBlend = (float)powerAction;
    g_fadeOutBlend = sleepFadeOutEnabled ? 1.0f : 0.0f;
    g_mediaPauseBlend = mediaPauseEnabled ? 1.0f : 0.0f;
    g_hotkeyBlend = globalHotkeyEnabled ? 1.0f : 0.0f;
    g_melodyBlend = (float)alarmMelody;
    g_fireBlend = audioFireEnabled ? 1.0f : 0.0f;
    g_rainBlend = audioRainEnabled ? 1.0f : 0.0f;
    g_rainModeBlend = (float)audioRainMode;
    g_fsToggleBlend = fullscreenSleepEnabled ? 1.0f : 0.0f;
    g_fsMultiMonBlend = fullscreenDimOtherMonitors ? 1.0f : 0.0f;
    g_fsThemeBlend = fullscreenUseCustomImg ? 1.0f : 0.0f;
}

static void SaveSettings() {
    HKEY hKey;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, MORIA_REG_KEY, 0, NULL, 0, KEY_WRITE, NULL, &hKey, NULL) == ERROR_SUCCESS) {
        DWORD val;
        val = (DWORD)opacityVal; RegSetValueExW(hKey, L"Opacity", 0, REG_DWORD, (const BYTE*)&val, sizeof(val));
        val = isEnglish ? 1 : 0; RegSetValueExW(hKey, L"Lang", 0, REG_DWORD, (const BYTE*)&val, sizeof(val));
        val = (DWORD)lastMinutes; RegSetValueExW(hKey, L"LastMinutes", 0, REG_DWORD, (const BYTE*)&val, sizeof(val));
        val = (DWORD)lastAlarmMinutes; RegSetValueExW(hKey, L"LastAlarmMinutes", 0, REG_DWORD, (const BYTE*)&val, sizeof(val));
        val = (DWORD)powerAction; RegSetValueExW(hKey, L"PowerAction", 0, REG_DWORD, (const BYTE*)&val, sizeof(val));
        val = sleepFadeOutEnabled ? 1 : 0; RegSetValueExW(hKey, L"SleepFadeOut", 0, REG_DWORD, (const BYTE*)&val, sizeof(val));
        val = mediaPauseEnabled ? 1 : 0; RegSetValueExW(hKey, L"MediaPause", 0, REG_DWORD, (const BYTE*)&val, sizeof(val));
        val = globalHotkeyEnabled ? 1 : 0; RegSetValueExW(hKey, L"GlobalHotkey", 0, REG_DWORD, (const BYTE*)&val, sizeof(val));
        val = (DWORD)alarmMelody; RegSetValueExW(hKey, L"AlarmMelody", 0, REG_DWORD, (const BYTE*)&val, sizeof(val));
        val = (DWORD)alarmVol; RegSetValueExW(hKey, L"AlarmVol", 0, REG_DWORD, (const BYTE*)&val, sizeof(val));
        val = audioFireEnabled ? 1 : 0; RegSetValueExW(hKey, L"AudioFireOn", 0, REG_DWORD, (const BYTE*)&val, sizeof(val));
        val = (DWORD)audioFireVol; RegSetValueExW(hKey, L"AudioFireVol", 0, REG_DWORD, (const BYTE*)&val, sizeof(val));
        val = audioRainEnabled ? 1 : 0; RegSetValueExW(hKey, L"AudioRainOn", 0, REG_DWORD, (const BYTE*)&val, sizeof(val));
        val = (DWORD)audioRainVol; RegSetValueExW(hKey, L"AudioRainVol", 0, REG_DWORD, (const BYTE*)&val, sizeof(val));
        val = (DWORD)audioRainMode; RegSetValueExW(hKey, L"AudioRainMode", 0, REG_DWORD, (const BYTE*)&val, sizeof(val));
        val = fullscreenSleepEnabled ? 1 : 0; RegSetValueExW(hKey, L"FullscreenOn", 0, REG_DWORD, (const BYTE*)&val, sizeof(val));
        val = fullscreenDimOtherMonitors ? 1 : 0; RegSetValueExW(hKey, L"FullscreenDimOther", 0, REG_DWORD, (const BYTE*)&val, sizeof(val));
        val = fullscreenUseCustomImg ? 1 : 0; RegSetValueExW(hKey, L"FullscreenCustom", 0, REG_DWORD, (const BYTE*)&val, sizeof(val));
        val = (DWORD)fullscreenDimmer; RegSetValueExW(hKey, L"FullscreenDimmer", 0, REG_DWORD, (const BYTE*)&val, sizeof(val));
        RegSetValueExW(hKey, L"FullscreenImage", 0, REG_SZ,
                       (const BYTE*)fullscreenCustomImgPath.c_str(),
                       (DWORD)((fullscreenCustomImgPath.size() + 1) * sizeof(wchar_t)));
        RegCloseKey(hKey);
    }
}

static void SyncVSyncNeed() {
    bool need = flyoutVisible || g_sanctuary.IsVisible();
    SetHighResTimer(need);
    SetVSyncActive(need);
}

static float ComputeSleepAudioFade() {
    if (!isTimerActive || !sleepFadeOutEnabled || audioPreviewOn) return 1.0f;
    int fadeDur = totalSeconds / 4;
    if (fadeDur > 180) fadeDur = 180;
    if (fadeDur < 30)  fadeDur = 30;
    if (remainingSeconds >= fadeDur) return 1.0f;
    if (remainingSeconds <= 0) return 0.0f;
    float t = (float)remainingSeconds / (float)fadeDur;
    return t * t;
}

static void SyncAudioEngine() {
    g_audio.SetFireplace(audioFireEnabled, audioFireVol / 100.0f);
    g_audio.SetRain(audioRainEnabled, audioRainMode, audioRainVol / 100.0f);
    g_audio.SetAmbientFade(ComputeSleepAudioFade());
    g_audio.SetAlarmConfig(alarmMelody, alarmVol / 100.0f);
    g_audio.SetAmbientPlaying((isTimerActive && !audioTimerMuted) || audioPreviewOn || g_sanctuary.IsVisible());
    g_audio.SetAlarmRinging(isAlarmRinging);
}

static MoriaFullscreen::StateSnapshot GetFullscreenState() {
    MoriaFullscreen::StateSnapshot st;
    st.isEnglish = isEnglish;
    st.haveRingbearer = haveRingbearer;
    st.isSleepActive = isTimerActive;
    st.isSleepClosing = (!isTimerActive && currentStatus == 4);
    st.sleepRemainingSec = remainingSeconds;
    st.sleepTotalSec = totalSeconds;
    st.sleepCloseClock = FormatClock(endTime);
    st.currentClockStr = FormatClock(time(NULL));
    st.isAlarmRinging = isAlarmRinging;
    st.fireEnabled = audioFireEnabled;
    st.fireVol = audioFireVol;
    st.rainEnabled = audioRainEnabled;
    st.rainVol = audioRainVol;
    st.rainMode = audioRainMode;
    st.useCustomImg = fullscreenUseCustomImg;
    st.customImgPath = fullscreenCustomImgPath;
    st.dimmer = fullscreenDimmer;
    st.dimOtherMonitors = fullscreenDimOtherMonitors;
    return st;
}

static time_t BootStamp() { return time(NULL) - (time_t)(GetTickCount64() / 1000); }

static void SavePending(bool active) {
    HKEY hKey;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, MORIA_REG_KEY, 0, NULL, 0, KEY_WRITE, NULL, &hKey, NULL) == ERROR_SUCCESS) {
        ULONGLONG end = active ? (ULONGLONG)endTime : 0;
        ULONGLONG boot = active ? (ULONGLONG)BootStamp() : 0;
        DWORD total = active ? (DWORD)totalSeconds : 0;
        DWORD act = active ? (DWORD)powerAction : 0;
        RegSetValueExW(hKey, L"PendingEnd", 0, REG_QWORD, (const BYTE*)&end, sizeof(end));
        RegSetValueExW(hKey, L"PendingBoot", 0, REG_QWORD, (const BYTE*)&boot, sizeof(boot));
        RegSetValueExW(hKey, L"PendingTotal", 0, REG_DWORD, (const BYTE*)&total, sizeof(total));
        RegSetValueExW(hKey, L"PendingAction", 0, REG_DWORD, (const BYTE*)&act, sizeof(act));
        RegCloseKey(hKey);
    }
}

static bool LoadPending() {
    bool ok = false;
    HKEY hKey;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, MORIA_REG_KEY, 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        ULONGLONG end = 0, boot = 0;
        DWORD total = 0, act = (DWORD)powerAction;
        DWORD s1 = sizeof(end), s2 = sizeof(total), s3 = sizeof(boot), s4 = sizeof(act);
        if (RegQueryValueExW(hKey, L"PendingEnd", NULL, NULL, (BYTE*)&end, &s1) == ERROR_SUCCESS &&
            RegQueryValueExW(hKey, L"PendingTotal", NULL, NULL, (BYTE*)&total, &s2) == ERROR_SUCCESS &&
            RegQueryValueExW(hKey, L"PendingBoot", NULL, NULL, (BYTE*)&boot, &s3) == ERROR_SUCCESS) {
            if (RegQueryValueExW(hKey, L"PendingAction", NULL, NULL, (BYTE*)&act, &s4) == ERROR_SUCCESS &&
                act <= (DWORD)PWR_SCREEN_OFF) {
                powerAction = (int)act;
                g_pwrBlend = (float)powerAction;
            }
            time_t now = time(NULL);
            long long drift = (long long)boot - (long long)BootStamp();
            if (drift < 0) drift = -drift;
            if (end > (ULONGLONG)now + 1 && drift <= 120) {
                ULONGLONG rem = end - (ULONGLONG)now;
                if (rem <= (ULONGLONG)(MAX_MINUTES * 60)) {
                    endTime = (time_t)end;
                    remainingSeconds = (int)rem;
                    totalSeconds = (total > 0 && total <= (DWORD)(MAX_MINUTES * 60)) ? (int)total : remainingSeconds;
                    ok = true;
                }
            }
        }
        RegCloseKey(hKey);
    }
    if (!ok) SavePending(false);
    return ok;
}

static void ToggleStartupStatus() {
#ifdef MORIA_ISOLATED_TEST
    isStartupEnabled = !isStartupEnabled;
    return;
#else
    HKEY hKey;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_SET_VALUE, &hKey) == ERROR_SUCCESS) {
        if (!isStartupEnabled) {
            wchar_t path[MAX_PATH];
            GetModuleFileNameW(NULL, path, MAX_PATH);
            std::wstring cmd = L"\"" + std::wstring(path) + L"\" --tray";
            if (RegSetValueExW(hKey, L"MORIA", 0, REG_SZ, (const BYTE*)cmd.c_str(),
                               (DWORD)((cmd.size() + 1) * sizeof(wchar_t))) == ERROR_SUCCESS) isStartupEnabled = true;
        } else {
            RegDeleteValueW(hKey, L"MORIA");
            isStartupEnabled = false;
        }
        RegCloseKey(hKey);
    }
#endif
}

// =====================================================================
//  PROGRAMATİK TEPSİ SİMGESİ (kapı kemeri)
// =====================================================================
static HICON MakeDoorIcon(int n, COLORREF glow) {
    HDC hs = GetDC(NULL);
    HDC dcC = CreateCompatibleDC(hs), dcM = CreateCompatibleDC(hs);
    HBITMAP bmC = CreateCompatibleBitmap(hs, n, n);
    HBITMAP bmM = CreateBitmap(n, n, 1, 1, NULL);
    HGDIOBJ oC = SelectObject(dcC, bmC), oM = SelectObject(dcM, bmM);

    RECT r = { 0, 0, n, n };
    FillRect(dcM, &r, (HBRUSH)GetStockObject(WHITE_BRUSH));
    FillRect(dcC, &r, (HBRUSH)GetStockObject(BLACK_BRUSH));

    float u = n / 32.0f;
    int x1 = (int)(5 * u), x2 = (int)(27 * u), yTop = (int)(3 * u), yBot = (int)(29 * u);
    int w = x2 - x1, yMid = yTop + w / 2;

    {
        HGDIOBJ ob = SelectObject(dcM, GetStockObject(BLACK_BRUSH));
        HGDIOBJ op = SelectObject(dcM, GetStockObject(BLACK_PEN));
        Ellipse(dcM, x1 - 1, yTop - 1, x2 + 1, yTop + w + 1);
        Rectangle(dcM, x1 - 1, yMid, x2 + 1, yBot + 1);
        SelectObject(dcM, op); SelectObject(dcM, ob);
    }
    {
        HBRUSH fill = CreateSolidBrush(COLOR_BG);
        HGDIOBJ ob = SelectObject(dcC, fill);
        HGDIOBJ op = SelectObject(dcC, GetStockObject(NULL_PEN));
        Ellipse(dcC, x1, yTop, x2 + 1, yTop + w + 1);
        Rectangle(dcC, x1, yMid, x2 + 1, yBot + 1);
        SelectObject(dcC, op); SelectObject(dcC, ob); DeleteObject(fill);

        SelectObject(dcC, GetStockObject(NULL_BRUSH));
        {
            PenScope pen(dcC, (int)(2.2f * u + 0.5f), glow);
            MoveToEx(dcC, x1, yBot, NULL); LineTo(dcC, x1, yMid);
            MoveToEx(dcC, x2, yBot, NULL); LineTo(dcC, x2, yMid);
            MoveToEx(dcC, x1, yBot, NULL); LineTo(dcC, x2, yBot);
            Arc(dcC, x1, yTop, x2, yTop + w, x2, yMid, x1, yMid);
        }
        {
            BrushScope br(dcC, glow);
            PenScope pen(dcC, 1, glow);
            DrawStarShape(dcC, (x1 + x2) / 2.0f, yMid + (yBot - yMid) * 0.2f, 5.5f * u, 2.2f * u, 4, -PI_F / 2.0f);
        }
    }

    SelectObject(dcC, oC); SelectObject(dcM, oM);
    ICONINFO ii = {};
    ii.fIcon = TRUE; ii.hbmMask = bmM; ii.hbmColor = bmC;
    HICON ic = CreateIconIndirect(&ii);
    DeleteObject(bmC); DeleteObject(bmM);
    DeleteDC(dcC); DeleteDC(dcM);
    ReleaseDC(NULL, hs);
    return ic;
}

// =====================================================================
//  TEPSİ
// =====================================================================
static std::wstring BuildTrayTooltip() {
    if (isAlarmRinging) {
        return Tr(S_ALARM_TIP_TITLE) + L"!";
    }
    if (isTimerActive && isAlarmActive) {
        return L"M.O.R.I.A. | " + Tr(S_TIPLEFT) + FormatShort(remainingSeconds) +
               L" | " + Tr(S_TIPALARM) + FormatShort(alarmRemainingSec);
    }
    if (isTimerActive) {
        return L"M.O.R.I.A. - " + Tr(S_TIPLEFT) + FormatShort(remainingSeconds);
    }
    if (isAlarmActive) {
        return L"M.O.R.I.A. - " + Tr(S_TIPALARM) + FormatShort(alarmRemainingSec);
    }
    return Tr(S_TIPREADY);
}

static void UpdateTray() {
    if (isTimerActive) nid.hIcon = hIconActive;
    else if (isAlarmActive || isAlarmRinging) nid.hIcon = hIconAlarm;
    else nid.hIcon = hIconIdle;
    std::wstring tip = BuildTrayTooltip();
    wcsncpy(nid.szTip, tip.c_str(), 127);
    nid.szTip[127] = 0;
    nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    Shell_NotifyIconW(NIM_MODIFY, &nid);
}

static void ShowTrayBalloon(const std::wstring& title, const std::wstring& msg) {
    nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP | NIF_INFO;
    wcsncpy(nid.szInfoTitle, title.c_str(), 63);
    nid.szInfoTitle[63] = 0;
    wcsncpy(nid.szInfo, msg.c_str(), 255);
    nid.szInfo[255] = 0;
    nid.dwInfoFlags = NIIF_INFO;
    Shell_NotifyIconW(NIM_MODIFY, &nid);
    nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
}

static void Refresh() {
    if (hMain && flyoutVisible) InvalidateRect(hMain, NULL, FALSE);
}

// =====================================================================
//  YERLEŞİM / ÖLÇEK / KONTROL GEOMETRİSİ
// =====================================================================
struct Placement { int x, y, offX, offY; };
struct RectF { float x, y, w, h; };

static int ClampI(int v, int lo, int hi) { if (hi < lo) return lo; return v < lo ? lo : (v > hi ? hi : v); }

static Placement ComputePlacement(int w, int h) {
    MONITORINFOEXW mi = {};
    GetAnchorMonitorEx(&mi);
    RECT mr = mi.rcMonitor, wa = mi.rcWork;
    int edge = 0;                                  // 0 alt, 1 üst, 2 sol, 3 sağ
    if (wa.bottom < mr.bottom) edge = 0;
    else if (wa.top > mr.top) edge = 1;
    else if (wa.left > mr.left) edge = 2;
    else if (wa.right < mr.right) edge = 3;
    const int mg = 12;
    Placement p = {};
    switch (edge) {
        case 0: p.x = ClampI(anchorPt.x - w / 2, wa.left + mg, wa.right - w - mg); p.y = wa.bottom - h - mg; p.offY = 16; break;
        case 1: p.x = ClampI(anchorPt.x - w / 2, wa.left + mg, wa.right - w - mg); p.y = wa.top + mg; p.offY = -16; break;
        case 2: p.x = wa.left + mg; p.y = ClampI(anchorPt.y - h / 2, wa.top + mg, wa.bottom - h - mg); p.offX = -16; break;
        default: p.x = wa.right - w - mg; p.y = ClampI(anchorPt.y - h / 2, wa.top + mg, wa.bottom - h - mg); p.offX = 16; break;
    }
    return p;
}

static float ComputeScale() {
    MONITORINFOEXW mi = {};
    GetAnchorMonitorEx(&mi);
    RECT wa = mi.rcWork;
    float maxS = ((wa.bottom - wa.top) - 36.0f) / (float)H_EXP;
    float s = dpiScale;
    if (s > maxS) s = maxS;
    if (s < 0.6f) s = 0.6f;
    return s;
}

static float DrawerProgress() {
    return MoriaUI::ClampF((currentBaseH - (float)H_COL) / (float)(H_EXP - H_COL), 0.0f, 1.0f);
}

static RectF GetCtrlRect(int ctrlId, float drawerSlidePx = 0.0f) {
    switch (ctrlId) {
        case CTRL_MODE_SLEEP:   return { PXF(102.0f), PXF((float)Y_MODE),   PXF(78.0f),  PXF(22.0f) };
        case CTRL_MODE_ALARM:   return { PXF(180.0f), PXF((float)Y_MODE),   PXF(78.0f),  PXF(22.0f) };
        case CTRL_ACTION:
            if (currentMode == MODE_SLEEP && isTimerActive)
                return { PXF(70.0f), PXF((float)Y_ACTION), PXF(144.0f), PXF(46.0f) };
            return { PXF(70.0f),  PXF((float)Y_ACTION), PXF(220.0f), PXF(46.0f) };
        case CTRL_SLEEP_EXTEND: return { PXF(220.0f), PXF((float)Y_ACTION), PXF(70.0f),  PXF(46.0f) };
        case CTRL_RING_DISMISS: return { PXF(70.0f),  PXF((float)Y_ACTION), PXF(132.0f), PXF(46.0f) };
        case CTRL_RING_SNOOZE:  return { PXF(208.0f), PXF((float)Y_ACTION), PXF(82.0f),  PXF(46.0f) };
        case CTRL_SETTINGS:     return { PXF(118.0f), PXF((float)Y_SETBTN), PXF(124.0f), PXF(25.0f) };

        // Ayarlar 4 Alt Sekme (Genel | Güç | Ses | Ekran — 220 / 4 = 55px)
        case CTRL_STAB0:        return { PXF(70.0f),  PXF((float)Y_STAB) + drawerSlidePx, PXF(55.0f), PXF(22.0f) };
        case CTRL_STAB1:        return { PXF(125.0f), PXF((float)Y_STAB) + drawerSlidePx, PXF(55.0f), PXF(22.0f) };
        case CTRL_STAB2:        return { PXF(180.0f), PXF((float)Y_STAB) + drawerSlidePx, PXF(55.0f), PXF(22.0f) };
        case CTRL_STAB3:        return { PXF(235.0f), PXF((float)Y_STAB) + drawerSlidePx, PXF(55.0f), PXF(22.0f) };

        // Sekme 0: Genel (Dil, Başlangıç, Küresel Kısayol, Opaklık)
        case CTRL_LANG:         return { PXF(70.0f),  PXF((float)Y_SET_R1) + drawerSlidePx, PXF(220.0f), PXF(26.0f) };
        case CTRL_STARTUP:      return { PXF(70.0f),  PXF((float)Y_SET_R2) + drawerSlidePx, PXF(220.0f), PXF(26.0f) };
        case CTRL_HOTKEY:       return { PXF(70.0f),  PXF((float)Y_SET_R3) + drawerSlidePx, PXF(220.0f), PXF(26.0f) };
        case CTRL_SLIDER:       return { PXF(74.0f),  PXF((float)Y_OPSLIDER - 13.0f) + drawerSlidePx, PXF(212.0f), PXF(26.0f) };

        // Sekme 1: Güç (4 Güç Eylemi, Ses Sönümü, Medya Duraklatma, Alarm Sesi, 3 Alarm Melodisi)
        case CTRL_PWR0:         return { PXF(70.0f),  PXF((float)Y_SET_R1 + 1.0f) + drawerSlidePx, PXF(55.0f), PXF(24.0f) };
        case CTRL_PWR1:         return { PXF(125.0f), PXF((float)Y_SET_R1 + 1.0f) + drawerSlidePx, PXF(55.0f), PXF(24.0f) };
        case CTRL_PWR2:         return { PXF(180.0f), PXF((float)Y_SET_R1 + 1.0f) + drawerSlidePx, PXF(55.0f), PXF(24.0f) };
        case CTRL_PWR3:         return { PXF(235.0f), PXF((float)Y_SET_R1 + 1.0f) + drawerSlidePx, PXF(55.0f), PXF(24.0f) };
        case CTRL_FADEOUT:      return { PXF(70.0f),  PXF((float)Y_SET_R2) + drawerSlidePx, PXF(220.0f), PXF(26.0f) };
        case CTRL_MEDIAPAUSE:   return { PXF(70.0f),  PXF((float)Y_SET_R3) + drawerSlidePx, PXF(220.0f), PXF(26.0f) };
        case CTRL_ALARM_VOL_SLIDER: return { PXF(148.0f), PXF((float)Y_SET_R4) + drawerSlidePx, PXF(134.0f), PXF(26.0f) };
        case CTRL_MELODY0:      return { PXF(70.0f),  PXF((float)Y_SET_R5 + 1.0f) + drawerSlidePx, PXF(73.3f), PXF(24.0f) };
        case CTRL_MELODY1:      return { PXF(143.3f), PXF((float)Y_SET_R5 + 1.0f) + drawerSlidePx, PXF(73.3f), PXF(24.0f) };
        case CTRL_MELODY2:      return { PXF(216.6f), PXF((float)Y_SET_R5 + 1.0f) + drawerSlidePx, PXF(73.4f), PXF(24.0f) };

        // Sekme 2: Ses (Şömine, Yağmur, 3 Yağmur Modu, 3 Hızlı Sahne, Önizleme)
        case CTRL_FIRE_SLIDER:  return { PXF(136.0f), PXF((float)Y_SET_R1) + drawerSlidePx, PXF(100.0f), PXF(26.0f) };
        case CTRL_FIRE_TOGGLE:  return { PXF(70.0f),  PXF((float)Y_SET_R1) + drawerSlidePx, PXF(220.0f), PXF(26.0f) };
        case CTRL_RAIN_SLIDER:  return { PXF(136.0f), PXF((float)Y_SET_R2) + drawerSlidePx, PXF(100.0f), PXF(26.0f) };
        case CTRL_RAIN_TOGGLE:  return { PXF(70.0f),  PXF((float)Y_SET_R2) + drawerSlidePx, PXF(220.0f), PXF(26.0f) };
        case CTRL_RAIN_M0:      return { PXF(70.0f),  PXF((float)Y_SET_R3 + 1.0f) + drawerSlidePx, PXF(73.3f), PXF(24.0f) };
        case CTRL_RAIN_M1:      return { PXF(143.3f), PXF((float)Y_SET_R3 + 1.0f) + drawerSlidePx, PXF(73.3f), PXF(24.0f) };
        case CTRL_RAIN_M2:      return { PXF(216.6f), PXF((float)Y_SET_R3 + 1.0f) + drawerSlidePx, PXF(73.4f), PXF(24.0f) };
        case CTRL_SCENE0:       return { PXF(70.0f),  PXF((float)Y_SET_R4 + 1.0f) + drawerSlidePx, PXF(70.0f), PXF(24.0f) };
        case CTRL_SCENE1:       return { PXF(145.0f), PXF((float)Y_SET_R4 + 1.0f) + drawerSlidePx, PXF(70.0f), PXF(24.0f) };
        case CTRL_SCENE2:       return { PXF(220.0f), PXF((float)Y_SET_R4 + 1.0f) + drawerSlidePx, PXF(70.0f), PXF(24.0f) };
        case CTRL_AUDIO_PREVIEW:return { PXF(70.0f),  PXF((float)Y_SET_R5) + drawerSlidePx, PXF(220.0f), PXF(26.0f) };

        // Sekme 3: Ekran (Tam Ekran Uyku, Diğer Ekranları Karart, Tema, Görsel Seç, Önizle)
        case CTRL_FS_TOGGLE:    return { PXF(70.0f),  PXF((float)Y_SET_R1) + drawerSlidePx, PXF(220.0f), PXF(26.0f) };
        case CTRL_FS_MULTIMON:  return { PXF(70.0f),  PXF((float)Y_SET_R2) + drawerSlidePx, PXF(220.0f), PXF(26.0f) };
        case CTRL_FS_THEME0:    return { PXF(70.0f),  PXF((float)Y_SET_R3 + 1.0f) + drawerSlidePx, PXF(110.0f), PXF(24.0f) };
        case CTRL_FS_THEME1:    return { PXF(180.0f), PXF((float)Y_SET_R3 + 1.0f) + drawerSlidePx, PXF(110.0f), PXF(24.0f) };
        case CTRL_FS_BROWSE:    return { PXF(70.0f),  PXF((float)Y_SET_R4) + drawerSlidePx, PXF(220.0f), PXF(26.0f) };
        case CTRL_FS_PREVIEW:   return { PXF(70.0f),  PXF((float)Y_SET_R5) + drawerSlidePx, PXF(220.0f), PXF(26.0f) };

        case CTRL_INPUT:        return { PXF(132.0f), PXF((float)Y_EDIT - 3.0f), PXF(96.0f), PXF(30.0f) };
        default:
            if (ctrlId >= CTRL_CHIP0 && ctrlId <= CTRL_CHIP4) {
                int i = ctrlId - CTRL_CHIP0;
                return { PXF(72.0f + i * 44.0f), PXF((float)Y_CHIPS + 2.0f), PXF(40.0f), PXF(22.0f) };
            }
            return { 0, 0, 0, 0 };
    }
}

static bool PtInRectF(const RectF& r, float x, float y, float pad = 0.0f) {
    return (x >= r.x - pad && x <= r.x + r.w + pad && y >= r.y - pad && y <= r.y + r.h + pad);
}

static inline bool IsSliderCtrl(int id) {
    return (id == CTRL_SLIDER || id == CTRL_FIRE_SLIDER ||
            id == CTRL_RAIN_SLIDER || id == CTRL_ALARM_VOL_SLIDER);
}

static inline bool IsInstantSegmentCtrl(int id) {
    return (id == CTRL_MODE_SLEEP || id == CTRL_MODE_ALARM ||
            (id >= CTRL_STAB0 && id <= CTRL_STAB3) ||
            (id >= CTRL_PWR0 && id <= CTRL_PWR3) ||
            (id >= CTRL_MELODY0 && id <= CTRL_MELODY2) ||
            (id >= CTRL_RAIN_M0 && id <= CTRL_RAIN_M2) ||
            id == CTRL_FS_THEME0 || id == CTRL_FS_THEME1);
}

static inline bool IsClickableButtonCtrl(int id) {
    return ((id >= CTRL_ACTION && id <= CTRL_SCENE2) ||
            id == CTRL_FIRE_TOGGLE || id == CTRL_RAIN_TOGGLE);
}

static inline bool IsDrawerCtrl(int id) {
    return (id == CTRL_LANG || id == CTRL_STARTUP || id == CTRL_HOTKEY ||
            (id >= CTRL_FADEOUT && id <= CTRL_SCENE2) ||
            (id >= CTRL_STAB0 && id <= CTRL_SLIDER));
}

static inline float DrawerRowSlideFactor(int id) {
    switch (id) {
        case CTRL_STARTUP:
        case CTRL_FADEOUT:
        case CTRL_RAIN_SLIDER:
        case CTRL_RAIN_TOGGLE:
        case CTRL_FS_MULTIMON: return 1.08f;

        case CTRL_HOTKEY:
        case CTRL_MEDIAPAUSE:
        case CTRL_RAIN_M0:
        case CTRL_RAIN_M1:
        case CTRL_RAIN_M2:
        case CTRL_FS_THEME0:
        case CTRL_FS_THEME1: return 1.14f;

        case CTRL_ALARM_VOL_SLIDER:
        case CTRL_SCENE0:
        case CTRL_SCENE1:
        case CTRL_SCENE2:
        case CTRL_FS_BROWSE: return 1.20f;

        case CTRL_SLIDER:
        case CTRL_MELODY0:
        case CTRL_MELODY1:
        case CTRL_MELODY2:
        case CTRL_AUDIO_PREVIEW:
        case CTRL_FS_PREVIEW: return 1.25f;

        default: return IsDrawerCtrl(id) ? 1.0f : 0.0f;
    }
}

static int HitTestControl(int x, int y) {
    if (!flyoutVisible) return CTRL_NONE;
    float fx = (float)x, fy = (float)y;
    if (fy > PXF(currentBaseH)) return CTRL_NONE;

    if (PtInRectF(GetCtrlRect(CTRL_MODE_SLEEP), fx, fy)) return CTRL_MODE_SLEEP;
    if (PtInRectF(GetCtrlRect(CTRL_MODE_ALARM), fx, fy)) return CTRL_MODE_ALARM;

    if (currentMode == MODE_ALARM && isAlarmRinging) {
        if (PtInRectF(GetCtrlRect(CTRL_RING_DISMISS), fx, fy)) return CTRL_RING_DISMISS;
        if (PtInRectF(GetCtrlRect(CTRL_RING_SNOOZE), fx, fy))  return CTRL_RING_SNOOZE;
    } else if (currentMode == MODE_SLEEP && isTimerActive) {
        if (PtInRectF(GetCtrlRect(CTRL_ACTION), fx, fy))       return CTRL_ACTION;
        if (PtInRectF(GetCtrlRect(CTRL_SLEEP_EXTEND), fx, fy)) return CTRL_SLEEP_EXTEND;
    } else {
        if (PtInRectF(GetCtrlRect(CTRL_ACTION), fx, fy)) return CTRL_ACTION;
    }
    if (PtInRectF(GetCtrlRect(CTRL_SETTINGS), fx, fy)) return CTRL_SETTINGS;

    if (!IsCurrentModeLocked()) {
        for (int i = 0; i < 5; i++) {
            if (PtInRectF(GetCtrlRect(CTRL_CHIP0 + i), fx, fy)) return CTRL_CHIP0 + i;
        }
    }

    float dp = DrawerProgress();
    if (showSettings && dp > 0.65f) {
        float drawerAlpha = MoriaUI::ClampF((dp - 0.12f) / 0.88f, 0.0f, 1.0f);
        float drawerSlide = (1.0f - drawerAlpha) * (-8.0f * g_s);
        auto hitD = [&](int cid) -> bool {
            return PtInRectF(GetCtrlRect(cid, drawerSlide * DrawerRowSlideFactor(cid)), fx, fy);
        };
        for (int t = 0; t < 4; t++) {
            if (hitD(CTRL_STAB0 + t)) return CTRL_STAB0 + t;
        }

        if (settingsTab == STAB_GENERAL) {
            if (hitD(CTRL_LANG))    return CTRL_LANG;
            if (hitD(CTRL_STARTUP)) return CTRL_STARTUP;
            if (hitD(CTRL_HOTKEY))  return CTRL_HOTKEY;
            if (hitD(CTRL_SLIDER))  return CTRL_SLIDER;
        } else if (settingsTab == STAB_POWER) {
            for (int p = 0; p < 4; p++) if (hitD(CTRL_PWR0 + p)) return CTRL_PWR0 + p;
            if (hitD(CTRL_FADEOUT))          return CTRL_FADEOUT;
            if (hitD(CTRL_MEDIAPAUSE))       return CTRL_MEDIAPAUSE;
            if (hitD(CTRL_ALARM_VOL_SLIDER)) return CTRL_ALARM_VOL_SLIDER;
            for (int m = 0; m < 3; m++) if (hitD(CTRL_MELODY0 + m)) return CTRL_MELODY0 + m;
        } else if (settingsTab == STAB_SOUND) {
            if (hitD(CTRL_FIRE_SLIDER)) return CTRL_FIRE_SLIDER;
            if (hitD(CTRL_FIRE_TOGGLE)) return CTRL_FIRE_TOGGLE;
            if (hitD(CTRL_RAIN_SLIDER)) return CTRL_RAIN_SLIDER;
            if (hitD(CTRL_RAIN_TOGGLE)) return CTRL_RAIN_TOGGLE;
            for (int m = 0; m < 3; m++) if (hitD(CTRL_RAIN_M0 + m)) return CTRL_RAIN_M0 + m;
            for (int c = 0; c < 3; c++) if (hitD(CTRL_SCENE0 + c))  return CTRL_SCENE0 + c;
            if (hitD(CTRL_AUDIO_PREVIEW)) return CTRL_AUDIO_PREVIEW;
        } else if (settingsTab == STAB_SCREEN) {
            if (hitD(CTRL_FS_TOGGLE))   return CTRL_FS_TOGGLE;
            if (hitD(CTRL_FS_MULTIMON)) return CTRL_FS_MULTIMON;
            if (hitD(CTRL_FS_THEME0))   return CTRL_FS_THEME0;
            if (hitD(CTRL_FS_THEME1))   return CTRL_FS_THEME1;
            if (hitD(CTRL_FS_BROWSE))   return CTRL_FS_BROWSE;
            if (hitD(CTRL_FS_PREVIEW))  return CTRL_FS_PREVIEW;
        }
    }
    return CTRL_NONE;
}

static void ApplyLayeredAlpha(HWND hwnd) {
    BYTE a = MoriaUI::ClampB(((255.0f * (float)opacityVal) / 100.0f) * g_flyoutAlpha);
    SetLayeredWindowAttributes(hwnd, COLOR_CHROMA, a, LWA_ALPHA | LWA_COLORKEY);
}

static int TargetWindowHeightPx() {
    return PX((float)((showSettings || isExpandingAnim) ? H_EXP : H_COL));
}

static void UpdateWindowGeometry(HWND hwnd, bool reposition) {
    if (!hwnd) return;
    int wpx = PX((float)W_BASE), winH = TargetWindowHeightPx(), curDoorH = PX(currentBaseH);
    g_forceFullClear = true;
    if (reposition && flyoutVisible) {
        Placement pl = ComputePlacement(wpx, curDoorH);
        animTx = pl.x; animTy = pl.y;
        SetWindowPos(hwnd, HWND_TOPMOST, pl.x, pl.y, wpx, winH, SWP_NOACTIVATE | SWP_NOCOPYBITS);
    } else {
        SetWindowPos(hwnd, NULL, 0, 0, wpx, winH, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOCOPYBITS);
    }
    InvalidateRect(hwnd, NULL, FALSE);
}

static void UpdateLayout(HWND hwnd, bool reposition) {
    g_s = ComputeScale();
    float s = g_s;

    auto mk = [&](float h, int weight, const wchar_t* face) {
        return CreateFontW(-(int)(h * s + 0.5f), 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                           OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, VARIABLE_PITCH, face);
    };
    HFONT nTitle       = haveRingbearer ? mk(38.0f, FW_NORMAL, L"Ringbearer") : mk(32.0f, FW_BOLD, L"Georgia");
    HFONT nTime        = mk(41.0f, FW_LIGHT, L"Segoe UI Light");
    HFONT nTimeCompact = mk(34.0f, FW_LIGHT, L"Segoe UI Light");
    HFONT nMellon      = haveRingbearer ? mk(33.0f, FW_NORMAL, L"Ringbearer") : mk(29.0f, FW_BOLD, L"Georgia");
    HFONT nEdit        = mk(19.0f, FW_SEMIBOLD, L"Segoe UI");
    HFONT nMed         = mk(13.5f, FW_NORMAL, L"Georgia");
    HFONT nSmall       = mk(12.0f, FW_NORMAL, L"Georgia");
    HFONT nChip        = mk(11.0f, FW_SEMIBOLD, L"Segoe UI");
    HFONT nBadge       = mk(10.0f, FW_BOLD, L"Segoe UI");

    // Alt başlıklar ağaç dalları arasına (x=82..278, 192px) taşmadan tam sığsın
    HFONT nSub = NULL;
    {
        HDC dcTmp = GetDC(NULL);
        int maxSubW = PX(192.0f);
        float subSz = 9.5f;
        for (int tries = 0; tries < 6; tries++) {
            if (nSub) DeleteObject(nSub);
            nSub = mk(subSz, FW_NORMAL, L"Georgia");
            HGDIOBJ oldF = SelectObject(dcTmp, nSub);
            const wchar_t* cands[4] = { STR[S_SUB][0], STR[S_SUB][1], STR[S_SUB_ALARM][0], STR[S_SUB_ALARM][1] };
            int maxW = 0;
            for (int c = 0; c < 4; c++) {
                SIZE sz = {};
                GetTextExtentPoint32W(dcTmp, cands[c], (int)wcslen(cands[c]), &sz);
                if (sz.cx > maxW) maxW = sz.cx;
            }
            SelectObject(dcTmp, oldF);
            if (maxW <= maxSubW || subSz <= 7.0f) break;
            subSz -= 0.5f;
        }
        ReleaseDC(NULL, dcTmp);
    }

    SendMessageW(hInput, WM_SETFONT, (WPARAM)nEdit, TRUE);
    if (hFontTitle)       DeleteObject(hFontTitle);
    if (hFontSub)         DeleteObject(hFontSub);
    if (hFontTime)        DeleteObject(hFontTime);
    if (hFontTimeCompact) DeleteObject(hFontTimeCompact);
    if (hFontMellon)      DeleteObject(hFontMellon);
    if (hFontEdit)        DeleteObject(hFontEdit);
    if (hFontMed)         DeleteObject(hFontMed);
    if (hFontSmall)       DeleteObject(hFontSmall);
    if (hFontChip)        DeleteObject(hFontChip);
    if (hFontBadge)       DeleteObject(hFontBadge);

    hFontTitle = nTitle;
    hFontSub = nSub;
    hFontTime = nTime;
    hFontTimeCompact = nTimeCompact;
    hFontMellon = nMellon;
    hFontEdit = nEdit;
    hFontMed = nMed;
    hFontSmall = nSmall;
    hFontChip = nChip;
    hFontBadge = nBadge;

    // Yerel EDIT kontrolü, pahlı Elf madalyonunun düz orta alanına kusursuz oturur
    MoveWindow(hInput, PX(144.0f), PX((float)Y_EDIT), PX(72.0f), PX(24.0f), TRUE);

    UpdateWindowGeometry(hwnd, reposition);
}

// =====================================================================
//  PROTOKOL İŞLEMLERİ (Uyku + Alarm — Ön Bildirimler)
// =====================================================================
static void HideFlyoutImmediate();
static void StartHideFlyout();
static void ShowFlyout(bool atCursor);
static void ExecuteControlAction(HWND hwnd, int ctrlId);

static void SetEditTextSafe(const std::wstring& txt) {
    if (!hInput) return;
    g_updatingEditText = true;
    SetWindowTextW(hInput, txt.c_str());
    g_updatingEditText = false;
}

static void SyncInputForCurrentMode() {
    if (!hInput) return;
    if (currentMode == MODE_ALARM) {
        SetEditTextSafe(alarmInputBuf);
        SendMessageW(hInput, EM_SETREADONLY, (isAlarmActive || isAlarmRinging) ? TRUE : FALSE, 0);
    } else {
        SetEditTextSafe(sleepInputBuf);
        SendMessageW(hInput, EM_SETREADONLY, isTimerActive ? TRUE : FALSE, 0);
    }
}

static void EnsureTimerRunning() {
    if (!hMain) return;
    if (isTimerActive || isAlarmActive) SetTimer(hMain, ID_TIMER, 500, NULL);
    else KillTimer(hMain, ID_TIMER);
}

static void SwitchMode(int newMode) {
    if (newMode != MODE_SLEEP && newMode != MODE_ALARM) return;
    if (newMode == currentMode) return;
    if (hInput) {
        wchar_t buf[32] = {};
        GetWindowTextW(hInput, buf, 32);
        if (currentMode == MODE_ALARM) alarmInputBuf = buf;
        else sleepInputBuf = buf;
    }
    currentMode = newMode;
    g_chipSelInit = false;
    SyncInputForCurrentMode();
    UpdateStatusText();
    if (!IsCurrentModeLocked() && flyoutVisible) {
        g_focusedCtrl = CTRL_INPUT;
        SetFocus(hInput);
        SendMessageW(hInput, EM_SETSEL, 0, -1);
    } else if (flyoutVisible) {
        if (g_focusedCtrl == CTRL_INPUT || (g_focusedCtrl >= CTRL_CHIP0 && g_focusedCtrl <= CTRL_CHIP4)) {
            g_focusedCtrl = CTRL_NONE;
        }
        SetFocus(hMain);
    }
    Refresh();
}

static void StartProtocol(int minutes) {
    if (minutes <= 0) minutes = 60;
    if (minutes > MAX_MINUTES) minutes = MAX_MINUTES;

    EnqueueShutdown(L"-a");
    remainingSeconds = minutes * 60;
    totalSeconds = remainingSeconds;
    warnedOneMinute = (remainingSeconds <= 60);
    g_mediaPausedThisRun = false;
    if (powerAction == PWR_SHUTDOWN) {
        EnqueueShutdown(L"-s -t " + std::to_wstring(remainingSeconds));
    }

    endTime = time(NULL) + remainingSeconds;
    isTimerActive = true;
    audioTimerMuted = false;
    currentStatus = 1;
    lastMinutes = minutes;
    sleepInputBuf = std::to_wstring(minutes);
    rippleStartMs = NowMs();
    if (currentMode == MODE_SLEEP) g_displayProgress = 0.0f;
    EnsureTimerRunning();
    SavePending(true);
    SaveSettings();
    if (currentMode == MODE_SLEEP) {
        SetEditTextSafe(sleepInputBuf);
        SendMessageW(hInput, EM_SETREADONLY, TRUE, 0);
        if (g_focusedCtrl == CTRL_INPUT || (g_focusedCtrl >= CTRL_CHIP0 && g_focusedCtrl <= CTRL_CHIP4)) {
            g_focusedCtrl = CTRL_NONE;
            SetFocus(hMain);
        }
    }
    UpdateStatusText();
    UpdateTray();
    SyncAudioEngine();
    Refresh();

    if (fullscreenSleepEnabled) {
        // Önce tam ekran sığınağını gösterip odakla (ön plan kilidini kaybetmemek için flyout ardından gizlenir)
        g_fsOpenedPreviewAudio = false;
        g_sanctuary.Open(anchorPt, false);
        HideFlyoutImmediate();
    }
}

static void ExtendProtocol(int addMinutes = 15) {
    if (!isTimerActive || addMinutes <= 0) return;
    int addSec = addMinutes * 60;
    int maxSec = MAX_MINUTES * 60;
    if (remainingSeconds >= maxSec) return;
    if (addSec > maxSec - remainingSeconds) addSec = maxSec - remainingSeconds;

    endTime += addSec;
    remainingSeconds += addSec;
    totalSeconds += addSec;
    if (remainingSeconds > 60) warnedOneMinute = false;
    g_mediaPausedThisRun = false;
    if (powerAction == PWR_SHUTDOWN) {
        EnqueueShutdown(L"-a");
        EnqueueShutdown(L"-s -t " + std::to_wstring(remainingSeconds));
    }
    rippleStartMs = NowMs();
    SavePending(true);
    UpdateStatusText();
    UpdateTray();
    SyncAudioEngine();
    Refresh();
}

static void ExecuteSleepExpiry() {
    isTimerActive = false;
    audioPreviewOn = false;
    audioTimerMuted = false;
    remainingSeconds = 0;
    currentStatus = 4;
    SavePending(false);
    if (mediaPauseEnabled && !g_mediaPausedThisRun) {
        g_mediaPausedThisRun = true;
        SendMediaPlayPause();
    }
    if (currentMode == MODE_SLEEP) {
        SendMessageW(hInput, EM_SETREADONLY, FALSE, 0);
        if (g_focusedCtrl == CTRL_SLEEP_EXTEND) g_focusedCtrl = CTRL_ACTION;
        UpdateStatusText();
    }
    if (powerAction != PWR_SHUTDOWN) {
        if (g_sanctuary.IsVisible()) g_sanctuary.HideImmediate();
        if (flyoutVisible) HideFlyoutImmediate();
    }
    SyncAudioEngine();
    Refresh();

    if (powerAction == PWR_SLEEP) {
        InvokePowerSuspend(false);
    } else if (powerAction == PWR_HIBERNATE) {
        InvokePowerSuspend(true);
    } else if (powerAction == PWR_SCREEN_OFF) {
        TurnOffMonitors();
    }
}

static void ApplySoundScene(int sceneIdx) {
    if (sceneIdx == 0) {
        // Gece Yolu: Araç içi yağmur %75, şömine kapalı
        audioFireEnabled = false;
        audioRainEnabled = true;
        audioRainMode = MoriaAudio::RAIN_CAR;
        audioRainVol = 75;
    } else if (sceneIdx == 1) {
        // Moria Ocağı: Şömine %72, hafif yağmur %25
        audioFireEnabled = true;
        audioFireVol = 72;
        audioRainEnabled = true;
        audioRainMode = MoriaAudio::RAIN_LIGHT;
        audioRainVol = 25;
    } else {
        // Fırtına: Şömine %55, fırtına %68
        audioFireEnabled = true;
        audioFireVol = 55;
        audioRainEnabled = true;
        audioRainMode = MoriaAudio::RAIN_STORM;
        audioRainVol = 68;
    }
    audioTimerMuted = false;
    SaveSettings();
    SyncAudioEngine();
}

static int DetectActiveSoundScene() {
    if (!audioFireEnabled && audioRainEnabled && audioRainMode == MoriaAudio::RAIN_CAR && abs(audioRainVol - 75) <= 3)
        return 0;
    if (audioFireEnabled && audioRainEnabled && audioRainMode == MoriaAudio::RAIN_LIGHT &&
        abs(audioFireVol - 72) <= 3 && abs(audioRainVol - 25) <= 3)
        return 1;
    if (audioFireEnabled && audioRainEnabled && audioRainMode == MoriaAudio::RAIN_STORM &&
        abs(audioFireVol - 55) <= 3 && abs(audioRainVol - 68) <= 3)
        return 2;
    return -1;
}

static void CancelProtocol() {
    EnqueueShutdown(L"-a");
    KillTimer(hMain, ID_AUTOHIDE);
    isTimerActive = false;
    audioPreviewOn = false;
    audioTimerMuted = false;
    currentStatus = 3;
    rippleStartMs = NowMs();
    EnsureTimerRunning();
    SavePending(false);
    if (currentMode == MODE_SLEEP) {
        SendMessageW(hInput, EM_SETREADONLY, FALSE, 0);
        if (g_focusedCtrl == CTRL_SLEEP_EXTEND) g_focusedCtrl = CTRL_ACTION;
    }
    if (g_sanctuary.IsVisible()) g_sanctuary.CloseSmooth();
    UpdateStatusText();
    UpdateTray();
    SyncAudioEngine();
    Refresh();
}

static void StopMellon() {
    EnqueueShutdown(L"-a");
    KillTimer(hMain, ID_AUTOHIDE);
    isTimerActive = false;
    audioPreviewOn = false;
    audioTimerMuted = false;
    currentStatus = 2;
    rippleStartMs = NowMs();
    EnsureTimerRunning();
    SavePending(false);
    sleepInputBuf = std::to_wstring(lastMinutes);
    if (currentMode == MODE_SLEEP) {
        SendMessageW(hInput, EM_SETREADONLY, FALSE, 0);
        SetEditTextSafe(sleepInputBuf);
        if (g_focusedCtrl == CTRL_SLEEP_EXTEND) g_focusedCtrl = CTRL_ACTION;
    }
    if (g_sanctuary.IsVisible()) g_sanctuary.CloseSmooth();
    UpdateStatusText();
    UpdateTray();
    SyncAudioEngine();
    Refresh();
}

static void StartAlarmSeconds(int sec, const std::wstring& displayLabel, int saveMinIfPreset) {
    if (sec < 1) sec = 60;
    if (sec > MAX_MINUTES * 60) sec = MAX_MINUTES * 60;
    KillTimer(hMain, ID_ALARM_CHIME);
    isAlarmRinging = false;
    isAlarmActive = true;
    alarmRemainingSec = sec;
    alarmTotalSec = sec;
    alarmEndTime = time(NULL) + sec;
    alarmStatus = 1;
    if (saveMinIfPreset > 0) {
        lastAlarmMinutes = saveMinIfPreset;
        SaveSettings();
    }
    alarmInputBuf = displayLabel;
    rippleStartMs = NowMs();
    if (currentMode == MODE_ALARM) {
        g_displayProgress = 0.0f;
        SetEditTextSafe(alarmInputBuf);
        SendMessageW(hInput, EM_SETREADONLY, TRUE, 0);
        if (g_focusedCtrl == CTRL_INPUT || (g_focusedCtrl >= CTRL_CHIP0 && g_focusedCtrl <= CTRL_CHIP4)) {
            g_focusedCtrl = CTRL_NONE;
            SetFocus(hMain);
        }
    }
    EnsureTimerRunning();
    UpdateStatusText();
    UpdateTray();
    SyncAudioEngine();
    Refresh();
}

static void CancelAlarm() {
    KillTimer(hMain, ID_ALARM_CHIME);
    isAlarmActive = false;
    isAlarmRinging = false;
    alarmRemainingSec = 0;
    alarmStatus = 3;
    rippleStartMs = NowMs();
    EnsureTimerRunning();
    if (currentMode == MODE_ALARM) {
        SendMessageW(hInput, EM_SETREADONLY, FALSE, 0);
    }
    UpdateStatusText();
    UpdateTray();
    SyncAudioEngine();
    Refresh();
}

static void DismissAlarm() {
    KillTimer(hMain, ID_ALARM_CHIME);
    isAlarmRinging = false;
    isAlarmActive = false;
    alarmRemainingSec = 0;
    alarmStatus = 0;
    rippleStartMs = NowMs();
    EnsureTimerRunning();
    if (currentMode == MODE_ALARM) {
        SendMessageW(hInput, EM_SETREADONLY, FALSE, 0);
    }
    UpdateStatusText();
    UpdateTray();
    SyncAudioEngine();
    Refresh();
}

static void SnoozeAlarm(int minutes = 5) {
    StartAlarmSeconds(minutes * 60, std::to_wstring(minutes), -1);
}

static void TriggerAlarmRing() {
    isAlarmActive = false;
    isAlarmRinging = true;
    alarmRemainingSec = 0;
    alarmStatus = 2;
    g_alarmRingStartTick = GetTickCount64();
    rippleStartMs = NowMs();
    EnsureTimerRunning();

    // Gerçekçi sentezlenmiş Mithril Çan / Elf Arpi melodisini başlat!
    SyncAudioEngine();

    if (currentMode != MODE_ALARM) {
        if (hInput) {
            wchar_t buf[32] = {};
            GetWindowTextW(hInput, buf, 32);
            sleepInputBuf = buf;
        }
        currentMode = MODE_ALARM;
        g_chipSelInit = false;
        SyncInputForCurrentMode();
    }
    UpdateStatusText();
    UpdateTray();
    ShowTrayBalloon(Tr(S_ALARM_TIP_TITLE), Tr(S_ALARM_TIP_MSG));
    if (!g_sanctuary.IsVisible() && !flyoutVisible) ShowFlyout(false);
    else Refresh();
}

static bool g_inFileDialog = false;

static void BrowseCustomFullscreenImage() {
    wchar_t path[MAX_PATH] = {};
    if (!fullscreenCustomImgPath.empty() &&
        GetFileAttributesW(fullscreenCustomImgPath.c_str()) != INVALID_FILE_ATTRIBUTES) {
        wcsncpy(path, fullscreenCustomImgPath.c_str(), MAX_PATH - 1);
    }
    OPENFILENAMEW ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hMain;
    ofn.lpstrFilter = L"Images (*.png;*.jpg;*.jpeg;*.bmp)\0*.png;*.jpg;*.jpeg;*.bmp\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = path;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    g_inFileDialog = true;
    KillTimer(hMain, ID_AUTOHIDE);
    BOOL ok = GetOpenFileNameW(&ofn);
    g_inFileDialog = false;
    if (ok && path[0] != 0) {
        fullscreenCustomImgPath = path;
        fullscreenUseCustomImg = true;
        g_sanctuary.InvalidateBgCache();
        SaveSettings();
    }
    if (!flyoutVisible) {
        ShowFlyout(false);
    } else {
        SetForegroundWindow(hMain);
        SetFocus(hMain);
        Refresh();
    }
}

// =====================================================================
//  PANELİ GÖSTER / GİZLE (Tek Birleşik Animasyon Döngüsüyle)
// =====================================================================
static void ShowFlyout(bool atCursor) {
    g_trayMenu.Hide();
    // Eğer Tam Ekran Sığınağı açıkken tepsiden panel çağrıldıysa Z-order çakışmasını önle
    if (g_sanctuary.IsVisible()) g_sanctuary.HideImmediate();
    if (atCursor) {
        GetCursorPos(&anchorPt);
    } else {
        POINT z = { 0, 0 };
        MONITORINFO mi = {};
        mi.cbSize = sizeof(mi);
        GetMonitorInfoW(MonitorFromPoint(z, MONITOR_DEFAULTTOPRIMARY), &mi);
        anchorPt.x = mi.rcWork.right - 1;
        anchorPt.y = mi.rcWork.bottom - 1;
    }

    // Per-Monitor DPI v2: hedef monitörün DPI değeri değiştiyse önbellekleri yenile
    {
        HMONITOR hTargetMon = MonitorFromPoint(anchorPt, MONITOR_DEFAULTTONEAREST);
        float newDpi = QueryMonitorDpiScale(hTargetMon, hMain);
        if (fabsf(newDpi - dpiScale) > 0.01f) {
            dpiScale = newDpi;
            FreeArtCache();
            FreeBackBuffer();
            FreeClipCache();
            FreeTitleClipCache();
        }
    }

    KillTimer(hMain, ID_AUTOHIDE);
    isExpandingAnim = false;
    currentBaseH = (float)(showSettings ? H_EXP : H_COL);
    g_chevronAngle = showSettings ? 180.0f : 0.0f;
    g_modeBlend = (currentMode == MODE_ALARM) ? 1.0f : 0.0f;
    bool curActive = (currentMode == MODE_ALARM) ? isAlarmActive : isTimerActive;
    g_activeBlend = curActive ? 1.0f : 0.0f;
    UpdateLayout(hMain, false);

    int wpx = PX((float)W_BASE), winH = TargetWindowHeightPx(), curDoorH = PX(currentBaseH);
    Placement pl = ComputePlacement(wpx, curDoorH);
    animTx = pl.x; animTy = pl.y; animOffX = pl.offX; animOffY = pl.offY;

    flyoutVisible = true;
    g_forceFullClear = true;
    g_flyoutAnimMode = 1;
    g_flyoutAnimStartMs = NowMs();
    if (g_flyoutAlpha < 0.06f) g_flyoutAlpha = 0.06f; // İlk karede alpha=0 click-through olmasını engelle
    g_flyoutAnimFromA = g_flyoutAlpha;
    g_lastFrameMs = g_flyoutAnimStartMs;
    g_hoverCtrl = CTRL_NONE;
    g_pressedCtrl = CTRL_NONE;
    g_showFocusRing = false;

    SetHighResTimer(true);

    ApplyLayeredAlpha(hMain);
    SetWindowPos(hMain, HWND_TOPMOST, pl.x + (int)((1.0f - g_flyoutAlpha) * pl.offX),
                 pl.y + (int)((1.0f - g_flyoutAlpha) * pl.offY),
                 wpx, winH, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    SetForegroundWindow(hMain);
    if (!IsCurrentModeLocked()) {
        g_focusedCtrl = CTRL_INPUT;
        SetFocus(hInput);
        SendMessageW(hInput, EM_SETSEL, 0, -1);
    } else {
        g_focusedCtrl = CTRL_NONE;
        SetFocus(hMain);
    }
    SyncVSyncNeed();
    Refresh();
}

static void HideFlyoutImmediate() {
    if (!flyoutVisible && g_flyoutAnimMode == 0) return;
    flyoutVisible = false;
    g_flyoutAnimMode = 0;
    g_flyoutAlpha = 0.0f;
    isExpandingAnim = false;
    KillTimer(hMain, ID_AUTOHIDE);
    SyncVSyncNeed();
    if (g_dragSliderCtrl != CTRL_NONE || g_pressedCtrl != CTRL_NONE) {
        g_dragSliderCtrl = CTRL_NONE;
        g_pressedCtrl = CTRL_NONE;
        ReleaseCapture();
    }
    ShowWindow(hMain, SW_HIDE);
    g_hoverCtrl = CTRL_NONE;
    g_mouseTracked = false;
}

static void StartHideFlyout() {
    if (!flyoutVisible || g_flyoutAnimMode == 2) return;
    KillTimer(hMain, ID_AUTOHIDE);
    if (g_dragSliderCtrl != CTRL_NONE || g_pressedCtrl != CTRL_NONE) {
        g_dragSliderCtrl = CTRL_NONE;
        g_pressedCtrl = CTRL_NONE;
        ReleaseCapture();
    }
    g_flyoutAnimMode = 2;
    g_flyoutAnimStartMs = NowMs();
    g_flyoutAnimFromA = g_flyoutAlpha;
    g_hoverCtrl = CTRL_NONE;
}

static void ExitApp() {
    g_trayMenu.Hide();
    bool cancelOnExit = false;
    POINT pt = {};
    GetCursorPos(&pt);
    float dlgDpi = QueryMonitorDpiScale(MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST), hMain);

    if (isTimerActive) {
        g_sanctuary.HideImmediate();
        HideFlyoutImmediate();
        if (powerAction == PWR_SHUTDOWN) {
            MoriaDialog::Spec sp;
            sp.subtitle = isEnglish ? L"SLEEP PROTOCOL ACTIVE" : L"UYKU PROTOKOLÜ AKTİF";
            sp.message = isEnglish
                ? L"The sleep timer is still running.\nWhat should happen to the scheduled shutdown?"
                : L"Uyku zamanlayıcısı hâlâ çalışıyor.\nÇıkarken zamanlanmış kapatma ne olsun?";
            sp.themeAccent = COLOR_ITHILDIN;
            sp.isAlarmIcon = false;
            sp.haveRingbearer = haveRingbearer;
            sp.dpiScale = dlgDpi;
            sp.cancelResult = IDCANCEL;
            sp.buttons = {
                { IDYES,    isEnglish ? L"Cancel Shutdown & Exit" : L"Kapatmayı İptal Et ve Çık", COLOR_RED,      false, true  },
                { IDNO,     isEnglish ? L"Keep Timer, Just Exit"  : L"Zamanlayıcı Kalsın, Çık",   COLOR_ITHILDIN, true,  false },
                { IDCANCEL, isEnglish ? L"Stay"                   : L"Vazgeç",                    COLOR_MUTED,    false, false }
            };
            int r = MoriaDialog::ModalDialog::Show(GetModuleHandleW(NULL), hMain, sp);
            if (r == IDCANCEL) return;
            if (r == IDYES) {
                cancelOnExit = true;
                SavePending(false);
            }
        } else {
            MoriaDialog::Spec sp;
            sp.subtitle = isEnglish ? L"SLEEP TIMER ACTIVE" : L"UYKU SAYACI AKTİF";
            sp.message = isEnglish
                ? L"The sleep timer is still active.\nExiting now will cancel the scheduled action."
                : L"Uyku sayacı hâlâ aktif.\nUygulamadan çıkarsanız zamanlanan işlem gerçekleşmeyecektir.";
            sp.themeAccent = COLOR_ITHILDIN;
            sp.isAlarmIcon = false;
            sp.haveRingbearer = haveRingbearer;
            sp.dpiScale = dlgDpi;
            sp.cancelResult = IDNO;
            sp.buttons = {
                { IDYES, isEnglish ? L"Exit Anyway" : L"Yine de Çık", COLOR_RED,      false, true  },
                { IDNO,  isEnglish ? L"Stay"        : L"Vazgeç",      COLOR_ITHILDIN, true,  false }
            };
            int r = MoriaDialog::ModalDialog::Show(GetModuleHandleW(NULL), hMain, sp);
            if (r != IDYES) return;
            SavePending(false);
        }
    } else if (isAlarmActive) {
        g_sanctuary.HideImmediate();
        HideFlyoutImmediate();
        MoriaDialog::Spec sp;
        sp.subtitle = isEnglish ? L"ALARM PROTOCOL ACTIVE" : L"ALARM PROTOKOLÜ AKTİF";
        sp.message = isEnglish
            ? L"An alarm is still active.\nExiting now will cancel the alarm."
            : L"Aktif bir alarm kurulmuş.\nUygulamadan çıkarsanız alarm çalmayacaktır.";
        sp.themeAccent = COLOR_GOLD;
        sp.isAlarmIcon = true;
        sp.haveRingbearer = haveRingbearer;
        sp.dpiScale = dlgDpi;
        sp.cancelResult = IDNO;
        sp.buttons = {
            { IDYES, isEnglish ? L"Cancel Alarm & Exit" : L"Alarmı İptal Et & Çık", COLOR_RED,  false, true  },
            { IDNO,  isEnglish ? L"Stay"                : L"Vazgeç",                COLOR_GOLD, true,  false }
        };
        int r = MoriaDialog::ModalDialog::Show(GetModuleHandleW(NULL), hMain, sp);
        if (r != IDYES) return;
    }
    StopShutdownWorker(cancelOnExit);
    DestroyWindow(hMain);
}

static void ExecuteTrayMenuCommand(int cmd) {
    switch (cmd) {
        case IDM_OPEN: ShowFlyout(true); break;
        case IDM_OPEN_FS:
            GetCursorPos(&anchorPt);
            g_fsOpenedPreviewAudio = (!isTimerActive && !audioPreviewOn);
            g_sanctuary.Open(anchorPt, !isTimerActive);
            SyncAudioEngine();
            break;
        case IDM_Q30: StartProtocol(30); break;
        case IDM_Q60: StartProtocol(60); break;
        case IDM_Q90: StartProtocol(90); break;
        case IDM_EXTEND15: ExtendProtocol(15); break;
        case IDM_CANCEL: CancelProtocol(); break;
        case IDM_ALARM_CANCEL: CancelAlarm(); break;
        case IDM_ALARM_DISMISS: DismissAlarm(); break;
        case IDM_MUTE_AMBIENT:
            audioPreviewOn = false;
            if (isTimerActive) audioTimerMuted = true;
            SyncAudioEngine();
            break;
        case IDM_EXIT: ExitApp(); break;
    }
}

static void OnTrayMenuCommand(int cmd) {
    // Menü penceresinin kendi WndProc çağrısı tamamen bittikten sonra yürüt
    // (ExitApp -> DestroyWindow(hMain) -> g_trayMenu.Destroy() re-entrancy'sini önler)
    if (hMain && IsWindow(hMain)) {
        PostMessageW(hMain, WM_APP_TRAY_CMD, (WPARAM)cmd, 0);
    }
}

static void ShowTrayMenu() {
    HideFlyoutImmediate();
    using namespace MoriaTrayMenu;
    std::vector<MenuItem> items;
    auto addSep = [&]() { MenuItem sep; sep.id = 0; items.push_back(sep); };
    auto addItem = [&](int id, const std::wstring& txt, IconKind ic, COLORREF acc = COLOR_ITHILDIN,
                       bool danger = false, bool hi = false) {
        MenuItem it;
        it.id = id; it.text = txt; it.icon = ic; it.accent = acc;
        it.isDanger = danger; it.isHighlight = hi;
        items.push_back(it);
    };

    addItem(IDM_OPEN, Tr(S_M_OPEN), ICON_DOOR, COLOR_ITHILDIN);
    addItem(IDM_OPEN_FS, Tr(S_M_OPEN_FS), ICON_FULLSCREEN, COLOR_ITHILDIN);
    addSep();

    if (isAlarmRinging) {
        addItem(IDM_ALARM_DISMISS, Tr(S_M_ALARM_DISMISS), ICON_BELL, COLOR_GOLD, false, true);
        addSep();
    } else if (isAlarmActive) {
        addItem(IDM_ALARM_CANCEL, Tr(S_M_ALARM_CANCEL), ICON_BELL, COLOR_GOLD, true, false);
        addSep();
    }

    if (isTimerActive) {
        addItem(IDM_EXTEND15, Tr(S_M_EXTEND15), ICON_PLUS, COLOR_ITHILDIN);
        addItem(IDM_CANCEL, Tr(S_M_CANCEL), ICON_CANCEL, COLOR_RED, true, false);
    } else {
        const int q[3] = { 30, 60, 90 };
        const int ids[3] = { IDM_Q30, IDM_Q60, IDM_Q90 };
        for (int i = 0; i < 3; i++) {
            std::wstring t = isEnglish ? (L"Sleep in " + std::to_wstring(q[i]) + L" min")
                                       : (std::to_wstring(q[i]) + L" dk sonra uykuya geç");
            addItem(ids[i], t, ICON_MOON, COLOR_ITHILDIN);
        }
    }

    if ((isTimerActive && !audioTimerMuted) || audioPreviewOn) {
        if (audioFireEnabled || audioRainEnabled) {
            addItem(IDM_MUTE_AMBIENT, Tr(S_M_MUTE_AMB), ICON_MUTE, COLOR_AMBER);
        }
    }

    addSep();
    addItem(IDM_EXIT, Tr(S_M_EXIT), ICON_EXIT, COLOR_RED, true, false);

    std::wstring sub;
    if (isAlarmRinging) {
        sub = isEnglish ? L"Alarm ringing!" : L"Alarm çalıyor!";
    } else if (isTimerActive && isAlarmActive) {
        sub = Tr(S_TIPLEFT) + FormatShort(remainingSeconds) + L"  \u2022  " + Tr(S_TIPALARM) + FormatShort(alarmRemainingSec);
    } else if (isTimerActive) {
        sub = Tr(S_TIPLEFT) + FormatShort(remainingSeconds);
    } else if (isAlarmActive) {
        sub = Tr(S_TIPALARM) + FormatShort(alarmRemainingSec);
    } else {
        sub = isEnglish ? L"Doors of Durin" : L"Durin'in Kapıları";
    }

    POINT pt;
    GetCursorPos(&pt);
    float menuDpi = QueryMonitorDpiScale(MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST), hMain);
    g_trayMenu.Show(pt, menuDpi, haveRingbearer, isAlarmRinging, sub, items);
}

// =====================================================================
//  KLAVYE ODAK & KONTROL İŞLEYİCİLERİ
// =====================================================================
static void StepMinutes(int delta) {
    if (IsCurrentModeLocked()) return;
    if (currentMode == MODE_ALARM) {
        bool isClk = false, isVal = false;
        ReadAlarmSecondsFromEdit(&isClk, &isVal, NULL);
        if (isClk) {
            wchar_t buf[32] = {};
            if (hInput) GetWindowTextW(hInput, buf, 32);
            std::wstring t = buf;
            size_t b = t.find_first_not_of(L" \t"), e = t.find_last_not_of(L" \t");
            t = (b == std::wstring::npos) ? L"" : t.substr(b, e - b + 1);
            size_t colon = t.find(L':');
            if (colon != std::wstring::npos) {
                int hh = _wtoi(t.substr(0, colon).c_str());
                int mm = _wtoi(t.substr(colon + 1).c_str());
                int tot = ((hh * 60 + mm + delta) % 1440 + 1440) % 1440;
                wchar_t out[16];
                _snwprintf(out, 16, L"%02d:%02d", tot / 60, tot % 60);
                alarmInputBuf = out;
                SetEditTextSafe(alarmInputBuf);
                SendMessageW(hInput, EM_SETSEL, 0, -1);
                Refresh();
                return;
            }
        }
    }
    bool mel = false, valid = false;
    int m = ReadMinutesFromEdit(&mel, &valid);
    if (mel || !valid) m = (currentMode == MODE_ALARM) ? lastAlarmMinutes : lastMinutes;
    else {
        if (m == 1 && delta == 5) m = 5;
        else if (m == 5 && delta == -5) m = 1;
        else m += delta;
    }
    if (m < 1) m = 1;
    if (m > MAX_MINUTES) m = MAX_MINUTES;
    std::wstring s = std::to_wstring(m);
    if (currentMode == MODE_ALARM) alarmInputBuf = s;
    else sleepInputBuf = s;
    SetEditTextSafe(s);
    SendMessageW(hInput, EM_SETSEL, 0, -1);
    Refresh();
}

static void CycleFocus(bool reverse) {
    int order[36];
    int n = 0;
    order[n++] = CTRL_MODE_SLEEP;
    order[n++] = CTRL_MODE_ALARM;
    if (!IsCurrentModeLocked()) {
        order[n++] = CTRL_INPUT;
        for (int i = 0; i < 5; i++) order[n++] = CTRL_CHIP0 + i;
    }
    if (currentMode == MODE_ALARM && isAlarmRinging) {
        order[n++] = CTRL_RING_DISMISS;
        order[n++] = CTRL_RING_SNOOZE;
    } else if (currentMode == MODE_SLEEP && isTimerActive) {
        order[n++] = CTRL_ACTION;
        order[n++] = CTRL_SLEEP_EXTEND;
    } else {
        order[n++] = CTRL_ACTION;
    }
    order[n++] = CTRL_SETTINGS;
    if (showSettings && DrawerProgress() > 0.65f) {
        for (int t = 0; t < 4; t++) order[n++] = CTRL_STAB0 + t;
        if (settingsTab == STAB_GENERAL) {
            order[n++] = CTRL_LANG;
            order[n++] = CTRL_STARTUP;
            order[n++] = CTRL_HOTKEY;
        } else if (settingsTab == STAB_POWER) {
            for (int p = 0; p < 4; p++) order[n++] = CTRL_PWR0 + p;
            order[n++] = CTRL_FADEOUT;
            order[n++] = CTRL_MEDIAPAUSE;
            for (int m = 0; m < 3; m++) order[n++] = CTRL_MELODY0 + m;
        } else if (settingsTab == STAB_SOUND) {
            order[n++] = CTRL_FIRE_TOGGLE;
            order[n++] = CTRL_RAIN_TOGGLE;
            for (int m = 0; m < 3; m++) order[n++] = CTRL_RAIN_M0 + m;
            for (int c = 0; c < 3; c++) order[n++] = CTRL_SCENE0 + c;
            order[n++] = CTRL_AUDIO_PREVIEW;
        } else if (settingsTab == STAB_SCREEN) {
            order[n++] = CTRL_FS_TOGGLE;
            order[n++] = CTRL_FS_MULTIMON;
            order[n++] = CTRL_FS_THEME0;
            order[n++] = CTRL_FS_THEME1;
            order[n++] = CTRL_FS_BROWSE;
            order[n++] = CTRL_FS_PREVIEW;
        }
    }
    int idx = -1;
    for (int i = 0; i < n; i++) {
        if (order[i] == g_focusedCtrl) { idx = i; break; }
    }
    if (idx < 0) idx = reverse ? (n - 1) : 0;
    else idx = (idx + (reverse ? n - 1 : 1)) % n;

    g_focusedCtrl = order[idx];
    g_showFocusRing = true;
    if (g_focusedCtrl == CTRL_INPUT && !IsCurrentModeLocked()) {
        SetFocus(hInput);
        SendMessageW(hInput, EM_SETSEL, 0, -1);
    } else {
        SetFocus(hMain);
    }
    Refresh();
}

static void ExecuteControlAction(HWND hwnd, int ctrlId) {
    KillTimer(hwnd, ID_AUTOHIDE);

    if (ctrlId == CTRL_MODE_SLEEP) {
        SwitchMode(MODE_SLEEP);
    } else if (ctrlId == CTRL_MODE_ALARM) {
        SwitchMode(MODE_ALARM);
    } else if (ctrlId == CTRL_RING_DISMISS) {
        DismissAlarm();
    } else if (ctrlId == CTRL_RING_SNOOZE) {
        SnoozeAlarm(5);
        SetTimer(hwnd, ID_AUTOHIDE, 1600, NULL);
    } else if (ctrlId == CTRL_SLEEP_EXTEND) {
        ExtendProtocol(15);
    } else if (ctrlId == CTRL_ACTION) {
        if (currentMode == MODE_ALARM) {
            if (isAlarmRinging) {
                DismissAlarm();
            } else if (!isAlarmActive) {
                bool isClock = false, isValid = false;
                int presetM = -1;
                int sec = ReadAlarmSecondsFromEdit(&isClock, &isValid, &presetM);
                std::wstring disp;
                if (isClock) {
                    wchar_t buf[32] = {};
                    if (hInput) GetWindowTextW(hInput, buf, 32);
                    std::wstring raw = buf;
                    size_t b = raw.find_first_not_of(L" \t"), e = raw.find_last_not_of(L" \t");
                    raw = (b == std::wstring::npos) ? L"" : raw.substr(b, e - b + 1);
                    size_t col = raw.find(L':');
                    if (col != std::wstring::npos) {
                        wchar_t fbuf[16];
                        _snwprintf(fbuf, 16, L"%02d:%02d", _wtoi(raw.substr(0, col).c_str()), _wtoi(raw.substr(col + 1).c_str()));
                        disp = fbuf;
                    } else {
                        disp = raw;
                    }
                } else {
                    disp = std::to_wstring(sec / 60);
                }
                StartAlarmSeconds(sec, disp, isClock ? -1 : (sec / 60));
                SetTimer(hwnd, ID_AUTOHIDE, 1800, NULL);
            } else {
                CancelAlarm();
            }
        } else {
            if (!isTimerActive) {
                bool mellon = false;
                int m = ReadMinutesFromEdit(&mellon);
                if (mellon) {
                    StopMellon();
                } else {
                    StartProtocol(m);
                    if (!fullscreenSleepEnabled) SetTimer(hwnd, ID_AUTOHIDE, 1800, NULL);
                }
            } else {
                CancelProtocol();
            }
        }
    } else if (ctrlId >= CTRL_CHIP0 && ctrlId <= CTRL_CHIP4) {
        if (!IsCurrentModeLocked()) {
            const int* pr = ActivePresets();
            std::wstring s = std::to_wstring(pr[ctrlId - CTRL_CHIP0]);
            if (currentMode == MODE_ALARM) alarmInputBuf = s;
            else sleepInputBuf = s;
            SetEditTextSafe(s);
            g_focusedCtrl = CTRL_INPUT;
            SetFocus(hInput);
            SendMessageW(hInput, EM_SETSEL, 0, -1);
        }
    } else if (ctrlId == CTRL_SETTINGS) {
        showSettings = !showSettings;
        expandFromH = currentBaseH;
        expandToH = (float)(showSettings ? H_EXP : H_COL);
        expandStartMs = NowMs();
        isExpandingAnim = true;
        // Animasyon boyunca pencere boyutu sabit (W_BASE x H_EXP) kalır; açılış başında 1 kez büyütülür
        if (showSettings) {
            int wpx = PX((float)W_BASE), maxH = PX((float)H_EXP);
            g_forceFullClear = true;
            SetWindowPos(hwnd, NULL, 0, 0, wpx, maxH, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOCOPYBITS);
            InvalidateRect(hwnd, NULL, FALSE);
            UpdateWindow(hwnd);
        }
        if (!showSettings && IsDrawerCtrl(g_focusedCtrl)) {
            g_focusedCtrl = CTRL_SETTINGS;
        }
    } else if (ctrlId == CTRL_LANG) {
        isEnglish = !isEnglish;
        SaveSettings();
        UpdateStatusText();
        UpdateTray();
    } else if (ctrlId == CTRL_STARTUP) {
        ToggleStartupStatus();
    } else if (ctrlId == CTRL_HOTKEY) {
        globalHotkeyEnabled = !globalHotkeyEnabled;
        SyncGlobalHotkey(hwnd);
        SaveSettings();
    } else if (ctrlId >= CTRL_STAB0 && ctrlId <= CTRL_STAB3) {
        settingsTab = ctrlId - CTRL_STAB0;
    } else if (ctrlId >= CTRL_PWR0 && ctrlId <= CTRL_PWR3) {
        int newAct = ctrlId - CTRL_PWR0;
        if (newAct != powerAction) {
            int oldAct = powerAction;
            powerAction = newAct;
            if (isTimerActive) {
                if (oldAct == PWR_SHUTDOWN && powerAction != PWR_SHUTDOWN) {
                    EnqueueShutdown(L"-a");
                } else if (oldAct != PWR_SHUTDOWN && powerAction == PWR_SHUTDOWN && remainingSeconds > 0) {
                    EnqueueShutdown(L"-a");
                    EnqueueShutdown(L"-s -t " + std::to_wstring(remainingSeconds));
                }
                SavePending(true);
            }
            SaveSettings();
            UpdateStatusText();
            UpdateTray();
        }
    } else if (ctrlId == CTRL_FADEOUT) {
        sleepFadeOutEnabled = !sleepFadeOutEnabled;
        SaveSettings();
        SyncAudioEngine();
    } else if (ctrlId == CTRL_MEDIAPAUSE) {
        mediaPauseEnabled = !mediaPauseEnabled;
        SaveSettings();
    } else if (ctrlId >= CTRL_MELODY0 && ctrlId <= CTRL_MELODY2) {
        alarmMelody = ctrlId - CTRL_MELODY0;
        SaveSettings();
        SyncAudioEngine();
    } else if (ctrlId >= CTRL_SCENE0 && ctrlId <= CTRL_SCENE2) {
        ApplySoundScene(ctrlId - CTRL_SCENE0);
    } else if (ctrlId == CTRL_FIRE_TOGGLE) {
        audioFireEnabled = !audioFireEnabled;
        if (audioFireEnabled) audioTimerMuted = false;
        SaveSettings();
        SyncAudioEngine();
    } else if (ctrlId == CTRL_RAIN_TOGGLE) {
        audioRainEnabled = !audioRainEnabled;
        if (audioRainEnabled) audioTimerMuted = false;
        SaveSettings();
        SyncAudioEngine();
    } else if (ctrlId >= CTRL_RAIN_M0 && ctrlId <= CTRL_RAIN_M2) {
        audioRainMode = ctrlId - CTRL_RAIN_M0;
        if (!audioRainEnabled) audioRainEnabled = true;
        audioTimerMuted = false;
        SaveSettings();
        SyncAudioEngine();
    } else if (ctrlId == CTRL_AUDIO_PREVIEW) {
        audioPreviewOn = !audioPreviewOn;
        if (audioPreviewOn) {
            audioTimerMuted = false;
            if (!audioFireEnabled && !audioRainEnabled) audioRainEnabled = true;
        }
        SyncAudioEngine();
    } else if (ctrlId == CTRL_FS_TOGGLE) {
        fullscreenSleepEnabled = !fullscreenSleepEnabled;
        SaveSettings();
    } else if (ctrlId == CTRL_FS_MULTIMON) {
        fullscreenDimOtherMonitors = !fullscreenDimOtherMonitors;
        SaveSettings();
        if (g_sanctuary.IsVisible()) g_sanctuary.OnDisplayChange();
    } else if (ctrlId == CTRL_FS_THEME0) {
        fullscreenUseCustomImg = false;
        g_sanctuary.InvalidateBgCache();
        SaveSettings();
    } else if (ctrlId == CTRL_FS_THEME1) {
        fullscreenUseCustomImg = true;
        g_sanctuary.InvalidateBgCache();
        SaveSettings();
        if (fullscreenCustomImgPath.empty()) PostMessageW(hwnd, WM_APP_BROWSE_IMG, 0, 0);
    } else if (ctrlId == CTRL_FS_BROWSE) {
        PostMessageW(hwnd, WM_APP_BROWSE_IMG, 0, 0);
    } else if (ctrlId == CTRL_FS_PREVIEW) {
        g_fsOpenedPreviewAudio = (!isTimerActive && !audioPreviewOn);
        g_sanctuary.Open(anchorPt, !isTimerActive);
        HideFlyoutImmediate();
        SyncAudioEngine();
        return;
    }
    Refresh();
}

static void ApplySliderDragAt(HWND hwnd, int ctrlId, int x) {
    if (ctrlId == CTRL_SLIDER) {
        float p = MoriaUI::ClampF((x - PXF(82.0f)) / PXF(196.0f), 0.0f, 1.0f);
        int v = 30 + (int)(p * 70.0f + 0.5f);
        if (v != opacityVal) {
            opacityVal = v;
            ApplyLayeredAlpha(hwnd);
        }
    } else if (ctrlId == CTRL_FIRE_SLIDER) {
        float p = MoriaUI::ClampF((x - PXF(140.0f)) / PXF(92.0f), 0.0f, 1.0f);
        int v = (int)(p * 100.0f + 0.5f);
        if (v != audioFireVol) {
            audioFireVol = v;
            if (v > 0) { if (!audioFireEnabled) audioFireEnabled = true; audioTimerMuted = false; }
            SyncAudioEngine();
        }
    } else if (ctrlId == CTRL_RAIN_SLIDER) {
        float p = MoriaUI::ClampF((x - PXF(140.0f)) / PXF(92.0f), 0.0f, 1.0f);
        int v = (int)(p * 100.0f + 0.5f);
        if (v != audioRainVol) {
            audioRainVol = v;
            if (v > 0) { if (!audioRainEnabled) audioRainEnabled = true; audioTimerMuted = false; }
            SyncAudioEngine();
        }
    } else if (ctrlId == CTRL_ALARM_VOL_SLIDER) {
        float p = MoriaUI::ClampF((x - PXF(152.0f)) / PXF(124.0f), 0.0f, 1.0f);
        int v = (int)(p * 100.0f + 0.5f);
        if (v != alarmVol) {
            alarmVol = v;
            SyncAudioEngine();
        }
    }
}

// Yerel EDIT kontrolü için temiz klavye & tekerlek alt-sınıfı
static LRESULT CALLBACK InputSubclassProc(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR) {
    switch (m) {
        case WM_KEYDOWN: {
            KillTimer(hMain, ID_AUTOHIDE);
            if (w == VK_ESCAPE) {
                if (isAlarmRinging) { DismissAlarm(); return 0; }
                StartHideFlyout();
                return 0;
            }
            if (w == VK_TAB) {
                CycleFocus(GetKeyState(VK_SHIFT) < 0);
                return 0;
            }
            if (w == VK_RETURN) {
                if (isAlarmRinging) {
                    MoriaUI::TriggerRipple(g_btnAnim[CTRL_RING_DISMISS], 0.5f, 0.5f);
                    DismissAlarm();
                    return 0;
                }
                if (!IsCurrentModeLocked()) {
                    MoriaUI::TriggerRipple(g_btnAnim[CTRL_ACTION], 0.5f, 0.5f);
                    ExecuteControlAction(hMain, CTRL_ACTION);
                }
                return 0;
            }
            if (w == VK_UP) {
                StepMinutes((GetKeyState(VK_SHIFT) < 0) ? 5 : 1);
                return 0;
            }
            if (w == VK_DOWN) {
                StepMinutes((GetKeyState(VK_SHIFT) < 0) ? -5 : -1);
                return 0;
            }
            break;
        }
        case WM_CHAR:
            // Enter/Esc/Tab bip sesini engelle
            if (w == VK_RETURN || w == VK_ESCAPE || w == VK_TAB) return 0;
            break;
        case WM_MOUSEWHEEL:
            SendMessageW(hMain, WM_MOUSEWHEEL, w, l);
            return 0;
    }
    return DefSubclassProc(h, m, w, l);
}

// =====================================================================
//  PENCERE PROSEDÜRÜ
// =====================================================================
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    static HBRUSH hChromaBrush = CreateSolidBrush(COLOR_CHROMA);
    static HBRUSH hInputBrush = CreateSolidBrush(COLOR_INPUT_BG);

    if (g_msgTaskbarCreated && msg == g_msgTaskbarCreated) {   // Explorer yeniden başladı
        nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
        Shell_NotifyIconW(NIM_ADD, &nid);
        return 0;
    }

    switch (msg) {
        case WM_CREATE: {
            hMain = hwnd;
            InitShutdownWorker();
            InitVSyncPacer();
            g_audio.Start();
            g_flyoutParticles.Init(22, 8, 10, 0, 0xD041417u);
            if (!fontPath.empty()) AddFontResourceExW(fontPath.c_str(), FR_PRIVATE, 0);
            if (!fontPathAlt.empty()) AddFontResourceExW(fontPathAlt.c_str(), FR_PRIVATE, 0);
            haveRingbearer = FontAvailable(L"Ringbearer");
            LoadSettings();
            SyncAudioEngine();

            // Tam Ekran Uyku Sığınağı penceresini başlat
            {
                MoriaFullscreen::Callbacks cb = {};
                cb.GetState = GetFullscreenState;
                cb.NowMs = NowMs;
                cb.OnToggleFire = []() {
                    audioFireEnabled = !audioFireEnabled;
                    if (audioFireEnabled) audioTimerMuted = false;
                    SaveSettings(); SyncAudioEngine();
                };
                cb.OnSetFireVol = [](int v) {
                    audioFireVol = ClampI(v, 0, 100);
                    if (audioFireVol > 0) { audioFireEnabled = true; audioTimerMuted = false; }
                    SaveSettings(); SyncAudioEngine();
                };
                cb.OnToggleRain = []() {
                    audioRainEnabled = !audioRainEnabled;
                    if (audioRainEnabled) audioTimerMuted = false;
                    SaveSettings(); SyncAudioEngine();
                };
                cb.OnSetRainVol = [](int v) {
                    audioRainVol = ClampI(v, 0, 100);
                    if (audioRainVol > 0) { audioRainEnabled = true; audioTimerMuted = false; }
                    SaveSettings(); SyncAudioEngine();
                };
                cb.OnSetRainMode = [](int m) {
                    audioRainMode = ClampI(m, 0, 2);
                    audioRainEnabled = true;
                    audioTimerMuted = false;
                    SaveSettings(); SyncAudioEngine();
                };
                cb.OnSetDimmer = [](int d) {
                    fullscreenDimmer = ClampI(d, 0, 75);
                    SaveSettings();
                };
                cb.OnExtendSleep = []() { ExtendProtocol(15); };
                cb.OnCancelSleep = []() { CancelProtocol(); };
                cb.OnDismissAlarm = []() { DismissAlarm(); };
                cb.OnSnoozeAlarm = []() { SnoozeAlarm(5); };
                cb.OnVisibilityChanged = [](bool vis) {
                    if (!vis && g_fsOpenedPreviewAudio) {
                        g_fsOpenedPreviewAudio = false;
                        audioPreviewOn = false;
                    }
                    SyncAudioEngine();
                    SyncVSyncNeed();
                };
                g_sanctuary.Init(GetModuleHandleW(NULL), cb);
            }
            g_trayMenu.Init(GetModuleHandleW(NULL), hwnd, OnTrayMenuCommand);

            SetWindowLongW(hwnd, GWL_EXSTYLE, GetWindowLongW(hwnd, GWL_EXSTYLE) | WS_EX_LAYERED);
            ApplyLayeredAlpha(hwnd);

            hInput = CreateWindowExW(0, L"EDIT", std::to_wstring(lastMinutes).c_str(),
                                     WS_VISIBLE | WS_CHILD | ES_CENTER | ES_AUTOHSCROLL,
                                     0, 0, 0, 0, hwnd, (HMENU)(INT_PTR)ID_INPUT, NULL, NULL);
            SendMessageW(hInput, EM_SETLIMITTEXT, 12, 0);
            SetWindowSubclass(hInput, InputSubclassProc, 0, 0);

            int sm = GetSystemMetrics(SM_CXSMICON);
            if (sm < 16) sm = 16;
            hIconIdle = MakeDoorIcon(sm, COLOR_ITHILDIN);
            hIconActive = MakeDoorIcon(sm, COLOR_AMBER);
            hIconAlarm = MakeDoorIcon(sm, COLOR_GOLD);
            nid.cbSize = sizeof(NOTIFYICONDATAW);
            nid.hWnd = hwnd; nid.uID = 2001;
            nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
            nid.uCallbackMessage = WM_TRAYICON;
            nid.hIcon = hIconIdle;

            UpdateLayout(hwnd, false);

            // Statik kapı mimarisi önbelleğini başlangıçta ısıt (ilk açılışta 0 gecikme)
            {
                HDC hs = GetDC(NULL);
                EnsureArtCache(hs, PX((float)W_BASE), PX((float)H_EXP), g_s);
                ReleaseDC(NULL, hs);
            }

            if (LoadPending()) {
                isTimerActive = true;
                g_activeBlend = 1.0f;
                currentStatus = 1;
                warnedOneMinute = (remainingSeconds <= 60);
                if (powerAction == PWR_SHUTDOWN) {
                    EnqueueShutdown(L"-a");
                    EnqueueShutdown(L"-s -t " + std::to_wstring(remainingSeconds));
                }
                SendMessageW(hInput, EM_SETREADONLY, TRUE, 0);
                EnsureTimerRunning();
                SyncAudioEngine();
            }
            SyncGlobalHotkey(hwnd);
            UpdateStatusText(false);
            wcsncpy(nid.szTip, BuildTrayTooltip().c_str(), 127);
            nid.szTip[127] = 0;
            nid.hIcon = isTimerActive ? hIconActive : hIconIdle;
            Shell_NotifyIconW(NIM_ADD, &nid);
            break;
        }

        case WM_ERASEBKGND:
            return 1;

#ifdef MORIA_ISOLATED_TEST
        case WM_TEST_TRIGGER_ALARM: {
            TriggerAlarmRing();
            return 0;
        }
#endif
        case WM_DPICHANGED: {
            float newDpi = (float)HIWORD(wp) / 96.0f;
            if (newDpi < 1.0f) newDpi = 1.0f;
            if (fabsf(newDpi - dpiScale) > 0.01f) {
                dpiScale = newDpi;
                FreeArtCache();
                FreeBackBuffer();
                FreeClipCache();
                FreeTitleClipCache();
                UpdateLayout(hwnd, flyoutVisible);
            }
            return 0;
        }

        case WM_HOTKEY: {
            if (wp == ID_HOTKEY_TOGGLE) {
                g_trayMenu.Hide();
                if (g_sanctuary.IsVisible()) {
                    g_sanctuary.CloseSmooth();
                } else if (flyoutVisible && g_flyoutAnimMode != 2) {
                    StartHideFlyout();
                } else {
                    ShowFlyout(false);
                }
            }
            return 0;
        }

        case WM_DISPLAYCHANGE: {
            g_trayMenu.Hide();
            dpiScale = QueryMonitorDpiScale(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), hwnd);
            FreeArtCache();
            FreeBackBuffer();
            FreeClipCache();
            FreeTitleClipCache();
            UpdateLayout(hwnd, flyoutVisible);
            g_sanctuary.OnDisplayChange();
            if (flyoutVisible) {
                InterlockedExchange(&g_targetHz, (LONG)(GetExactMonitorHz() + 0.5));
            }
            break;
        }

        case WM_ACTIVATE: {
            if (LOWORD(wp) == WA_INACTIVE && flyoutVisible && g_dragSliderCtrl == CTRL_NONE && !g_inFileDialog) {
                if (isAlarmRinging && GetTickCount64() - g_alarmRingStartTick < 1500) break;
                lastDeactivateTick = GetTickCount64();
                StartHideFlyout();
            }
            break;
        }

        case WM_CLOSE:
            StartHideFlyout();
            return 0;

        case WM_SHOWFLYOUT:
            ShowFlyout(false);
            return 0;

        case WM_APP_BROWSE_IMG:
            BrowseCustomFullscreenImage();
            return 0;

        case WM_APP_TRAY_CMD:
            ExecuteTrayMenuCommand((int)wp);
            return 0;

        case WM_SETCURSOR: {
            if (LOWORD(lp) == HTCLIENT) {
                POINT pt;
                GetCursorPos(&pt);
                ScreenToClient(hwnd, &pt);
                int hit = HitTestControl(pt.x, pt.y);
                if (hit != CTRL_NONE) {
                    SetCursor(LoadCursor(NULL, IDC_HAND));
                    return TRUE;
                }
            }
            return DefWindowProc(hwnd, msg, wp, lp);
        }

        case WM_KEYDOWN: {
            KillTimer(hwnd, ID_AUTOHIDE);
            if (wp == VK_ESCAPE) {
                if (isAlarmRinging) { DismissAlarm(); return 0; }
                StartHideFlyout();
                return 0;
            }
            if (wp == VK_TAB) {
                CycleFocus(GetKeyState(VK_SHIFT) < 0);
                return 0;
            }
            if (wp == VK_RETURN || wp == VK_SPACE) {
                if (isAlarmRinging && g_focusedCtrl != CTRL_RING_SNOOZE) {
                    MoriaUI::TriggerRipple(g_btnAnim[CTRL_RING_DISMISS], 0.5f, 0.5f);
                    DismissAlarm();
                    return 0;
                }
                if (IsClickableButtonCtrl(g_focusedCtrl) || IsInstantSegmentCtrl(g_focusedCtrl)) {
                    MoriaUI::TriggerRipple(g_btnAnim[g_focusedCtrl], 0.5f, 0.5f);
                    ExecuteControlAction(hwnd, g_focusedCtrl);
                    return 0;
                }
            }
            break;
        }

        case WM_MOUSEWHEEL: {
            if (!flyoutVisible || g_flyoutAnimMode == 2) return 0;
            KillTimer(hwnd, ID_AUTOHIDE);
            int steps = GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA;
            if (steps == 0) return 0;

            // Fare kaydırıcıların üzerindeyse ilgili değeri ayarla
            POINT pt;
            GetCursorPos(&pt);
            ScreenToClient(hwnd, &pt);
            if (showSettings && DrawerProgress() > 0.65f) {
                int hitW = HitTestControl(pt.x, pt.y);
                if (hitW == CTRL_SLIDER) {
                    opacityVal = ClampI(opacityVal + steps * 5, 30, 100);
                    ApplyLayeredAlpha(hwnd);
                    SaveSettings();
                    Refresh();
                    return 0;
                } else if (hitW == CTRL_FIRE_SLIDER) {
                    audioFireVol = ClampI(audioFireVol + steps * 5, 0, 100);
                    if (audioFireVol > 0) { audioFireEnabled = true; audioTimerMuted = false; }
                    SaveSettings(); SyncAudioEngine(); Refresh(); return 0;
                } else if (hitW == CTRL_RAIN_SLIDER) {
                    audioRainVol = ClampI(audioRainVol + steps * 5, 0, 100);
                    if (audioRainVol > 0) { audioRainEnabled = true; audioTimerMuted = false; }
                    SaveSettings(); SyncAudioEngine(); Refresh(); return 0;
                } else if (hitW == CTRL_ALARM_VOL_SLIDER) {
                    alarmVol = ClampI(alarmVol + steps * 5, 0, 100);
                    SaveSettings(); SyncAudioEngine(); Refresh(); return 0;
                }
            }

            if (!IsCurrentModeLocked()) {
                StepMinutes(steps * 5);
            }
            return 0;
        }

        case WM_LBUTTONDBLCLK:
        case WM_LBUTTONDOWN: {
            // Kapanış animasyonu sırasında kullanıcı tıklarsa kapanışı iptal edip tıklamayı işle
            if (g_flyoutAnimMode == 2) {
                g_flyoutAnimMode = 1;
                g_flyoutAnimStartMs = NowMs();
                g_flyoutAnimFromA = g_flyoutAlpha;
            }
            KillTimer(hwnd, ID_AUTOHIDE);
            g_showFocusRing = false;
            int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
            int hit = HitTestControl(x, y);

            if (IsSliderCtrl(hit)) {
                g_dragSliderCtrl = hit;
                SetCapture(hwnd);
                SetFocus(hwnd);
                ApplySliderDragAt(hwnd, hit, x);
            } else if (IsInstantSegmentCtrl(hit)) {
                float dp = DrawerProgress();
                float da = MoriaUI::ClampF((dp - 0.12f) / 0.88f, 0.0f, 1.0f);
                float ds = (1.0f - da) * (-8.0f * g_s);
                RectF r = GetCtrlRect(hit, ds * DrawerRowSlideFactor(hit));
                float rx = (r.w > 1.0f) ? ((x - r.x) / r.w) : 0.5f;
                float ry = (r.h > 1.0f) ? ((y - r.y) / r.h) : 0.5f;
                MoriaUI::TriggerRipple(g_btnAnim[hit], rx, ry);
                ExecuteControlAction(hwnd, hit);
            } else if (IsClickableButtonCtrl(hit)) {
                g_pressedCtrl = hit;
                g_focusedCtrl = hit;
                SetCapture(hwnd);
                SetFocus(hwnd);
            } else {
                g_focusedCtrl = CTRL_NONE;
                SetFocus(hwnd);
            }
            Refresh();
            break;
        }

        case WM_MOUSEMOVE: {
            if (!g_mouseTracked) {
                TRACKMOUSEEVENT tme = {};
                tme.cbSize = sizeof(tme);
                tme.dwFlags = TME_LEAVE;
                tme.hwndTrack = hwnd;
                TrackMouseEvent(&tme);
                g_mouseTracked = true;
            }

            int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
            if (abs(x - g_lastMouseX) > 2 || abs(y - g_lastMouseY) > 2) {
                g_lastMouseX = x; g_lastMouseY = y;
                // Kullanıcı fareyi panel üstünde hareket ettiriyorsa otomatik gizlemeyi kes (buton elinden kaçmasın)
                KillTimer(hwnd, ID_AUTOHIDE);
            }
            if (g_dragSliderCtrl != CTRL_NONE) {
                ApplySliderDragAt(hwnd, g_dragSliderCtrl, x);
            } else {
                g_hoverCtrl = HitTestControl(x, y);
            }
            break;
        }

        case WM_MOUSELEAVE: {
            g_mouseTracked = false;
            g_hoverCtrl = CTRL_NONE;
            break;
        }

        case WM_LBUTTONUP: {
            int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
            if (g_dragSliderCtrl != CTRL_NONE) {
                g_dragSliderCtrl = CTRL_NONE;
                ReleaseCapture();
                SaveSettings();
            } else if (g_pressedCtrl != CTRL_NONE) {
                int clicked = g_pressedCtrl;
                g_pressedCtrl = CTRL_NONE;
                ReleaseCapture();
                int upHit = HitTestControl(x, y);
                float dp = DrawerProgress();
                float da = MoriaUI::ClampF((dp - 0.12f) / 0.88f, 0.0f, 1.0f);
                float ds = (1.0f - da) * (-8.0f * g_s);
                float slidePx = ds * DrawerRowSlideFactor(clicked);
                RectF r = GetCtrlRect(clicked, slidePx);
                bool withinTol = (upHit == clicked) || (r.w > 1.0f && PtInRectF(r, (float)x, (float)y, 5.0f * g_s));
                if (withinTol) {
                    float rx = (r.w > 1.0f) ? ((x - r.x) / r.w) : 0.5f;
                    float ry = (r.h > 1.0f) ? ((y - r.y) / r.h) : 0.5f;
                    MoriaUI::TriggerRipple(g_btnAnim[clicked], rx, ry);
                    ExecuteControlAction(hwnd, clicked);
                }
            }
            break;
        }

        case WM_CAPTURECHANGED:
            g_dragSliderCtrl = CTRL_NONE;
            g_pressedCtrl = CTRL_NONE;
            break;

        case WM_VSYNC_TICK: {
            if (g_sanctuary.IsVisible()) {
                g_sanctuary.OnVSyncTick();
            }
            if (!flyoutVisible) {
                InterlockedExchange(&g_framePending, 0);
                return 0;
            }

            double now = NowMs();
            float dt = (float)((now - g_lastFrameMs) * 0.001);
            if (dt < 0.0005f) dt = 0.0005f;
            if (dt > 0.05f)   dt = 0.05f;
            g_lastFrameMs = now;

            bool needPosUpdate = false;
            bool needShrinkEnd = false;
            int posX = animTx, posY = animTy;

            // 1. Ayarlar açılış/kapanış yüksekliği (DWM SetWindowRgn çağrısı olmadan)
            if (isExpandingAnim) {
                double t = (now - expandStartMs) / 210.0;
                if (t >= 1.0) {
                    t = 1.0;
                    isExpandingAnim = false;
                    currentBaseH = expandToH;
                    if (!showSettings) needShrinkEnd = true;
                } else {
                    float u = 1.0f - (float)t;
                    float e = 1.0f - u * u * u;
                    currentBaseH = expandFromH + (expandToH - expandFromH) * e;
                }
                int wpx = PX((float)W_BASE), curDoorH = PX(currentBaseH);
                Placement pl = ComputePlacement(wpx, curDoorH);
                animTx = pl.x; animTy = pl.y;
                posX = pl.x; posY = pl.y;
                needPosUpdate = true;
            }

            // 2. Birleşik Flyout Açılış / Kapanış Animasyonu (Native Hz kilitli)
            if (g_flyoutAnimMode == 1) {
                double t = (now - g_flyoutAnimStartMs) / 170.0;
                if (t >= 1.0) {
                    t = 1.0;
                    g_flyoutAnimMode = 0;
                }
                float e = 1.0f - powf(1.0f - (float)t, 3.0f);
                g_flyoutAlpha = g_flyoutAnimFromA + (1.0f - g_flyoutAnimFromA) * e;
                ApplyLayeredAlpha(hwnd);
                posX = animTx + (int)((1.0f - g_flyoutAlpha) * animOffX);
                posY = animTy + (int)((1.0f - g_flyoutAlpha) * animOffY);
                needPosUpdate = true;
            } else if (g_flyoutAnimMode == 2) {
                double t = (now - g_flyoutAnimStartMs) / 115.0;
                if (t >= 1.0) {
                    HideFlyoutImmediate();
                    InterlockedExchange(&g_framePending, 0);
                    return 0;
                }
                float e = (float)t * (float)t;
                g_flyoutAlpha = g_flyoutAnimFromA * (1.0f - e);
                ApplyLayeredAlpha(hwnd);
                posX = animTx + (int)((1.0f - g_flyoutAlpha) * animOffX * 0.65f);
                posY = animTy + (int)((1.0f - g_flyoutAlpha) * animOffY * 0.65f);
                needPosUpdate = true;
            }

            if (needShrinkEnd) {
                // Kapanış bittiğinde pencereyi tam H_COL (480) yüksekliğine geri indir (görev çubuğu taşması %0)
                g_forceFullClear = true;
                SetWindowPos(hwnd, NULL, posX, posY, PX((float)W_BASE), PX((float)H_COL),
                             SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOCOPYBITS);
            } else if (needPosUpdate) {
                SetWindowPos(hwnd, NULL, posX, posY, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
            }

            // 3. Fare Konumu (başka pencere üstteyse yanlış hover önleme) & Delta-Time Animasyonlar
            if (g_dragSliderCtrl == CTRL_NONE) {
                POINT screenPt;
                GetCursorPos(&screenPt);
                HWND hUnder = WindowFromPoint(screenPt);
                if (hUnder == hwnd || hUnder == hInput) {
                    POINT pt = screenPt;
                    ScreenToClient(hwnd, &pt);
                    g_hoverCtrl = HitTestControl(pt.x, pt.y);
                } else {
                    g_hoverCtrl = CTRL_NONE;
                }
            }

            for (int cid = 1; cid < CTRL_COUNT; cid++) {
                bool isDisabled = (cid >= CTRL_CHIP0 && cid <= CTRL_CHIP4 && IsCurrentModeLocked());
                bool hov = (!isDisabled && g_dragSliderCtrl == CTRL_NONE && g_hoverCtrl == cid &&
                            (g_pressedCtrl == CTRL_NONE || g_pressedCtrl == cid));
                bool prs = (!isDisabled && g_pressedCtrl == cid && g_hoverCtrl == cid);
                MoriaUI::UpdateButtonAnim(g_btnAnim[cid], hov, prs, dt);
            }

            bool curActive = (currentMode == MODE_ALARM) ? isAlarmActive : isTimerActive;
            g_modeBlend            = MoriaUI::SmoothExp(g_modeBlend, (currentMode == MODE_ALARM) ? 1.0f : 0.0f, 15.0f, dt);
            g_modeHoverSleep       = MoriaUI::SmoothExp(g_modeHoverSleep, (g_hoverCtrl == CTRL_MODE_SLEEP) ? 1.0f : 0.0f, 14.0f, dt);
            g_modeHoverAlarm       = MoriaUI::SmoothExp(g_modeHoverAlarm, (g_hoverCtrl == CTRL_MODE_ALARM) ? 1.0f : 0.0f, 14.0f, dt);
            g_activeBlend          = MoriaUI::SmoothExp(g_activeBlend, curActive ? 1.0f : 0.0f, 9.0f, dt);
            g_chevronAngle         = MoriaUI::SmoothExp(g_chevronAngle, showSettings ? 180.0f : 0.0f, 13.0f, dt);
            g_langBlend            = MoriaUI::SmoothExp(g_langBlend, isEnglish ? 1.0f : 0.0f, 16.0f, dt);
            g_startupBlend         = MoriaUI::SmoothExp(g_startupBlend, isStartupEnabled ? 1.0f : 0.0f, 16.0f, dt);
            g_hotkeyBlend          = MoriaUI::SmoothExp(g_hotkeyBlend, globalHotkeyEnabled ? 1.0f : 0.0f, 16.0f, dt);
            g_stabBlend            = MoriaUI::SmoothExp(g_stabBlend, (float)settingsTab, 17.0f, dt);
            g_pwrBlend             = MoriaUI::SmoothExp(g_pwrBlend, (float)powerAction, 17.0f, dt);
            g_fadeOutBlend         = MoriaUI::SmoothExp(g_fadeOutBlend, sleepFadeOutEnabled ? 1.0f : 0.0f, 16.0f, dt);
            g_mediaPauseBlend      = MoriaUI::SmoothExp(g_mediaPauseBlend, mediaPauseEnabled ? 1.0f : 0.0f, 16.0f, dt);
            g_melodyBlend          = MoriaUI::SmoothExp(g_melodyBlend, (float)alarmMelody, 17.0f, dt);
            g_alarmVolHoverBlend   = MoriaUI::SmoothExp(g_alarmVolHoverBlend, (g_hoverCtrl == CTRL_ALARM_VOL_SLIDER || g_dragSliderCtrl == CTRL_ALARM_VOL_SLIDER) ? 1.0f : 0.0f, 14.0f, dt);
            g_fireBlend            = MoriaUI::SmoothExp(g_fireBlend, audioFireEnabled ? 1.0f : 0.0f, 16.0f, dt);
            g_rainBlend            = MoriaUI::SmoothExp(g_rainBlend, audioRainEnabled ? 1.0f : 0.0f, 16.0f, dt);
            g_rainModeBlend        = MoriaUI::SmoothExp(g_rainModeBlend, (float)audioRainMode, 17.0f, dt);
            g_fsToggleBlend        = MoriaUI::SmoothExp(g_fsToggleBlend, fullscreenSleepEnabled ? 1.0f : 0.0f, 16.0f, dt);
            g_fsMultiMonBlend      = MoriaUI::SmoothExp(g_fsMultiMonBlend, fullscreenDimOtherMonitors ? 1.0f : 0.0f, 16.0f, dt);
            g_fsThemeBlend         = MoriaUI::SmoothExp(g_fsThemeBlend, fullscreenUseCustomImg ? 1.0f : 0.0f, 17.0f, dt);
            g_inputFocusBlend      = MoriaUI::SmoothExp(g_inputFocusBlend, (g_inputHasFocus && !IsCurrentModeLocked()) ? 1.0f : 0.0f, 13.0f, dt);
            g_sliderHoverBlend     = MoriaUI::SmoothExp(g_sliderHoverBlend, (g_hoverCtrl == CTRL_SLIDER || g_dragSliderCtrl == CTRL_SLIDER) ? 1.0f : 0.0f, 14.0f, dt);
            g_fireSliderHoverBlend = MoriaUI::SmoothExp(g_fireSliderHoverBlend, (g_hoverCtrl == CTRL_FIRE_SLIDER || g_dragSliderCtrl == CTRL_FIRE_SLIDER) ? 1.0f : 0.0f, 14.0f, dt);
            g_rainSliderHoverBlend = MoriaUI::SmoothExp(g_rainSliderHoverBlend, (g_hoverCtrl == CTRL_RAIN_SLIDER || g_dragSliderCtrl == CTRL_RAIN_SLIDER) ? 1.0f : 0.0f, 14.0f, dt);
            g_statusFade           = MoriaUI::SmoothExp(g_statusFade, 1.0f, 10.0f, dt);

            // Hazır süre kayan seçim halosu (spring-glide)
            {
                const int* pr = ActivePresets();
                int selIdx = -1;
                if (currentMode == MODE_ALARM) {
                    int pMin = -1;
                    bool isClk = false, isVal = false;
                    if (isAlarmActive || isAlarmRinging) {
                        int refM = (alarmTotalSec % 60 == 0) ? (alarmTotalSec / 60) : -1;
                        for (int i = 0; i < 5; i++) if (pr[i] == refM) { selIdx = i; break; }
                    } else {
                        ReadAlarmSecondsFromEdit(&isClk, &isVal, &pMin);
                        if (!isClk && isVal && pMin > 0) {
                            for (int i = 0; i < 5; i++) if (pr[i] == pMin) { selIdx = i; break; }
                        }
                    }
                } else {
                    bool mel = false, valid = false;
                    int curMin = isTimerActive ? lastMinutes : ReadMinutesFromEdit(&mel, &valid);
                    if (!mel && (isTimerActive || valid)) {
                        for (int i = 0; i < 5; i++) {
                            if (pr[i] == curMin) { selIdx = i; break; }
                        }
                    }
                }
                if (selIdx >= 0) {
                    float targetX = 72.0f + selIdx * 44.0f;
                    if (!g_chipSelInit) { g_chipSelX = targetX; g_chipSelInit = true; }
                    else g_chipSelX = MoriaUI::SmoothExp(g_chipSelX, targetX, 17.0f, dt);
                    g_chipSelAlpha = MoriaUI::SmoothExp(g_chipSelAlpha, 1.0f, 14.0f, dt);
                } else {
                    g_chipSelAlpha = MoriaUI::SmoothExp(g_chipSelAlpha, 0.0f, 14.0f, dt);
                }
            }

            // İlerleme çubuğu yumuşak interpolasyonu
            float targetProg = 0.0f;
            if (currentMode == MODE_ALARM) {
                if (isAlarmRinging) targetProg = 1.0f;
                else if (isAlarmActive && alarmTotalSec > 0) {
                    targetProg = MoriaUI::ClampF(1.0f - (float)alarmRemainingSec / (float)alarmTotalSec, 0.0f, 1.0f);
                }
            } else {
                if (isTimerActive && totalSeconds > 0) {
                    targetProg = MoriaUI::ClampF(1.0f - (float)remainingSeconds / (float)totalSeconds, 0.0f, 1.0f);
                }
            }
            g_displayProgress = MoriaUI::SmoothExp(g_displayProgress, targetProg, 8.0f, dt);

            float flyEmber = (audioFireEnabled && (isTimerActive || audioPreviewOn)) ? (audioFireVol / 100.0f) : 0.0f;
            g_flyoutParticles.Update(dt, flyEmber, 0.0f, audioRainMode);

            InvalidateRect(hwnd, NULL, FALSE);
            UpdateWindow(hwnd);
            InterlockedExchange(&g_framePending, 0);
            return 0;
        }

        case WM_TIMER: {
            if (wp == ID_TIMER) {
                bool trayDirty = false;
                if (isTimerActive) {
                    int left = (int)difftime(endTime, time(NULL));
                    if (left > 0) {
                        if (left != remainingSeconds) {
                            remainingSeconds = left;
                            if (currentMode == MODE_SLEEP) UpdateStatusText(false);
                            if (sleepFadeOutEnabled) SyncAudioEngine();
                            // Kapatma modunda son 2 saniyede medyayı duraklat (OS uygulamaları kapatmadan önce)
                            if (powerAction == PWR_SHUTDOWN && mediaPauseEnabled && !g_mediaPausedThisRun && remainingSeconds <= 2) {
                                g_mediaPausedThisRun = true;
                                SendMediaPlayPause();
                            }
                            trayDirty = true;
                            if (remainingSeconds <= 60 && !warnedOneMinute) {
                                warnedOneMinute = true;
                                ShowTrayBalloon(Tr(S_WARN_TITLE), Tr(S_WARN_MSG));
                            }
                        }
                    } else {
                        ExecuteSleepExpiry();
                        trayDirty = true;
                    }
                }
                if (isAlarmActive) {
                    int left = (int)difftime(alarmEndTime, time(NULL));
                    if (left > 0) {
                        if (left != alarmRemainingSec) {
                            alarmRemainingSec = left;
                            if (currentMode == MODE_ALARM) UpdateStatusText(false);
                            trayDirty = true;
                        }
                    } else {
                        TriggerAlarmRing();
                        trayDirty = false;
                    }
                }
                EnsureTimerRunning();
                if (trayDirty) UpdateTray();
            }
            else if (wp == ID_AUTOHIDE) {
                KillTimer(hwnd, ID_AUTOHIDE);
                StartHideFlyout();
            }
            break;
        }

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdcWindow = BeginPaint(hwnd, &ps);
            float s = g_s;

            RECT rcClient;
            GetClientRect(hwnd, &rcClient);
            int clientW = rcClient.right, clientH = rcClient.bottom;
            if (clientW <= 0 || clientH <= 0) { EndPaint(hwnd, &ps); break; }

            // Kalıcı arka tampon (her karede kernel bitmap tahsisi YOK!)
            EnsureBackBuffer(hdcWindow, clientW, clientH);
            HDC hdc = g_backDC;
            HGDIOBJ origFont = GetCurrentObject(hdc, OBJ_FONT);

            // 0. DWM şeffaf anahtar rengiyle temizle (SW_HIDE->SW_SHOW veya boyut değişiminde tam tampon temizliği şart!)
            static int s_prevDoorH = 0;
            int curDoorH = PX(currentBaseH);
            if (curDoorH > clientH) curDoorH = clientH;
            int dirtyH = (curDoorH > s_prevDoorH) ? curDoorH : s_prevDoorH;
            if ((int)ps.rcPaint.bottom > dirtyH) dirtyH = (int)ps.rcPaint.bottom;
            if (g_forceFullClear || s_prevDoorH == 0) {
                dirtyH = clientH;
                g_forceFullClear = false;
            }
            if (dirtyH > clientH) dirtyH = clientH;
            s_prevDoorH = curDoorH;

            RECT rcDirty = { 0, 0, clientW, dirtyH };
            FillRect(hdc, &rcDirty, hChromaBrush);

            // Önbellekli kemer kırpma bölgesi
            HRGN hDoorClip = EnsureDoorClip(clientW, curDoorH);
            SelectClipRgn(hdc, hDoorClip);

            // 1. Önbellekli statik film kapısı mimarisini 0.03ms'de kopyala (DOKUNULMADI)
            int maxCacheH = PX((float)H_EXP);
            EnsureArtCache(hdcWindow, clientW, maxCacheH, s);
            BitBlt(hdc, 0, 0, clientW, curDoorH, g_artCacheDC, 0, 0, SRCCOPY);

            SetBkMode(hdc, TRANSPARENT);
            SelectObject(hdc, GetStockObject(NULL_BRUSH));

            double timeMs = NowMs();
            double pulse = 0.72 + 0.28 * sin(timeMs * 0.0025);

            double rippleBoost = 0.0;
            if (rippleStartMs > 0.0) {
                double elapsed = (timeMs - rippleStartMs) / 900.0;
                if (elapsed < 1.0) rippleBoost = sin(elapsed * PI_F) * 0.35;
                else rippleStartMs = 0.0;
            }
            double pGlow = pulse + rippleBoost;
            if (pGlow > 1.15) pGlow = 1.15;

            auto cClamp = [](double v) -> BYTE { return (BYTE)(v < 0 ? 0 : (v > 255 ? 255 : v)); };
            COLORREF auraGlow  = RGB(cClamp(15 * pGlow), cClamp(34 * pGlow), cClamp(52 * pGlow));
            COLORREF outerGlow = RGB(cClamp(42 * pGlow), cClamp(88 * pGlow), cClamp(122 * pGlow));
            COLORREF midGlow   = RGB(cClamp(84 * pGlow), cClamp(165 * pGlow), cClamp(212 * pGlow));
            COLORREF coreGlow  = RGB(cClamp(145 * pGlow), cClamp(230 * pGlow), cClamp(255 * pGlow));
            COLORREF crispGlow = RGB(220, 248, 255);

            float baseH = currentBaseH;
            float x1 = 4.0f * s, x2 = (W_BASE - 4.0f) * s;
            float yArcTop = 4.0f * s;
            float yBottom = (baseH - 4.0f) * s;
            float cxF = (W_BASE * 0.5f) * s;

            // 2. ANA MORİA KAPISI DIŞ ÇERÇEVE IŞIMASI (GDI+ ile 200Hz/360Hz'de 0.08ms, pürüzsüz anti-aliased!)
            {
                Gdiplus::Graphics gRim(hdc);
                gRim.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
                float aw = x2 - x1;
                float aMid = yArcTop + aw * 0.5f;
                Gdiplus::GraphicsPath rimP;
                rimP.AddLine(x1, yBottom, x1, aMid);
                rimP.AddArc(x1, yArcTop, aw, aw, 180.0f, 180.0f);
                rimP.AddLine(x2, aMid, x2, yBottom);
                rimP.CloseFigure();

                auto drawRim = [&](float pw, COLORREF col) {
                    Gdiplus::Pen pen(Gdiplus::Color(255, GetRValue(col), GetGValue(col), GetBValue(col)), pw);
                    pen.SetLineJoin(Gdiplus::LineJoinRound);
                    gRim.DrawPath(&pen, &rimP);
                };
                drawRim(8.0f * s, auraGlow);
                drawRim(4.0f * s, outerGlow);
                drawRim(2.0f * s, midGlow);
                drawRim(1.0f,     coreGlow);

                // Alt sütun kaideleri ve eşik çizgisi
                Gdiplus::Pen pMid(Gdiplus::Color(255, GetRValue(midGlow), GetGValue(midGlow), GetBValue(midGlow)), 3.0f * s);
                Gdiplus::Pen pCore(Gdiplus::Color(255, GetRValue(crispGlow), GetGValue(crispGlow), GetBValue(crispGlow)), 1.0f);
                gRim.DrawLine(&pMid,  PXF(30.0f), yBottom - 3.0f * s, PXF((float)(W_BASE - 30)), yBottom - 3.0f * s);
                gRim.DrawLine(&pCore, PXF(30.0f), yBottom - 3.0f * s, PXF((float)(W_BASE - 30)), yBottom - 3.0f * s);
            }

            // Saat yönünde dönen Tengwar rünleri, 7 Yıldız, Alt Usta Mührü
            DrawFlowingInscriptionFastGDI(hdc, s, x1, x2, 176.0f * s, yBottom, timeMs, midGlow, coreGlow);
            DrawSevenStarsFastGDI(hdc, s, cxF, 162.0f * s, timeMs, midGlow, crispGlow, 108.0f);
            DrawMakerMarkFastGDI(hdc, s, cxF, yBottom - 20.0f * s, midGlow, coreGlow);

            // --- Başlık (kayan parıltı ile — önbellekli kırpma bölgesiyle 240Hz/360Hz dostu)
            SelectObject(hdc, hFontTitle);
            RECT rTitle = { 0, PX((float)Y_TITLE), PX((float)W_BASE), PX((float)Y_TITLE + 40) };
            std::wstring titleStr = L"M.O.R.I.A.";
            if (!g_titleClipRgn || fabsf(g_titleClipS - s) > 0.001f) {
                FreeTitleClipCache();
                SIZE sz;
                GetTextExtentPoint32W(hdc, titleStr.c_str(), (int)titleStr.length(), &sz);
                g_titleTextX = (int)((PX((float)W_BASE) - sz.cx) / 2);
                g_titleTextY = rTitle.top + ((rTitle.bottom - rTitle.top) - sz.cy) / 2;
                BeginPath(hdc);
                TextOutW(hdc, g_titleTextX, g_titleTextY, titleStr.c_str(), (int)titleStr.length());
                EndPath(hdc);
                g_titleClipRgn = PathToRegion(hdc);
                g_titleClipS = s;
            }
            SetTextColor(hdc, COLOR_ITHILDIN);
            TextOutW(hdc, g_titleTextX, g_titleTextY, titleStr.c_str(), (int)titleStr.length());

            if (g_titleClipRgn) {
                SelectClipRgn(hdc, g_titleClipRgn);
                double phase = fmod(timeMs, 3000.0) / 3000.0;
                int sx = (int)(-60 * s + phase * 480 * s);
                POINT pts[4] = {
                    Pt((float)(sx + 25 * s), (float)rTitle.top), Pt((float)(sx + 45 * s), (float)rTitle.top),
                    Pt((float)(sx - 15 * s), (float)rTitle.bottom), Pt((float)(sx - 35 * s), (float)rTitle.bottom)
                };
                BrushScope br(hdc, RGB(230, 252, 255));
                HGDIOBJ oldPen = SelectObject(hdc, GetStockObject(NULL_PEN));
                Polygon(hdc, pts, 4);
                SelectObject(hdc, oldPen);
                SelectClipRgn(hdc, hDoorClip);
            }

            // =================================================================
            //  YENİ VEKTÖREL GDI+ ARAYÜZ KATMANI (Tek Geçişte Anti-Aliased)
            // =================================================================
            bool modeLocked = IsCurrentModeLocked();
            bool isMellonTyped = false, isNumValid = false, isAlarmClock = false;
            int editMinutes = 60, alarmPreviewSec = lastAlarmMinutes * 60, alarmPresetMin = -1;
            int selectedPresetIdx = -1;
            const int* activePresets = ActivePresets();
            if (currentMode == MODE_ALARM) {
                alarmPreviewSec = ReadAlarmSecondsFromEdit(&isAlarmClock, &isNumValid, &alarmPresetMin);
                int refMin = (isAlarmActive || isAlarmRinging)
                    ? ((alarmTotalSec % 60 == 0) ? (alarmTotalSec / 60) : -1)
                    : (isAlarmClock ? -1 : alarmPresetMin);
                for (int i = 0; i < 5; i++) {
                    if (activePresets[i] == refMin) { selectedPresetIdx = i; break; }
                }
            } else {
                editMinutes = ReadMinutesFromEdit(&isMellonTyped, &isNumValid);
                int refMin = isTimerActive ? lastMinutes : editMinutes;
                if (!isMellonTyped && (isTimerActive || isNumValid)) {
                    for (int i = 0; i < 5; i++) {
                        if (activePresets[i] == refMin) { selectedPresetIdx = i; break; }
                    }
                }
            }

            float drawerP = DrawerProgress();
            float drawerAlpha = MoriaUI::ClampF((drawerP - 0.12f) / 0.88f, 0.0f, 1.0f);
            float drawerSlide = (1.0f - drawerAlpha) * (-8.0f * s);
            float r1X = 0, r1Y = 0, r1W = 0, r1H = 0;
            float r2X = 0, r2Y = 0, r2W = 0, r2H = 0;
            float r3X = 0, r3Y = 0, r3W = 0, r3H = 0;
            float r4X = 0, r4Y = 0, r4W = 0, r4H = 0;
            float r5X = 0, r5Y = 0, r5W = 0, r5H = 0;

            {
                Gdiplus::Graphics g(hdc);
                g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
                g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);

                // -1. Arka Plan Durin Tema Partikülleri (metin ve butonların arkasında, okunurluğu %100 korur)
                float flyEmber = (audioFireEnabled && (isTimerActive || audioPreviewOn)) ? (audioFireVol / 100.0f) : 0.0f;
                g_flyoutParticles.Render(g, (float)clientW, (float)curDoorH, s,
                                         0.72f, g_modeBlend, flyEmber, 0.0f, audioRainMode);

                // 0. Mod Seçici (Uyku | Alarm — Pahlı Elf Kristal Rayı + Sheen & Ripple)
                MoriaUI::DrawModeSwitcher(g, PXF(102.0f), PXF((float)Y_MODE), PXF(156.0f), PXF(22.0f), s,
                                          g_modeBlend, g_modeHoverSleep, g_modeHoverAlarm,
                                          isTimerActive, isAlarmActive, isAlarmRinging, timeMs,
                                          &g_btnAnim[CTRL_MODE_SLEEP], &g_btnAnim[CTRL_MODE_ALARM],
                                          (g_showFocusRing && g_focusedCtrl == CTRL_MODE_SLEEP),
                                          (g_showFocusRing && g_focusedCtrl == CTRL_MODE_ALARM));

                // A. İlerleme Çubuğu
                bool progActive = (currentMode == MODE_ALARM) ? (isAlarmActive || isAlarmRinging) : isTimerActive;
                bool urgent = (currentMode == MODE_ALARM)
                    ? (isAlarmRinging || (isAlarmActive && alarmRemainingSec <= 60))
                    : (isTimerActive && remainingSeconds <= 60);
                MoriaUI::DrawProgressBarGdip(g, PXF(86.0f), PXF(274.0f), PXF((float)Y_BAR), s,
                                             g_displayProgress, progActive, urgent, timeMs, g_modeBlend);

                // B. Hazır Süre Rayı, Kayan Seçim Halosu ve 5 Mücevher Çip
                MoriaUI::DrawPresetRail(g, PXF(68.0f), PXF((float)Y_CHIPS), PXF(224.0f), PXF(26.0f), s, modeLocked);
                MoriaUI::DrawSlidingChipIndicator(g, PXF(g_chipSelX), PXF((float)Y_CHIPS + 2.0f),
                                                  PXF(40.0f), PXF(22.0f), s, g_chipSelAlpha, modeLocked, g_modeBlend);
                for (int i = 0; i < 5; i++) {
                    int cid = CTRL_CHIP0 + i;
                    RectF cr = GetCtrlRect(cid);
                    MoriaUI::DrawPresetChipSurface(g, cr.x, cr.y, cr.w, cr.h, s,
                                                   g_btnAnim[cid], (i == selectedPresetIdx),
                                                   (g_showFocusRing && g_focusedCtrl == cid), modeLocked, g_modeBlend);
                }

                // C. Dakika Giriş Madalyonu (Fëanor Yıldızı Üzerinde)
                RectF ir = GetCtrlRect(CTRL_INPUT);
                MoriaUI::DrawInputMedallion(g, ir.x, ir.y, ir.w, ir.h, s,
                                            g_inputFocusBlend, (currentMode == MODE_SLEEP && !isTimerActive && isMellonTyped),
                                            modeLocked, (float)pulse, g_modeBlend);

                // D. Ana Aksiyon Butonu (Alarm çalarken Sustur+Ertele; Uyku aktifken İptal +15 dk bölünmüş Elf kalkanı)
                if (currentMode == MODE_ALARM && isAlarmRinging) {
                    RectF rDis = GetCtrlRect(CTRL_RING_DISMISS);
                    RectF rSnz = GetCtrlRect(CTRL_RING_SNOOZE);
                    MoriaUI::DrawRingingButton(g, rDis.x, rDis.y, rDis.w, rDis.h, s,
                                               g_btnAnim[CTRL_RING_DISMISS], true,
                                               (g_showFocusRing && g_focusedCtrl == CTRL_RING_DISMISS), timeMs);
                    MoriaUI::DrawRingingButton(g, rSnz.x, rSnz.y, rSnz.w, rSnz.h, s,
                                               g_btnAnim[CTRL_RING_SNOOZE], false,
                                               (g_showFocusRing && g_focusedCtrl == CTRL_RING_SNOOZE), timeMs);
                } else if (currentMode == MODE_SLEEP && isTimerActive) {
                    RectF ar = GetCtrlRect(CTRL_ACTION);
                    MoriaUI::DrawActionCrestButton(g, ar.x, ar.y, ar.w, ar.h, s,
                                                   g_btnAnim[CTRL_ACTION], g_activeBlend,
                                                   (g_showFocusRing && g_focusedCtrl == CTRL_ACTION),
                                                   timeMs, (float)pulse, 0.0f);
                    RectF er = GetCtrlRect(CTRL_SLEEP_EXTEND);
                    MoriaUI::DrawActionCrestButton(g, er.x, er.y, er.w, er.h, s,
                                                   g_btnAnim[CTRL_SLEEP_EXTEND], 0.0f,
                                                   (g_showFocusRing && g_focusedCtrl == CTRL_SLEEP_EXTEND),
                                                   timeMs, (float)pulse, 0.0f);
                } else {
                    RectF ar = GetCtrlRect(CTRL_ACTION);
                    MoriaUI::DrawActionCrestButton(g, ar.x, ar.y, ar.w, ar.h, s,
                                                   g_btnAnim[CTRL_ACTION], g_activeBlend,
                                                   (g_showFocusRing && g_focusedCtrl == CTRL_ACTION),
                                                   timeMs, (float)pulse, g_modeBlend);
                }

                // E. Ayarlar Kapsül Butonu + Dönen Ok + Kanat Çizgileri
                RectF sr = GetCtrlRect(CTRL_SETTINGS);
                MoriaUI::DrawSettingsPillButton(g, sr.x, sr.y, sr.w, sr.h, s,
                                                g_btnAnim[CTRL_SETTINGS], g_chevronAngle,
                                                (g_showFocusRing && g_focusedCtrl == CTRL_SETTINGS),
                                                PXF(70.0f), PXF(290.0f));

                // F. Ayarlar Çekmecesi — 4 Estetik Sekme (Genel | Güç | Ses | Ekran)
                if (drawerAlpha > 0.01f) {
                    // Üst ince degrade ayırıcı
                    Gdiplus::LinearGradientBrush sepBr(
                        Gdiplus::PointF(PXF(76.0f), PXF((float)Y_SEP)),
                        Gdiplus::PointF(PXF(284.0f), PXF((float)Y_SEP)),
                        Gdiplus::Color(0, 95, 165, 210),
                        Gdiplus::Color(0, 95, 165, 210)
                    );
                    Gdiplus::Color sepCols[3] = {
                        Gdiplus::Color(0, 90, 165, 210),
                        Gdiplus::Color(MoriaUI::ClampB(125.0f * drawerAlpha), 130, 215, 250),
                        Gdiplus::Color(0, 90, 165, 210)
                    };
                    Gdiplus::REAL sepPos[3] = { 0.0f, 0.5f, 1.0f };
                    sepBr.SetInterpolationColors(sepCols, sepPos, 3);
                    Gdiplus::Pen sepPen(&sepBr, 1.0f * s);
                    g.DrawLine(&sepPen, PXF(76.0f), PXF((float)Y_SEP), PXF(284.0f), PXF((float)Y_SEP));

                    // 4 Alt Sekme Çubuğu (Genel | Güç | Ses | Ekran)
                    int stabHover = (g_hoverCtrl >= CTRL_STAB0 && g_hoverCtrl <= CTRL_STAB3) ? (g_hoverCtrl - CTRL_STAB0) : -1;
                    int stabFocus = (g_showFocusRing && g_focusedCtrl >= CTRL_STAB0 && g_focusedCtrl <= CTRL_STAB3) ? (g_focusedCtrl - CTRL_STAB0) : -1;
                    MoriaUI::DrawSegmentedBar(g, PXF(70.0f), PXF((float)Y_STAB) + drawerSlide, PXF(220.0f), PXF(22.0f),
                                              s, 4, g_stabBlend, stabHover, drawerAlpha, COLOR_ITHILDIN,
                                              &g_btnAnim[CTRL_STAB0], stabFocus);

                    float a1 = MoriaUI::ClampF(drawerAlpha * 1.25f, 0.0f, 1.0f);
                    float a2 = MoriaUI::ClampF((drawerAlpha - 0.06f) / 0.94f, 0.0f, 1.0f);
                    float a3 = MoriaUI::ClampF((drawerAlpha - 0.11f) / 0.89f, 0.0f, 1.0f);
                    float a4 = MoriaUI::ClampF((drawerAlpha - 0.16f) / 0.84f, 0.0f, 1.0f);
                    float a5 = MoriaUI::ClampF((drawerAlpha - 0.20f) / 0.80f, 0.0f, 1.0f);

                    if (settingsTab == STAB_GENERAL) {
                        RectF lr = GetCtrlRect(CTRL_LANG, drawerSlide * DrawerRowSlideFactor(CTRL_LANG));
                        MoriaUI::DrawSettingsRowBase(g, lr.x, lr.y, lr.w, lr.h, s,
                                                     g_btnAnim[CTRL_LANG], (g_showFocusRing && g_focusedCtrl == CTRL_LANG),
                                                     a1, r1X, r1Y, r1W, r1H);
                        MoriaUI::DrawLangSegmentedBadge(g, r1X, r1Y, r1W, r1H, s, g_langBlend, a1);

                        if (a2 > 0.01f) {
                            RectF str = GetCtrlRect(CTRL_STARTUP, drawerSlide * DrawerRowSlideFactor(CTRL_STARTUP));
                            MoriaUI::DrawSettingsRowBase(g, str.x, str.y, str.w, str.h, s,
                                                         g_btnAnim[CTRL_STARTUP], (g_showFocusRing && g_focusedCtrl == CTRL_STARTUP),
                                                         a2, r2X, r2Y, r2W, r2H);
                            MoriaUI::DrawStartupToggleSwitch(g, r2X, r2Y, r2W, r2H, s, g_startupBlend, a2);
                        }
                        if (a3 > 0.01f) {
                            RectF hr = GetCtrlRect(CTRL_HOTKEY, drawerSlide * DrawerRowSlideFactor(CTRL_HOTKEY));
                            MoriaUI::DrawSettingsRowBase(g, hr.x, hr.y, hr.w, hr.h, s,
                                                         g_btnAnim[CTRL_HOTKEY], (g_showFocusRing && g_focusedCtrl == CTRL_HOTKEY),
                                                         a3, r3X, r3Y, r3W, r3H);
                            MoriaUI::DrawStartupToggleSwitch(g, r3X, r3Y, r3W, r3H, s, g_hotkeyBlend, a3);
                        }
                        if (a5 > 0.01f) {
                            float opNorm = (float)(opacityVal - 30) / 70.0f;
                            MoriaUI::DrawOpacitySliderGdip(g, PXF(82.0f), PXF(278.0f),
                                                           PXF((float)Y_OPSLIDER) + drawerSlide * DrawerRowSlideFactor(CTRL_SLIDER),
                                                           s, opNorm, g_sliderHoverBlend, (g_dragSliderCtrl == CTRL_SLIDER), a5);
                        }
                    } else if (settingsTab == STAB_POWER) {
                        // Satır 1: 4 Güç Eylemi (Kapat | Uyku | Hazırda | Ekran)
                        int pwrHov = (g_hoverCtrl >= CTRL_PWR0 && g_hoverCtrl <= CTRL_PWR3) ? (g_hoverCtrl - CTRL_PWR0) : -1;
                        int pwrFoc = (g_showFocusRing && g_focusedCtrl >= CTRL_PWR0 && g_focusedCtrl <= CTRL_PWR3) ? (g_focusedCtrl - CTRL_PWR0) : -1;
                        MoriaUI::DrawSegmentedBar(g, PXF(70.0f), PXF((float)Y_SET_R1 + 1.0f) + drawerSlide * DrawerRowSlideFactor(CTRL_PWR0),
                                                  PXF(220.0f), PXF(24.0f), s, 4, g_pwrBlend, pwrHov, a1, COLOR_ITHILDIN,
                                                  &g_btnAnim[CTRL_PWR0], pwrFoc);

                        // Satır 2: Son 3 dk Ses Sönümü toggle
                        if (a2 > 0.01f) {
                            RectF fdr = GetCtrlRect(CTRL_FADEOUT, drawerSlide * DrawerRowSlideFactor(CTRL_FADEOUT));
                            MoriaUI::DrawSettingsRowBase(g, fdr.x, fdr.y, fdr.w, fdr.h, s,
                                                         g_btnAnim[CTRL_FADEOUT], (g_showFocusRing && g_focusedCtrl == CTRL_FADEOUT),
                                                         a2, r2X, r2Y, r2W, r2H, COLOR_ITHILDIN);
                            MoriaUI::DrawStartupToggleSwitch(g, r2X, r2Y, r2W, r2H, s, g_fadeOutBlend, a2, COLOR_ITHILDIN);
                        }

                        // Satır 3: Medyayı Duraklat toggle
                        if (a3 > 0.01f) {
                            RectF mpr = GetCtrlRect(CTRL_MEDIAPAUSE, drawerSlide * DrawerRowSlideFactor(CTRL_MEDIAPAUSE));
                            MoriaUI::DrawSettingsRowBase(g, mpr.x, mpr.y, mpr.w, mpr.h, s,
                                                         g_btnAnim[CTRL_MEDIAPAUSE], (g_showFocusRing && g_focusedCtrl == CTRL_MEDIAPAUSE),
                                                         a3, r3X, r3Y, r3W, r3H, COLOR_ITHILDIN);
                            MoriaUI::DrawStartupToggleSwitch(g, r3X, r3Y, r3W, r3H, s, g_mediaPauseBlend, a3, COLOR_ITHILDIN);
                        }

                        // Satır 4: Alarm Sesi (Altın Laurelin satır içi kristal kaydırıcı)
                        if (a4 > 0.01f) {
                            MoriaUI::AnimButtonState avSt = {};
                            avSt.hover = g_alarmVolHoverBlend * 0.7f;
                            float ry4 = PXF((float)Y_SET_R4) + drawerSlide * DrawerRowSlideFactor(CTRL_ALARM_VOL_SLIDER);
                            MoriaUI::DrawSettingsRowBase(g, PXF(70.0f), ry4, PXF(220.0f), PXF(26.0f), s,
                                                         avSt, false, a4, r4X, r4Y, r4W, r4H, COLOR_GOLD);
                            MoriaUI::DrawInlineVolumeSlider(g, PXF(152.0f), PXF(276.0f), r4Y + r4H * 0.5f, s,
                                                            alarmVol / 100.0f, (alarmVol > 0),
                                                            g_alarmVolHoverBlend, a4, COLOR_GOLD);
                        }

                        // Satır 5: 3 Alarm Melodisi (Mithril | Elf Arpı | Boru)
                        if (a5 > 0.01f) {
                            int melHov = (g_hoverCtrl >= CTRL_MELODY0 && g_hoverCtrl <= CTRL_MELODY2) ? (g_hoverCtrl - CTRL_MELODY0) : -1;
                            int melFoc = (g_showFocusRing && g_focusedCtrl >= CTRL_MELODY0 && g_focusedCtrl <= CTRL_MELODY2) ? (g_focusedCtrl - CTRL_MELODY0) : -1;
                            MoriaUI::DrawSegmentedBar(g, PXF(70.0f), PXF((float)Y_SET_R5 + 1.0f) + drawerSlide * DrawerRowSlideFactor(CTRL_MELODY0),
                                                      PXF(220.0f), PXF(24.0f), s, 3, g_melodyBlend, melHov, a5, COLOR_GOLD,
                                                      &g_btnAnim[CTRL_MELODY0], melFoc);
                        }
                    } else if (settingsTab == STAB_SOUND) {
                        // Satır 1: Şömine (satır içi kristal elmas kaydırıcı + kehribar toggle)
                        RectF fr = GetCtrlRect(CTRL_FIRE_TOGGLE, drawerSlide * DrawerRowSlideFactor(CTRL_FIRE_TOGGLE));
                        MoriaUI::AnimButtonState fireSt = g_btnAnim[CTRL_FIRE_TOGGLE];
                        if (g_fireSliderHoverBlend * 0.7f > fireSt.hover) fireSt.hover = g_fireSliderHoverBlend * 0.7f;
                        MoriaUI::DrawSettingsRowBase(g, fr.x, fr.y, fr.w, fr.h, s, fireSt,
                                                     (g_showFocusRing && g_focusedCtrl == CTRL_FIRE_TOGGLE), a1, r1X, r1Y, r1W, r1H,
                                                     RGB(255, 174, 88));
                        MoriaUI::DrawInlineVolumeSlider(g, PXF(140.0f), PXF(232.0f), r1Y + r1H * 0.5f, s,
                                                        audioFireVol / 100.0f, audioFireEnabled,
                                                        g_fireSliderHoverBlend, a1, RGB(255, 174, 88));
                        MoriaUI::DrawStartupToggleSwitch(g, r1X, r1Y, r1W, r1H, s, g_fireBlend, a1, RGB(255, 174, 88));

                        // Satır 2: Yağmur (satır içi kristal elmas kaydırıcı + Ithildin toggle)
                        if (a2 > 0.01f) {
                            RectF rr = GetCtrlRect(CTRL_RAIN_TOGGLE, drawerSlide * DrawerRowSlideFactor(CTRL_RAIN_TOGGLE));
                            MoriaUI::AnimButtonState rainSt = g_btnAnim[CTRL_RAIN_TOGGLE];
                            if (g_rainSliderHoverBlend * 0.7f > rainSt.hover) rainSt.hover = g_rainSliderHoverBlend * 0.7f;
                            MoriaUI::DrawSettingsRowBase(g, rr.x, rr.y, rr.w, rr.h, s, rainSt,
                                                         (g_showFocusRing && g_focusedCtrl == CTRL_RAIN_TOGGLE), a2, r2X, r2Y, r2W, r2H,
                                                         COLOR_ITHILDIN);
                            MoriaUI::DrawInlineVolumeSlider(g, PXF(140.0f), PXF(232.0f), r2Y + r2H * 0.5f, s,
                                                            audioRainVol / 100.0f, audioRainEnabled,
                                                            g_rainSliderHoverBlend, a2, COLOR_ITHILDIN);
                            MoriaUI::DrawStartupToggleSwitch(g, r2X, r2Y, r2W, r2H, s, g_rainBlend, a2, COLOR_ITHILDIN);
                        }

                        // Satır 3: 3 Yağmur Modu (Araç İçi | Hafif | Fırtına — Pahlı Kristal Ray + Ripple)
                        if (a3 > 0.01f) {
                            int rmHov = (g_hoverCtrl >= CTRL_RAIN_M0 && g_hoverCtrl <= CTRL_RAIN_M2) ? (g_hoverCtrl - CTRL_RAIN_M0) : -1;
                            int rmFoc = (g_showFocusRing && g_focusedCtrl >= CTRL_RAIN_M0 && g_focusedCtrl <= CTRL_RAIN_M2) ? (g_focusedCtrl - CTRL_RAIN_M0) : -1;
                            MoriaUI::DrawSegmentedBar(g, PXF(70.0f), PXF((float)Y_SET_R3 + 1.0f) + drawerSlide * DrawerRowSlideFactor(CTRL_RAIN_M0),
                                                      PXF(220.0f), PXF(24.0f), s, 3, g_rainModeBlend, rmHov, a3, COLOR_ITHILDIN,
                                                      &g_btnAnim[CTRL_RAIN_M0], rmFoc);
                        }

                        // Satır 4: 3 Tek Tık Ses Sahnesi (Gece Yolu | Ocak | Fırtına)
                        if (a4 > 0.01f) {
                            int actScene = DetectActiveSoundScene();
                            COLORREF scAcc[3] = { COLOR_ITHILDIN, RGB(255, 174, 88), RGB(165, 210, 255) };
                            for (int c = 0; c < 3; c++) {
                                int cid = CTRL_SCENE0 + c;
                                RectF scR = GetCtrlRect(cid, drawerSlide * DrawerRowSlideFactor(cid));
                                MoriaUI::DrawDockCrystalButton(g, scR.x, scR.y, scR.w, scR.h, s,
                                                               g_btnAnim[cid], (actScene == c), scAcc[c], a4, false);
                                if (g_showFocusRing && g_focusedCtrl == cid) {
                                    Gdiplus::GraphicsPath fp;
                                    MoriaUI::AddChamferPath(fp, scR.x - 1.5f * s, scR.y - 1.5f * s, scR.w + 3.0f * s, scR.h + 3.0f * s, 7.0f * s);
                                    Gdiplus::Pen fPen(MoriaUI::ToGd(scAcc[c], 0.72f * a4), 1.0f * s);
                                    fPen.SetDashStyle(Gdiplus::DashStyleDot);
                                    g.DrawPath(&fPen, &fp);
                                }
                            }
                        }

                        // Satır 5: Ortam Sesini Dene / Durdur (elmas klipsli aksiyon satırı)
                        if (a5 > 0.01f) {
                            RectF pr = GetCtrlRect(CTRL_AUDIO_PREVIEW, drawerSlide * DrawerRowSlideFactor(CTRL_AUDIO_PREVIEW));
                            MoriaUI::DrawSettingsRowBase(g, pr.x, pr.y, pr.w, pr.h, s,
                                                         g_btnAnim[CTRL_AUDIO_PREVIEW],
                                                         (g_showFocusRing && g_focusedCtrl == CTRL_AUDIO_PREVIEW),
                                                         a5, r5X, r5Y, r5W, r5H,
                                                         audioPreviewOn ? COLOR_GOLD : COLOR_ITHILDIN, true);
                        }
                    } else if (settingsTab == STAB_SCREEN) {
                        // Satır 1: Tam Ekran Uyku toggle
                        RectF tr = GetCtrlRect(CTRL_FS_TOGGLE, drawerSlide * DrawerRowSlideFactor(CTRL_FS_TOGGLE));
                        MoriaUI::DrawSettingsRowBase(g, tr.x, tr.y, tr.w, tr.h, s,
                                                     g_btnAnim[CTRL_FS_TOGGLE],
                                                     (g_showFocusRing && g_focusedCtrl == CTRL_FS_TOGGLE),
                                                     a1, r1X, r1Y, r1W, r1H, COLOR_ITHILDIN);
                        MoriaUI::DrawStartupToggleSwitch(g, r1X, r1Y, r1W, r1H, s, g_fsToggleBlend, a1, COLOR_ITHILDIN);

                        // Satır 2: Diğer Ekranları Karart toggle
                        if (a2 > 0.01f) {
                            RectF mr = GetCtrlRect(CTRL_FS_MULTIMON, drawerSlide * DrawerRowSlideFactor(CTRL_FS_MULTIMON));
                            MoriaUI::DrawSettingsRowBase(g, mr.x, mr.y, mr.w, mr.h, s,
                                                         g_btnAnim[CTRL_FS_MULTIMON],
                                                         (g_showFocusRing && g_focusedCtrl == CTRL_FS_MULTIMON),
                                                         a2, r2X, r2Y, r2W, r2H, COLOR_ITHILDIN);
                            MoriaUI::DrawStartupToggleSwitch(g, r2X, r2Y, r2W, r2H, s, g_fsMultiMonBlend, a2, COLOR_ITHILDIN);
                        }

                        // Satır 3: Tema Seçici (Durin Kapısı | Özel Görsel — Pahlı Kristal Ray + Ripple)
                        if (a3 > 0.01f) {
                            int thHov = (g_hoverCtrl == CTRL_FS_THEME0) ? 0 : ((g_hoverCtrl == CTRL_FS_THEME1) ? 1 : -1);
                            int thFoc = (g_showFocusRing && (g_focusedCtrl == CTRL_FS_THEME0 || g_focusedCtrl == CTRL_FS_THEME1))
                                ? (g_focusedCtrl - CTRL_FS_THEME0) : -1;
                            MoriaUI::DrawSegmentedBar(g, PXF(70.0f), PXF((float)Y_SET_R3 + 1.0f) + drawerSlide * DrawerRowSlideFactor(CTRL_FS_THEME0),
                                                      PXF(220.0f), PXF(24.0f), s, 2, g_fsThemeBlend, thHov, a3, COLOR_ITHILDIN,
                                                      &g_btnAnim[CTRL_FS_THEME0], thFoc);
                        }

                        // Satır 4: Görsel Seç...
                        if (a4 > 0.01f) {
                            RectF br = GetCtrlRect(CTRL_FS_BROWSE, drawerSlide * DrawerRowSlideFactor(CTRL_FS_BROWSE));
                            MoriaUI::DrawSettingsRowBase(g, br.x, br.y, br.w, br.h, s,
                                                         g_btnAnim[CTRL_FS_BROWSE],
                                                         (g_showFocusRing && g_focusedCtrl == CTRL_FS_BROWSE),
                                                         a4, r4X, r4Y, r4W, r4H, COLOR_ITHILDIN, true);
                        }

                        // Satır 5: Tam Ekranı Önizle
                        if (a5 > 0.01f) {
                            RectF pv = GetCtrlRect(CTRL_FS_PREVIEW, drawerSlide * DrawerRowSlideFactor(CTRL_FS_PREVIEW));
                            MoriaUI::DrawSettingsRowBase(g, pv.x, pv.y, pv.w, pv.h, s,
                                                         g_btnAnim[CTRL_FS_PREVIEW],
                                                         (g_showFocusRing && g_focusedCtrl == CTRL_FS_PREVIEW),
                                                         a5, r5X, r5Y, r5W, r5H, COLOR_ITHILDIN, true);
                        }
                    }
                }
            }

            // =================================================================
            //  KESKİN CLEARTYPE METİN KATMANI (GDI)
            // =================================================================

            // --- Alt başlık (iki ağaç dalı arasına taşmadan hizalı)
            COLORREF subCol = MoriaUI::MixRGB(RGB(140, 200, 232), RGB(238, 198, 120), g_modeBlend);
            SetTextColor(hdc, subCol);
            SelectObject(hdc, hFontSub ? hFontSub : hFontSmall);
            {
                std::wstring sub = Tr(currentMode == MODE_ALARM ? S_SUB_ALARM : S_SUB);
                RECT r = { PX(76.0f), PX((float)Y_SUB), PX((float)W_BASE - 76.0f), PX((float)Y_SUB + 16.0f) };
                DrawTextW(hdc, sub.c_str(), -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            }

            // --- Mod Seçici Etiketleri (Uyku | Alarm)
            {
                SelectObject(hdc, hFontBadge);
                RectF rs = GetCtrlRect(CTRL_MODE_SLEEP);
                RectF ra = GetCtrlRect(CTRL_MODE_ALARM);
                RECT rSlp = { (LONG)(rs.x + 20.0f * s), (LONG)rs.y, (LONG)(rs.x + rs.w - 4.0f * s), (LONG)(rs.y + rs.h) };
                RECT rAlm = { (LONG)(ra.x + 20.0f * s), (LONG)ra.y, (LONG)(ra.x + ra.w - 4.0f * s), (LONG)(ra.y + ra.h) };
                SetTextColor(hdc, MoriaUI::MixRGB(RGB(232, 250, 255), RGB(126, 158, 184), g_modeBlend));
                std::wstring tSlp = Tr(S_MODE_SLEEP);
                DrawTextW(hdc, tSlp.c_str(), -1, &rSlp, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                SetTextColor(hdc, MoriaUI::MixRGB(RGB(126, 158, 184), RGB(255, 238, 186), g_modeBlend));
                std::wstring tAlm = Tr(S_MODE_ALARM);
                DrawTextW(hdc, tAlm.c_str(), -1, &rAlm, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            }

            // --- Büyük saat ("mellon" önizlemesi, Alarm çalma nabzı ve 100+ saat kompakt font desteği ile)
            {
                std::wstring tmStr;
                bool useCompact = false;
                bool useGlow = false;
                COLORREF tc = COLOR_TEXT;
                COLORREF glowTxt = outerGlow;

                bool isMellonMode = (!isTimerActive && isMellonTyped && currentMode != MODE_ALARM);
                if (currentMode == MODE_ALARM) {
                    if (isAlarmRinging) {
                        tmStr = L"00:00:00";
                        float rp = 0.5f + 0.5f * (float)sin(timeMs * 0.01);
                        tc = MoriaUI::MixRGB(COLOR_GOLD, COLOR_RED, rp);
                        glowTxt = RGB(135, 78, 20);
                        useGlow = true;
                    } else {
                        int showSec = isAlarmActive ? alarmRemainingSec : alarmPreviewSec;
                        tmStr = FormatHMS(showSec);
                        useCompact = (showSec >= 360000);
                        if (isAlarmActive) {
                            tc = (alarmRemainingSec <= 60) ? COLOR_RED : COLOR_GOLD;
                            glowTxt = (alarmRemainingSec <= 60) ? RGB(115, 32, 32) : RGB(122, 86, 24);
                            useGlow = true;
                        }
                    }
                } else if (isMellonMode) {
                    tmStr = L"MELLON";
                    tc = COLOR_ITHILDIN;
                    useCompact = true;
                    useGlow = true;
                } else {
                    int showSec = isTimerActive ? remainingSeconds : editMinutes * 60;
                    tmStr = FormatHMS(showSec);
                    useCompact = (showSec >= 360000); // 100+ saatte taşmayı önle
                    if (isTimerActive) {
                        tc = (remainingSeconds <= 60) ? COLOR_RED : COLOR_ITHILDIN;
                        glowTxt = (remainingSeconds <= 60) ? RGB(115, 32, 32) : outerGlow;
                        useGlow = true;
                    }
                }

                SelectObject(hdc, isMellonMode ? (hFontMellon ? hFontMellon : hFontTimeCompact) : (useCompact ? hFontTimeCompact : hFontTime));
                RECT r = { 0, PX((float)Y_TIME), PX((float)W_BASE), PX((float)Y_TIME + 46) };
                if (useGlow) {
                    SetTextColor(hdc, glowTxt);
                    RECT r1 = r; OffsetRect(&r1, -1, 0); DrawTextW(hdc, tmStr.c_str(), -1, &r1, DT_CENTER | DT_SINGLELINE | DT_VCENTER);
                    RECT r2 = r; OffsetRect(&r2, 1, 0);  DrawTextW(hdc, tmStr.c_str(), -1, &r2, DT_CENTER | DT_SINGLELINE | DT_VCENTER);
                }
                SetTextColor(hdc, tc);
                DrawTextW(hdc, tmStr.c_str(), -1, &r, DT_CENTER | DT_SINGLELINE | DT_VCENTER);
            }

            // --- Durum yazısı (değişimlerde yumuşak belirme)
            {
                COLORREF baseCol = COLOR_TEXT;
                if (currentMode == MODE_ALARM) {
                    if (isAlarmRinging) baseCol = COLOR_GOLD;
                    else if (isAlarmActive) baseCol = COLOR_GOLD;
                    else if (alarmStatus == 3) baseCol = COLOR_RED;
                } else {
                    if (currentStatus == 1 || currentStatus == 2) baseCol = COLOR_ITHILDIN;
                    else if (currentStatus == 3 || currentStatus == 4) baseCol = COLOR_RED;
                }
                SetTextColor(hdc, MoriaUI::MixRGB(RGB(14, 22, 30), baseCol, g_statusFade));
                SelectObject(hdc, hFontMed);
                RECT r = { PX(58), PX((float)Y_STATUS), PX((float)W_BASE - 58), PX((float)Y_STATUS + 22) };
                DrawTextW(hdc, statusText.c_str(), -1, &r, DT_CENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            }

            // --- Hazır Süre Çip Metinleri
            SelectObject(hdc, hFontChip);
            COLORREF chipAcc = MoriaUI::MixRGB(COLOR_ITHILDIN, COLOR_GOLD, g_modeBlend);
            for (int i = 0; i < 5; i++) {
                int cid = CTRL_CHIP0 + i;
                RectF cr = GetCtrlRect(cid);
                float yOff = modeLocked ? 0.0f : (g_btnAnim[cid].press * 1.0f * s - g_btnAnim[cid].hover * 0.6f * s);
                RECT r = { (LONG)cr.x, (LONG)(cr.y + yOff), (LONG)(cr.x + cr.w), (LONG)(cr.y + cr.h + yOff) };
                bool sel = (i == selectedPresetIdx);
                COLORREF tc = modeLocked
                    ? COLOR_MUTED
                    : (sel ? RGB(248, 250, 255) : MoriaUI::MixRGB(COLOR_TEXT, chipAcc, g_btnAnim[cid].hover));
                SetTextColor(hdc, tc);
                std::wstring txt = std::to_wstring(activePresets[i]) + L" " + Tr(S_UNIT);
                DrawTextW(hdc, txt.c_str(), -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            }

            // --- Dakika etiketi
            SetTextColor(hdc, MoriaUI::MixRGB(RGB(145, 205, 235), RGB(236, 198, 126), g_modeBlend));
            SelectObject(hdc, hFontSmall);
            {
                std::wstring lbl = Tr(currentMode == MODE_ALARM ? S_ALARM_MINLABEL : S_MINLABEL);
                RECT r = { PX(58), PX((float)Y_LABEL), PX((float)W_BASE - 58), PX((float)Y_LABEL + 17) };
                DrawTextW(hdc, lbl.c_str(), -1, &r, DT_CENTER | DT_SINGLELINE);
            }

            // --- Ana Aksiyon Butonu Metni (Alarm çalarken Sustur/Ertele; Uyku aktifken İptal +15 dk)
            if (currentMode == MODE_ALARM && isAlarmRinging) {
                SelectObject(hdc, hFontSmall);
                RectF rDis = GetCtrlRect(CTRL_RING_DISMISS);
                float yD = g_btnAnim[CTRL_RING_DISMISS].press * 1.2f * s - g_btnAnim[CTRL_RING_DISMISS].hover * 0.5f * s;
                RECT rd = { (LONG)rDis.x, (LONG)(rDis.y + yD), (LONG)(rDis.x + rDis.w), (LONG)(rDis.y + rDis.h + yD) };
                SetTextColor(hdc, RGB(255, 224, 212));
                std::wstring tDis = Tr(S_RING_DISMISS);
                DrawTextW(hdc, tDis.c_str(), -1, &rd, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

                RectF rSnz = GetCtrlRect(CTRL_RING_SNOOZE);
                float yS = g_btnAnim[CTRL_RING_SNOOZE].press * 1.2f * s - g_btnAnim[CTRL_RING_SNOOZE].hover * 0.5f * s;
                RECT rs = { (LONG)rSnz.x, (LONG)(rSnz.y + yS), (LONG)(rSnz.x + rSnz.w), (LONG)(rSnz.y + rSnz.h + yS) };
                SetTextColor(hdc, RGB(255, 232, 168));
                std::wstring tSnz = Tr(S_RING_SNOOZE);
                DrawTextW(hdc, tSnz.c_str(), -1, &rs, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            } else if (currentMode == MODE_SLEEP && isTimerActive) {
                SelectObject(hdc, hFontSmall);
                RectF ar = GetCtrlRect(CTRL_ACTION);
                const auto& stA = g_btnAnim[CTRL_ACTION];
                float yA = stA.press * 1.4f * s - stA.hover * 0.6f * s;
                RECT ra = { (LONG)(ar.x + 8.0f * s), (LONG)(ar.y + yA), (LONG)(ar.x + ar.w - 8.0f * s), (LONG)(ar.y + ar.h + yA) };
                SetTextColor(hdc, MoriaUI::MixRGB(COLOR_RED, RGB(255, 236, 232), stA.hover * 0.45f));
                std::wstring cTxt = Tr(S_CANCEL);
                DrawTextW(hdc, cTxt.c_str(), -1, &ra, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

                RectF er = GetCtrlRect(CTRL_SLEEP_EXTEND);
                const auto& stE = g_btnAnim[CTRL_SLEEP_EXTEND];
                float yE = stE.press * 1.4f * s - stE.hover * 0.6f * s;
                RECT re = { (LONG)(er.x + 6.0f * s), (LONG)(er.y + yE), (LONG)(er.x + er.w - 6.0f * s), (LONG)(er.y + er.h + yE) };
                SetTextColor(hdc, MoriaUI::MixRGB(COLOR_ITHILDIN, RGB(248, 252, 255), stE.hover * 0.45f));
                std::wstring eTxt = Tr(S_EXTEND15);
                DrawTextW(hdc, eTxt.c_str(), -1, &re, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            } else {
                RectF ar = GetCtrlRect(CTRL_ACTION);
                const auto& st = g_btnAnim[CTRL_ACTION];
                float yOff = st.press * 1.4f * s - st.hover * 0.6f * s;
                RECT r = { (LONG)(ar.x + 12.0f * s), (LONG)(ar.y + yOff), (LONG)(ar.x + ar.w - 12.0f * s), (LONG)(ar.y + ar.h + yOff) };

                std::wstring actTxt = (currentMode == MODE_ALARM)
                    ? Tr(isAlarmActive ? S_ALARM_CANCEL : S_ALARM_START)
                    : Tr(isTimerActive ? S_CANCEL : S_START);
                COLORREF idleTxt = MoriaUI::MixRGB(COLOR_ITHILDIN, COLOR_GOLD, g_modeBlend);
                COLORREF baseCol = MoriaUI::MixRGB(idleTxt, COLOR_RED, g_activeBlend);
                COLORREF txtCol = MoriaUI::MixRGB(baseCol, RGB(248, 252, 255), st.hover * 0.45f);
                SelectObject(hdc, hFontSmall);
                SetTextColor(hdc, txtCol);

                if (actTxt.find(L'\n') != std::wstring::npos) {
                    RECT calc = r;
                    DrawTextW(hdc, actTxt.c_str(), -1, &calc, DT_CENTER | DT_WORDBREAK | DT_CALCRECT);
                    int th = calc.bottom - calc.top;
                    int bh = r.bottom - r.top;
                    RECT rd = r;
                    rd.top += (bh - th) / 2;
                    DrawTextW(hdc, actTxt.c_str(), -1, &rd, DT_CENTER | DT_WORDBREAK);
                } else {
                    DrawTextW(hdc, actTxt.c_str(), -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                }
            }

            // --- Ayarlar Kapsül Butonu Metni
            {
                RectF sr = GetCtrlRect(CTRL_SETTINGS);
                const auto& st = g_btnAnim[CTRL_SETTINGS];
                float yOff = st.press * 1.0f * s - st.hover * 0.4f * s;
                RECT r = { (LONG)(sr.x + 8.0f * s), (LONG)(sr.y + yOff), (LONG)(sr.x + sr.w - 22.0f * s), (LONG)(sr.y + sr.h + yOff) };
                SelectObject(hdc, hFontSmall);
                SetTextColor(hdc, MoriaUI::MixRGB(COLOR_ITHILDIN, RGB(235, 252, 255), st.hover * 0.5f));
                std::wstring setTxt = Tr(S_SETTINGS);
                DrawTextW(hdc, setTxt.c_str(), -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            }

            // --- Ayarlar Çekmecesi Metinleri (4 Sekme: Genel | Güç | Ses | Ekran)
            if (drawerAlpha > 0.05f) {
                COLORREF darkStone = RGB(12, 20, 29);

                // Sekme Başlıkları (Genel | Güç | Ses | Ekran)
                SelectObject(hdc, hFontBadge);
                int stabIds[4] = { S_STAB_GEN, S_STAB_PWR, S_STAB_SND, S_STAB_SCR };
                for (int t = 0; t < 4; t++) {
                    RectF rt = GetCtrlRect(CTRL_STAB0 + t, drawerSlide * DrawerRowSlideFactor(CTRL_STAB0 + t));
                    RECT rc = { (LONG)rt.x, (LONG)rt.y, (LONG)(rt.x + rt.w), (LONG)(rt.y + rt.h) };
                    COLORREF col = (settingsTab == t) ? RGB(238, 252, 255) : RGB(124, 158, 184);
                    SetTextColor(hdc, MoriaUI::MixRGB(darkStone, col, drawerAlpha));
                    std::wstring txt = Tr(stabIds[t]);
                    DrawTextW(hdc, txt.c_str(), -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                }

                float a1 = MoriaUI::ClampF(drawerAlpha * 1.25f, 0.0f, 1.0f);
                float a2 = MoriaUI::ClampF((drawerAlpha - 0.06f) / 0.94f, 0.0f, 1.0f);
                float a3 = MoriaUI::ClampF((drawerAlpha - 0.11f) / 0.89f, 0.0f, 1.0f);
                float a4 = MoriaUI::ClampF((drawerAlpha - 0.16f) / 0.84f, 0.0f, 1.0f);
                float a5 = MoriaUI::ClampF((drawerAlpha - 0.20f) / 0.80f, 0.0f, 1.0f);

                if (settingsTab == STAB_GENERAL) {
                    SelectObject(hdc, hFontSmall);
                    COLORREF lblCol = MoriaUI::MixRGB(darkStone, MoriaUI::MixRGB(COLOR_TEXT, COLOR_ITHILDIN, g_btnAnim[CTRL_LANG].hover * 0.4f), a1);
                    SetTextColor(hdc, lblCol);
                    RECT rLbl = { (LONG)(r1X + 12.0f * s), (LONG)r1Y, (LONG)(r1X + r1W - 70.0f * s), (LONG)(r1Y + r1H) };
                    std::wstring lTxt = Tr(S_LANG_LBL);
                    DrawTextW(hdc, lTxt.c_str(), -1, &rLbl, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

                    float bw = 54.0f * s, bh = 18.0f * s;
                    float bx = r1X + r1W - bw - 10.0f * s;
                    float by = r1Y + (r1H - bh) * 0.5f;
                    SelectObject(hdc, hFontBadge);
                    RECT rTr = { (LONG)bx, (LONG)by, (LONG)(bx + bw * 0.5f), (LONG)(by + bh) };
                    RECT rEn = { (LONG)(bx + bw * 0.5f), (LONG)by, (LONG)(bx + bw), (LONG)(by + bh) };
                    SetTextColor(hdc, MoriaUI::MixRGB(darkStone, MoriaUI::MixRGB(RGB(238, 252, 255), RGB(118, 154, 182), g_langBlend), a1));
                    DrawTextW(hdc, L"TR", -1, &rTr, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                    SetTextColor(hdc, MoriaUI::MixRGB(darkStone, MoriaUI::MixRGB(RGB(118, 154, 182), RGB(238, 252, 255), g_langBlend), a1));
                    DrawTextW(hdc, L"EN", -1, &rEn, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

                    if (a2 > 0.05f) {
                        SelectObject(hdc, hFontSmall);
                        COLORREF sc = MoriaUI::MixRGB(darkStone, MoriaUI::MixRGB(COLOR_TEXT, COLOR_ITHILDIN, g_btnAnim[CTRL_STARTUP].hover * 0.4f), a2);
                        SetTextColor(hdc, sc);
                        RECT rSL = { (LONG)(r2X + 12.0f * s), (LONG)r2Y, (LONG)(r2X + r2W - 56.0f * s), (LONG)(r2Y + r2H) };
                        std::wstring sTxt = Tr(S_STARTUP_LBL);
                        DrawTextW(hdc, sTxt.c_str(), -1, &rSL, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                    }
                    if (a3 > 0.05f) {
                        SelectObject(hdc, hFontSmall);
                        COLORREF hc = MoriaUI::MixRGB(darkStone, MoriaUI::MixRGB(COLOR_TEXT, COLOR_ITHILDIN, g_btnAnim[CTRL_HOTKEY].hover * 0.4f), a3);
                        SetTextColor(hdc, hc);
                        RECT rHL = { (LONG)(r3X + 12.0f * s), (LONG)r3Y, (LONG)(r3X + r3W - 56.0f * s), (LONG)(r3Y + r3H) };
                        std::wstring hTxt = Tr(S_HOTKEY_LBL);
                        DrawTextW(hdc, hTxt.c_str(), -1, &rHL, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                    }
                    if (a4 > 0.05f) {
                        SelectObject(hdc, hFontSmall);
                        COLORREF opCol = MoriaUI::MixRGB(darkStone, MoriaUI::MixRGB(COLOR_TEXT, COLOR_ITHILDIN, g_sliderHoverBlend * 0.55f), a4);
                        SetTextColor(hdc, opCol);
                        std::wstring opTxt = Tr(S_OPACITY) + PercentText(opacityVal);
                        RECT rOp = { PX(58), (LONG)(PXF((float)Y_OPLBL) + drawerSlide * DrawerRowSlideFactor(CTRL_SLIDER)),
                                     PX((float)W_BASE - 58), (LONG)(PXF((float)Y_OPLBL + 18.0f) + drawerSlide * DrawerRowSlideFactor(CTRL_SLIDER)) };
                        DrawTextW(hdc, opTxt.c_str(), -1, &rOp, DT_CENTER | DT_SINGLELINE);
                    }
                } else if (settingsTab == STAB_POWER) {
                    // Satır 1: 4 Güç Eylemi etiketleri
                    SelectObject(hdc, hFontBadge);
                    int pwrIds[4] = { S_PWR_OFF, S_PWR_SLEEP, S_PWR_HIB, S_PWR_SCREEN };
                    for (int p = 0; p < 4; p++) {
                        RectF rp = GetCtrlRect(CTRL_PWR0 + p, drawerSlide * DrawerRowSlideFactor(CTRL_PWR0 + p));
                        RECT rc = { (LONG)rp.x, (LONG)rp.y, (LONG)(rp.x + rp.w), (LONG)(rp.y + rp.h) };
                        COLORREF c = (powerAction == p) ? RGB(238, 252, 255) : RGB(124, 158, 184);
                        SetTextColor(hdc, MoriaUI::MixRGB(darkStone, c, a1));
                        std::wstring pt = Tr(pwrIds[p]);
                        DrawTextW(hdc, pt.c_str(), -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                    }
                    if (a2 > 0.05f) {
                        SelectObject(hdc, hFontSmall);
                        COLORREF fc = MoriaUI::MixRGB(darkStone, MoriaUI::MixRGB(COLOR_TEXT, COLOR_ITHILDIN, g_btnAnim[CTRL_FADEOUT].hover * 0.4f), a2);
                        SetTextColor(hdc, fc);
                        RECT rFD = { (LONG)(r2X + 12.0f * s), (LONG)r2Y, (LONG)(r2X + r2W - 56.0f * s), (LONG)(r2Y + r2H) };
                        std::wstring fdTxt = Tr(S_FADEOUT_LBL);
                        DrawTextW(hdc, fdTxt.c_str(), -1, &rFD, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                    }
                    if (a3 > 0.05f) {
                        SelectObject(hdc, hFontSmall);
                        COLORREF mc = MoriaUI::MixRGB(darkStone, MoriaUI::MixRGB(COLOR_TEXT, COLOR_ITHILDIN, g_btnAnim[CTRL_MEDIAPAUSE].hover * 0.4f), a3);
                        SetTextColor(hdc, mc);
                        RECT rMP = { (LONG)(r3X + 12.0f * s), (LONG)r3Y, (LONG)(r3X + r3W - 56.0f * s), (LONG)(r3Y + r3H) };
                        std::wstring mpTxt = Tr(S_MEDIAPAUSE_LBL);
                        DrawTextW(hdc, mpTxt.c_str(), -1, &rMP, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                    }
                    if (a4 > 0.05f) {
                        SelectObject(hdc, hFontSmall);
                        bool showAvPct = (g_dragSliderCtrl == CTRL_ALARM_VOL_SLIDER || g_hoverCtrl == CTRL_ALARM_VOL_SLIDER);
                        SetTextColor(hdc, MoriaUI::MixRGB(darkStone, (alarmVol > 0) ? COLOR_GOLD : COLOR_MUTED, a4));
                        RECT rAL = { (LONG)(r4X + 10.0f * s), (LONG)r4Y, (LONG)PXF(148.0f), (LONG)(r4Y + r4H) };
                        std::wstring avTxt = showAvPct ? PercentText(alarmVol) : Tr(S_ALARM_VOL_LBL);
                        DrawTextW(hdc, avTxt.c_str(), -1, &rAL, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                    }
                    if (a5 > 0.05f) {
                        SelectObject(hdc, hFontBadge);
                        int melIds[3] = { S_MEL_MITHRIL, S_MEL_HARP, S_MEL_HORN };
                        for (int m = 0; m < 3; m++) {
                            RectF rm = GetCtrlRect(CTRL_MELODY0 + m, drawerSlide * DrawerRowSlideFactor(CTRL_MELODY0 + m));
                            RECT rc = { (LONG)rm.x, (LONG)rm.y, (LONG)(rm.x + rm.w), (LONG)(rm.y + rm.h) };
                            COLORREF c = (alarmMelody == m) ? RGB(255, 240, 198) : RGB(154, 146, 128);
                            SetTextColor(hdc, MoriaUI::MixRGB(darkStone, c, a5));
                            std::wstring mt = Tr(melIds[m]);
                            DrawTextW(hdc, mt.c_str(), -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                        }
                    }
                } else if (settingsTab == STAB_SOUND) {
                    SelectObject(hdc, hFontSmall);
                    bool showFirePct = (g_dragSliderCtrl == CTRL_FIRE_SLIDER || g_hoverCtrl == CTRL_FIRE_SLIDER);
                    SetTextColor(hdc, MoriaUI::MixRGB(darkStone, audioFireEnabled ? RGB(255, 208, 148) : COLOR_MUTED, a1));
                    RECT rFL = { (LONG)(r1X + 10.0f * s), (LONG)r1Y, (LONG)(PXF(136.0f)), (LONG)(r1Y + r1H) };
                    std::wstring fTxt = showFirePct ? PercentText(audioFireVol) : Tr(S_FIRE_LBL);
                    DrawTextW(hdc, fTxt.c_str(), -1, &rFL, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

                    if (a2 > 0.05f) {
                        bool showRainPct = (g_dragSliderCtrl == CTRL_RAIN_SLIDER || g_hoverCtrl == CTRL_RAIN_SLIDER);
                        SetTextColor(hdc, MoriaUI::MixRGB(darkStone, audioRainEnabled ? COLOR_ITHILDIN : COLOR_MUTED, a2));
                        RECT rRL = { (LONG)(r2X + 10.0f * s), (LONG)r2Y, (LONG)(PXF(136.0f)), (LONG)(r2Y + r2H) };
                        std::wstring rnTxt = showRainPct ? PercentText(audioRainVol) : Tr(S_RAIN_LBL);
                        DrawTextW(hdc, rnTxt.c_str(), -1, &rRL, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                    }
                    if (a3 > 0.05f) {
                        SelectObject(hdc, hFontBadge);
                        int rIds[3] = { S_RAIN_CAR, S_RAIN_LIGHT, S_RAIN_STORM };
                        for (int m = 0; m < 3; m++) {
                            RectF rm = GetCtrlRect(CTRL_RAIN_M0 + m, drawerSlide * DrawerRowSlideFactor(CTRL_RAIN_M0 + m));
                            RECT rc = { (LONG)rm.x, (LONG)rm.y, (LONG)(rm.x + rm.w), (LONG)(rm.y + rm.h) };
                            COLORREF c = (audioRainMode == m) ? RGB(238, 252, 255) : RGB(124, 158, 184);
                            SetTextColor(hdc, MoriaUI::MixRGB(darkStone, c, a3));
                            std::wstring mt = Tr(rIds[m]);
                            DrawTextW(hdc, mt.c_str(), -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                        }
                    }
                    if (a4 > 0.05f) {
                        SelectObject(hdc, hFontBadge);
                        int scIds[3] = { S_SCENE_ROAD, S_SCENE_HEARTH, S_SCENE_STORM };
                        int actScene = DetectActiveSoundScene();
                        for (int c = 0; c < 3; c++) {
                            int cid = CTRL_SCENE0 + c;
                            RectF scR = GetCtrlRect(cid, drawerSlide * DrawerRowSlideFactor(cid));
                            float yOff = g_btnAnim[cid].press * 1.0f * s - g_btnAnim[cid].hover * 0.4f * s;
                            RECT rc = { (LONG)scR.x, (LONG)(scR.y + yOff), (LONG)(scR.x + scR.w), (LONG)(scR.y + scR.h + yOff) };
                            COLORREF baseC = (actScene == c) ? RGB(242, 252, 255) : RGB(144, 182, 210);
                            COLORREF litC = MoriaUI::MixRGB(baseC, RGB(248, 252, 255), g_btnAnim[cid].hover * 0.45f);
                            SetTextColor(hdc, MoriaUI::MixRGB(darkStone, litC, a4));
                            std::wstring st = Tr(scIds[c]);
                            DrawTextW(hdc, st.c_str(), -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                        }
                    }
                    if (a5 > 0.05f) {
                        SelectObject(hdc, hFontSmall);
                        COLORREF pc = audioPreviewOn ? COLOR_GOLD : COLOR_ITHILDIN;
                        SetTextColor(hdc, MoriaUI::MixRGB(darkStone, MoriaUI::MixRGB(pc, RGB(248, 252, 255), g_btnAnim[CTRL_AUDIO_PREVIEW].hover * 0.45f), a5));
                        RECT rP = { (LONG)r5X, (LONG)r5Y, (LONG)(r5X + r5W), (LONG)(r5Y + r5H) };
                        std::wstring pt = Tr(audioPreviewOn ? S_SND_STOP : S_SND_PREVIEW);
                        DrawTextW(hdc, pt.c_str(), -1, &rP, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                    }
                } else if (settingsTab == STAB_SCREEN) {
                    SelectObject(hdc, hFontSmall);
                    SetTextColor(hdc, MoriaUI::MixRGB(darkStone, COLOR_TEXT, a1));
                    RECT rFT = { (LONG)(r1X + 12.0f * s), (LONG)r1Y, (LONG)(r1X + r1W - 56.0f * s), (LONG)(r1Y + r1H) };
                    std::wstring ft = Tr(S_FS_ENABLE);
                    DrawTextW(hdc, ft.c_str(), -1, &rFT, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

                    if (a2 > 0.05f) {
                        SelectObject(hdc, hFontSmall);
                        COLORREF mc = MoriaUI::MixRGB(darkStone, MoriaUI::MixRGB(COLOR_TEXT, COLOR_ITHILDIN, g_btnAnim[CTRL_FS_MULTIMON].hover * 0.4f), a2);
                        SetTextColor(hdc, mc);
                        RECT rMM = { (LONG)(r2X + 12.0f * s), (LONG)r2Y, (LONG)(r2X + r2W - 56.0f * s), (LONG)(r2Y + r2H) };
                        std::wstring mmt = Tr(S_FS_MULTIMON);
                        DrawTextW(hdc, mmt.c_str(), -1, &rMM, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                    }
                    if (a3 > 0.05f) {
                        SelectObject(hdc, hFontBadge);
                        int thIds[2] = { S_FS_DURIN, S_FS_CUSTOM };
                        for (int k = 0; k < 2; k++) {
                            RectF rk = GetCtrlRect(CTRL_FS_THEME0 + k, drawerSlide * DrawerRowSlideFactor(CTRL_FS_THEME0 + k));
                            RECT rc = { (LONG)rk.x, (LONG)rk.y, (LONG)(rk.x + rk.w), (LONG)(rk.y + rk.h) };
                            bool sel = ((fullscreenUseCustomImg ? 1 : 0) == k);
                            SetTextColor(hdc, MoriaUI::MixRGB(darkStone, sel ? RGB(238, 252, 255) : RGB(124, 158, 184), a3));
                            std::wstring kt = Tr(thIds[k]);
                            DrawTextW(hdc, kt.c_str(), -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                        }
                    }
                    if (a4 > 0.05f) {
                        SelectObject(hdc, hFontSmall);
                        std::wstring label = Tr(S_FS_BROWSE);
                        if (!fullscreenCustomImgPath.empty()) {
                            size_t sl = fullscreenCustomImgPath.find_last_of(L"\\/");
                            std::wstring fname = (sl == std::wstring::npos) ? fullscreenCustomImgPath : fullscreenCustomImgPath.substr(sl + 1);
                            label = (isEnglish ? L"Image: " : L"Görsel: ") + fname;
                        }
                        SetTextColor(hdc, MoriaUI::MixRGB(darkStone, fullscreenUseCustomImg ? COLOR_ITHILDIN : COLOR_TEXT, a4));
                        RECT rB = { (LONG)(r4X + 10.0f * s), (LONG)r4Y, (LONG)(r4X + r4W - 10.0f * s), (LONG)(r4Y + r4H) };
                        DrawTextW(hdc, label.c_str(), -1, &rB, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                    }
                    if (a5 > 0.05f) {
                        SelectObject(hdc, hFontSmall);
                        SetTextColor(hdc, MoriaUI::MixRGB(darkStone, MoriaUI::MixRGB(COLOR_ITHILDIN, RGB(248, 252, 255), g_btnAnim[CTRL_FS_PREVIEW].hover * 0.45f), a5));
                        RECT rPV = { (LONG)r5X, (LONG)r5Y, (LONG)(r5X + r5W), (LONG)(r5Y + r5H) };
                        std::wstring pv = Tr(S_FS_PREVIEW);
                        DrawTextW(hdc, pv.c_str(), -1, &rPV, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                    }
                }
            }

            SelectClipRgn(hdc, NULL);
            SelectObject(hdc, origFont);

            // LWA_COLORKEY click-through delik koruması: kapı içi piksellerde asla COLOR_CHROMA oluşmasın
            if (g_backBits && g_backW == clientW && g_backH >= curDoorH) {
                GdiFlush();
                const DWORD chromaKeyRGB = ((DWORD)GetRValue(COLOR_CHROMA) << 16) |
                                           ((DWORD)GetGValue(COLOR_CHROMA) << 8)  |
                                           (DWORD)GetBValue(COLOR_CHROMA);
                const DWORD chromaSafeRGB = chromaKeyRGB ^ 0x00000001u;
                int rad = clientW / 2;
                int radSq = rad * rad;
                int maxY = (curDoorH < g_backH) ? curDoorH : g_backH;
                for (int y = 0; y < maxY; y++) {
                    DWORD* row = g_backBits + (size_t)y * (size_t)g_backW;
                    if (y >= rad) {
                        for (int x = 0; x < clientW; x++) {
                            if ((row[x] & 0x00FFFFFFu) == chromaKeyRGB) row[x] = (row[x] & 0xFF000000u) | chromaSafeRGB;
                        }
                    } else {
                        int dy = y - rad;
                        int rem = radSq - dy * dy;
                        if (rem > 0) {
                            int span = (int)sqrtf((float)rem);
                            int sx0 = rad - span; if (sx0 < 0) sx0 = 0;
                            int sx1 = rad + span; if (sx1 > clientW) sx1 = clientW;
                            for (int x = sx0; x < sx1; x++) {
                                if ((row[x] & 0x00FFFFFFu) == chromaKeyRGB) row[x] = (row[x] & 0xFF000000u) | chromaSafeRGB;
                            }
                        }
                    }
                }
            }

            BitBlt(hdcWindow, 0, 0, clientW, dirtyH, hdc, 0, 0, SRCCOPY);
            EndPaint(hwnd, &ps);
            break;
        }

        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORSTATIC: {
            HDC hdc = (HDC)wp;
            COLORREF txtC = (currentMode == MODE_ALARM) ? COLOR_GOLD : COLOR_ITHILDIN;
            SetTextColor(hdc, IsCurrentModeLocked() ? COLOR_MUTED : txtC);
            SetBkColor(hdc, COLOR_INPUT_BG);
            return (LRESULT)hInputBrush;
        }

        case WM_COMMAND: {
            int id = LOWORD(wp), code = HIWORD(wp);
            if (id == ID_INPUT) {
                if (code == EN_CHANGE && !g_updatingEditText) {
                    KillTimer(hwnd, ID_AUTOHIDE);
                    wchar_t buf[32] = {};
                    GetWindowTextW(hInput, buf, 32);
                    if (currentMode == MODE_ALARM) alarmInputBuf = buf;
                    else sleepInputBuf = buf;
                    Refresh();
                } else if (code == EN_SETFOCUS) {
                    g_inputHasFocus = true;
                    g_focusedCtrl = CTRL_INPUT;
                    Refresh();
                } else if (code == EN_KILLFOCUS) {
                    g_inputHasFocus = false;
                    Refresh();
                }
            }
            break;
        }

        case WM_TRAYICON: {
            if (lp == WM_LBUTTONUP) {
                if (flyoutVisible && g_flyoutAnimMode != 2) {
                    StartHideFlyout();
                } else if (g_flyoutAnimMode != 2 && GetTickCount64() - lastDeactivateTick > 450) {
                    ShowFlyout(true);
                }
            } else if (lp == WM_RBUTTONUP) {
                ShowTrayMenu();
            } else if (lp == NIN_BALLOONUSERCLICK) {
                ShowFlyout(false);
            }
            break;
        }

        case WM_DESTROY: {
            if (g_hotkeyRegistered) {
                UnregisterHotKey(hwnd, ID_HOTKEY_TOGGLE);
                g_hotkeyRegistered = false;
            }
            g_trayMenu.Destroy();
            g_sanctuary.Destroy();
            SetHighResTimer(false);
            StopVSyncPacer();
            g_audio.Stop();
            if (hInput) RemoveWindowSubclass(hInput, InputSubclassProc, 0);
            if (!fontPath.empty()) RemoveFontResourceExW(fontPath.c_str(), FR_PRIVATE, 0);
            if (!fontPathAlt.empty()) RemoveFontResourceExW(fontPathAlt.c_str(), FR_PRIVATE, 0);
            KillTimer(hwnd, ID_TIMER);
            KillTimer(hwnd, ID_AUTOHIDE);
            KillTimer(hwnd, ID_ALARM_CHIME);
            StopShutdownWorker(false);
            FreeArtCache();
            FreeBackBuffer();
            FreeClipCache();
            FreeTitleClipCache();
            Shell_NotifyIconW(NIM_DELETE, &nid);
            if (hIconIdle) DestroyIcon(hIconIdle);
            if (hIconActive) DestroyIcon(hIconActive);
            if (hIconAlarm) DestroyIcon(hIconAlarm);
            if (hIconBig) DestroyIcon(hIconBig);
            if (hFontTitle) DeleteObject(hFontTitle);
            if (hFontSub) DeleteObject(hFontSub);
            if (hFontTime) DeleteObject(hFontTime);
            if (hFontTimeCompact) DeleteObject(hFontTimeCompact);
            if (hFontMellon) DeleteObject(hFontMellon);
            if (hFontEdit) DeleteObject(hFontEdit);
            if (hFontMed) DeleteObject(hFontMed);
            if (hFontSmall) DeleteObject(hFontSmall);
            if (hFontChip) DeleteObject(hFontChip);
            if (hFontBadge) DeleteObject(hFontBadge);
            DeleteObject(hChromaBrush); DeleteObject(hInputBrush);
            PostQuitMessage(0);
            break;
        }
        default: return DefWindowProc(hwnd, msg, wp, lp);
    }
    return 0;
}

// =====================================================================
//  GİRİŞ NOKTASI
// =====================================================================
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    (void)hPrevInstance; (void)lpCmdLine; (void)nCmdShow;
    HANDLE hMutex = CreateMutexW(NULL, TRUE, MORIA_MUTEX_NAME);
    if (hMutex && GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND hOther = FindWindowW(MORIA_WND_CLASS, NULL);
        if (hOther) {
            AllowSetForegroundWindow(ASFW_ANY);
            PostMessageW(hOther, WM_SHOWFLYOUT, 0, 0);
        }
        CloseHandle(hMutex);
        return 0;
    }

    Gdiplus::GdiplusStartupInput gdiplusStartupInput;
    ULONG_PTR gdiplusToken = 0;
    Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);

    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_STANDARD_CLASSES };
    InitCommonControlsEx(&icc);

    {
        typedef BOOL (WINAPI *SetProcessDpiAwarenessContextFn)(HANDLE);
        HMODULE hU32 = GetModuleHandleW(L"user32.dll");
        SetProcessDpiAwarenessContextFn pDpiCtx = hU32
            ? (SetProcessDpiAwarenessContextFn)(void*)GetProcAddress(hU32, "SetProcessDpiAwarenessContext")
            : NULL;
        // DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2 = (HANDLE)-4 (Windows 10 1703+)
        if (!pDpiCtx || !pDpiCtx((HANDLE)(INT_PTR)-4)) {
            SetProcessDPIAware();
        }
    }
    dpiScale = QueryMonitorDpiScale(NULL, NULL);
    g_s = dpiScale;

    wchar_t exePath[MAX_PATH];
    GetModuleFileNameW(NULL, exePath, MAX_PATH);
    std::wstring dir = exePath;
    size_t slash = dir.find_last_of(L"\\/");
    dir = (slash == std::wstring::npos) ? L"" : dir.substr(0, slash + 1);
    fontPath = dir + L"ringbearer.ttf";
    if (GetFileAttributesW(fontPath.c_str()) == INVALID_FILE_ATTRIBUTES) {
        std::wstring resFont = dir + L"res\\ringbearer.ttf";
        if (GetFileAttributesW(resFont.c_str()) != INVALID_FILE_ATTRIBUTES) fontPath = resFont;
    }
    fontPathAlt = dir + L"RINGM__.TTF";
    if (GetFileAttributesW(fontPathAlt.c_str()) == INVALID_FILE_ATTRIBUTES) {
        std::wstring resAlt = dir + L"res\\RINGM__.TTF";
        if (GetFileAttributesW(resAlt.c_str()) != INVALID_FILE_ATTRIBUTES) fontPathAlt = resAlt;
    }

    bool trayOnly = (wcsstr(GetCommandLineW(), L"--tray") != NULL);
    g_msgTaskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");

    hIconBig = MakeDoorIcon(GetSystemMetrics(SM_CXICON), COLOR_ITHILDIN);

    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = MORIA_WND_CLASS;
    wc.hbrBackground = NULL;
    wc.hIcon = hIconBig;
    wc.hIconSm = hIconBig;
    if (!RegisterClassExW(&wc)) {
        if (hIconBig) { DestroyIcon(hIconBig); hIconBig = NULL; }
        Gdiplus::GdiplusShutdown(gdiplusToken);
        if (hMutex) CloseHandle(hMutex);
        return 0;
    }

    HWND hwnd = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_LAYERED,
                                MORIA_WND_CLASS, L"M.O.R.I.A. - Doors of Durin",
                                WS_POPUP | WS_CLIPCHILDREN,
                                0, 0, W_BASE, H_COL, NULL, NULL, hInstance, NULL);
    if (!hwnd) {
        if (hIconBig) { DestroyIcon(hIconBig); hIconBig = NULL; }
        Gdiplus::GdiplusShutdown(gdiplusToken);
        if (hMutex) CloseHandle(hMutex);
        return 0;
    }

    if (!trayOnly) ShowFlyout(false);

    auto dispatchOne = [&](MSG& m) {
        if (m.message == WM_KEYDOWN && m.wParam == VK_ESCAPE && g_sanctuary.IsVisible()) {
            g_sanctuary.HandleEscape();
            return;
        }
        TranslateMessage(&m);
        DispatchMessage(&m);
    };

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0) > 0) {
        // VSync (PostMessage) kareleri asla donanım fare/klavye (QS_INPUT) mesajlarını aç bırakmasın!
        // Klavye ve fare olaylarını gerçek kronolojik sırada (time) boşalt: tıkla->yaz sırası bozulmasın!
        if (msg.message == WM_VSYNC_TICK) {
            MSG kMsg, mMsg, inMsg;
            int drained = 0;
            while (drained < 32) {
                bool hasK = (PeekMessageW(&kMsg, NULL, WM_KEYFIRST, WM_KEYLAST, PM_NOREMOVE) != 0);
                bool hasM = (PeekMessageW(&mMsg, NULL, WM_MOUSEFIRST, WM_MOUSELAST, PM_NOREMOVE) != 0);
                if (!hasK && !hasM) break;
                bool takeKey = hasK && (!hasM || (LONG)(kMsg.time - mMsg.time) <= 0);
                UINT lo = takeKey ? WM_KEYFIRST : WM_MOUSEFIRST;
                UINT hi = takeKey ? WM_KEYLAST  : WM_MOUSELAST;
                if (!PeekMessageW(&inMsg, NULL, lo, hi, PM_REMOVE)) break;
                dispatchOne(inMsg);
                drained++;
            }
            // Kuyrukta birikmiş fazla VSYNC tick'lerini tek karede birleştir
            while (PeekMessageW(&inMsg, NULL, WM_VSYNC_TICK, WM_VSYNC_TICK, PM_REMOVE)) {}
        }
        dispatchOne(msg);
    }

    Gdiplus::GdiplusShutdown(gdiplusToken);
    if (hMutex) CloseHandle(hMutex);
    return (int)msg.wParam;
}
