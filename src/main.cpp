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
static const int H_EXP = 612;        // ayarlar açıkken yükseklik
static const int Y_TITLE = 112, Y_SUB = 152, Y_TIME = 174, Y_BAR = 228, Y_STATUS = 236;
static const int Y_CHIPS = 264, Y_LABEL = 297, Y_EDIT = 322, Y_ACTION = 364, Y_SETBTN = 418;
static const int Y_SEP = 450, Y_LANG = 458, Y_START = 494, Y_OPLBL = 532, Y_OPSLIDER = 560;
static const int PRESETS[5] = { 15, 30, 45, 60, 90 };

#include "door_art.h"
#include "ui_widgets.h"

#ifdef _MSC_VER
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "comctl32.lib")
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
#define COLOR_RED      RGB(255, 92, 82)
#define COLOR_AMBER    RGB(255, 150, 70)
#define COLOR_TEXT     RGB(220, 242, 255)
#define COLOR_MUTED    RGB(76, 114, 146)

// ---------------------------------------------------------------- Kimlikler
#define ID_INPUT 101
#define ID_TIMER 1001
#define ID_AUTOHIDE 1004

#define WM_TRAYICON (WM_USER + 1)
#define WM_SHOWFLYOUT (WM_APP + 2)
#define WM_VSYNC_TICK (WM_APP + 3)

#define IDM_OPEN 201
#define IDM_Q30 202
#define IDM_Q60 203
#define IDM_Q90 204
#define IDM_CANCEL 205
#define IDM_EXIT 206

#define MAX_MINUTES 43200            // 30 gün

// Birleşik Canvas Kontrol Kimlikleri (sıfır flicker, non-rectangular GDI+ butonlar)
enum CtrlId {
    CTRL_NONE = 0,
    CTRL_ACTION = 1,
    CTRL_SETTINGS = 2,
    CTRL_LANG = 3,
    CTRL_STARTUP = 4,
    CTRL_CHIP0 = 5,
    CTRL_CHIP1 = 6,
    CTRL_CHIP2 = 7,
    CTRL_CHIP3 = 8,
    CTRL_CHIP4 = 9,
    CTRL_SLIDER = 10,
    CTRL_INPUT = 11
};

// ---------------------------------------------------------------- Genel durum
HWND hMain = NULL, hInput = NULL;
HFONT hFontTitle = NULL, hFontSub = NULL, hFontTime = NULL, hFontTimeCompact = NULL;
HFONT hFontEdit = NULL, hFontMed = NULL, hFontSmall = NULL, hFontChip = NULL, hFontBadge = NULL;
HICON hIconIdle = NULL, hIconActive = NULL, hIconBig = NULL;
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
int currentStatus = 0;               // 0 hazır, 1 sayıyor, 2 mellon, 3 iptal, 4 kapanıyor
std::wstring statusText;
bool isEnglish = false, isStartupEnabled = false, showSettings = false, isTimerActive = false;
bool warnedOneMinute = false;
int remainingSeconds = 0, totalSeconds = 0, lastMinutes = 60;
time_t endTime = 0;
int opacityVal = 92;
bool isDraggingOpacity = false;

float dpiScale = 1.0f, g_s = 1.0f;
float currentBaseH = (float)H_COL;   // yumuşak ayarlar açılış/kapanış yüksekliği
double expandStartMs = 0.0;
float expandFromH = (float)H_COL, expandToH = (float)H_COL;
bool isExpandingAnim = false;
double rippleStartMs = 0.0;          // "mellon" veya başlatma kapı ışık dalgası zamanı

// Birleşik Canvas Etkileşim & Delta-Time Animasyon Durumları
static MoriaUI::AnimButtonState g_btnAnim[10]; // indeks 1..9 (CTRL_ACTION..CTRL_CHIP4)
static int g_hoverCtrl = CTRL_NONE;
static int g_pressedCtrl = CTRL_NONE;
static int g_focusedCtrl = CTRL_INPUT;
static bool g_showFocusRing = false;
static bool g_mouseTracked = false;
static bool g_inputHasFocus = false;

static double g_lastFrameMs = 0.0;
static float g_activeBlend = 0.0f;       // 0 = hazır camgöbeği, 1 = aktif iptal kızılı
static float g_chevronAngle = 0.0f;      // 0..180 derece dönen ayarlar oku
static float g_langBlend = 0.0f;         // 0 = TR, 1 = EN kayan rozet
static float g_startupBlend = 0.0f;      // 0 = KAPALI, 1 = AÇIK kayan toggle
static float g_inputFocusBlend = 0.0f;   // 0..1 odaklanma halosu
static float g_sliderHoverBlend = 0.0f;  // 0..1 kaydırıcı hover halosu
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

UINT g_msgTaskbarCreated = 0;
std::wstring fontPath;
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
    g_vsyncThread = CreateThread(NULL, 0, VSyncPacerProc, NULL, 0, NULL);
    if (g_vsyncThread) {
        SetThreadPriority(g_vsyncThread, THREAD_PRIORITY_ABOVE_NORMAL);
    }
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
        WaitForSingleObject(g_vsyncThread, 1500);
        CloseHandle(g_vsyncThread);
        g_vsyncThread = NULL;
    }
    if (g_vsyncWakeEvent) {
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
    if (!g_backBmp) g_backBmp = CreateCompatibleBitmap(refDC, w, h);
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
    S_SUB, S_START, S_CANCEL, S_SETTINGS, S_LANG_LBL, S_STARTUP_LBL, S_MINLABEL, S_CLOSEAT, S_OPACITY, S_UNIT,
    S_M_OPEN, S_M_CANCEL, S_M_EXIT, S_EXIT_Q, S_READY, S_MELLON, S_CANCELLED, S_CLOSING, S_TIPREADY, S_TIPLEFT,
    S_WARN_TITLE, S_WARN_MSG,
    S_COUNT
};

static const wchar_t* STR[S_COUNT][2] = {
    { L"DURİN'İN KAPILARI - UYKU PROTOKOLÜ", L"DOORS OF DURIN - SLEEP PROTOCOL" },
    { L"Söyle dost ve öyle gir.\n(Uykuyu başlat)", L"Speak friend, and enter.\n(Start Sleep)" },
    { L"Protokolü İptal Et", L"Cancel Protocol" },
    { L"Ayarlar", L"Settings" },
    { L"Dil", L"Language" },
    { L"Windows ile Başla", L"Run at Startup" },
    { L"Dakika (veya 'mellon')", L"Minutes (or 'mellon')" },
    { L"Kapılar şu saatte kapanır: ", L"The doors close at " },
    { L"Ithildin Opaklığı: ", L"Ithildin Opacity: " },
    { L"dk", L"min" },
    { L"Kapıyı Aç", L"Open the Doors" },
    { L"Protokolü İptal Et", L"Cancel Protocol" },
    { L"Çıkış", L"Exit" },
    { L"Zamanlayıcı hâlâ çalışıyor.\n\nEvet: Kapatmayı iptal et ve çık\nHayır: Zamanlayıcı kalsın, sadece çık\nİptal: Vazgeç",
      L"The timer is still running.\n\nYes: Cancel the shutdown and exit\nNo: Keep the timer, just exit\nCancel: Stay" },
    { L"Sistem hazır. Kapılar kapalı.", L"System ready. Doors closed." },
    { L"Dost de ve gir. (Protokoller iptal edildi)", L"Speak friend, and enter. (Doors unlocked)" },
    { L"Protokol iptal edildi. Kapılar açık.", L"Protocol cancelled. Doors remain open." },
    { L"Kapılar kapanıyor...", L"The doors are closing..." },
    { L"M.O.R.I.A. - Hazır", L"M.O.R.I.A. - Ready" },
    { L"M.O.R.I.A. - Kalan: ", L"M.O.R.I.A. - Left: " },
    { L"M.O.R.I.A. - Durin'in Kapıları", L"M.O.R.I.A. - Doors of Durin" },
    { L"Kapıların kapanmasına 1 dakika kaldı.\nİptal etmek için simgeye tıklayın.",
      L"1 minute left until the doors close.\nClick the icon to cancel." }
};

