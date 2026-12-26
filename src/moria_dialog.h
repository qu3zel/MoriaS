// moria_dialog.h - M.O.R.I.A. Temalı Özel Onay Diyaloğu (MessageBoxW yerine)
// Pahlı Elf kristali gövde, Ithildin/Laurelin ışıması, vektör amblem, klavye
// navigasyonu (Tab/Ok/Enter/Esc) ve Per-Monitor DPI v2 desteği.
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
#include "ui_widgets.h"

namespace MoriaDialog {

struct ButtonDef {
    int resultId = IDCANCEL;
    std::wstring label;
    COLORREF accent = RGB(135, 225, 255);
    bool isPrimary = false;
    bool isDanger = false;
};

struct Spec {
    std::wstring subtitle;
    std::wstring message;
    COLORREF themeAccent = RGB(135, 225, 255); // Uyku: Ithildin, Alarm: Laurelin Altını
    bool isAlarmIcon = false;
    bool haveRingbearer = false;
    float dpiScale = 1.0f;
    int cancelResult = IDCANCEL;
    std::vector<ButtonDef> buttons;
};

class ModalDialog {
public:
    static int Show(HINSTANCE hInst, HWND hOwner, const Spec& spec) {
        if (ActiveHwnd() && IsWindow(ActiveHwnd())) {
            ShowWindow(ActiveHwnd(), SW_SHOW);
            ForceForeground(ActiveHwnd());
            return spec.cancelResult;
        }
        ModalDialog dlg;
        return dlg.Run(hInst, hOwner, spec);
    }

    static bool IsOpen() {
        return (ActiveHwnd() != NULL && IsWindow(ActiveHwnd()));
    }

private:
    static const UINT_PTR TIMER_ANIM = 1;
    static const COLORREF CHROMA_KEY = RGB(1, 2, 3);

    static HWND& ActiveHwnd() {
        static HWND s_hwnd = NULL;
        return s_hwnd;
    }

    static void ForceForeground(HWND hwnd) {
        if (!SetForegroundWindow(hwnd)) {
            HWND hFg = GetForegroundWindow();
            DWORD fgTid = hFg ? GetWindowThreadProcessId(hFg, NULL) : 0;
            DWORD myTid = GetCurrentThreadId();
            if (fgTid && fgTid != myTid) {
                AttachThreadInput(myTid, fgTid, TRUE);
                BringWindowToTop(hwnd);
                SetForegroundWindow(hwnd);
                AttachThreadInput(myTid, fgTid, FALSE);
            }
        }
        SetActiveWindow(hwnd);
        SetFocus(hwnd);
    }

    int Run(HINSTANCE hInst, HWND hOwner, const Spec& spec) {
        m_spec = spec;
        m_s = (spec.dpiScale < 1.0f) ? 1.0f : spec.dpiScale;
        m_result = spec.cancelResult;
        m_done = false;
        m_hoverIdx = -1;
        m_pressedIdx = -1;
        m_focusIdx = (int)spec.buttons.size() - 1; // Güvenli varsayılan: Vazgeç/Stay
        m_closeHover = false;
        m_closePressed = false;
        m_mouseTracked = false;

        WNDCLASSEXW wc = {};
        wc.cbSize = sizeof(wc);
        wc.style = CS_HREDRAW | CS_VREDRAW;
        wc.lpfnWndProc = StaticWndProc;
        wc.hInstance = hInst;
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
#ifdef MORIA_ISOLATED_TEST
        wc.lpszClassName = L"MoriaDialogTestClass";
#else
        wc.lpszClassName = L"MoriaDialogClass";
#endif
        wc.hbrBackground = NULL;
        RegisterClassExW(&wc);

        RebuildFonts();
        ComputeGeometry();

        // Aktif imleç monitöründe ortala
        POINT pt = {};
        GetCursorPos(&pt);
        HMONITOR mon = MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST);
        MONITORINFO mi = {};
        mi.cbSize = sizeof(mi);
        GetMonitorInfoW(mon, &mi);
        RECT wa = mi.rcWork;
        int x = wa.left + ((wa.right - wa.left) - m_w) / 2;
        int y = wa.top  + ((wa.bottom - wa.top) - m_h) / 2;

