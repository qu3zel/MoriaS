// fullscreen_mode.h - M.O.R.I.A. Tam Ekran Uyku Sığınağı (Fullscreen Sleep Sanctuary)
// - Varsayılan tema: Tam ekran çözünürlüklü prosedürel Durin'in Kapıları + Moria kaya duvarı
// - Özel görsel desteği: PNG / JPG / BMP (en-boy oranı korumalı kaplama + gece vinyeti)
// - Çok katmanlı Durin tema partikülleri (Ithildin tozları, Elf parıltıları, şömine korları, dış yağmur çizgileri)
// - Fare hareketsizken 3.5 sn sonra gizlenen cam kontrol paneli (Şömine, Yağmur + 3 Mod, Karartma, İptal, Çık)
// - Native monitör yenileme hızına (DwmFlush VSync) tam senkronize
#pragma once

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#include <windows.h>
#include <windowsx.h>
#include <objidl.h>
#include <gdiplus.h>
#include <string>
#include <vector>
#include <math.h>
#include "door_art.h"
#include "ui_widgets.h"
#include "particles.h"

namespace MoriaFullscreen {

struct StateSnapshot {
    bool isEnglish = false;
    bool haveRingbearer = false;
    bool isSleepActive = false;
    bool isSleepClosing = false;
    int  sleepRemainingSec = 0;
    int  sleepTotalSec = 0;
    std::wstring sleepCloseClock;
    std::wstring currentClockStr;

    bool isAlarmRinging = false;

    bool fireEnabled = true;
    int  fireVol = 55;
    bool rainEnabled = true;
    int  rainVol = 68;
    int  rainMode = 0;       // 0=Car, 1=Light, 2=Storm

    bool useCustomImg = false;
    std::wstring customImgPath;
    int  dimmer = 12;        // 0..75 %
    bool dimOtherMonitors = true;
};

struct Callbacks {
    StateSnapshot (*GetState)() = NULL;
    void (*OnToggleFire)() = NULL;
    void (*OnSetFireVol)(int vol) = NULL;
    void (*OnToggleRain)() = NULL;
    void (*OnSetRainVol)(int vol) = NULL;
    void (*OnSetRainMode)(int mode) = NULL;
    void (*OnSetDimmer)(int dim) = NULL;
    void (*OnExtendSleep)() = NULL;
    void (*OnCancelSleep)() = NULL;
    void (*OnDismissAlarm)() = NULL;
    void (*OnSnoozeAlarm)() = NULL;
    void (*OnVisibilityChanged)(bool visible) = NULL;
    double (*NowMs)() = NULL;
};

enum DockCtrl {
    DC_NONE = 0,
    DC_FIRE_TOGGLE = 1,
    DC_FIRE_SLIDER = 2,
    DC_RAIN_TOGGLE = 3,
    DC_RAIN_MODE   = 4,
    DC_RAIN_SLIDER = 5,
    DC_DIM_SLIDER  = 6,
    DC_CANCEL      = 7,
    DC_EXIT        = 8,
    DC_ALARM_DISMISS = 9,
    DC_ALARM_SNOOZE  = 10,
    DC_EXTEND        = 11,
    DC_COUNT         = 12
};

struct RectF { float x, y, w, h; };
static inline bool InR(const RectF& r, float x, float y, float pad = 0.0f) {
    return x >= r.x - pad && x <= r.x + r.w + pad && y >= r.y - pad && y <= r.y + r.h + pad;
}

class Sanctuary {
public:
    bool Init(HINSTANCE hInst, const Callbacks& cb) {
        m_hInst = hInst;
        m_cb = cb;

        WNDCLASSEXW wc = {};
        wc.cbSize = sizeof(wc);
        wc.style = CS_DBLCLKS | CS_HREDRAW | CS_VREDRAW;
        wc.lpfnWndProc = StaticWndProc;
        wc.hInstance = hInst;
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
#ifdef MORIA_ISOLATED_TEST
        wc.lpszClassName = L"MoriaFullscreenTestClass";
#else
        wc.lpszClassName = L"MoriaFullscreenClass";
#endif
        wc.hbrBackground = NULL;
        RegisterClassExW(&wc);

        WNDCLASSEXW wcDim = {};
        wcDim.cbSize = sizeof(wcDim);
        wcDim.style = CS_DBLCLKS;
        wcDim.lpfnWndProc = StaticDimWndProc;
        wcDim.hInstance = hInst;
        wcDim.hCursor = LoadCursor(NULL, IDC_ARROW);
#ifdef MORIA_ISOLATED_TEST
        wcDim.lpszClassName = L"MoriaDimOverlayTestClass";
#else
        wcDim.lpszClassName = L"MoriaDimOverlayClass";
#endif
        wcDim.hbrBackground = NULL;
        RegisterClassExW(&wcDim);
        m_dimClassName = wcDim.lpszClassName;

        m_hwnd = CreateWindowExW(
            WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TOOLWINDOW,
            wc.lpszClassName, L"M.O.R.I.A. - Doors of Durin Sanctuary",
            WS_POPUP,
            0, 0, 1280, 720, NULL, NULL, hInst, this
        );
        if (!m_hwnd) return false;
        m_particles.Init(68, 20, 22, 36, 0xA490177u);
        return true;
    }

    void Destroy() {
        HideImmediate();
        FreeCaches();
        FreeFonts();
        if (m_hwnd) {
            DestroyWindow(m_hwnd);
            m_hwnd = NULL;
        }
    }

    HWND GetHwnd() const { return m_hwnd; }
    bool IsVisible() const { return m_visible; }

    void Open(POINT anchorPt, bool previewMode) {
        if (!m_hwnd || !m_cb.GetState || !m_cb.NowMs) return;
        m_previewMode = previewMode;

        HMONITOR mon = MonitorFromPoint(anchorPt, MONITOR_DEFAULTTONEAREST);
        MONITORINFO mi = {};
        mi.cbSize = sizeof(mi);
        GetMonitorInfoW(mon, &mi);
        m_monRect = mi.rcMonitor;
        int w = m_monRect.right - m_monRect.left;
        int h = m_monRect.bottom - m_monRect.top;
        if (w < 320) w = 1280;
        if (h < 240) h = 720;

        m_w = w;
        m_h = h;
        UpdateMetricsForSize(w, h);

        RebuildFonts();
        // Not: Çözünürlük veya özel görsel değişmediyse arka plan önbelleğini sıfırlama (anında açılış!)

        double now = m_cb.NowMs();
        m_openTick = GetTickCount64();
        m_visible = true;
        m_animMode = 1; // fade-in
        m_animStartMs = now;
        if (m_winAlpha < 0.06f) m_winAlpha = 0.06f; // İlk karede alpha=0 click-through olmasını engelle
        m_animFromA = m_winAlpha;
        m_lastFrameMs = now;
        m_lastMouseMoveMs = now;
        m_hudAlpha = 1.0f;
        m_hoverCtrl = DC_NONE;
        m_pressedCtrl = DC_NONE;
        m_dragCtrl = DC_NONE;
        m_cursorHidden = false;

        SetLayeredWindowAttributes(m_hwnd, 0, MoriaUI::ClampB(m_winAlpha * 255.0f), LWA_ALPHA);
        StateSnapshot stOpen = m_cb.GetState();
        SyncMonitorOverlays(mon, stOpen.dimOtherMonitors);
        SetWindowPos(m_hwnd, HWND_TOPMOST, m_monRect.left, m_monRect.top, w, h, SWP_SHOWWINDOW);
        ActivateWindowRobust();

        if (m_cb.OnVisibilityChanged) m_cb.OnVisibilityChanged(true);
        InvalidateRect(m_hwnd, NULL, FALSE);
    }

    bool HandleEscape() {
        if (!m_visible || m_animMode == 2 || !m_cb.GetState) return false;
        StateSnapshot st = m_cb.GetState();
        if (st.isAlarmRinging && m_cb.OnDismissAlarm) {
            m_cb.OnDismissAlarm();
        } else {
            CloseSmooth();
        }
        return true;
    }

    void OnDisplayChange() {
        if (!m_visible || !m_hwnd) return;
        HMONITOR mon = MonitorFromWindow(m_hwnd, MONITOR_DEFAULTTONEAREST);
        MONITORINFO mi = {};
        mi.cbSize = sizeof(mi);
        if (!GetMonitorInfoW(mon, &mi)) return;
        m_monRect = mi.rcMonitor;
        int w = m_monRect.right - m_monRect.left;
        int h = m_monRect.bottom - m_monRect.top;
        if (w < 320 || h < 240) return;
        m_w = w;
        m_h = h;
        UpdateMetricsForSize(w, h);
        RebuildFonts();
        InvalidateBgCache();
        if (m_cb.GetState) {
            StateSnapshot st = m_cb.GetState();
            SyncMonitorOverlays(mon, st.dimOtherMonitors);
        }
        SetWindowPos(m_hwnd, HWND_TOPMOST, m_monRect.left, m_monRect.top, w, h, SWP_NOACTIVATE);
        InvalidateRect(m_hwnd, NULL, FALSE);
    }