static std::wstring Tr(int id) { return STR[id][isEnglish ? 1 : 0]; }
static std::wstring PercentText(int v) { return isEnglish ? (std::to_wstring(v) + L"%") : (L"%" + std::to_wstring(v)); }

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
    switch (currentStatus) {
        case 0: next = Tr(S_READY); break;
        case 1: next = Tr(S_CLOSEAT) + FormatClock(endTime); break;
        case 2: next = Tr(S_MELLON); break;
        case 3: next = Tr(S_CANCELLED); break;
        case 4: next = Tr(S_CLOSING); break;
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
    if (!valid) m = 60;
    if (m > MAX_MINUTES) m = MAX_MINUTES;
    return (int)m;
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
    g_cmdThread = CreateThread(NULL, 0, ShutdownWorkerProc, NULL, 0, NULL);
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
        WaitForSingleObject(g_cmdThread, 6000);
        CloseHandle(g_cmdThread);
        g_cmdThread = NULL;
    }
    if (g_cmdEvent) {
        CloseHandle(g_cmdEvent);
        g_cmdEvent = NULL;
    }
    DeleteCriticalSection(&g_cmdLock);
    g_cmdLockInit = false;
    if (clearPendingAndCancel) {
        RunCommandSilentSync(BuildShutdownCmd(L"-a"));
    }
}

// =====================================================================
//  KAYIT DEFTERİ (AYARLAR & OTURUM KORUMA)
// =====================================================================
static void MigrateLegacySettings() {
    HKEY hNew;
    DWORD disp = 0;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\MORIA", 0, NULL, 0, KEY_READ | KEY_WRITE, NULL, &hNew, &disp) == ERROR_SUCCESS) {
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
}

static void LoadSettings() {
    MigrateLegacySettings();
    isEnglish = (PRIMARYLANGID(GetUserDefaultUILanguage()) != LANG_TURKISH);
    HKEY hKey;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\MORIA", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        auto rd = [&](const wchar_t* name, int& dst) {
            DWORD val = 0, size = sizeof(DWORD);
            if (RegQueryValueExW(hKey, name, NULL, NULL, (BYTE*)&val, &size) == ERROR_SUCCESS) dst = (int)val;
        };
        int lang = isEnglish ? 1 : 0;
        rd(L"Opacity", opacityVal);
        rd(L"Lang", lang);
        rd(L"LastMinutes", lastMinutes);
        isEnglish = (lang != 0);
        RegCloseKey(hKey);
    }
    if (opacityVal < 30) opacityVal = 30;
    if (opacityVal > 100) opacityVal = 100;
    if (lastMinutes < 1 || lastMinutes > MAX_MINUTES) lastMinutes = 60;

    isStartupEnabled = false;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        DWORD type = 0, size = 0;
        if (RegQueryValueExW(hKey, L"MORIA", NULL, &type, NULL, &size) == ERROR_SUCCESS) isStartupEnabled = true;
        RegCloseKey(hKey);
    }

    g_langBlend = isEnglish ? 1.0f : 0.0f;
    g_startupBlend = isStartupEnabled ? 1.0f : 0.0f;
}

static void SaveSettings() {
    HKEY hKey;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\MORIA", 0, NULL, 0, KEY_WRITE, NULL, &hKey, NULL) == ERROR_SUCCESS) {
        DWORD val;
        val = (DWORD)opacityVal; RegSetValueExW(hKey, L"Opacity", 0, REG_DWORD, (const BYTE*)&val, sizeof(val));
        val = isEnglish ? 1 : 0; RegSetValueExW(hKey, L"Lang", 0, REG_DWORD, (const BYTE*)&val, sizeof(val));
        val = (DWORD)lastMinutes; RegSetValueExW(hKey, L"LastMinutes", 0, REG_DWORD, (const BYTE*)&val, sizeof(val));
        RegCloseKey(hKey);
    }
}

static time_t BootStamp() { return time(NULL) - (time_t)(GetTickCount64() / 1000); }

static void SavePending(bool active) {
    HKEY hKey;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\MORIA", 0, NULL, 0, KEY_WRITE, NULL, &hKey, NULL) == ERROR_SUCCESS) {
        ULONGLONG end = active ? (ULONGLONG)endTime : 0;
        ULONGLONG boot = active ? (ULONGLONG)BootStamp() : 0;
        DWORD total = active ? (DWORD)totalSeconds : 0;
        RegSetValueExW(hKey, L"PendingEnd", 0, REG_QWORD, (const BYTE*)&end, sizeof(end));
        RegSetValueExW(hKey, L"PendingBoot", 0, REG_QWORD, (const BYTE*)&boot, sizeof(boot));
        RegSetValueExW(hKey, L"PendingTotal", 0, REG_DWORD, (const BYTE*)&total, sizeof(total));
        RegCloseKey(hKey);
    }
}

static bool LoadPending() {
    bool ok = false;
    HKEY hKey;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\MORIA", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        ULONGLONG end = 0, boot = 0;
        DWORD total = 0;
        DWORD s1 = sizeof(end), s2 = sizeof(total), s3 = sizeof(boot);
        if (RegQueryValueExW(hKey, L"PendingEnd", NULL, NULL, (BYTE*)&end, &s1) == ERROR_SUCCESS &&
            RegQueryValueExW(hKey, L"PendingTotal", NULL, NULL, (BYTE*)&total, &s2) == ERROR_SUCCESS &&
            RegQueryValueExW(hKey, L"PendingBoot", NULL, NULL, (BYTE*)&boot, &s3) == ERROR_SUCCESS) {
            time_t now = time(NULL);
            long long drift = (long long)boot - (long long)BootStamp();
            if (drift < 0) drift = -drift;
            if (end > (ULONGLONG)now + 1 && drift <= 120) {
                endTime = (time_t)end;
                remainingSeconds = (int)(end - (ULONGLONG)now);
                totalSeconds = total > 0 ? (int)total : remainingSeconds;
                ok = true;
            }
        }
        RegCloseKey(hKey);
    }
    if (!ok) SavePending(false);
    return ok;
}