        m_btnAnim.assign(m_spec.buttons.size(), MoriaUI::AnimButtonState{});
        m_alpha = 0.08f;
        m_animStartTick = GetTickCount64();
        m_lastTick = m_animStartTick;

        m_hwnd = CreateWindowExW(
            WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_LAYERED,
            wc.lpszClassName, L"M.O.R.I.A.",
            WS_POPUP,
            x, y, m_w, m_h, hOwner, NULL, hInst, this
        );
        if (!m_hwnd) {
            FreeFonts();
            return m_result;
        }

        ActiveHwnd() = m_hwnd;
        ApplyAlpha();
        SetWindowPos(m_hwnd, HWND_TOPMOST, x, y, m_w, m_h, SWP_SHOWWINDOW);
        ForceForeground(m_hwnd);
        SetTimer(m_hwnd, TIMER_ANIM, 12, NULL);
        InvalidateRect(m_hwnd, NULL, FALSE);
        UpdateWindow(m_hwnd);

        MSG msg;
        while (!m_done) {
            BOOL gm = GetMessageW(&msg, NULL, 0, 0);
            if (gm <= 0) {
                if (gm == 0) PostQuitMessage((int)msg.wParam);
                break;
            }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }

        if (ActiveHwnd() == m_hwnd) ActiveHwnd() = NULL;
        if (m_hwnd && IsWindow(m_hwnd)) {
            KillTimer(m_hwnd, TIMER_ANIM);
            DestroyWindow(m_hwnd);
        }
        m_hwnd = NULL;
        FreeBackBuffer();
        FreeFonts();
        return m_result;
    }