    void CloseSmooth() {
        if (!m_visible || m_animMode == 2) return;
        ShowCursorForce(true);
        if (m_dragCtrl != DC_NONE || m_pressedCtrl != DC_NONE) {
            m_dragCtrl = DC_NONE;
            m_pressedCtrl = DC_NONE;
            ReleaseCapture();
        }
        m_animMode = 2;
        m_animStartMs = m_cb.NowMs ? m_cb.NowMs() : 0.0;
        m_animFromA = m_winAlpha;
    }

    void HideImmediate() {
        if (!m_visible && m_animMode == 0) return;
        ShowCursorForce(true);
        m_visible = false;
        m_animMode = 0;
        m_winAlpha = 0.0f;
        m_dragCtrl = DC_NONE;
        m_pressedCtrl = DC_NONE;
        DestroyMonitorOverlays();
        if (m_hwnd) ShowWindow(m_hwnd, SW_HIDE);
        if (m_cb.OnVisibilityChanged) m_cb.OnVisibilityChanged(false);
    }

    void InvalidateBgCache() {
        m_bgDirty = true;
    }

    // DwmFlush VSync tick'i doğrudan ana pacer tarafından her monitör karesinde çağrılır
    void OnVSyncTick() {
        if (!m_visible || !m_hwnd || !m_cb.NowMs || !m_cb.GetState) return;
        double now = m_cb.NowMs();
        float dt = (float)((now - m_lastFrameMs) * 0.001);
        if (dt < 0.0004f) dt = 0.0004f;
        if (dt > 0.05f)   dt = 0.05f;
        m_lastFrameMs = now;

        // 1. Yumuşak tam ekran açılış / kapanış
        if (m_animMode == 1) {
            double t = (now - m_animStartMs) / 280.0;
            if (t >= 1.0) { t = 1.0; m_animMode = 0; }
            float e = 1.0f - powf(1.0f - (float)t, 3.0f);
            m_winAlpha = m_animFromA + (1.0f - m_animFromA) * e;
            SetLayeredWindowAttributes(m_hwnd, 0, MoriaUI::ClampB(m_winAlpha * 255.0f), LWA_ALPHA);
            UpdateOverlayAlphas();
        } else if (m_animMode == 2) {
            double t = (now - m_animStartMs) / 180.0;
            if (t >= 1.0) {
                HideImmediate();
                return;
            }
            float e = (float)t * (float)t;
            m_winAlpha = m_animFromA * (1.0f - e);
            SetLayeredWindowAttributes(m_hwnd, 0, MoriaUI::ClampB(m_winAlpha * 255.0f), LWA_ALPHA);
            UpdateOverlayAlphas();
        }

        StateSnapshot st = m_cb.GetState();

        // 2. Fare hareketsizliğinde kontrol panelini & imleci 3.5 sn sonra gizle
        bool keepHud = (m_dragCtrl != DC_NONE) || (m_pressedCtrl != DC_NONE) || (m_hoverCtrl != DC_NONE) ||
                       st.isAlarmRinging || ((now - m_lastMouseMoveMs) < 3500.0);
        m_hudAlpha = MoriaUI::SmoothExp(m_hudAlpha, keepHud ? 1.0f : 0.0f, keepHud ? 10.0f : 3.2f, dt);

        if (!keepHud && m_hudAlpha < 0.06f && m_animMode == 0) {
            ShowCursorForce(false);
        } else if (keepHud) {
            ShowCursorForce(true);
        }

        // 2b. Dock buton & kaydırıcı Native Hz delta-time animasyonları
        for (int cid = 1; cid < DC_COUNT; cid++) {
            bool hov = (m_dragCtrl == DC_NONE && m_hoverCtrl == cid &&
                        (m_pressedCtrl == DC_NONE || m_pressedCtrl == cid));
            bool prs = (m_pressedCtrl == cid && m_hoverCtrl == cid);
            MoriaUI::UpdateButtonAnim(m_btnAnim[cid], hov, prs, dt);
        }
        m_sliderHover[0] = MoriaUI::SmoothExp(m_sliderHover[0], (m_hoverCtrl == DC_FIRE_SLIDER || m_dragCtrl == DC_FIRE_SLIDER) ? 1.0f : 0.0f, 14.0f, dt);
        m_sliderHover[1] = MoriaUI::SmoothExp(m_sliderHover[1], (m_hoverCtrl == DC_RAIN_SLIDER || m_dragCtrl == DC_RAIN_SLIDER) ? 1.0f : 0.0f, 14.0f, dt);
        m_sliderHover[2] = MoriaUI::SmoothExp(m_sliderHover[2], (m_hoverCtrl == DC_DIM_SLIDER  || m_dragCtrl == DC_DIM_SLIDER)  ? 1.0f : 0.0f, 14.0f, dt);

        // 3. Partiküller & ilerleme yumuşatma
        float emberInt = st.fireEnabled ? (st.fireVol / 100.0f) : 0.0f;
        float rainInt  = st.rainEnabled ? (st.rainVol / 100.0f) : 0.0f;
        m_particles.Update(dt, emberInt, rainInt, st.rainMode);

        float targetProg = 0.0f;
        if (st.isSleepActive && st.sleepTotalSec > 0) {
            targetProg = MoriaUI::ClampF(1.0f - (float)st.sleepRemainingSec / (float)st.sleepTotalSec, 0.0f, 1.0f);
        }
        m_dispProg = MoriaUI::SmoothExp(m_dispProg, targetProg, 8.0f, dt);

        InvalidateRect(m_hwnd, NULL, FALSE);
        UpdateWindow(m_hwnd);
    }

private:
    static LRESULT CALLBACK StaticDimWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        Sanctuary* self = NULL;
        if (msg == WM_NCCREATE) {
            CREATESTRUCTW* cs = (CREATESTRUCTW*)lp;
            self = (Sanctuary*)cs->lpCreateParams;
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)self);
        } else {
            self = (Sanctuary*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
        }
        switch (msg) {
            case WM_ERASEBKGND:
                return 1;
            case WM_PAINT: {
                PAINTSTRUCT ps;
                HDC hdc = BeginPaint(hwnd, &ps);
                RECT rc;
                GetClientRect(hwnd, &rc);
                HBRUSH br = CreateSolidBrush(RGB(4, 7, 11));
                FillRect(hdc, &rc, br);
                DeleteObject(br);
                EndPaint(hwnd, &ps);
                return 0;
            }
            case WM_KEYDOWN:
            case WM_SYSKEYDOWN:
                if (wp == VK_ESCAPE && self) {
                    self->HandleEscape();
                    return 0;
                }
                break;
            case WM_LBUTTONDBLCLK:
            case WM_RBUTTONUP:
                if (self) {
                    self->CloseSmooth();
                    return 0;
                }
                break;
            case WM_LBUTTONDOWN:
                if (self) {
                    if (self->m_cb.NowMs) self->m_lastMouseMoveMs = self->m_cb.NowMs();
                    self->ActivateWindowRobust();
                    return 0;
                }
                break;
            case WM_CLOSE:
                if (self) self->CloseSmooth();
                return 0;
        }
        return DefWindowProcW(hwnd, msg, wp, lp);
    }

    struct MonCollectCtx {
        HMONITOR excludeMon;
        std::vector<RECT> rects;
    };

    static BOOL CALLBACK CollectOtherMonitorsProc(HMONITOR hMon, HDC, LPRECT lprcMon, LPARAM data) {
        MonCollectCtx* ctx = (MonCollectCtx*)data;
        if (ctx && hMon != ctx->excludeMon && lprcMon) {
            ctx->rects.push_back(*lprcMon);
        }
        return TRUE;
    }

    bool IsOverlayHwnd(HWND h) const {
        if (!h) return false;
        for (size_t i = 0; i < m_dimOverlays.size(); i++) {
            if (m_dimOverlays[i] == h) return true;
        }
        return false;
    }

    void DestroyMonitorOverlays() {
        for (size_t i = 0; i < m_dimOverlays.size(); i++) {
            if (m_dimOverlays[i] && IsWindow(m_dimOverlays[i])) {
                DestroyWindow(m_dimOverlays[i]);
            }
        }
        m_dimOverlays.clear();
    }

    void UpdateOverlayAlphas() {
        BYTE a = MoriaUI::ClampB(m_winAlpha * 242.0f);
        for (size_t i = 0; i < m_dimOverlays.size(); i++) {
            if (m_dimOverlays[i] && IsWindow(m_dimOverlays[i])) {
                SetLayeredWindowAttributes(m_dimOverlays[i], 0, a, LWA_ALPHA);
            }
        }
    }

    void SetOverlayZOrder(HWND insertAfter) {
        for (size_t i = 0; i < m_dimOverlays.size(); i++) {
            if (m_dimOverlays[i] && IsWindow(m_dimOverlays[i])) {
                SetWindowPos(m_dimOverlays[i], insertAfter, 0, 0, 0, 0,
                             SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
            }
        }
    }

    void SyncMonitorOverlays(HMONITOR mainMon, bool enabled) {
        DestroyMonitorOverlays();
        if (!enabled || !m_hInst || m_dimClassName.empty()) return;
        MonCollectCtx ctx;
        ctx.excludeMon = mainMon;
        EnumDisplayMonitors(NULL, NULL, CollectOtherMonitorsProc, (LPARAM)&ctx);
        BYTE a = MoriaUI::ClampB(m_winAlpha * 242.0f);
        for (size_t i = 0; i < ctx.rects.size(); i++) {
            const RECT& rc = ctx.rects[i];
            int rw = rc.right - rc.left;
            int rh = rc.bottom - rc.top;
            if (rw < 64 || rh < 64) continue;
            HWND hOv = CreateWindowExW(
                WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
                m_dimClassName.c_str(), L"",
                WS_POPUP,
                rc.left, rc.top, rw, rh, NULL, NULL, m_hInst, this
            );
            if (hOv) {
                SetLayeredWindowAttributes(hOv, 0, a, LWA_ALPHA);
                SetWindowPos(hOv, HWND_TOPMOST, rc.left, rc.top, rw, rh, SWP_SHOWWINDOW | SWP_NOACTIVATE);
                m_dimOverlays.push_back(hOv);
            }
        }
    }

    static LRESULT CALLBACK StaticWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        Sanctuary* self = NULL;
        if (msg == WM_NCCREATE) {
            CREATESTRUCTW* cs = (CREATESTRUCTW*)lp;
            self = (Sanctuary*)cs->lpCreateParams;
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)self);
            self->m_hwnd = hwnd;
        } else {
            self = (Sanctuary*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
        }
        if (self) return self->WndProc(hwnd, msg, wp, lp);
        return DefWindowProcW(hwnd, msg, wp, lp);
    }

    void UpdateMetricsForSize(int w, int h) {
        m_uiScale = (float)h / 1080.0f;
        if (m_uiScale < 0.72f) m_uiScale = 0.72f;
        if (m_uiScale > 2.2f)  m_uiScale = 2.2f;
        float maxDockS = ((float)w - 32.0f) / 768.0f;
        if (maxDockS > 0.45f && m_uiScale > maxDockS) m_uiScale = maxDockS;

        // Hem dikey hem yatay/dikey-ekran sınırına sığan orantılı Durin Kapısı
        float sH = ((float)h * 0.83f) / 480.0f;
        float sW = ((float)w * 0.90f) / 360.0f;
        m_doorS = (sH < sW) ? sH : sW;
        if (m_doorS < 0.5f) m_doorS = 0.5f;
        m_doorW = (int)(360.0f * m_doorS + 0.5f);
        m_doorH = (int)(480.0f * m_doorS + 0.5f);
        m_doorOffX = (w - m_doorW) / 2;
        m_doorOffY = (int)(((float)h - m_doorH - 82.0f * m_uiScale) * 0.45f);
        if (m_doorOffY < (int)(h * 0.025f)) m_doorOffY = (int)(h * 0.025f);
    }

    void ActivateWindowRobust() {
        if (!m_hwnd) return;
        BringWindowToTop(m_hwnd);
        SetWindowPos(m_hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
        if (GetForegroundWindow() != m_hwnd) {
            HWND hFg = GetForegroundWindow();
            DWORD fgTid = hFg ? GetWindowThreadProcessId(hFg, NULL) : 0;
            DWORD myTid = GetCurrentThreadId();
            if (fgTid && fgTid != myTid) {
                AttachThreadInput(myTid, fgTid, TRUE);
                BringWindowToTop(m_hwnd);
                SetForegroundWindow(m_hwnd);
                SetActiveWindow(m_hwnd);
                AttachThreadInput(myTid, fgTid, FALSE);
            } else {
                SetForegroundWindow(m_hwnd);
            }
        }
        SetActiveWindow(m_hwnd);
        SetFocus(m_hwnd);
    }

    void ShowCursorForce(bool show) {
        if (show && m_cursorHidden) {
            while (ShowCursor(TRUE) < 0) {}
            m_cursorHidden = false;
        } else if (!show && !m_cursorHidden) {
            while (ShowCursor(FALSE) >= 0) {}
            m_cursorHidden = true;
        }
    }

    void FreeFonts() {
        auto del = [](HFONT& f) { if (f) { DeleteObject(f); f = NULL; } };
        del(m_fTitle); del(m_fSub); del(m_fClock); del(m_fStatus); del(m_fHud); del(m_fHudBold);
    }

    void RebuildFonts() {
        FreeFonts();
        StateSnapshot st = m_cb.GetState ? m_cb.GetState() : StateSnapshot{};
        auto mk = [](float px, int w, const wchar_t* face) {
            return CreateFontW(-(int)(px + 0.5f), 0, 0, 0, w, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                               OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, VARIABLE_PITCH, face);
        };
        m_fTitle  = st.haveRingbearer ? mk(38.0f * m_doorS, FW_NORMAL, L"Ringbearer")
                                      : mk(32.0f * m_doorS, FW_BOLD,   L"Georgia");
        m_fSub    = mk(9.0f * m_doorS,  FW_NORMAL,   L"Georgia");
        m_fClock  = mk(42.0f * m_doorS, FW_LIGHT,    L"Segoe UI Light");
        m_fStatus = mk(10.2f * m_doorS, FW_NORMAL,   L"Georgia");
        m_fHud    = mk(12.0f * m_uiScale, FW_NORMAL, L"Segoe UI");
        m_fHudBold= mk(13.0f * m_uiScale, FW_SEMIBOLD, L"Segoe UI");

        if (m_titleClipRgn) { DeleteObject(m_titleClipRgn); m_titleClipRgn = NULL; }
    }

    void FreeCaches() {
        if (m_bgDC) {
            if (m_bgOld) SelectObject(m_bgDC, m_bgOld);
            DeleteDC(m_bgDC); m_bgDC = NULL; m_bgOld = NULL;
        }
        if (m_bgBmp) { DeleteObject(m_bgBmp); m_bgBmp = NULL; }
        if (m_backDC) {
            if (m_backOld) SelectObject(m_backDC, m_backOld);
            DeleteDC(m_backDC); m_backDC = NULL; m_backOld = NULL;
        }
        if (m_backBmp) { DeleteObject(m_backBmp); m_backBmp = NULL; }
        if (m_titleClipRgn) { DeleteObject(m_titleClipRgn); m_titleClipRgn = NULL; }
        m_bgW = m_bgH = m_backW = m_backH = 0;
    }

    void EnsureBackBuffer(HDC refDC) {
        if (m_backDC && m_backW == m_w && m_backH == m_h) return;
        if (m_backDC) {
            if (m_backOld) SelectObject(m_backDC, m_backOld);
            DeleteDC(m_backDC); m_backDC = NULL; m_backOld = NULL;
        }
        if (m_backBmp) { DeleteObject(m_backBmp); m_backBmp = NULL; }

        m_backDC = CreateCompatibleDC(refDC);
        BITMAPINFO bmi = {};
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = m_w;
        bmi.bmiHeader.biHeight = -m_h;
        bmi.bmiHeader.biPlanes = 1;
        bmi.bmiHeader.biBitCount = 32;
        bmi.bmiHeader.biCompression = BI_RGB;
        void* bits = NULL;
        m_backBmp = CreateDIBSection(refDC, &bmi, DIB_RGB_COLORS, &bits, NULL, 0);
        m_backBits = (DWORD*)bits;
        if (!m_backBmp) { m_backBmp = CreateCompatibleBitmap(refDC, m_w, m_h); m_backBits = NULL; }
        m_backOld = SelectObject(m_backDC, m_backBmp);
        m_backW = m_w; m_backH = m_h;
    }

    void EnsureBgCache(HDC refDC, const StateSnapshot& st) {
        if (!m_bgDirty && m_bgDC && m_bgW == m_w && m_bgH == m_h &&
            m_cachedCustom == st.useCustomImg && m_cachedImgPath == st.customImgPath) {
            return;
        }
        if (m_bgDC) {
            if (m_bgOld) SelectObject(m_bgDC, m_bgOld);
            DeleteDC(m_bgDC); m_bgDC = NULL; m_bgOld = NULL;
        }
        if (m_bgBmp) { DeleteObject(m_bgBmp); m_bgBmp = NULL; }

        m_bgDC = CreateCompatibleDC(refDC);
        m_bgBmp = CreateCompatibleBitmap(refDC, m_w, m_h);
        m_bgOld = SelectObject(m_bgDC, m_bgBmp);
        m_bgW = m_w; m_bgH = m_h;
        m_cachedCustom = st.useCustomImg;
        m_cachedImgPath = st.customImgPath;
        m_bgDirty = false;
        m_usingCustomRendered = false;

        // Özel görsel seçiliyse aspect-fill yükle
        if (st.useCustomImg && !st.customImgPath.empty()) {
            Gdiplus::Image img(st.customImgPath.c_str());
            if (img.GetLastStatus() == Gdiplus::Ok && img.GetWidth() > 0 && img.GetHeight() > 0) {
                Gdiplus::Graphics g(m_bgDC);
                g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
                g.Clear(Gdiplus::Color(255, 6, 10, 15));

                float iw = (float)img.GetWidth(), ih = (float)img.GetHeight();
                float sx = (float)m_w / iw, sy = (float)m_h / ih;
                float sc = (sx > sy) ? sx : sy;
                float dw = iw * sc, dh = ih * sc;
                float dx = ((float)m_w - dw) * 0.5f;
                float dy = ((float)m_h - dh) * 0.5f;
                g.DrawImage(&img, dx, dy, dw, dh);

                // Sinematik gece vinyeti (köşelerde kesinlikle keskin sınır oluşmaz)
                Gdiplus::GraphicsPath vp;
                vp.AddEllipse(-m_w * 0.35f, -m_h * 0.35f, m_w * 1.70f, m_h * 1.70f);
                Gdiplus::PathGradientBrush vbr(&vp);
                vbr.SetCenterColor(Gdiplus::Color(80, 5, 9, 15));
                Gdiplus::Color sur[1] = { Gdiplus::Color(220, 3, 6, 10) };
                int cnt = 1;
                vbr.SetSurroundColors(sur, &cnt);
                g.FillRectangle(&vbr, 0, 0, m_w, m_h);
                m_usingCustomRendered = true;
                return;
            }
        }

        // Varsayılan tema: Tam ekran prosedürel Moria kaya mağarası + Tam çözünürlüklü Durin Kapıları!
        // Kaya dokusunu çeyrek çözünürlükte (~15-25ms) hızlı üretip HALFTONE ile ipeksi biçimde tam ekrana yay
        int rw = m_w / 4, rh = m_h / 4;
        if (rw < 320) rw = 320;
        if (rh < 180) rh = 180;
        HDC rockDC = CreateCompatibleDC(refDC);
        HBITMAP rockBmp = CreateCompatibleBitmap(refDC, rw, rh);
        HGDIOBJ rockOld = SelectObject(rockDC, rockBmp);
        RenderRockTextureDIB(rockDC, rw, rh, m_doorS * 0.28f);
        SetStretchBltMode(m_bgDC, HALFTONE);
        SetBrushOrgEx(m_bgDC, 0, 0, NULL);
        StretchBlt(m_bgDC, 0, 0, m_w, m_h, rockDC, 0, 0, rw, rh, SRCCOPY);
        SelectObject(rockDC, rockOld);
        DeleteObject(rockBmp);
        DeleteDC(rockDC);

        // Mağara derinlik vinyeti (4 köşeyi aşan geniş yumuşak elips -> sıfır sert kenar!) + kapı ay ışığı
        Gdiplus::Graphics g(m_bgDC);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);

        {
            Gdiplus::GraphicsPath vp;
            vp.AddEllipse(-m_w * 0.35f, -m_h * 0.35f, m_w * 1.70f, m_h * 1.70f);
            Gdiplus::PathGradientBrush vbr(&vp);
            vbr.SetCenterColor(Gdiplus::Color(0, 4, 8, 12));
            Gdiplus::Color sur[1] = { Gdiplus::Color(205, 3, 6, 10) };
            int cnt = 1;
            vbr.SetSurroundColors(sur, &cnt);
            g.FillRectangle(&vbr, 0, 0, m_w, m_h);
        }

        // Kapı içi ay ışığı taş zemini hafif vurgusu
        {
            Gdiplus::GraphicsPath halo;
            float hr = m_doorW * 0.72f;
            float hcx = (float)m_w * 0.5f, hcy = (float)m_doorOffY + m_doorH * 0.42f;
            halo.AddEllipse(hcx - hr, hcy - hr, hr * 2.0f, hr * 2.0f);
            Gdiplus::PathGradientBrush hbr(&halo);
            hbr.SetCenterColor(Gdiplus::Color(28, 85, 195, 250));
            Gdiplus::Color sur[1] = { Gdiplus::Color(0, 8, 14, 20) };
            int cnt = 1;
            hbr.SetSurroundColors(sur, &cnt);
            g.FillPath(&hbr, &halo);
        }

        g.TranslateTransform((float)m_doorOffX, (float)m_doorOffY);
        DrawMovieAccurateMoriaDoor(g, m_doorS, m_doorW, m_doorH);
    }

    // Alt kontrol çubuğu geometrisi (çakışmasız, ekrana orantılı pahlı Elf cam tableti)
    RectF GetDockRect() const {
        float s = m_uiScale;
        float dw = 768.0f * s;
        if (dw > (float)m_w - 32.0f) dw = (float)m_w - 32.0f;
        float ds = dw / 768.0f;
        float dh = 56.0f * ds;
        return { ((float)m_w - dw) * 0.5f, (float)m_h - dh - 26.0f * s, dw, dh };
    }

    RectF GetDockCtrlRect(int ctrl, bool isSleepActive, bool isAlarmRinging) const {
        RectF d = GetDockRect();
        float s = d.w / 768.0f;
        float cy = d.y + d.h * 0.5f;
        float bh = 30.0f * s;
        float by = cy - bh * 0.5f;

        if (isAlarmRinging) {
            if (ctrl == DC_ALARM_DISMISS) return { d.x + d.w * 0.5f - 186.0f * s, by, 200.0f * s, bh };
            if (ctrl == DC_ALARM_SNOOZE)  return { d.x + d.w * 0.5f + 26.0f * s,  by, 156.0f * s, bh };
            return { 0, 0, 0, 0 };
        }

        float x = d.x + 16.0f * s;
        if (ctrl == DC_FIRE_TOGGLE) return { x, by, 68.0f * s, bh };
        x += 72.0f * s;
        if (ctrl == DC_FIRE_SLIDER) return { x, by, 66.0f * s, bh };
        x += 78.0f * s;
        if (ctrl == DC_RAIN_TOGGLE) return { x, by, 68.0f * s, bh };
        x += 72.0f * s;
        if (ctrl == DC_RAIN_MODE)   return { x, by, 80.0f * s, bh };
        x += 84.0f * s;
        if (ctrl == DC_RAIN_SLIDER) return { x, by, 66.0f * s, bh };
        x += 78.0f * s;
        if (ctrl == DC_DIM_SLIDER)  return { x, by, 68.0f * s, bh };

        float rightX = d.x + d.w - 16.0f * s;
        float exitW = 88.0f * s;
        if (ctrl == DC_EXIT) return { rightX - exitW, by, exitW, bh };
        if (isSleepActive) {
            float cancW = 88.0f * s;
            float cancX = rightX - exitW - 10.0f * s - cancW;
            if (ctrl == DC_CANCEL) return { cancX, by, cancW, bh };
            if (ctrl == DC_EXTEND) {
                float extW = 74.0f * s;
                return { cancX - 10.0f * s - extW, by, extW, bh };
            }
        }
        return { 0, 0, 0, 0 };
    }

    int HitTestDock(float x, float y, const StateSnapshot& st) const {
        if (m_hudAlpha < 0.05f) return DC_NONE;
        float slideY = (1.0f - m_hudAlpha) * 14.0f * m_uiScale;
        if (st.isAlarmRinging) {
            RectF r1 = GetDockCtrlRect(DC_ALARM_DISMISS, st.isSleepActive, true); r1.y += slideY;
            if (InR(r1, x, y)) return DC_ALARM_DISMISS;
            RectF r2 = GetDockCtrlRect(DC_ALARM_SNOOZE,  st.isSleepActive, true); r2.y += slideY;
            if (InR(r2, x, y)) return DC_ALARM_SNOOZE;
            return DC_NONE;
        }
        const int list[9] = {
            DC_FIRE_TOGGLE, DC_FIRE_SLIDER, DC_RAIN_TOGGLE, DC_RAIN_MODE,
            DC_RAIN_SLIDER, DC_DIM_SLIDER, DC_EXTEND, DC_CANCEL, DC_EXIT
        };
        for (int i = 0; i < 9; i++) {
            RectF r = GetDockCtrlRect(list[i], st.isSleepActive, false);
            r.y += slideY;
            if (r.w > 1.0f && InR(r, x, y)) return list[i];
        }
        return DC_NONE;
    }

    void ApplyDockSlider(int ctrl, float x, const StateSnapshot& st) {
        RectF r = GetDockCtrlRect(ctrl, st.isSleepActive, false);
        if (r.w < 4.0f) return;
        float s = GetDockRect().w / 768.0f;
        float p = MoriaUI::ClampF((x - (r.x + 6.0f * s)) / (r.w - 12.0f * s), 0.0f, 1.0f);
        if (ctrl == DC_FIRE_SLIDER && m_cb.OnSetFireVol) m_cb.OnSetFireVol((int)(p * 100.0f + 0.5f));
        else if (ctrl == DC_RAIN_SLIDER && m_cb.OnSetRainVol) m_cb.OnSetRainVol((int)(p * 100.0f + 0.5f));
        else if (ctrl == DC_DIM_SLIDER && m_cb.OnSetDimmer)   m_cb.OnSetDimmer((int)(p * 75.0f + 0.5f));
    }

    void ExecuteDockAction(int hit, const StateSnapshot& st) {
        if (hit == DC_FIRE_TOGGLE && m_cb.OnToggleFire) {
            m_cb.OnToggleFire();
        } else if (hit == DC_RAIN_TOGGLE && m_cb.OnToggleRain) {
            m_cb.OnToggleRain();
        } else if (hit == DC_RAIN_MODE && m_cb.OnSetRainMode) {
            m_cb.OnSetRainMode((st.rainMode + 1) % 3);
        } else if (hit == DC_EXTEND && m_cb.OnExtendSleep) {
            m_cb.OnExtendSleep();
        } else if (hit == DC_CANCEL && m_cb.OnCancelSleep) {
            m_cb.OnCancelSleep();
            CloseSmooth();
        } else if (hit == DC_EXIT) {
            CloseSmooth();
        } else if (hit == DC_ALARM_DISMISS && m_cb.OnDismissAlarm) {
            m_cb.OnDismissAlarm();
        } else if (hit == DC_ALARM_SNOOZE && m_cb.OnSnoozeAlarm) {
            m_cb.OnSnoozeAlarm();
        }
    }

    void HandleDockMouseDown(HWND hwnd, int x, int y) {
        if (GetForegroundWindow() != hwnd) {
            ActivateWindowRobust();
        } else if (GetFocus() != hwnd) {
            SetFocus(hwnd);
        }
        if (m_cb.NowMs) m_lastMouseMoveMs = m_cb.NowMs();
        if (m_hudAlpha < 0.05f) m_hudAlpha = 0.35f; // Gizli Dock üzerine tıklanırsa anında uyandır
        StateSnapshot st = m_cb.GetState();
        int hit = HitTestDock((float)x, (float)y, st);
        if (hit == DC_FIRE_SLIDER || hit == DC_RAIN_SLIDER || hit == DC_DIM_SLIDER) {
            m_dragCtrl = hit;
            SetCapture(hwnd);
            ApplyDockSlider(hit, (float)x, st);
        } else if (hit != DC_NONE) {
            m_pressedCtrl = hit;
            m_hoverCtrl = hit;
            SetCapture(hwnd);
        }
    }

    LRESULT WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        switch (msg) {
            case WM_ERASEBKGND: return 1;

            case WM_GETDLGCODE:
                return DLGC_WANTALLKEYS;

            case WM_CLOSE:
                CloseSmooth();
                return 0;

            case WM_DESTROY:
                ShowCursorForce(true);
                DestroyMonitorOverlays();
                m_visible = false;
                m_animMode = 0;
                m_hwnd = NULL;
                break;

            case WM_ACTIVATE: {
                if (LOWORD(wp) == WA_INACTIVE) {
                    HWND hOther = (HWND)lp;
                    if (IsOverlayHwnd(hOther)) break;
                    ShowCursorForce(true);
                    m_hoverCtrl = DC_NONE;
                    m_mouseTracked = false;
                    if (m_visible && m_animMode != 2 && (GetTickCount64() - m_openTick) > 350) {
                        // Kullanıcı Alt+Tab / Win ile başka uygulamaya geçerse ekran kilitlenmesin
                        SetOverlayZOrder(HWND_NOTOPMOST);
                        SetWindowPos(hwnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
                    }
                } else if (m_visible && m_animMode != 2) {
                    SetOverlayZOrder(HWND_TOPMOST);
                    SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
                    SetFocus(hwnd);
                }
                break;
            }

            case WM_KEYDOWN:
            case WM_SYSKEYDOWN: {
                if (wp == VK_ESCAPE) {
                    HandleEscape();
                    return 0;
                }
                if (wp == VK_SPACE && msg == WM_KEYDOWN) {
                    StateSnapshot st = m_cb.GetState();
                    if (st.isAlarmRinging && m_cb.OnDismissAlarm) {
                        m_cb.OnDismissAlarm();
                        return 0;
                    }
                }
                break;
            }

            case WM_MOUSEMOVE: {
                if (!m_mouseTracked) {
                    TRACKMOUSEEVENT tme = {};
                    tme.cbSize = sizeof(tme);
                    tme.dwFlags = TME_LEAVE;
                    tme.hwndTrack = hwnd;
                    TrackMouseEvent(&tme);
                    m_mouseTracked = true;
                }
                int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
                if (abs(x - m_lastMouseX) > 2 || abs(y - m_lastMouseY) > 2) {
                    m_lastMouseX = x; m_lastMouseY = y;
                    if (m_cb.NowMs) m_lastMouseMoveMs = m_cb.NowMs();
                }
                StateSnapshot st = m_cb.GetState();
                if (m_dragCtrl != DC_NONE) {
                    ApplyDockSlider(m_dragCtrl, (float)x, st);
                } else {
                    m_hoverCtrl = HitTestDock((float)x, (float)y, st);
                }
                break;
            }

            case WM_MOUSELEAVE:
                m_mouseTracked = false;
                if (m_dragCtrl == DC_NONE) m_hoverCtrl = DC_NONE;
                break;

            case WM_SETCURSOR: {
                if (LOWORD(lp) == HTCLIENT) {
                    if (m_cursorHidden) { SetCursor(NULL); return TRUE; }
                    if (m_hoverCtrl != DC_NONE) { SetCursor(LoadCursor(NULL, IDC_HAND)); return TRUE; }
                }
                return DefWindowProcW(hwnd, msg, wp, lp);
            }

            case WM_LBUTTONDBLCLK: {
                int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
                RectF d = GetDockRect();
                d.y += (1.0f - m_hudAlpha) * 14.0f * m_uiScale;
                if (m_hudAlpha >= 0.05f && InR(d, (float)x, (float)y)) {
                    // Dock içinde hızlı çift tıklama ikinci tıkı yutmasın; normal basma gibi işle
                    HandleDockMouseDown(hwnd, x, y);
                } else {
                    CloseSmooth();
                }
                return 0;
            }

            case WM_LBUTTONDOWN: {
                HandleDockMouseDown(hwnd, GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
                return 0;
            }

            case WM_LBUTTONUP: {
                int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
                if (m_dragCtrl != DC_NONE) {
                    m_dragCtrl = DC_NONE;
                    ReleaseCapture();
                } else if (m_pressedCtrl != DC_NONE) {
                    int clicked = m_pressedCtrl;
                    m_pressedCtrl = DC_NONE;
                    ReleaseCapture();
                    StateSnapshot st = m_cb.GetState();
                    RectF r = GetDockCtrlRect(clicked, st.isSleepActive, st.isAlarmRinging);
                    r.y += (1.0f - m_hudAlpha) * 14.0f * m_uiScale;
                    if (r.w > 1.0f && InR(r, (float)x, (float)y, 6.0f * m_uiScale)) {
                        float rx = (x - r.x) / r.w;
                        float ry = (y - r.y) / r.h;
                        MoriaUI::TriggerRipple(m_btnAnim[clicked], rx, ry);
                        ExecuteDockAction(clicked, st);
                    }
                }
                return 0;
            }

            case WM_CAPTURECHANGED:
                m_dragCtrl = DC_NONE;
                m_pressedCtrl = DC_NONE;
                break;

            case WM_PAINT: {
                PAINTSTRUCT ps;
                HDC hdcWin = BeginPaint(hwnd, &ps);
                Paint(hdcWin);
                EndPaint(hwnd, &ps);
                return 0;
            }
        }
        return DefWindowProcW(hwnd, msg, wp, lp);
    }

    void Paint(HDC hdcWin) {
        if (m_w <= 0 || m_h <= 0 || !m_cb.GetState || !m_cb.NowMs) return;
        StateSnapshot st = m_cb.GetState();
        EnsureBackBuffer(hdcWin);
        EnsureBgCache(hdcWin, st);

        HDC hdc = m_backDC;
        HGDIOBJ origFont = GetCurrentObject(hdc, OBJ_FONT);

        // 1. Önbellekli tam çözünürlüklü arka plan (Durin Kapıları veya Özel Görsel) — 0.15ms!
        BitBlt(hdc, 0, 0, m_w, m_h, m_bgDC, 0, 0, SRCCOPY);
        SetBkMode(hdc, TRANSPARENT);
        SelectObject(hdc, GetStockObject(NULL_BRUSH));

        double timeMs = m_cb.NowMs();
        double pulse = 0.74 + 0.26 * sin(timeMs * 0.0022);
        auto cClamp = [](double v) -> BYTE { return (BYTE)(v < 0 ? 0 : (v > 255 ? 255 : v)); };
        COLORREF auraGlow  = RGB(cClamp(15 * pulse), cClamp(34 * pulse), cClamp(52 * pulse));
        COLORREF outerGlow = RGB(cClamp(42 * pulse), cClamp(88 * pulse), cClamp(122 * pulse));
        COLORREF midGlow   = RGB(cClamp(84 * pulse), cClamp(165 * pulse), cClamp(212 * pulse));
        COLORREF coreGlow  = RGB(cClamp(145 * pulse), cClamp(230 * pulse), cClamp(255 * pulse));
        COLORREF crispGlow = RGB(220, 248, 255);

        // 2. Varsayılan Durin Kapısı temasında dinamik dış kemer, saat yönünde dönen rünler, 7 yıldız ve alt mühür
        if (!m_usingCustomRendered) {
            float s = m_doorS;
            float x1 = 4.0f * s, x2 = (360.0f - 4.0f) * s;
            float yArcTop = 4.0f * s, yBottom = (480.0f - 4.0f) * s;
            float cxF = 180.0f * s;

            {
                Gdiplus::Graphics gRim(hdc);
                gRim.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
                gRim.TranslateTransform((float)m_doorOffX, (float)m_doorOffY);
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
                drawRim(1.2f,     coreGlow);

                Gdiplus::Pen pMid(Gdiplus::Color(255, GetRValue(midGlow), GetGValue(midGlow), GetBValue(midGlow)), 3.0f * s);
                Gdiplus::Pen pCore(Gdiplus::Color(255, GetRValue(crispGlow), GetGValue(crispGlow), GetBValue(crispGlow)), 1.2f);
                gRim.DrawLine(&pMid,  30.0f * s, yBottom - 3.0f * s, 330.0f * s, yBottom - 3.0f * s);
                gRim.DrawLine(&pCore, 30.0f * s, yBottom - 3.0f * s, 330.0f * s, yBottom - 3.0f * s);
            }

            POINT oldOrg = {};
            SetViewportOrgEx(hdc, m_doorOffX, m_doorOffY, &oldOrg);
            DrawFlowingInscriptionFastGDI(hdc, s, x1, x2, 176.0f * s, yBottom, timeMs, midGlow, coreGlow);
            DrawSevenStarsFastGDI(hdc, s, cxF, 162.0f * s, timeMs, midGlow, crispGlow, 108.0f);
            DrawMakerMarkFastGDI(hdc, s, cxF, yBottom - 20.0f * s, midGlow, coreGlow);
            SetViewportOrgEx(hdc, oldOrg.x, oldOrg.y, NULL);
        }

        // 3. Çok katmanlı Durin Tema Partikülleri + Şömine Açıkken Altta Pürüzsüz Sıcak Kor Işıması
        {
            float emberInt = (st.fireEnabled && st.fireVol > 0) ? MoriaUI::ClampF(0.35f + 0.65f * (st.fireVol / 100.0f), 0.0f, 1.0f) : 0.0f;
            float rainInt  = st.rainEnabled ? (st.rainVol / 100.0f) : 0.0f;

            // Doğrudan DIB pikselleri üzerinde kübik sönümlü şömine alt parıltısı (0.15ms, sıfır GDI+ alfa artefaktı)
            if (emberInt > 0.02f && m_backBits) {
                GdiFlush();
                float hearthPulse = 0.80f + 0.20f * (float)sin(timeMs * 0.0042) * (float)cos(timeMs * 0.0027);
                int yStart = (int)(m_h * 0.76f);
                if (yStart < 0) yStart = 0;
                int span = m_h - yStart;
                if (span > 0) {
                    float maxA = 0.145f * emberInt * hearthPulse;
                    for (int y = yStart; y < m_h; y++) {
                        float t = (float)(y - yStart) / (float)span;
                        float a = maxA * (t * t); // alt kenara doğru pürüzsüz karesel artış
                        int ia = (int)(a * 256.0f + 0.5f);
                        if (ia <= 0) continue;
                        int inv = 256 - ia;
                        int addR = 245 * ia;
                        int addG = 112 * ia;
                        int addB = 32  * ia;
                        DWORD* row = m_backBits + (size_t)y * (size_t)m_w;
                        for (int x = 0; x < m_w; x++) {
                            DWORD px = row[x];
                            int r = (((int)((px >> 16) & 0xFF) * inv) + addR) >> 8;
                            int g = (((int)((px >> 8)  & 0xFF) * inv) + addG) >> 8;
                            int b = (((int)(px & 0xFF)         * inv) + addB) >> 8;
                            row[x] = 0xFF000000u | ((DWORD)r << 16) | ((DWORD)g << 8) | (DWORD)b;
                        }
                    }
                }
            }

            Gdiplus::Graphics g(hdc);
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

            m_particles.Render(g, (float)m_w, (float)m_h, m_uiScale,
                               0.95f, st.isAlarmRinging ? 1.0f : 0.0f, emberInt, rainInt, st.rainMode);

            // İlerleme Çubuğu (kapı içi ortalanmış)
            if (st.isSleepActive) {
                float bx1 = (float)m_doorOffX + 86.0f * m_doorS;
                float bx2 = (float)m_doorOffX + 274.0f * m_doorS;
                float bcy = (float)m_doorOffY + 252.0f * m_doorS;
                MoriaUI::DrawProgressBarGdip(g, bx1, bx2, bcy, m_doorS,
                                             m_dispProg, true, (st.sleepRemainingSec <= 60), timeMs, 0.0f);
            }

            // Özel görsel arka planında saat/başlık okunurluğu için yumuşak kozmik hale
            if (m_usingCustomRendered) {
                float hs = m_doorS;
                Gdiplus::GraphicsPath scrimPath;
                scrimPath.AddEllipse((float)m_doorOffX + 38.0f * hs, (float)m_doorOffY + 96.0f * hs,
                                     284.0f * hs, 224.0f * hs);
                Gdiplus::PathGradientBrush pgb(&scrimPath);
                pgb.SetCenterColor(Gdiplus::Color(142, 8, 13, 20));
                int cnt = 1;
                Gdiplus::Color edgeCol(0, 8, 13, 20);
                pgb.SetSurroundColors(&edgeCol, &cnt);
                pgb.SetFocusScales(0.55f, 0.45f);
                g.FillPath(&pgb, &scrimPath);
            }
        }

        // 4. Ringbearer Başlığı + Kayan Ay Işığı Parıltısı + Dev Geri Sayım Saati
        {
            float s = m_doorS;
            SelectObject(hdc, m_fTitle);
            std::wstring titleStr = L"M.O.R.I.A.";
            int tTop = m_doorOffY + (int)(114.0f * s);
            int tBot = m_doorOffY + (int)(158.0f * s);
            if (!m_titleClipRgn) {
                SIZE sz = {};
                GetTextExtentPoint32W(hdc, titleStr.c_str(), (int)titleStr.length(), &sz);
                m_titleX = m_doorOffX + (m_doorW - sz.cx) / 2;
                m_titleY = tTop + ((tBot - tTop) - sz.cy) / 2;
                BeginPath(hdc);
                TextOutW(hdc, m_titleX, m_titleY, titleStr.c_str(), (int)titleStr.length());
                EndPath(hdc);
                m_titleClipRgn = PathToRegion(hdc);
            }
            SetTextColor(hdc, RGB(135, 225, 255));
            TextOutW(hdc, m_titleX, m_titleY, titleStr.c_str(), (int)titleStr.length());

            if (m_titleClipRgn) {
                SelectClipRgn(hdc, m_titleClipRgn);
                double phase = fmod(timeMs, 3400.0) / 3400.0;
                int sx = m_doorOffX + (int)(-60.0f * s + phase * 480.0f * s);
                POINT pts[4] = {
                    Pt((float)(sx + 25 * s), (float)tTop), Pt((float)(sx + 48 * s), (float)tTop),
                    Pt((float)(sx - 18 * s), (float)tBot), Pt((float)(sx - 40 * s), (float)tBot)
                };
                BrushScope br(hdc, RGB(232, 252, 255));
                HGDIOBJ op = SelectObject(hdc, GetStockObject(NULL_PEN));
                Polygon(hdc, pts, 4);
                SelectObject(hdc, op);
                SelectClipRgn(hdc, NULL);
            }

            // Alt Başlık
            SelectObject(hdc, m_fSub);
            SetTextColor(hdc, RGB(145, 208, 238));
            std::wstring sub = st.isEnglish ? L"DOORS OF DURIN - SLEEP SANCTUARY" : L"DURİN'İN KAPILARI - UYKU SIĞINAĞI";
            RECT rSub = { m_doorOffX + (int)(74 * s), m_doorOffY + (int)(158 * s),
                          m_doorOffX + (int)(286 * s), m_doorOffY + (int)(178 * s) };
            DrawTextW(hdc, sub.c_str(), -1, &rSub, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

            // Büyük Geri Sayım Saati (uyku yoksa güncel saat)
            std::wstring clockStr;
            COLORREF clockCol = RGB(226, 244, 255);
            if (st.isSleepClosing) {
                clockStr = L"00:00:00";
                clockCol = RGB(255, 96, 86);
            } else if (st.isSleepActive) {
                int sec = st.sleepRemainingSec < 0 ? 0 : st.sleepRemainingSec;
                wchar_t buf[32];
                swprintf_s(buf, L"%02d:%02d:%02d", sec / 3600, (sec % 3600) / 60, sec % 60);
                clockStr = buf;
                clockCol = (sec <= 60) ? RGB(255, 96, 86) : RGB(155, 232, 255);
            } else {
                clockStr = st.currentClockStr;
            }
            SelectObject(hdc, m_fClock);
            RECT rClk = { m_doorOffX, m_doorOffY + (int)(192 * s), m_doorOffX + m_doorW, m_doorOffY + (int)(246 * s) };
            SetTextColor(hdc, (st.isSleepClosing || (st.isSleepActive && st.sleepRemainingSec <= 60)) ? RGB(115, 32, 32) : outerGlow);
            RECT rC1 = rClk; OffsetRect(&rC1, -1, 0); DrawTextW(hdc, clockStr.c_str(), -1, &rC1, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            RECT rC2 = rClk; OffsetRect(&rC2,  1, 0); DrawTextW(hdc, clockStr.c_str(), -1, &rC2, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            SetTextColor(hdc, clockCol);
            DrawTextW(hdc, clockStr.c_str(), -1, &rClk, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

            // Durum satırı
            SelectObject(hdc, m_fStatus);
            std::wstring statStr;
            if (st.isAlarmRinging) {
                statStr = st.isEnglish ? L"The Bell of Durin rings!" : L"Süre doldu! Durin'in Çanı çalıyor.";
                SetTextColor(hdc, RGB(255, 212, 118));
            } else if (st.isSleepClosing) {
                statStr = st.isEnglish ? L"The doors are closing..." : L"Kapılar kapanıyor...";
                SetTextColor(hdc, RGB(255, 110, 100));
            } else if (st.isSleepActive) {
                statStr = (st.isEnglish ? L"The doors close at " : L"Kapılar şu saatte kapanır: ") + st.sleepCloseClock;
                SetTextColor(hdc, RGB(180, 230, 252));
            } else if (m_previewMode) {
                statStr = st.isEnglish ? L"Sanctuary Preview — Press Esc to exit" : L"Uyku Sığınağı Önizleme — Çıkmak için Esc";
                SetTextColor(hdc, RGB(165, 212, 236));
            } else {
                statStr = st.isEnglish ? L"Doors of Durin Sanctuary — Press Esc to exit" : L"Durin'in Kapıları Sığınağı — Çıkmak için Esc";
                SetTextColor(hdc, RGB(165, 212, 236));
            }
            RECT rStat = { m_doorOffX + (int)(74 * s), m_doorOffY + (int)(264 * s),
                           m_doorOffX + m_doorW - (int)(74 * s), m_doorOffY + (int)(290 * s) };
            DrawTextW(hdc, statStr.c_str(), -1, &rStat, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        }

        // 5. Gece Ekran Karartma Perdesi (doğrudan DIB piksellerinde — 2560x1440'da ~0.2ms, HUD'un altında!)
        if (st.dimmer > 0 && m_backBits) {
            GdiFlush();
            int ia = (int)((float)st.dimmer * 2.56f + 0.5f);
            if (ia > 210) ia = 210;
            int inv = 256 - ia;
            int addR = 2 * ia, addG = 4 * ia, addB = 7 * ia;
            size_t totalPx = (size_t)m_w * (size_t)m_h;
            for (size_t i = 0; i < totalPx; i++) {
                DWORD px = m_backBits[i];
                int r = (((int)((px >> 16) & 0xFF) * inv) + addR) >> 8;
                int g = (((int)((px >> 8)  & 0xFF) * inv) + addG) >> 8;
                int b = (int)((px & 0xFF)         * inv + addB) >> 8;
                m_backBits[i] = 0xFF000000u | ((DWORD)r << 16) | ((DWORD)g << 8) | (DWORD)b;
            }
        }

        // 6. Fareyle Beliren Alt Cam Kontrol Çubuğu (Dock)
        if (m_hudAlpha > 0.02f) {
            PaintDock(hdc, st, timeMs);
        }

        SelectObject(hdc, origFont);
        BitBlt(hdcWin, 0, 0, m_w, m_h, hdc, 0, 0, SRCCOPY);
    }

    void PaintDock(HDC hdc, const StateSnapshot& st, double timeMs) {
        float a = m_hudAlpha;
        RectF d = GetDockRect();
        float s = d.w / 768.0f;
        float slideY = (1.0f - a) * 14.0f * m_uiScale;
        d.y += slideY;

        {
            Gdiplus::Graphics g(hdc);
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);

            // v1.1.0 Pahlı Uzun Elf Tableti çerçevesi + dış hale + iç kristal çizgi + uç elmasları
            Gdiplus::GraphicsPath dp;
            MoriaUI::AddChamferPath(dp, d.x, d.y, d.w, d.h, 13.0f * s);

            COLORREF rimCol = st.isAlarmRinging ? RGB(255, 206, 110) : RGB(135, 225, 255);
            Gdiplus::Pen glowP(MoriaUI::ToGd(rimCol, 0.26f * a), 5.2f * s);
            glowP.SetLineJoin(Gdiplus::LineJoinRound);
            g.DrawPath(&glowP, &dp);

            Gdiplus::LinearGradientBrush bgBr(
                Gdiplus::PointF(d.x, d.y), Gdiplus::PointF(d.x, d.y + d.h),
                Gdiplus::Color(MoriaUI::ClampB(224.0f * a), 14, 25, 38),
                Gdiplus::Color(MoriaUI::ClampB(238.0f * a), 7, 13, 21)
            );
            g.FillPath(&bgBr, &dp);

            Gdiplus::GraphicsPath innerDp;
            MoriaUI::AddChamferPath(innerDp, d.x + 2.5f * s, d.y + 2.5f * s, d.w - 5.0f * s, d.h - 5.0f * s, 11.0f * s);
            Gdiplus::Pen innerP(MoriaUI::ToGd(rimCol, 0.20f * a), 0.9f * s);
            g.DrawPath(&innerP, &innerDp);

            Gdiplus::Pen rimP(MoriaUI::ToGd(rimCol, 0.78f * a), 1.2f * s);
            g.DrawPath(&rimP, &dp);

            float dr = 3.0f * s;
            Gdiplus::Color dFill = MoriaUI::ToGd(MoriaUI::MixRGB(rimCol, RGB(240, 252, 255), 0.55f), 0.92f * a);
            Gdiplus::Color dRim  = MoriaUI::ToGd(rimCol, 0.95f * a);
            MoriaUI::DrawDiamond(g, d.x,       d.y + d.h * 0.5f, dr, dr, dFill, &dRim, 1.0f * s);
            MoriaUI::DrawDiamond(g, d.x + d.w, d.y + d.h * 0.5f, dr, dr, dFill, &dRim, 1.0f * s);

            auto drawBtn = [&](int cid, bool active, COLORREF acc, bool isCrest = false) {
                RectF r = GetDockCtrlRect(cid, st.isSleepActive, st.isAlarmRinging);
                r.y += slideY;
                MoriaUI::DrawDockCrystalButton(g, r.x, r.y, r.w, r.h, s, m_btnAnim[cid], active, acc, a, isCrest);
            };

            if (st.isAlarmRinging) {
                float rp = 0.55f + 0.45f * (float)sin(timeMs * 0.009);
                drawBtn(DC_ALARM_DISMISS, true, MoriaUI::MixRGB(RGB(255, 102, 84), RGB(255, 206, 110), rp * 0.4f), true);
                drawBtn(DC_ALARM_SNOOZE,  true, RGB(255, 206, 110), true);
            } else {
                drawBtn(DC_FIRE_TOGGLE, st.fireEnabled, RGB(255, 174, 88));
                RectF rf = GetDockCtrlRect(DC_FIRE_SLIDER, st.isSleepActive, false);
                MoriaUI::DrawInlineVolumeSlider(g, rf.x + 6.0f * s, rf.x + rf.w - 6.0f * s, rf.y + rf.h * 0.5f + slideY,
                                                s, st.fireVol / 100.0f, st.fireEnabled, m_sliderHover[0], a, RGB(255, 174, 88));

                drawBtn(DC_RAIN_TOGGLE, st.rainEnabled, RGB(135, 225, 255));
                drawBtn(DC_RAIN_MODE,   st.rainEnabled, RGB(135, 225, 255));
                RectF rr = GetDockCtrlRect(DC_RAIN_SLIDER, st.isSleepActive, false);
                MoriaUI::DrawInlineVolumeSlider(g, rr.x + 6.0f * s, rr.x + rr.w - 6.0f * s, rr.y + rr.h * 0.5f + slideY,
                                                s, st.rainVol / 100.0f, st.rainEnabled, m_sliderHover[1], a, RGB(135, 225, 255));

                RectF rd = GetDockCtrlRect(DC_DIM_SLIDER, st.isSleepActive, false);
                MoriaUI::DrawInlineVolumeSlider(g, rd.x + 6.0f * s, rd.x + rd.w - 6.0f * s, rd.y + rd.h * 0.68f + slideY,
                                                s, st.dimmer / 75.0f, true, m_sliderHover[2], a, RGB(175, 198, 232));

                if (st.isSleepActive) {
                    drawBtn(DC_EXTEND, true, RGB(135, 225, 255), false);
                    drawBtn(DC_CANCEL, true, RGB(255, 96, 86), true);
                }
                drawBtn(DC_EXIT, false, RGB(135, 225, 255), true);
            }
        }

        // Dock Metinleri (buton basma/hover esnemesiyle birebir senkron kayma)
        SelectObject(hdc, m_fHudBold);
        COLORREF darkBg = RGB(10, 18, 27);
        auto drawTxt = [&](int cid, const wchar_t* text, COLORREF col) {
            RectF r = GetDockCtrlRect(cid, st.isSleepActive, st.isAlarmRinging);
            if (r.w < 1.0f) return;
            const auto& stB = m_btnAnim[cid];
            float yOff = stB.press * 1.1f * s - stB.hover * 0.5f * s;
            r.y += slideY + yOff;
            RECT rc = { (LONG)r.x, (LONG)r.y, (LONG)(r.x + r.w), (LONG)(r.y + r.h) };
            COLORREF lit = MoriaUI::MixRGB(col, RGB(248, 252, 255), stB.hover * 0.35f);
            SetTextColor(hdc, MoriaUI::MixRGB(darkBg, lit, a));
            DrawTextW(hdc, text, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        };

        if (st.isAlarmRinging) {
            drawTxt(DC_ALARM_DISMISS, st.isEnglish ? L"Dismiss Alarm (Esc)" : L"Alarmı Sustur (Esc)", RGB(255, 232, 220));
            drawTxt(DC_ALARM_SNOOZE,  st.isEnglish ? L"Snooze +5 min" : L"Ertele +5 dk", RGB(255, 234, 172));
        } else {
            drawTxt(DC_FIRE_TOGGLE, st.isEnglish ? L"Fire" : L"Şömine", st.fireEnabled ? RGB(255, 212, 152) : RGB(115, 142, 165));
            drawTxt(DC_RAIN_TOGGLE, st.isEnglish ? L"Rain" : L"Yağmur", st.rainEnabled ? RGB(175, 238, 255) : RGB(115, 142, 165));
            const wchar_t* rmStr[3][2] = {
                { L"Araç İçi", L"Car" },
                { L"Hafif",    L"Light" },
                { L"Fırtına",  L"Storm" }
            };
            int m = (st.rainMode >= 0 && st.rainMode <= 2) ? st.rainMode : 0;
            drawTxt(DC_RAIN_MODE, rmStr[m][st.isEnglish ? 1 : 0], st.rainEnabled ? RGB(228, 248, 255) : RGB(115, 142, 165));

            // Karartma etiketi (kaydırıcı üstünde temiz hizalı)
            SelectObject(hdc, m_fHud);
            RectF rd = GetDockCtrlRect(DC_DIM_SLIDER, st.isSleepActive, false);
            RECT rdl = { (LONG)rd.x, (LONG)(rd.y - 2.0f * s + slideY), (LONG)(rd.x + rd.w), (LONG)(rd.y + 13.0f * s + slideY) };
            SetTextColor(hdc, MoriaUI::MixRGB(darkBg, RGB(148, 184, 212), a));
            DrawTextW(hdc, st.isEnglish ? L"Dim" : L"Karart", -1, &rdl, DT_CENTER | DT_SINGLELINE);

            SelectObject(hdc, m_fHudBold);
            if (st.isSleepActive) {
                drawTxt(DC_EXTEND, st.isEnglish ? L"+15m" : L"+15 dk", RGB(180, 238, 255));
                drawTxt(DC_CANCEL, st.isEnglish ? L"Cancel" : L"İptal", RGB(255, 185, 178));
            }
            drawTxt(DC_EXIT, st.isEnglish ? L"Exit (Esc)" : L"Çık (Esc)", RGB(210, 240, 255));
        }
    }

    HINSTANCE m_hInst = NULL;
    HWND m_hwnd = NULL;
    std::wstring m_dimClassName;
    std::vector<HWND> m_dimOverlays;
    Callbacks m_cb = {};
    RECT m_monRect = {};
    int m_w = 1280, m_h = 720;
    float m_uiScale = 1.0f;
    float m_doorS = 1.5f;
    int m_doorW = 540, m_doorH = 720, m_doorOffX = 370, m_doorOffY = 0;

    bool m_visible = false;
    bool m_previewMode = false;
    ULONGLONG m_openTick = 0;
    int  m_animMode = 0; // 0 sabit, 1 açılış, 2 kapanış
    double m_animStartMs = 0.0;
    float m_animFromA = 0.0f;
    float m_winAlpha = 0.0f;
    double m_lastFrameMs = 0.0;
    double m_lastMouseMoveMs = 0.0;
    int m_lastMouseX = -999, m_lastMouseY = -999;
    float m_hudAlpha = 1.0f;
    float m_dispProg = 0.0f;
    int m_hoverCtrl = DC_NONE;
    int m_pressedCtrl = DC_NONE;
    int m_dragCtrl = DC_NONE;
    MoriaUI::AnimButtonState m_btnAnim[DC_COUNT];
    float m_sliderHover[3] = { 0.0f, 0.0f, 0.0f };
    bool m_cursorHidden = false;
    bool m_mouseTracked = false;

    HDC m_bgDC = NULL; HBITMAP m_bgBmp = NULL; HGDIOBJ m_bgOld = NULL;
    int m_bgW = 0, m_bgH = 0;
    bool m_bgDirty = true;
    bool m_cachedCustom = false;
    bool m_usingCustomRendered = false;
    std::wstring m_cachedImgPath;

    HDC m_backDC = NULL; HBITMAP m_backBmp = NULL; HGDIOBJ m_backOld = NULL;
    DWORD* m_backBits = NULL;
    int m_backW = 0, m_backH = 0;

    HFONT m_fTitle = NULL, m_fSub = NULL, m_fClock = NULL, m_fStatus = NULL, m_fHud = NULL, m_fHudBold = NULL;
    HRGN m_titleClipRgn = NULL;
    int m_titleX = 0, m_titleY = 0;

    MoriaParticles::System m_particles;
};

} // namespace MoriaFullscreen