static void ToggleStartupStatus() {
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
static void UpdateTray() {
    nid.hIcon = isTimerActive ? hIconActive : hIconIdle;
    std::wstring tip = isTimerActive ? (Tr(S_TIPLEFT) + FormatShort(remainingSeconds)) : Tr(S_TIPREADY);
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
        case CTRL_ACTION:   return { PXF(70.0f),  PXF((float)Y_ACTION), PXF(220.0f), PXF(46.0f) };
        case CTRL_SETTINGS: return { PXF(118.0f), PXF((float)Y_SETBTN), PXF(124.0f), PXF(25.0f) };
        case CTRL_LANG:     return { PXF(70.0f),  PXF((float)Y_LANG)  + drawerSlidePx, PXF(220.0f), PXF(30.0f) };
        case CTRL_STARTUP:  return { PXF(70.0f),  PXF((float)Y_START) + drawerSlidePx, PXF(220.0f), PXF(30.0f) };
        case CTRL_SLIDER:   return { PXF(74.0f),  PXF((float)Y_OPSLIDER - 13.0f) + drawerSlidePx, PXF(212.0f), PXF(26.0f) };
        case CTRL_INPUT:    return { PXF(132.0f), PXF((float)Y_EDIT - 3.0f), PXF(96.0f), PXF(30.0f) };
        default:
            if (ctrlId >= CTRL_CHIP0 && ctrlId <= CTRL_CHIP4) {
                int i = ctrlId - CTRL_CHIP0;
                return { PXF(72.0f + i * 44.0f), PXF((float)Y_CHIPS + 3.0f), PXF(40.0f), PXF(22.0f) };
            }
            return { 0, 0, 0, 0 };
    }
}

static bool PtInRectF(const RectF& r, float x, float y) {
    return (x >= r.x && x <= r.x + r.w && y >= r.y && y <= r.y + r.h);
}