    static LRESULT CALLBACK StaticWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        ModalDialog* self = NULL;
        if (msg == WM_NCCREATE) {
            CREATESTRUCTW* cs = (CREATESTRUCTW*)lp;
            self = (ModalDialog*)cs->lpCreateParams;
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)self);
            self->m_hwnd = hwnd;
        } else {
            self = (ModalDialog*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
        }
        if (self) return self->WndProc(hwnd, msg, wp, lp);
        return DefWindowProcW(hwnd, msg, wp, lp);
    }

    void ApplyAlpha() {
        BYTE a = MoriaUI::ClampB(m_alpha * 248.0f);
        SetLayeredWindowAttributes(m_hwnd, CHROMA_KEY, a, LWA_ALPHA | LWA_COLORKEY);
    }

    void FreeFonts() {
        auto del = [](HFONT& f) { if (f) { DeleteObject(f); f = NULL; } };
        del(m_fTitle); del(m_fSub); del(m_fBody); del(m_fBtn);
    }

    void RebuildFonts() {
        FreeFonts();
        auto mk = [&](float px, int w, const wchar_t* face) {
            return CreateFontW(-(int)(px * m_s + 0.5f), 0, 0, 0, w, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                               OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, VARIABLE_PITCH, face);
        };
        m_fTitle = m_spec.haveRingbearer ? mk(17.5f, FW_NORMAL, L"Ringbearer") : mk(15.5f, FW_BOLD, L"Georgia");
        m_fSub   = mk(10.5f, FW_NORMAL, L"Georgia");
        m_fBody  = mk(12.5f, FW_NORMAL, L"Segoe UI");
        m_fBtn   = mk(12.5f, FW_SEMIBOLD, L"Segoe UI");
    }

    void FreeBackBuffer() {
        if (m_backDC) {
            if (m_backOld) SelectObject(m_backDC, m_backOld);
            DeleteDC(m_backDC); m_backDC = NULL; m_backOld = NULL;
        }
        if (m_backBmp) { DeleteObject(m_backBmp); m_backBmp = NULL; }
        m_backBits = NULL;
        m_backW = m_backH = 0;
    }

    void EnsureBackBuffer(HDC refDC) {
        if (m_backDC && m_backW == m_w && m_backH == m_h) return;
        FreeBackBuffer();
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
        if (!m_backBmp) {
            m_backBmp = CreateCompatibleBitmap(refDC, m_w, m_h);
            m_backBits = NULL;
        }
        m_backOld = SelectObject(m_backDC, m_backBmp);
        m_backW = m_w; m_backH = m_h;
    }

    void ComputeGeometry() {
        float s = m_s;
        m_w = (int)(364.0f * s + 0.5f);
        m_headerH = (int)(48.0f * s + 0.5f);

        int padX = (int)(22.0f * s + 0.5f);
        int iconCol = (int)(54.0f * s + 0.5f);
        int textLeft = padX + iconCol;
        int textRight = m_w - padX;

        // Mesaj yüksekliğini gerçek ClearType metrikleriyle hesapla
        HDC dc = GetDC(NULL);
        HGDIOBJ oldF = SelectObject(dc, m_fBody);
        RECT rcCalc = { textLeft, 0, textRight, 0 };
        DrawTextW(dc, m_spec.message.c_str(), -1, &rcCalc, DT_LEFT | DT_WORDBREAK | DT_CALCRECT);
        SelectObject(dc, oldF);
        ReleaseDC(NULL, dc);

        int msgH = rcCalc.bottom - rcCalc.top;
        int minBodyH = (int)(46.0f * s + 0.5f);
        if (msgH < minBodyH) msgH = minBodyH;

        int bodyTop = m_headerH + (int)(16.0f * s);
        m_bodyRect = { textLeft, bodyTop, textRight, bodyTop + msgH };
        m_iconCx = (float)padX + 20.0f * s;
        m_iconCy = (float)bodyTop + (float)msgH * 0.5f;

        int closeSz = (int)(24.0f * s + 0.5f);
        m_closeRect = { m_w - (int)(14.0f * s) - closeSz, (int)(12.0f * s),
                        m_w - (int)(14.0f * s), (int)(12.0f * s) + closeSz };

        int btnTop = bodyTop + msgH + (int)(18.0f * s);
        int btnH = (int)(34.0f * s + 0.5f);
        int gap = (int)(8.0f * s + 0.5f);
        size_t n = m_spec.buttons.size();
        m_btnRects.resize(n);

        if (n == 2) {
            int bw = (m_w - padX * 2 - gap) / 2;
            m_btnRects[0] = { padX, btnTop, padX + bw, btnTop + btnH };
            m_btnRects[1] = { padX + bw + gap, btnTop, m_w - padX, btnTop + btnH };
            m_h = btnTop + btnH + (int)(20.0f * s);
        } else {
            int y = btnTop;
            for (size_t i = 0; i < n; i++) {
                m_btnRects[i] = { padX, y, m_w - padX, y + btnH };
                y += btnH + gap;
            }
            m_h = y - gap + (int)(18.0f * s);
        }
    }

    int HitTestBtn(int x, int y, float tol = 0.0f) const {
        int t = (int)(tol + 0.5f);
        for (size_t i = 0; i < m_btnRects.size(); i++) {
            const RECT& r = m_btnRects[i];
            if (x >= r.left - t && x <= r.right + t && y >= r.top - t && y <= r.bottom + t) return (int)i;
        }
        return -1;
    }

    bool HitTestClose(int x, int y, float tol = 0.0f) const {
        int t = (int)(tol + 0.5f);
        return (x >= m_closeRect.left - t && x <= m_closeRect.right + t &&
                y >= m_closeRect.top - t  && y <= m_closeRect.bottom + t);
    }

    void Paint(HDC hdcWin) {
        if (m_w <= 0 || m_h <= 0) return;
        EnsureBackBuffer(hdcWin);
        HDC hdc = m_backDC;
        HGDIOBJ origFont = GetCurrentObject(hdc, OBJ_FONT);

        RECT rcFull = { 0, 0, m_w, m_h };
        HBRUSH hChroma = CreateSolidBrush(CHROMA_KEY);
        FillRect(hdc, &rcFull, hChroma);
        DeleteObject(hChroma);

        float s = m_s;
        float cut = 13.0f * s;
        float pad = 2.0f * s;
        float bw = (float)m_w - pad * 2.0f;
        float bh = (float)m_h - pad * 2.0f;
        COLORREF acc = m_spec.themeAccent;

        {
            Gdiplus::Graphics g(hdc);
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);

            // 1. Pahlı Elf Tableti arka plan + cam parlama + Ithildin çerçeve
            Gdiplus::GraphicsPath bgP;
            MoriaUI::AddChamferPath(bgP, pad, pad, bw, bh, cut);

            Gdiplus::LinearGradientBrush bgBr(
                Gdiplus::PointF(pad, pad), Gdiplus::PointF(pad, pad + bh),
                Gdiplus::Color(255, 17, 30, 44),
                Gdiplus::Color(255, 8, 14, 22)
            );
            Gdiplus::Color stops[3] = {
                Gdiplus::Color(255, 22, 38, 56),
                Gdiplus::Color(255, 12, 21, 32),
                Gdiplus::Color(255, 8, 14, 22)
            };
            Gdiplus::REAL pos[3] = { 0.0f, 0.24f, 1.0f };
            bgBr.SetInterpolationColors(stops, pos, 3);
            g.FillPath(&bgBr, &bgP);

            Gdiplus::GraphicsPath inP;
            MoriaUI::AddChamferPath(inP, pad + 3.0f * s, pad + 3.0f * s, bw - 6.0f * s, bh - 6.0f * s, cut - 2.0f * s);
            Gdiplus::Pen inPen(MoriaUI::ToGd(acc, 0.22f), 0.9f * s);
            g.DrawPath(&inPen, &inP);

            Gdiplus::Pen auraPen(MoriaUI::ToGd(acc, 0.28f), 4.0f * s);
            auraPen.SetLineJoin(Gdiplus::LineJoinRound);
            g.DrawPath(&auraPen, &bgP);

            Gdiplus::Pen rimPen(MoriaUI::ToGd(acc, 0.88f), 1.3f * s);
            rimPen.SetLineJoin(Gdiplus::LineJoinRound);
            g.DrawPath(&rimPen, &bgP);

            // 4 kenar Mithril elmas aksanı
            Gdiplus::Color dFill = MoriaUI::ToGd(MoriaUI::MixRGB(acc, RGB(245, 253, 255), 0.55f), 0.95f);
            Gdiplus::Color dRim  = MoriaUI::ToGd(acc, 0.96f);
            float dr = 2.6f * s;
            MoriaUI::DrawDiamond(g, (float)m_w * 0.5f, pad, dr, dr, dFill, &dRim, 0.9f * s);
            MoriaUI::DrawDiamond(g, (float)m_w * 0.5f, pad + bh, dr, dr, dFill, &dRim, 0.9f * s);
            MoriaUI::DrawDiamond(g, pad, (float)m_h * 0.5f, dr, dr, dFill, &dRim, 0.9f * s);
            MoriaUI::DrawDiamond(g, pad + bw, (float)m_h * 0.5f, dr, dr, dFill, &dRim, 0.9f * s);

            // 2. Başlık altı degrade ayırıcı + orta elmas
            float sepY = (float)m_headerH;
            {
                Gdiplus::LinearGradientBrush sBr(
                    Gdiplus::PointF(20.0f * s, sepY), Gdiplus::PointF((float)m_w - 20.0f * s, sepY),
                    Gdiplus::Color(0, 90, 165, 210), Gdiplus::Color(0, 90, 165, 210)
                );
                Gdiplus::Color sc[3] = { MoriaUI::ToGd(acc, 0.0f), MoriaUI::ToGd(acc, 0.62f), MoriaUI::ToGd(acc, 0.0f) };
                Gdiplus::REAL sp[3] = { 0.0f, 0.5f, 1.0f };
                sBr.SetInterpolationColors(sc, sp, 3);
                Gdiplus::Pen sPen(&sBr, 1.0f * s);
                g.DrawLine(&sPen, 20.0f * s, sepY, (float)m_w - 20.0f * s, sepY);
                MoriaUI::DrawDiamond(g, (float)m_w * 0.5f, sepY, 2.3f * s, 2.3f * s, dFill);
            }

            // 3. Sağ üst kapatma (×) kristal butonu
            {
                float cx = (float)m_closeRect.left, cy = (float)m_closeRect.top;
                float cw = (float)(m_closeRect.right - m_closeRect.left);
                float ch = (float)(m_closeRect.bottom - m_closeRect.top);
                if (m_closeHover) {
                    Gdiplus::GraphicsPath cp;
                    MoriaUI::AddChamferPath(cp, cx, cy, cw, ch, 5.0f * s);
                    Gdiplus::SolidBrush cbr(MoriaUI::ToGd(RGB(255, 96, 86), m_closePressed ? 0.36f : 0.22f));
                    g.FillPath(&cbr, &cp);
                    Gdiplus::Pen crim(MoriaUI::ToGd(RGB(255, 118, 108), 0.78f), 1.0f * s);
                    g.DrawPath(&crim, &cp);
                }
                float mx = cx + cw * 0.5f, my = cy + ch * 0.5f, xr = 4.2f * s;
                Gdiplus::Pen xPen(MoriaUI::ToGd(m_closeHover ? RGB(255, 215, 210) : RGB(130, 175, 205), 0.92f), 1.45f * s);
                xPen.SetStartCap(Gdiplus::LineCapRound);
                xPen.SetEndCap(Gdiplus::LineCapRound);
                g.DrawLine(&xPen, mx - xr, my - xr, mx + xr, my + xr);
                g.DrawLine(&xPen, mx + xr, my - xr, mx - xr, my + xr);
            }

            // 4. Sol Elf Amblemi (Durin Kapısı veya Alarm Çanı madalyonu)
            {
                float r = 19.5f * s;
                Gdiplus::GraphicsPath mp;
                MoriaUI::AddChamferPath(mp, m_iconCx - r, m_iconCy - r, r * 2.0f, r * 2.0f, 8.0f * s);
                Gdiplus::SolidBrush mBg(MoriaUI::ToGd(acc, 0.14f));
                g.FillPath(&mBg, &mp);
                Gdiplus::Pen mRim(MoriaUI::ToGd(acc, 0.72f), 1.15f * s);
                g.DrawPath(&mRim, &mp);

                Gdiplus::Pen gPen(MoriaUI::ToGd(MoriaUI::MixRGB(acc, RGB(240, 252, 255), 0.35f), 0.96f), 1.6f * s);
                gPen.SetStartCap(Gdiplus::LineCapRound);
                gPen.SetEndCap(Gdiplus::LineCapRound);
                gPen.SetLineJoin(Gdiplus::LineJoinRound);
                if (m_spec.isAlarmIcon) {
                    float br = 6.2f * s;
                    g.DrawArc(&gPen, m_iconCx - br, m_iconCy - br - 1.2f * s, br * 2.0f, br * 2.0f, 180.0f, 180.0f);
                    g.DrawLine(&gPen, m_iconCx - br, m_iconCy - 1.2f * s, m_iconCx - br - 2.0f * s, m_iconCy + 4.4f * s);
                    g.DrawLine(&gPen, m_iconCx + br, m_iconCy - 1.2f * s, m_iconCx + br + 2.0f * s, m_iconCy + 4.4f * s);
                    g.DrawLine(&gPen, m_iconCx - br - 2.4f * s, m_iconCy + 4.4f * s, m_iconCx + br + 2.4f * s, m_iconCy + 4.4f * s);
                    Gdiplus::SolidBrush clp(MoriaUI::ToGd(acc, 0.96f));
                    g.FillEllipse(&clp, m_iconCx - 2.0f * s, m_iconCy + 4.8f * s, 4.0f * s, 4.0f * s);
                } else {
                    float dw = 13.5f * s, dh = 18.0f * s;
                    float dx = m_iconCx - dw * 0.5f, dy = m_iconCy - dh * 0.5f;
                    Gdiplus::GraphicsPath dp;
                    dp.AddLine(dx, dy + dh, dx, dy + dw * 0.5f);
                    dp.AddArc(dx, dy, dw, dw, 180.0f, 180.0f);
                    dp.AddLine(dx + dw, dy + dw * 0.5f, dx + dw, dy + dh);
                    dp.CloseFigure();
                    g.DrawPath(&gPen, &dp);
                    MoriaUI::DrawDiamond(g, m_iconCx, m_iconCy + 2.0f * s, 2.8f * s, 2.8f * s, dFill);
                }
            }

            // 5. Elf Kristali Aksiyon Butonları
            for (size_t i = 0; i < m_spec.buttons.size(); i++) {
                const ButtonDef& bd = m_spec.buttons[i];
                const RECT& r = m_btnRects[i];
                float bx = (float)r.left, by = (float)r.top;
                float bww = (float)(r.right - r.left), bhh = (float)(r.bottom - r.top);
                COLORREF bAcc = bd.isDanger ? RGB(255, 96, 86) : bd.accent;
                bool activeStyle = bd.isPrimary || bd.isDanger;
                MoriaUI::DrawDockCrystalButton(g, bx, by, bww, bhh, s, m_btnAnim[i], activeStyle, bAcc, 1.0f, true);

                if (m_showFocus && (int)i == m_focusIdx) {
                    Gdiplus::GraphicsPath fp;
                    MoriaUI::AddElvenCrestPath(fp, bx - 2.0f * s, by - 2.0f * s, bww + 4.0f * s, bhh + 4.0f * s, 8.5f * s);
                    Gdiplus::Pen fPen(MoriaUI::ToGd(bAcc, 0.72f), 1.0f * s);
                    fPen.SetDashStyle(Gdiplus::DashStyleDot);
                    g.DrawPath(&fPen, &fp);
                }
            }
        }

        // 6. Keskin ClearType Metinler
        SetBkMode(hdc, TRANSPARENT);
        SelectObject(hdc, m_fTitle);
        SetTextColor(hdc, acc);
        RECT rT = { (LONG)(36.0f * s), (LONG)(6.0f * s), m_w - (LONG)(36.0f * s), (LONG)(28.0f * s) };
        DrawTextW(hdc, L"M.O.R.I.A.", -1, &rT, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        SelectObject(hdc, m_fSub);
        SetTextColor(hdc, RGB(132, 182, 212));
        RECT rS = { (LONG)(36.0f * s), (LONG)(27.0f * s), m_w - (LONG)(36.0f * s), (LONG)(44.0f * s) };
        DrawTextW(hdc, m_spec.subtitle.c_str(), -1, &rS, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

        SelectObject(hdc, m_fBody);
        SetTextColor(hdc, RGB(222, 240, 252));
        RECT rB = m_bodyRect;
        DrawTextW(hdc, m_spec.message.c_str(), -1, &rB, DT_LEFT | DT_WORDBREAK);

        SelectObject(hdc, m_fBtn);
        for (size_t i = 0; i < m_spec.buttons.size(); i++) {
            const ButtonDef& bd = m_spec.buttons[i];
            const RECT& r = m_btnRects[i];
            const auto& st = m_btnAnim[i];
            float yOff = st.press * 1.1f * s - st.hover * 0.5f * s;
            RECT rt = { r.left + (LONG)(10.0f * s), (LONG)(r.top + yOff),
                        r.right - (LONG)(10.0f * s), (LONG)(r.bottom + yOff) };
            COLORREF baseC = bd.isDanger
                ? RGB(255, 206, 198)
                : (bd.isPrimary ? MoriaUI::MixRGB(bd.accent, RGB(248, 252, 255), 0.45f) : RGB(204, 232, 248));
            SetTextColor(hdc, MoriaUI::MixRGB(baseC, RGB(250, 253, 255), st.hover * 0.45f));
            DrawTextW(hdc, bd.label.c_str(), -1, &rt, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        }

        SelectObject(hdc, origFont);

        // LWA_COLORKEY delik koruması
        if (m_backBits && m_backW == m_w && m_backH == m_h) {
            GdiFlush();
            const DWORD keyRGB  = ((DWORD)GetRValue(CHROMA_KEY) << 16) | ((DWORD)GetGValue(CHROMA_KEY) << 8) | (DWORD)GetBValue(CHROMA_KEY);
            const DWORD safeRGB = keyRGB ^ 0x00000001u;
            int cPx = (int)(cut + pad + 1.0f);
            for (int y = (int)pad + 1; y < m_h - (int)pad - 1; y++) {
                int inset = (int)pad + 1;
                if (y < cPx) inset += (cPx - y);
                else if (y > m_h - 1 - cPx) inset += (y - (m_h - 1 - cPx));
                DWORD* row = m_backBits + (size_t)y * (size_t)m_w;
                for (int x = inset; x < m_w - inset; x++) {
                    if ((row[x] & 0x00FFFFFFu) == keyRGB) row[x] = (row[x] & 0xFF000000u) | safeRGB;
                }
            }
        }

        BitBlt(hdcWin, 0, 0, m_w, m_h, hdc, 0, 0, SRCCOPY);
    }

    LRESULT WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        switch (msg) {
            case WM_ERASEBKGND: return 1;

            case WM_CLOSE:
                m_result = m_spec.cancelResult;
                m_done = true;
                return 0;

            case WM_TIMER: {
                if (wp == TIMER_ANIM) {
                    ULONGLONG now = GetTickCount64();
                    float dt = (float)(now - m_lastTick) * 0.001f;
                    if (dt < 0.001f) dt = 0.001f;
                    if (dt > 0.05f)  dt = 0.05f;
                    m_lastTick = now;

                    if (m_alpha < 1.0f) {
                        double t = (double)(now - m_animStartTick) / 140.0;
                        if (t >= 1.0) t = 1.0;
                        float u = 1.0f - (float)t;
                        m_alpha = 0.08f + 0.92f * (1.0f - u * u * u);
                        ApplyAlpha();
                    }

                    for (size_t i = 0; i < m_btnAnim.size(); i++) {
                        bool hov = ((int)i == m_hoverIdx && (m_pressedIdx < 0 || m_pressedIdx == (int)i));
                        bool prs = ((int)i == m_pressedIdx && (int)i == m_hoverIdx);
                        MoriaUI::UpdateButtonAnim(m_btnAnim[i], hov, prs, dt);
                    }
                    InvalidateRect(hwnd, NULL, FALSE);
                }
                return 0;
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
                m_hoverIdx = HitTestBtn(x, y);
                m_closeHover = HitTestClose(x, y);
                return 0;
            }

            case WM_MOUSELEAVE:
                m_mouseTracked = false;
                m_hoverIdx = -1;
                m_closeHover = false;
                return 0;

            case WM_SETCURSOR:
                if (LOWORD(lp) == HTCLIENT && (m_hoverIdx >= 0 || m_closeHover)) {
                    SetCursor(LoadCursor(NULL, IDC_HAND));
                    return TRUE;
                }
                return DefWindowProcW(hwnd, msg, wp, lp);

            case WM_LBUTTONDOWN: {
                int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
                m_showFocus = false;
                if (HitTestClose(x, y)) {
                    m_closePressed = true;
                    SetCapture(hwnd);
                } else {
                    int hit = HitTestBtn(x, y);
                    if (hit >= 0) {
                        m_pressedIdx = hit;
                        m_focusIdx = hit;
                        SetCapture(hwnd);
                    } else if (y < m_headerH) {
                        // Başlık çubuğundan pencereyi sürükle
                        ReleaseCapture();
                        SendMessageW(hwnd, WM_NCLBUTTONDOWN, HTCAPTION, 0);
                    }
                }
                return 0;
            }

            case WM_LBUTTONUP: {
                int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
                // ÖNEMLİ: ReleaseCapture() senkron olarak WM_CAPTURECHANGED yollar ve
                // m_pressedIdx / m_closePressed alanlarını sıfırlar; bu yüzden önce kopyala!
                bool wasClose = m_closePressed;
                int wasBtn = m_pressedIdx;
                m_closePressed = false;
                m_pressedIdx = -1;
                if (GetCapture() == hwnd) ReleaseCapture();
                if (wasClose) {
                    if (HitTestClose(x, y, 3.0f * m_s)) {
                        m_result = m_spec.cancelResult;
                        m_done = true;
                    }
                } else if (wasBtn >= 0 && wasBtn < (int)m_spec.buttons.size()) {
                    if (HitTestBtn(x, y, 4.0f * m_s) == wasBtn) {
                        m_result = m_spec.buttons[wasBtn].resultId;
                        m_done = true;
                    }
                }
                return 0;
            }

            case WM_CAPTURECHANGED:
                m_pressedIdx = -1;
                m_closePressed = false;
                break;

            case WM_KEYDOWN: {
                int n = (int)m_spec.buttons.size();
                if (wp == VK_ESCAPE) {
                    m_result = m_spec.cancelResult;
                    m_done = true;
                    return 0;
                }
                if (n > 0 && (wp == VK_TAB || wp == VK_DOWN || wp == VK_RIGHT || wp == VK_UP || wp == VK_LEFT)) {
                    bool rev = (wp == VK_UP || wp == VK_LEFT || (wp == VK_TAB && GetKeyState(VK_SHIFT) < 0));
                    m_focusIdx = (m_focusIdx + (rev ? n - 1 : 1)) % n;
                    m_showFocus = true;
                    return 0;
                }
                if ((wp == VK_RETURN || wp == VK_SPACE) && m_focusIdx >= 0 && m_focusIdx < n) {
                    m_result = m_spec.buttons[m_focusIdx].resultId;
                    m_done = true;
                    return 0;
                }
                break;
            }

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

    HWND m_hwnd = NULL;
    Spec m_spec;
    float m_s = 1.0f;
    int m_w = 364, m_h = 220, m_headerH = 48;
    RECT m_bodyRect = {}, m_closeRect = {};
    float m_iconCx = 42.0f, m_iconCy = 90.0f;
    std::vector<RECT> m_btnRects;
    std::vector<MoriaUI::AnimButtonState> m_btnAnim;

    int m_result = IDCANCEL;
    bool m_done = false;
    float m_alpha = 0.0f;
    ULONGLONG m_animStartTick = 0, m_lastTick = 0;
    int m_hoverIdx = -1, m_pressedIdx = -1, m_focusIdx = 0;
    bool m_showFocus = false, m_closeHover = false, m_closePressed = false, m_mouseTracked = false;

    HFONT m_fTitle = NULL, m_fSub = NULL, m_fBody = NULL, m_fBtn = NULL;
    HDC m_backDC = NULL; HBITMAP m_backBmp = NULL; HGDIOBJ m_backOld = NULL;
    DWORD* m_backBits = NULL;
    int m_backW = 0, m_backH = 0;
};

} // namespace MoriaDialog