static int HitTestControl(int x, int y) {
    if (g_flyoutAnimMode == 2) return CTRL_NONE;
    float fx = (float)x, fy = (float)y;
    if (fy > PXF(currentBaseH)) return CTRL_NONE;

    if (PtInRectF(GetCtrlRect(CTRL_ACTION), fx, fy))   return CTRL_ACTION;
    if (PtInRectF(GetCtrlRect(CTRL_SETTINGS), fx, fy)) return CTRL_SETTINGS;

    if (!isTimerActive) {
        for (int i = 0; i < 5; i++) {
            if (PtInRectF(GetCtrlRect(CTRL_CHIP0 + i), fx, fy)) return CTRL_CHIP0 + i;
        }
    }

    float dp = DrawerProgress();
    if (showSettings && dp > 0.65f) {
        float drawerAlpha = MoriaUI::ClampF((dp - 0.12f) / 0.88f, 0.0f, 1.0f);
        float drawerSlide = (1.0f - drawerAlpha) * (-8.0f * g_s);
        if (PtInRectF(GetCtrlRect(CTRL_LANG, drawerSlide), fx, fy))            return CTRL_LANG;
        if (PtInRectF(GetCtrlRect(CTRL_STARTUP, drawerSlide * 1.15f), fx, fy)) return CTRL_STARTUP;
        if (PtInRectF(GetCtrlRect(CTRL_SLIDER, drawerSlide * 1.25f), fx, fy))  return CTRL_SLIDER;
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
    HFONT nTime        = mk(44.0f, FW_LIGHT, L"Segoe UI Light");
    HFONT nTimeCompact = mk(36.0f, FW_LIGHT, L"Segoe UI Light");
    HFONT nEdit        = mk(19.0f, FW_SEMIBOLD, L"Segoe UI");
    HFONT nMed         = mk(14.0f, FW_NORMAL, L"Georgia");
    HFONT nSmall       = mk(12.0f, FW_NORMAL, L"Georgia");
    HFONT nChip        = mk(11.0f, FW_SEMIBOLD, L"Segoe UI");
    HFONT nBadge       = mk(10.0f, FW_BOLD, L"Segoe UI");

    // Alt başlık ("DURİN'İN KAPILARI - UYKU PROTOKOLÜ") ağaç dalları arasına (x=82..278, 196px) taşmadan tam sığsın
    HFONT nSub = NULL;
    {
        HDC dcTmp = GetDC(NULL);
        int maxSubW = PX(192.0f);
        float subSz = 10.0f;
        for (int tries = 0; tries < 6; tries++) {
            if (nSub) DeleteObject(nSub);
            nSub = mk(subSz, FW_NORMAL, L"Georgia");
            HGDIOBJ oldF = SelectObject(dcTmp, nSub);
            SIZE sTr = {}, sEn = {};
            const wchar_t* t0 = STR[S_SUB][0];
            const wchar_t* t1 = STR[S_SUB][1];
            GetTextExtentPoint32W(dcTmp, t0, (int)wcslen(t0), &sTr);
            GetTextExtentPoint32W(dcTmp, t1, (int)wcslen(t1), &sEn);
            SelectObject(dcTmp, oldF);
            int maxW = (sTr.cx > sEn.cx) ? sTr.cx : sEn.cx;
            if (maxW <= maxSubW || subSz <= 7.5f) break;
            subSz -= 0.5f;
        }
        ReleaseDC(NULL, dcTmp);
    }

    SendMessageW(hInput, WM_SETFONT, (WPARAM)nEdit, TRUE);
    if (hFontTitle)       DeleteObject(hFontTitle);
    if (hFontSub)         DeleteObject(hFontSub);
    if (hFontTime)        DeleteObject(hFontTime);
    if (hFontTimeCompact) DeleteObject(hFontTimeCompact);
    if (hFontEdit)        DeleteObject(hFontEdit);
    if (hFontMed)         DeleteObject(hFontMed);
    if (hFontSmall)       DeleteObject(hFontSmall);
    if (hFontChip)        DeleteObject(hFontChip);
    if (hFontBadge)       DeleteObject(hFontBadge);

    hFontTitle = nTitle;
    hFontSub = nSub;
    hFontTime = nTime;
    hFontTimeCompact = nTimeCompact;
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
//  PROTOKOL İŞLEMLERİ (Ön Bildirimler)
// =====================================================================
static void HideFlyoutImmediate();
static void StartHideFlyout();
static void ExecuteControlAction(HWND hwnd, int ctrlId);

static void StartProtocol(int minutes) {
    if (minutes <= 0) minutes = 60;
    if (minutes > MAX_MINUTES) minutes = MAX_MINUTES;

    EnqueueShutdown(L"-a");
    remainingSeconds = minutes * 60;
    totalSeconds = remainingSeconds;
    warnedOneMinute = (remainingSeconds <= 60);
    EnqueueShutdown(L"-s -t " + std::to_wstring(remainingSeconds));

    endTime = time(NULL) + remainingSeconds;
    isTimerActive = true;
    currentStatus = 1;
    lastMinutes = minutes;
    rippleStartMs = NowMs();
    g_displayProgress = 0.0f;
    SetTimer(hMain, ID_TIMER, 500, NULL);
    SavePending(true);
    SaveSettings();
    SetWindowTextW(hInput, std::to_wstring(minutes).c_str());
    SendMessageW(hInput, EM_SETREADONLY, TRUE, 0);
    if (g_focusedCtrl == CTRL_INPUT || (g_focusedCtrl >= CTRL_CHIP0 && g_focusedCtrl <= CTRL_CHIP4)) {
        g_focusedCtrl = CTRL_NONE;
        SetFocus(hMain);
    }
    UpdateStatusText();
    UpdateTray();
    Refresh();
}

static void CancelProtocol() {
    EnqueueShutdown(L"-a");
    KillTimer(hMain, ID_TIMER);
    KillTimer(hMain, ID_AUTOHIDE);
    isTimerActive = false;
    currentStatus = 3;
    rippleStartMs = NowMs();
    SavePending(false);
    SendMessageW(hInput, EM_SETREADONLY, FALSE, 0);
    UpdateStatusText();
    UpdateTray();
    Refresh();
}

static void StopMellon() {
    EnqueueShutdown(L"-a");
    KillTimer(hMain, ID_TIMER);
    KillTimer(hMain, ID_AUTOHIDE);
    isTimerActive = false;
    currentStatus = 2;
    rippleStartMs = NowMs();
    SavePending(false);
    SendMessageW(hInput, EM_SETREADONLY, FALSE, 0);
    SetWindowTextW(hInput, std::to_wstring(lastMinutes).c_str());
    UpdateStatusText();
    UpdateTray();
    Refresh();
}

// =====================================================================
//  PANELİ GÖSTER / GİZLE (Tek Birleşik Animasyon Döngüsüyle)
// =====================================================================
static void ShowFlyout(bool atCursor) {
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

    KillTimer(hMain, ID_AUTOHIDE);
    isExpandingAnim = false;
    currentBaseH = (float)(showSettings ? H_EXP : H_COL);
    g_chevronAngle = showSettings ? 180.0f : 0.0f;
    g_activeBlend = isTimerActive ? 1.0f : 0.0f;
    UpdateLayout(hMain, false);

    int wpx = PX((float)W_BASE), winH = TargetWindowHeightPx(), curDoorH = PX(currentBaseH);
    Placement pl = ComputePlacement(wpx, curDoorH);
    animTx = pl.x; animTy = pl.y; animOffX = pl.offX; animOffY = pl.offY;

    flyoutVisible = true;
    g_forceFullClear = true;
    g_flyoutAnimMode = 1;
    g_flyoutAnimStartMs = NowMs();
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
    if (!isTimerActive) {
        g_focusedCtrl = CTRL_INPUT;
        SetFocus(hInput);
        SendMessageW(hInput, EM_SETSEL, 0, -1);
    } else {
        g_focusedCtrl = CTRL_NONE;
        SetFocus(hMain);
    }
    SetVSyncActive(true);
    Refresh();
}

static void HideFlyoutImmediate() {
    if (!flyoutVisible && g_flyoutAnimMode == 0) return;
    flyoutVisible = false;
    g_flyoutAnimMode = 0;
    g_flyoutAlpha = 0.0f;
    isExpandingAnim = false;
    SetVSyncActive(false);
    KillTimer(hMain, ID_AUTOHIDE);
    SetHighResTimer(false);
    if (isDraggingOpacity || g_pressedCtrl != CTRL_NONE) {
        isDraggingOpacity = false;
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
    if (isDraggingOpacity || g_pressedCtrl != CTRL_NONE) {
        isDraggingOpacity = false;
        g_pressedCtrl = CTRL_NONE;
        ReleaseCapture();
    }
    g_flyoutAnimMode = 2;
    g_flyoutAnimStartMs = NowMs();
    g_flyoutAnimFromA = g_flyoutAlpha;
    g_hoverCtrl = CTRL_NONE;
}

static void ExitApp() {
    bool cancelOnExit = false;
    if (isTimerActive) {
        HideFlyoutImmediate();
        int r = MessageBoxW(NULL, Tr(S_EXIT_Q).c_str(), L"M.O.R.I.A.", MB_YESNOCANCEL | MB_ICONQUESTION | MB_TOPMOST);
        if (r == IDCANCEL) return;
        if (r == IDYES) {
            cancelOnExit = true;
            SavePending(false);
        }
    }
    StopShutdownWorker(cancelOnExit);
    DestroyWindow(hMain);
}

static void ShowTrayMenu() {
    HideFlyoutImmediate();
    HMENU m = CreatePopupMenu();
    AppendMenuW(m, MF_STRING, IDM_OPEN, Tr(S_M_OPEN).c_str());
    AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    if (isTimerActive) {
        AppendMenuW(m, MF_STRING, IDM_CANCEL, Tr(S_M_CANCEL).c_str());
    } else {
        const int q[3] = { 30, 60, 90 };
        const int ids[3] = { IDM_Q30, IDM_Q60, IDM_Q90 };
        for (int i = 0; i < 3; i++) {
            std::wstring t = isEnglish ? (L"Sleep in " + std::to_wstring(q[i]) + L" min")
                                       : (std::to_wstring(q[i]) + L" dk sonra uykuya geç");
            AppendMenuW(m, MF_STRING, ids[i], t.c_str());
        }
    }
    AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    AppendMenuW(m, MF_STRING, IDM_EXIT, Tr(S_M_EXIT).c_str());

    POINT pt;
    GetCursorPos(&pt);
    SetForegroundWindow(hMain);
    int cmd = (int)TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, pt.x, pt.y, 0, hMain, NULL);
    PostMessageW(hMain, WM_NULL, 0, 0);
    DestroyMenu(m);

    switch (cmd) {
        case IDM_OPEN: ShowFlyout(true); break;
        case IDM_Q30: StartProtocol(30); break;
        case IDM_Q60: StartProtocol(60); break;
        case IDM_Q90: StartProtocol(90); break;
        case IDM_CANCEL: CancelProtocol(); break;
        case IDM_EXIT: ExitApp(); break;
    }
}

// =====================================================================
//  KLAVYE ODAK & KONTROL İŞLEYİCİLERİ
// =====================================================================
static void StepMinutes(int delta) {
    if (isTimerActive) return;
    bool mel = false, valid = false;
    int m = ReadMinutesFromEdit(&mel, &valid);
    if (mel || !valid) m = lastMinutes;
    else {
        if (m == 1 && delta == 5) m = 5;
        else if (m == 5 && delta == -5) m = 1;
        else m += delta;
    }
    if (m < 1) m = 1;
    if (m > MAX_MINUTES) m = MAX_MINUTES;
    SetWindowTextW(hInput, std::to_wstring(m).c_str());
    SendMessageW(hInput, EM_SETSEL, 0, -1);
}

static void CycleFocus(bool reverse) {
    int order[10];
    int n = 0;
    if (!isTimerActive) {
        order[n++] = CTRL_INPUT;
        for (int i = 0; i < 5; i++) order[n++] = CTRL_CHIP0 + i;
    }
    order[n++] = CTRL_ACTION;
    order[n++] = CTRL_SETTINGS;
    if (showSettings && DrawerProgress() > 0.65f) {
        order[n++] = CTRL_LANG;
        order[n++] = CTRL_STARTUP;
    }
    int idx = -1;
    for (int i = 0; i < n; i++) {
        if (order[i] == g_focusedCtrl) { idx = i; break; }
    }
    if (idx < 0) idx = reverse ? (n - 1) : 0;
    else idx = (idx + (reverse ? n - 1 : 1)) % n;

    g_focusedCtrl = order[idx];
    g_showFocusRing = true;
    if (g_focusedCtrl == CTRL_INPUT && !isTimerActive) {
        SetFocus(hInput);
        SendMessageW(hInput, EM_SETSEL, 0, -1);
    } else {
        SetFocus(hMain);
    }
    Refresh();
}

static void ExecuteControlAction(HWND hwnd, int ctrlId) {
    KillTimer(hwnd, ID_AUTOHIDE);

    if (ctrlId == CTRL_ACTION) {
        if (!isTimerActive) {
            bool mellon = false;
            int m = ReadMinutesFromEdit(&mellon);
            if (mellon) {
                StopMellon();
            } else {
                StartProtocol(m);
                SetTimer(hwnd, ID_AUTOHIDE, 1800, NULL);
            }
        } else {
            CancelProtocol();
        }
    } else if (ctrlId >= CTRL_CHIP0 && ctrlId <= CTRL_CHIP4) {
        if (!isTimerActive) {
            SetWindowTextW(hInput, std::to_wstring(PRESETS[ctrlId - CTRL_CHIP0]).c_str());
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
        if (!showSettings && (g_focusedCtrl == CTRL_LANG || g_focusedCtrl == CTRL_STARTUP)) {
            g_focusedCtrl = CTRL_SETTINGS;
        }
    } else if (ctrlId == CTRL_LANG) {
        isEnglish = !isEnglish;
        SaveSettings();
        UpdateStatusText();
        UpdateTray();
    } else if (ctrlId == CTRL_STARTUP) {
        ToggleStartupStatus();
    }
    Refresh();
}

// Yerel EDIT kontrolü için temiz klavye & tekerlek alt-sınıfı
static LRESULT CALLBACK InputSubclassProc(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR) {
    switch (m) {
        case WM_KEYDOWN: {
            KillTimer(hMain, ID_AUTOHIDE);
            if (w == VK_ESCAPE) {
                StartHideFlyout();
                return 0;
            }
            if (w == VK_TAB) {
                CycleFocus(GetKeyState(VK_SHIFT) < 0);
                return 0;
            }
            if (w == VK_RETURN) {
                if (!isTimerActive) {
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
            AddFontResourceExW(fontPath.c_str(), FR_PRIVATE, 0);
            haveRingbearer = FontAvailable(L"Ringbearer");
            LoadSettings();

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
                EnqueueShutdown(L"-a");
                EnqueueShutdown(L"-s -t " + std::to_wstring(remainingSeconds));
                SendMessageW(hInput, EM_SETREADONLY, TRUE, 0);
                SetTimer(hwnd, ID_TIMER, 500, NULL);
            }
            UpdateStatusText(false);
            wcsncpy(nid.szTip, (isTimerActive ? (Tr(S_TIPLEFT) + FormatShort(remainingSeconds)) : Tr(S_TIPREADY)).c_str(), 127);
            nid.hIcon = isTimerActive ? hIconActive : hIconIdle;
            Shell_NotifyIconW(NIM_ADD, &nid);
            break;
        }

        case WM_ERASEBKGND:
            return 1;

        case WM_DISPLAYCHANGE: {
            HDC hs = GetDC(NULL);
            dpiScale = GetDeviceCaps(hs, LOGPIXELSX) / 96.0f;
            ReleaseDC(NULL, hs);
            if (dpiScale < 1.0f) dpiScale = 1.0f;
            FreeArtCache();
            FreeBackBuffer();
            FreeClipCache();
            FreeTitleClipCache();
            UpdateLayout(hwnd, flyoutVisible);
            if (flyoutVisible) {
                InterlockedExchange(&g_targetHz, (LONG)(GetExactMonitorHz() + 0.5));
            }
            break;
        }

        case WM_ACTIVATE: {
            if (LOWORD(wp) == WA_INACTIVE && flyoutVisible && !isDraggingOpacity) {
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
                StartHideFlyout();
                return 0;
            }
            if (wp == VK_TAB) {
                CycleFocus(GetKeyState(VK_SHIFT) < 0);
                return 0;
            }
            if (wp == VK_RETURN || wp == VK_SPACE) {
                if (g_focusedCtrl >= CTRL_ACTION && g_focusedCtrl <= CTRL_CHIP4) {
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

            // Fare opaklık kaydırıcısının üzerindeyse opaklığı ayarla
            POINT pt;
            GetCursorPos(&pt);
            ScreenToClient(hwnd, &pt);
            if (showSettings && DrawerProgress() > 0.65f &&
                PtInRectF(GetCtrlRect(CTRL_SLIDER), (float)pt.x, (float)pt.y)) {
                opacityVal = ClampI(opacityVal + steps * 5, 30, 100);
                ApplyLayeredAlpha(hwnd);
                SaveSettings();
                Refresh();
                return 0;
            }

            if (!isTimerActive) {
                StepMinutes(steps * 5);
            }
            return 0;
        }

        case WM_LBUTTONDOWN: {
            if (g_flyoutAnimMode == 2) break;
            KillTimer(hwnd, ID_AUTOHIDE);
            g_showFocusRing = false;
            int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
            int hit = HitTestControl(x, y);

            if (hit == CTRL_SLIDER) {
                isDraggingOpacity = true;
                SetCapture(hwnd);
                SetFocus(hwnd);
                float p = MoriaUI::ClampF((x - PXF(82.0f)) / PXF(196.0f), 0.0f, 1.0f);
                int v = 30 + (int)(p * 70.0f + 0.5f);
                if (v != opacityVal) {
                    opacityVal = v;
                    ApplyLayeredAlpha(hwnd);
                }
            } else if (hit >= CTRL_ACTION && hit <= CTRL_CHIP4) {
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
            if (isDraggingOpacity) {
                float p = MoriaUI::ClampF((x - PXF(82.0f)) / PXF(196.0f), 0.0f, 1.0f);
                int v = 30 + (int)(p * 70.0f + 0.5f);
                if (v != opacityVal) {
                    opacityVal = v;
                    ApplyLayeredAlpha(hwnd);
                }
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
            if (isDraggingOpacity) {
                isDraggingOpacity = false;
                ReleaseCapture();
                SaveSettings();
            } else if (g_pressedCtrl != CTRL_NONE) {
                int clicked = g_pressedCtrl;
                g_pressedCtrl = CTRL_NONE;
                ReleaseCapture();
                if (HitTestControl(x, y) == clicked) {
                    RectF r = GetCtrlRect(clicked);
                    float rx = (r.w > 1.0f) ? ((x - r.x) / r.w) : 0.5f;
                    float ry = (r.h > 1.0f) ? ((y - r.y) / r.h) : 0.5f;
                    MoriaUI::TriggerRipple(g_btnAnim[clicked], rx, ry);
                    ExecuteControlAction(hwnd, clicked);
                }
            }
            break;
        }

        case WM_CAPTURECHANGED:
            isDraggingOpacity = false;
            g_pressedCtrl = CTRL_NONE;
            break;

        case WM_VSYNC_TICK: {
            InterlockedExchange(&g_framePending, 0);
            if (!flyoutVisible) return 0;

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
            if (!isDraggingOpacity) {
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

            for (int cid = CTRL_ACTION; cid <= CTRL_CHIP4; cid++) {
                bool isDisabled = (cid >= CTRL_CHIP0 && cid <= CTRL_CHIP4 && isTimerActive);
                bool hov = (!isDisabled && !isDraggingOpacity && g_hoverCtrl == cid &&
                            (g_pressedCtrl == CTRL_NONE || g_pressedCtrl == cid));
                bool prs = (!isDisabled && g_pressedCtrl == cid && g_hoverCtrl == cid);
                MoriaUI::UpdateButtonAnim(g_btnAnim[cid], hov, prs, dt);
            }

            g_activeBlend      = MoriaUI::SmoothExp(g_activeBlend, isTimerActive ? 1.0f : 0.0f, 9.0f, dt);
            g_chevronAngle     = MoriaUI::SmoothExp(g_chevronAngle, showSettings ? 180.0f : 0.0f, 13.0f, dt);
            g_langBlend        = MoriaUI::SmoothExp(g_langBlend, isEnglish ? 1.0f : 0.0f, 16.0f, dt);
            g_startupBlend     = MoriaUI::SmoothExp(g_startupBlend, isStartupEnabled ? 1.0f : 0.0f, 16.0f, dt);
            g_inputFocusBlend  = MoriaUI::SmoothExp(g_inputFocusBlend, (g_inputHasFocus && !isTimerActive) ? 1.0f : 0.0f, 13.0f, dt);
            g_sliderHoverBlend = MoriaUI::SmoothExp(g_sliderHoverBlend, (g_hoverCtrl == CTRL_SLIDER || isDraggingOpacity) ? 1.0f : 0.0f, 14.0f, dt);
            g_statusFade       = MoriaUI::SmoothExp(g_statusFade, 1.0f, 10.0f, dt);

            // Hazır süre kayan seçim halosu (spring-glide)
            {
                bool mel = false, valid = false;
                int curMin = isTimerActive ? lastMinutes : ReadMinutesFromEdit(&mel, &valid);
                int selIdx = -1;
                if (!mel && (isTimerActive || valid)) {
                    for (int i = 0; i < 5; i++) {
                        if (PRESETS[i] == curMin) { selIdx = i; break; }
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
            if (isTimerActive && totalSeconds > 0) {
                targetProg = MoriaUI::ClampF(1.0f - (float)remainingSeconds / (float)totalSeconds, 0.0f, 1.0f);
            }
            g_displayProgress = MoriaUI::SmoothExp(g_displayProgress, targetProg, 8.0f, dt);

            InvalidateRect(hwnd, NULL, FALSE);
            UpdateWindow(hwnd);
            return 0;
        }

        case WM_TIMER: {
            if (wp == ID_TIMER && isTimerActive) {
                int left = (int)difftime(endTime, time(NULL));
                if (left > 0) {
                    if (left != remainingSeconds) {
                        remainingSeconds = left;
                        UpdateStatusText(false);
                        UpdateTray();
                        if (remainingSeconds <= 60 && !warnedOneMinute) {
                            warnedOneMinute = true;
                            ShowTrayBalloon(Tr(S_WARN_TITLE), Tr(S_WARN_MSG));
                        }
                    }
                } else {
                    KillTimer(hwnd, ID_TIMER);
                    isTimerActive = false;
                    remainingSeconds = 0;
                    currentStatus = 4;
                    SavePending(false);
                    SendMessageW(hInput, EM_SETREADONLY, FALSE, 0);
                    UpdateStatusText();
                    UpdateTray();
                    Refresh();
                }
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
            bool isMellonTyped = false, isNumValid = false;
            int editMinutes = ReadMinutesFromEdit(&isMellonTyped, &isNumValid);
            int selectedPresetIdx = -1;
            {
                int refMin = isTimerActive ? lastMinutes : editMinutes;
                if (!isMellonTyped && (isTimerActive || isNumValid)) {
                    for (int i = 0; i < 5; i++) {
                        if (PRESETS[i] == refMin) { selectedPresetIdx = i; break; }
                    }
                }
            }

            float drawerP = DrawerProgress();
            float drawerAlpha = MoriaUI::ClampF((drawerP - 0.12f) / 0.88f, 0.0f, 1.0f);
            float drawerSlide = (1.0f - drawerAlpha) * (-8.0f * s);
            float langRowX = 0, langRowY = 0, langRowW = 0, langRowH = 0;
            float startRowX = 0, startRowY = 0, startRowW = 0, startRowH = 0;

            {
                Gdiplus::Graphics g(hdc);
                g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
                g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);

                // A. İlerleme Çubuğu
                bool urgent = (isTimerActive && remainingSeconds <= 60);
                MoriaUI::DrawProgressBarGdip(g, PXF(86.0f), PXF(274.0f), PXF((float)Y_BAR), s,
                                             g_displayProgress, isTimerActive, urgent, timeMs);

                // B. Hazır Süre Rayı, Kayan Seçim Halosu ve 5 Mücevher Çip
                MoriaUI::DrawPresetRail(g, PXF(68.0f), PXF((float)Y_CHIPS), PXF(224.0f), PXF(28.0f), s, isTimerActive);
                MoriaUI::DrawSlidingChipIndicator(g, PXF(g_chipSelX), PXF((float)Y_CHIPS + 3.0f),
                                                  PXF(40.0f), PXF(22.0f), s, g_chipSelAlpha, isTimerActive);
                for (int i = 0; i < 5; i++) {
                    int cid = CTRL_CHIP0 + i;
                    RectF cr = GetCtrlRect(cid);
                    MoriaUI::DrawPresetChipSurface(g, cr.x, cr.y, cr.w, cr.h, s,
                                                   g_btnAnim[cid], (i == selectedPresetIdx),
                                                   (g_showFocusRing && g_focusedCtrl == cid), isTimerActive);
                }

                // C. Dakika Giriş Madalyonu (Fëanor Yıldızı Üzerinde)
                RectF ir = GetCtrlRect(CTRL_INPUT);
                MoriaUI::DrawInputMedallion(g, ir.x, ir.y, ir.w, ir.h, s,
                                            g_inputFocusBlend, (!isTimerActive && isMellonTyped),
                                            isTimerActive, (float)pulse);

                // D. Ana Aksiyon Elf Kalkanı Butonu
                RectF ar = GetCtrlRect(CTRL_ACTION);
                MoriaUI::DrawActionCrestButton(g, ar.x, ar.y, ar.w, ar.h, s,
                                               g_btnAnim[CTRL_ACTION], g_activeBlend,
                                               (g_showFocusRing && g_focusedCtrl == CTRL_ACTION), timeMs, (float)pulse);

                // E. Ayarlar Kapsül Butonu + Dönen Ok + Kanat Çizgileri
                RectF sr = GetCtrlRect(CTRL_SETTINGS);
                MoriaUI::DrawSettingsPillButton(g, sr.x, sr.y, sr.w, sr.h, s,
                                                g_btnAnim[CTRL_SETTINGS], g_chevronAngle,
                                                (g_showFocusRing && g_focusedCtrl == CTRL_SETTINGS),
                                                PXF(70.0f), PXF(290.0f));

                // F. Ayarlar Çekmecesi (Kademeli Kayarak Belirme, Sıfır Hayalet Buton!)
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

                    // Dil satırı + TR/EN bölünmüş rozeti
                    float aLang = MoriaUI::ClampF(drawerAlpha * 1.25f, 0.0f, 1.0f);
                    RectF lr = GetCtrlRect(CTRL_LANG, drawerSlide);
                    MoriaUI::DrawSettingsRowBase(g, lr.x, lr.y, lr.w, lr.h, s,
                                                 g_btnAnim[CTRL_LANG], (g_showFocusRing && g_focusedCtrl == CTRL_LANG),
                                                 aLang, langRowX, langRowY, langRowW, langRowH);
                    MoriaUI::DrawLangSegmentedBadge(g, langRowX, langRowY, langRowW, langRowH,
                                                    s, g_langBlend, aLang);

                    // Windows ile Başla satırı + Animasyonlu Toggle Switch
                    float aStart = MoriaUI::ClampF((drawerAlpha - 0.10f) / 0.90f, 0.0f, 1.0f);
                    if (aStart > 0.01f) {
                        RectF str = GetCtrlRect(CTRL_STARTUP, drawerSlide * 1.15f);
                        MoriaUI::DrawSettingsRowBase(g, str.x, str.y, str.w, str.h, s,
                                                     g_btnAnim[CTRL_STARTUP], (g_showFocusRing && g_focusedCtrl == CTRL_STARTUP),
                                                     aStart, startRowX, startRowY, startRowW, startRowH);
                        MoriaUI::DrawStartupToggleSwitch(g, startRowX, startRowY, startRowW, startRowH,
                                                         s, g_startupBlend, aStart);
                    }

                    // Opaklık Kaydırıcısı
                    float aSlid = MoriaUI::ClampF((drawerAlpha - 0.18f) / 0.82f, 0.0f, 1.0f);
                    if (aSlid > 0.01f) {
                        float opNorm = (float)(opacityVal - 30) / 70.0f;
                        MoriaUI::DrawOpacitySliderGdip(g, PXF(82.0f), PXF(278.0f),
                                                       PXF((float)Y_OPSLIDER) + drawerSlide * 1.25f,
                                                       s, opNorm, g_sliderHoverBlend, isDraggingOpacity, aSlid);
                    }
                }
            }

            // =================================================================
            //  KESKİN CLEARTYPE METİN KATMANI (GDI)
            // =================================================================

            // --- Alt başlık (iki ağaç dalı arasına taşmadan hizalı)
            SetTextColor(hdc, RGB(140, 200, 232));
            SelectObject(hdc, hFontSub ? hFontSub : hFontSmall);
            {
                std::wstring sub = Tr(S_SUB);
                RECT r = { PX(76.0f), PX((float)Y_SUB + 2.0f), PX((float)W_BASE - 76.0f), PX((float)Y_SUB + 18.0f) };
                DrawTextW(hdc, sub.c_str(), -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            }

            // --- Büyük saat ("mellon" önizlemesi ve 100+ saat kompakt font desteği ile)
            {
                std::wstring tmStr;
                bool useCompact = false;
                COLORREF tc = COLOR_TEXT;

                if (!isTimerActive && isMellonTyped) {
                    tmStr = L"MELLON";
                    tc = COLOR_ITHILDIN;
                    useCompact = true;
                } else {
                    int showSec = isTimerActive ? remainingSeconds : editMinutes * 60;
                    tmStr = FormatHMS(showSec);
                    useCompact = (showSec >= 360000); // 100+ saatte taşmayı önle
                    if (isTimerActive) {
                        tc = (remainingSeconds <= 60) ? COLOR_RED : COLOR_ITHILDIN;
                    }
                }

                SelectObject(hdc, useCompact ? hFontTimeCompact : hFontTime);
                RECT r = { 0, PX((float)Y_TIME), PX((float)W_BASE), PX((float)Y_TIME + 52) };
                if (isTimerActive || isMellonTyped) {
                    COLORREF glowTxt = (isTimerActive && remainingSeconds <= 60) ? RGB(115, 32, 32) : outerGlow;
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
                if (currentStatus == 1 || currentStatus == 2) baseCol = COLOR_ITHILDIN;
                else if (currentStatus == 3 || currentStatus == 4) baseCol = COLOR_RED;
                SetTextColor(hdc, MoriaUI::MixRGB(RGB(14, 22, 30), baseCol, g_statusFade));
                SelectObject(hdc, hFontMed);
                RECT r = { PX(58), PX((float)Y_STATUS), PX((float)W_BASE - 58), PX((float)Y_STATUS + 24) };
                DrawTextW(hdc, statusText.c_str(), -1, &r, DT_CENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            }

            // --- Hazır Süre Çip Metinleri (15 / 30 / 45 / 60 / 90 dk)
            SelectObject(hdc, hFontChip);
            for (int i = 0; i < 5; i++) {
                int cid = CTRL_CHIP0 + i;
                RectF cr = GetCtrlRect(cid);
                float yOff = isTimerActive ? 0.0f : (g_btnAnim[cid].press * 1.0f * s - g_btnAnim[cid].hover * 0.6f * s);
                RECT r = { (LONG)cr.x, (LONG)(cr.y + yOff), (LONG)(cr.x + cr.w), (LONG)(cr.y + cr.h + yOff) };
                bool sel = (i == selectedPresetIdx);
                COLORREF tc = isTimerActive
                    ? COLOR_MUTED
                    : (sel ? RGB(230, 250, 255) : MoriaUI::MixRGB(COLOR_TEXT, COLOR_ITHILDIN, g_btnAnim[cid].hover));
                SetTextColor(hdc, tc);
                std::wstring txt = std::to_wstring(PRESETS[i]) + L" " + Tr(S_UNIT);
                DrawTextW(hdc, txt.c_str(), -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            }

            // --- Dakika etiketi
            SetTextColor(hdc, RGB(145, 205, 235));
            SelectObject(hdc, hFontSmall);
            {
                std::wstring lbl = Tr(S_MINLABEL);
                RECT r = { PX(58), PX((float)Y_LABEL), PX((float)W_BASE - 58), PX((float)Y_LABEL + 18) };
                DrawTextW(hdc, lbl.c_str(), -1, &r, DT_CENTER | DT_SINGLELINE);
            }

            // --- Ana Aksiyon Butonu Metni (fiziksel basma kayması ile)
            {
                RectF ar = GetCtrlRect(CTRL_ACTION);
                const auto& st = g_btnAnim[CTRL_ACTION];
                float yOff = st.press * 1.4f * s - st.hover * 0.6f * s;
                RECT r = { (LONG)(ar.x + 12.0f * s), (LONG)(ar.y + yOff), (LONG)(ar.x + ar.w - 12.0f * s), (LONG)(ar.y + ar.h + yOff) };

                std::wstring actTxt = Tr(isTimerActive ? S_CANCEL : S_START);
                COLORREF baseCol = MoriaUI::MixRGB(COLOR_ITHILDIN, COLOR_RED, g_activeBlend);
                COLORREF txtCol = MoriaUI::MixRGB(baseCol, RGB(240, 252, 255), st.hover * 0.45f);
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

            // --- Ayarlar Çekmecesi Metinleri (Kademeli Solma ile)
            if (drawerAlpha > 0.05f) {
                COLORREF darkStone = RGB(12, 20, 29);

                // 1. Dil Satırı + TR / EN Rozet Yazıları
                float aLang = MoriaUI::ClampF(drawerAlpha * 1.25f, 0.0f, 1.0f);
                {
                    SelectObject(hdc, hFontSmall);
                    COLORREF lblCol = MoriaUI::MixRGB(darkStone, MoriaUI::MixRGB(COLOR_TEXT, COLOR_ITHILDIN, g_btnAnim[CTRL_LANG].hover * 0.4f), aLang);
                    SetTextColor(hdc, lblCol);
                    RECT rLbl = { (LONG)(langRowX + 14.0f * s), (LONG)langRowY, (LONG)(langRowX + langRowW - 70.0f * s), (LONG)(langRowY + langRowH) };
                    std::wstring lTxt = Tr(S_LANG_LBL);
                    DrawTextW(hdc, lTxt.c_str(), -1, &rLbl, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

                    // Rozet içi TR | EN
                    float bw = 54.0f * s, bh = 18.0f * s;
                    float bx = langRowX + langRowW - bw - 10.0f * s;
                    float by = langRowY + (langRowH - bh) * 0.5f;
                    SelectObject(hdc, hFontBadge);
                    RECT rTr = { (LONG)bx, (LONG)by, (LONG)(bx + bw * 0.5f), (LONG)(by + bh) };
                    RECT rEn = { (LONG)(bx + bw * 0.5f), (LONG)by, (LONG)(bx + bw), (LONG)(by + bh) };
                    SetTextColor(hdc, MoriaUI::MixRGB(darkStone, MoriaUI::MixRGB(RGB(238, 252, 255), RGB(118, 154, 182), g_langBlend), aLang));
                    DrawTextW(hdc, L"TR", -1, &rTr, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                    SetTextColor(hdc, MoriaUI::MixRGB(darkStone, MoriaUI::MixRGB(RGB(118, 154, 182), RGB(238, 252, 255), g_langBlend), aLang));
                    DrawTextW(hdc, L"EN", -1, &rEn, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                }

                // 2. Windows ile Başla Satırı
                float aStart = MoriaUI::ClampF((drawerAlpha - 0.10f) / 0.90f, 0.0f, 1.0f);
                if (aStart > 0.05f) {
                    SelectObject(hdc, hFontSmall);
                    COLORREF lblCol = MoriaUI::MixRGB(darkStone, MoriaUI::MixRGB(COLOR_TEXT, COLOR_ITHILDIN, g_btnAnim[CTRL_STARTUP].hover * 0.4f), aStart);
                    SetTextColor(hdc, lblCol);
                    RECT rLbl = { (LONG)(startRowX + 14.0f * s), (LONG)startRowY, (LONG)(startRowX + startRowW - 56.0f * s), (LONG)(startRowY + startRowH) };
                    std::wstring sTxt = Tr(S_STARTUP_LBL);
                    DrawTextW(hdc, sTxt.c_str(), -1, &rLbl, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                }

                // 3. Opaklık Etiketi
                float aSlid = MoriaUI::ClampF((drawerAlpha - 0.18f) / 0.82f, 0.0f, 1.0f);
                if (aSlid > 0.05f) {
                    SelectObject(hdc, hFontSmall);
                    COLORREF opCol = MoriaUI::MixRGB(darkStone, MoriaUI::MixRGB(COLOR_TEXT, COLOR_ITHILDIN, g_sliderHoverBlend * 0.55f), aSlid);
                    SetTextColor(hdc, opCol);
                    std::wstring opTxt = Tr(S_OPACITY) + PercentText(opacityVal);
                    RECT rOp = { PX(58), (LONG)(PXF((float)Y_OPLBL) + drawerSlide * 1.25f),
                                 PX((float)W_BASE - 58), (LONG)(PXF((float)Y_OPLBL + 20.0f) + drawerSlide * 1.25f) };
                    DrawTextW(hdc, opTxt.c_str(), -1, &rOp, DT_CENTER | DT_SINGLELINE);
                }
            }

            SelectClipRgn(hdc, NULL);
            SelectObject(hdc, origFont);
            BitBlt(hdcWindow, 0, 0, clientW, dirtyH, hdc, 0, 0, SRCCOPY);
            EndPaint(hwnd, &ps);
            break;
        }

        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORSTATIC: {
            HDC hdc = (HDC)wp;
            SetTextColor(hdc, isTimerActive ? COLOR_MUTED : COLOR_ITHILDIN);
            SetBkColor(hdc, COLOR_INPUT_BG);
            return (LRESULT)hInputBrush;
        }

        case WM_COMMAND: {
            int id = LOWORD(wp), code = HIWORD(wp);
            if (id == ID_INPUT) {
                if (code == EN_CHANGE) {
                    KillTimer(hwnd, ID_AUTOHIDE);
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
            SetHighResTimer(false);
            StopVSyncPacer();
            if (hInput) RemoveWindowSubclass(hInput, InputSubclassProc, 0);
            RemoveFontResourceExW(fontPath.c_str(), FR_PRIVATE, 0);
            KillTimer(hwnd, ID_TIMER);
            KillTimer(hwnd, ID_AUTOHIDE);
            StopShutdownWorker(false);
            FreeArtCache();
            FreeBackBuffer();
            FreeClipCache();
            FreeTitleClipCache();
            Shell_NotifyIconW(NIM_DELETE, &nid);
            if (hIconIdle) DestroyIcon(hIconIdle);
            if (hIconActive) DestroyIcon(hIconActive);
            if (hIconBig) DestroyIcon(hIconBig);
            if (hFontTitle) DeleteObject(hFontTitle);
            if (hFontSub) DeleteObject(hFontSub);
            if (hFontTime) DeleteObject(hFontTime);
            if (hFontTimeCompact) DeleteObject(hFontTimeCompact);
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
    HANDLE hMutex = CreateMutexW(NULL, TRUE, L"Local\\MORIA.SingleInstance");
    if (hMutex && GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND hOther = FindWindowW(L"MoriaFlyoutClass", NULL);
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

    SetProcessDPIAware();
    HDC hScreen = GetDC(NULL);
    dpiScale = GetDeviceCaps(hScreen, LOGPIXELSX) / 96.0f;
    ReleaseDC(NULL, hScreen);
    if (dpiScale < 1.0f) dpiScale = 1.0f;
    g_s = dpiScale;

    wchar_t exePath[MAX_PATH];
    GetModuleFileNameW(NULL, exePath, MAX_PATH);
    std::wstring dir = exePath;
    size_t slash = dir.find_last_of(L"\\/");
    dir = (slash == std::wstring::npos) ? L"" : dir.substr(0, slash + 1);
    fontPath = dir + L"ringbearer.ttf";

    bool trayOnly = (wcsstr(GetCommandLineW(), L"--tray") != NULL);
    g_msgTaskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");

    hIconBig = MakeDoorIcon(GetSystemMetrics(SM_CXICON), COLOR_ITHILDIN);

    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = L"MoriaFlyoutClass";
    wc.hbrBackground = NULL;
    wc.hIcon = hIconBig;
    wc.hIconSm = hIconBig;
    if (!RegisterClassExW(&wc)) {
        Gdiplus::GdiplusShutdown(gdiplusToken);
        return 0;
    }

    HWND hwnd = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_LAYERED,
                                L"MoriaFlyoutClass", L"M.O.R.I.A. - Doors of Durin",
                                WS_POPUP | WS_CLIPCHILDREN,
                                0, 0, W_BASE, H_COL, NULL, NULL, hInstance, NULL);
    if (!hwnd) {
        Gdiplus::GdiplusShutdown(gdiplusToken);
        return 0;
    }

    if (!trayOnly) ShowFlyout(false);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    Gdiplus::GdiplusShutdown(gdiplusToken);
    if (hMutex) CloseHandle(hMutex);
    return (int)msg.wParam;
}
