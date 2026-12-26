// tray_menu.h - M.O.R.I.A. Temalı Özel Sistem Tepsisi Sağ Tık Menüsü
// Standart Windows TrackPopupMenu yerine uygulamanın pahlı Elf kristali / Ithildin
// tasarım dilinde, sıfır flicker, Per-Monitor DPI v2 destekli, vektör ikonlu bağlam menüsü.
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

namespace MoriaTrayMenu {

enum IconKind {
    ICON_NONE = 0,
    ICON_DOOR,
    ICON_FULLSCREEN,
    ICON_MOON,
    ICON_PLUS,
    ICON_CANCEL,
    ICON_BELL,
    ICON_MUTE,
    ICON_EXIT
};

struct MenuItem {
    int id = 0;                 // 0 = ayırıcı çizgi
    std::wstring text;
    IconKind icon = ICON_NONE;
    COLORREF accent = RGB(135, 225, 255);
    bool isDanger = false;
    bool isHighlight = false;
};

class Popup {
public:
    typedef void (*CommandFn)(int cmdId);

    bool Init(HINSTANCE hInst, HWND hOwner, CommandFn onCmd) {
        m_hInst = hInst;
        m_hOwner = hOwner;
        m_onCmd = onCmd;

        WNDCLASSEXW wc = {};
        wc.cbSize = sizeof(wc);
        wc.style = CS_HREDRAW | CS_VREDRAW;
        wc.lpfnWndProc = StaticWndProc;
        wc.hInstance = hInst;
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
#ifdef MORIA_ISOLATED_TEST
        wc.lpszClassName = L"MoriaTrayMenuTestClass";
#else
        wc.lpszClassName = L"MoriaTrayMenuClass";
#endif
        wc.hbrBackground = NULL;
        RegisterClassExW(&wc);

        m_hwnd = CreateWindowExW(
            WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_LAYERED,
            wc.lpszClassName, L"",
            WS_POPUP,
            0, 0, 220, 200, hOwner, NULL, hInst, this
        );
        return (m_hwnd != NULL);
    }

    void Destroy() {
        Hide();
        FreeFonts();
        FreeBackBuffer();
        if (m_hwnd) {
            DestroyWindow(m_hwnd);
            m_hwnd = NULL;
        }
    }

    bool IsVisible() const { return m_visible; }

    void Hide() {
        if (!m_visible && m_animMode == 0) return;
        m_visible = false;
        m_animMode = 0;
        m_alpha = 0.0f;
        m_hoverIdx = -1;
        m_pressedIdx = -1;
        m_mouseTracked = false;
        if (m_hwnd) {
            KillTimer(m_hwnd, TIMER_ANIM);
            ShowWindow(m_hwnd, SW_HIDE);
        }
    }

    void Show(POINT pt, float dpiScale, bool haveRingbearer, bool alarmRinging,
              const std::wstring& statusSub, const std::vector<MenuItem>& items) {
        if (!m_hwnd || items.empty()) return;
        m_items = items;
        m_statusSub = statusSub;
        m_haveRingbearer = haveRingbearer;
        m_alarmRinging = alarmRinging;
        m_s = (dpiScale < 1.0f) ? 1.0f : dpiScale;
        m_hoverIdx = -1;
        m_pressedIdx = -1;
        m_mouseTracked = false;

        RebuildFonts();
        ComputeGeometry();

        // Görev çubuğu ve çoklu monitör sınırlarına göre kusursuz konumlandırma
        HMONITOR mon = MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST);
        MONITORINFO mi = {};
        mi.cbSize = sizeof(mi);
        GetMonitorInfoW(mon, &mi);
        RECT wa = mi.rcWork;
        int mg = (int)(8.0f * m_s + 0.5f);

        int x = pt.x - m_w / 2;
        int y = pt.y - m_h - mg;
        if (y < wa.top + mg) y = pt.y + mg;
        if (x + m_w > wa.right - mg) x = wa.right - m_w - mg;
        if (x < wa.left + mg) x = wa.left + mg;
        if (y + m_h > wa.bottom - mg) y = wa.bottom - m_h - mg;
        if (y < wa.top + mg) y = wa.top + mg;

        m_targetX = x;
        m_targetY = y;
        m_slideOffY = (pt.y > (wa.top + wa.bottom) / 2) ? (int)(8.0f * m_s) : -(int)(8.0f * m_s);

        m_hoverBlend.assign(m_items.size(), 0.0f);
        m_visible = true;
        m_animMode = 1;
        m_alpha = 0.08f;
        m_animStartTick = GetTickCount64();

        ApplyAlpha();
        SetWindowPos(m_hwnd, HWND_TOPMOST, m_targetX, m_targetY + m_slideOffY, m_w, m_h,
                     SWP_SHOWWINDOW | SWP_NOCOPYBITS);
        if (!SetForegroundWindow(m_hwnd)) {
            HWND hFg = GetForegroundWindow();
            DWORD fgTid = hFg ? GetWindowThreadProcessId(hFg, NULL) : 0;
            DWORD myTid = GetCurrentThreadId();
            if (fgTid && fgTid != myTid) {
                AttachThreadInput(myTid, fgTid, TRUE);
                BringWindowToTop(m_hwnd);
                SetForegroundWindow(m_hwnd);
                AttachThreadInput(myTid, fgTid, FALSE);
            }
        }
        SetActiveWindow(m_hwnd);
        SetFocus(m_hwnd);

        SetTimer(m_hwnd, TIMER_ANIM, 12, NULL);
        InvalidateRect(m_hwnd, NULL, FALSE);
        UpdateWindow(m_hwnd);
    }

private:
    static const UINT_PTR TIMER_ANIM = 1;
    static const COLORREF CHROMA_KEY = RGB(1, 2, 3);

    static LRESULT CALLBACK StaticWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        Popup* self = NULL;
        if (msg == WM_NCCREATE) {
            CREATESTRUCTW* cs = (CREATESTRUCTW*)lp;
            self = (Popup*)cs->lpCreateParams;
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)self);
            self->m_hwnd = hwnd;
        } else {
            self = (Popup*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
        }
        if (self) return self->WndProc(hwnd, msg, wp, lp);
        return DefWindowProcW(hwnd, msg, wp, lp);
    }

    void ApplyAlpha() {
        BYTE a = MoriaUI::ClampB(m_alpha * 246.0f);
        SetLayeredWindowAttributes(m_hwnd, CHROMA_KEY, a, LWA_ALPHA | LWA_COLORKEY);
    }

    void FreeFonts() {
        auto del = [](HFONT& f) { if (f) { DeleteObject(f); f = NULL; } };
        del(m_fHeader); del(m_fSub); del(m_fItem); del(m_fItemBold);
    }

    void RebuildFonts() {
        FreeFonts();
        auto mk = [&](float px, int w, const wchar_t* face) {
            return CreateFontW(-(int)(px * m_s + 0.5f), 0, 0, 0, w, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                               OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, VARIABLE_PITCH, face);
        };
        m_fHeader   = m_haveRingbearer ? mk(15.0f, FW_NORMAL, L"Ringbearer") : mk(13.5f, FW_BOLD, L"Georgia");
        m_fSub      = mk(10.0f, FW_NORMAL, L"Segoe UI");
        m_fItem     = mk(12.2f, FW_NORMAL, L"Segoe UI");
        m_fItemBold = mk(12.2f, FW_SEMIBOLD, L"Segoe UI");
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
        HDC dc = GetDC(NULL);
        HGDIOBJ oldF = SelectObject(dc, m_fItemBold);
        int maxTxtW = (int)(164.0f * m_s);
        for (size_t i = 0; i < m_items.size(); i++) {
            if (m_items[i].id == 0) continue;
            SIZE sz = {};
            GetTextExtentPoint32W(dc, m_items[i].text.c_str(), (int)m_items[i].text.length(), &sz);
            if (sz.cx > maxTxtW) maxTxtW = sz.cx;
        }
        SelectObject(dc, m_fSub);
        if (!m_statusSub.empty()) {
            SIZE sz = {};
            GetTextExtentPoint32W(dc, m_statusSub.c_str(), (int)m_statusSub.length(), &sz);
            if (sz.cx > maxTxtW) maxTxtW = sz.cx;
        }
        SelectObject(dc, oldF);
        ReleaseDC(NULL, dc);

        int padX = (int)(12.0f * m_s + 0.5f);
        int iconArea = (int)(26.0f * m_s + 0.5f);
        m_w = maxTxtW + padX * 2 + iconArea + (int)(18.0f * m_s);
        int minW = (int)(228.0f * m_s + 0.5f);
        int maxW = (int)(320.0f * m_s + 0.5f);
        if (m_w < minW) m_w = minW;
        if (m_w > maxW) m_w = maxW;

        m_headerH = (int)(44.0f * m_s + 0.5f);
        int itemH = (int)(30.0f * m_s + 0.5f);
        int sepH  = (int)(9.0f * m_s + 0.5f);
        int y = m_headerH + (int)(6.0f * m_s);

        m_itemRects.resize(m_items.size());
        for (size_t i = 0; i < m_items.size(); i++) {
            if (m_items[i].id == 0) {
                m_itemRects[i] = { padX, y, m_w - padX, y + sepH };
                y += sepH;
            } else {
                m_itemRects[i] = { padX - (int)(2.0f * m_s), y, m_w - padX + (int)(2.0f * m_s), y + itemH };
                y += itemH + (int)(2.0f * m_s);
            }
        }
        m_h = y + (int)(8.0f * m_s);
    }

    int HitTest(int x, int y) const {
        for (size_t i = 0; i < m_items.size(); i++) {
            if (m_items[i].id == 0) continue;
            const RECT& r = m_itemRects[i];
            if (x >= r.left && x <= r.right && y >= r.top && y <= r.bottom) return (int)i;
        }
        return -1;
    }

    void MoveKeyboardFocus(int dir) {
        if (m_items.empty()) return;
        int n = (int)m_items.size();
        int idx = m_hoverIdx;
        for (int tries = 0; tries < n; tries++) {
            idx = (idx < 0) ? (dir > 0 ? 0 : n - 1) : ((idx + dir + n) % n);
            if (m_items[idx].id != 0) {
                m_hoverIdx = idx;
                InvalidateRect(m_hwnd, NULL, FALSE);
                return;
            }
        }
    }

    void InvokeItem(int idx) {
        if (idx < 0 || idx >= (int)m_items.size()) return;
        int cmd = m_items[idx].id;
        if (cmd == 0) return;
        Hide();
        if (m_onCmd) m_onCmd(cmd);
    }

    static void DrawGlyph(Gdiplus::Graphics& g, IconKind kind, float cx, float cy, float s, COLORREF col, float alpha) {
        Gdiplus::Color c = MoriaUI::ToGd(col, alpha);
        Gdiplus::Pen p(c, 1.35f * s);
        p.SetStartCap(Gdiplus::LineCapRound);
        p.SetEndCap(Gdiplus::LineCapRound);
        p.SetLineJoin(Gdiplus::LineJoinRound);
        Gdiplus::SolidBrush br(c);

        switch (kind) {
            case ICON_DOOR: {
                float w = 8.4f * s, h = 10.6f * s;
                float x = cx - w * 0.5f, y = cy - h * 0.5f;
                Gdiplus::GraphicsPath dp;
                dp.AddLine(x, y + h, x, y + w * 0.5f);
                dp.AddArc(x, y, w, w, 180.0f, 180.0f);
                dp.AddLine(x + w, y + w * 0.5f, x + w, y + h);
                dp.CloseFigure();
                g.DrawPath(&p, &dp);
                MoriaUI::DrawDiamond(g, cx, cy + 1.2f * s, 1.8f * s, 1.8f * s, c);
                break;
            }
            case ICON_FULLSCREEN: {
                float r = 4.6f * s, d = 2.6f * s;
                // 4 köşe çerçeve
                g.DrawLine(&p, cx - r, cy - r + d, cx - r, cy - r); g.DrawLine(&p, cx - r, cy - r, cx - r + d, cy - r);
                g.DrawLine(&p, cx + r - d, cy - r, cx + r, cy - r); g.DrawLine(&p, cx + r, cy - r, cx + r, cy - r + d);
                g.DrawLine(&p, cx - r, cy + r - d, cx - r, cy + r); g.DrawLine(&p, cx - r, cy + r, cx - r + d, cy + r);
                g.DrawLine(&p, cx + r - d, cy + r, cx + r, cy + r); g.DrawLine(&p, cx + r, cy + r, cx + r, cy + r - d);
                MoriaUI::DrawDiamond(g, cx, cy, 1.7f * s, 1.7f * s, c);
                break;
            }
            case ICON_MOON: {
                float r = 4.4f * s;
                Gdiplus::GraphicsPath mp;
                mp.AddArc(cx - r, cy - r, r * 2.0f, r * 2.0f, 35.0f, 290.0f);
                g.DrawPath(&p, &mp);
                break;
            }
            case ICON_PLUS: {
                float r = 4.2f * s;
                g.DrawLine(&p, cx - r, cy, cx + r, cy);
                g.DrawLine(&p, cx, cy - r, cx, cy + r);
                break;
            }
            case ICON_CANCEL: {
                float r = 3.8f * s;
                g.DrawLine(&p, cx - r, cy - r, cx + r, cy + r);
                g.DrawLine(&p, cx + r, cy - r, cx - r, cy + r);
                break;
            }
            case ICON_BELL: {
                float r = 3.6f * s;
                g.DrawArc(&p, cx - r, cy - r - 0.6f * s, r * 2.0f, r * 2.0f, 180.0f, 180.0f);
                g.DrawLine(&p, cx - r, cy - 0.6f * s, cx - r - 1.1f * s, cy + 2.4f * s);
                g.DrawLine(&p, cx + r, cy - 0.6f * s, cx + r + 1.1f * s, cy + 2.4f * s);
                g.DrawLine(&p, cx - r - 1.3f * s, cy + 2.4f * s, cx + r + 1.3f * s, cy + 2.4f * s);
                g.FillEllipse(&br, cx - 1.1f * s, cy + 2.6f * s, 2.2f * s, 2.2f * s);
                break;
            }
            case ICON_MUTE: {
                float r = 4.0f * s;
                g.DrawLine(&p, cx - r, cy - 1.4f * s, cx - 1.8f * s, cy - 1.4f * s);
                g.DrawLine(&p, cx - 1.8f * s, cy - 1.4f * s, cx + 0.8f * s, cy - 3.8f * s);
                g.DrawLine(&p, cx + 0.8f * s, cy - 3.8f * s, cx + 0.8f * s, cy + 3.8f * s);
                g.DrawLine(&p, cx + 0.8f * s, cy + 3.8f * s, cx - 1.8f * s, cy + 1.4f * s);
                g.DrawLine(&p, cx - 1.8f * s, cy + 1.4f * s, cx - r, cy + 1.4f * s);
                g.DrawLine(&p, cx - r, cy + 1.4f * s, cx - r, cy - 1.4f * s);
                g.DrawLine(&p, cx + 2.4f * s, cy - 2.2f * s, cx + 5.2f * s, cy + 2.2f * s);
                g.DrawLine(&p, cx + 5.2f * s, cy - 2.2f * s, cx + 2.4f * s, cy + 2.2f * s);
                break;
            }
            case ICON_EXIT: {
                float r = 4.2f * s;
                Gdiplus::GraphicsPath ep;
                ep.AddArc(cx - r, cy - r, r * 2.0f, r * 2.0f, -50.0f, 280.0f);
                g.DrawPath(&p, &ep);
                g.DrawLine(&p, cx, cy - r - 1.2f * s, cx, cy - 0.5f * s);
                break;
            }
            default: break;
        }
    }

    void Paint(HDC hdcWin) {
        if (m_w <= 0 || m_h <= 0) return;
        EnsureBackBuffer(hdcWin);
        HDC hdc = m_backDC;
        HGDIOBJ origFont = GetCurrentObject(hdc, OBJ_FONT);

        // 1. Chroma şeffaf arka plan temizliği
        RECT rcFull = { 0, 0, m_w, m_h };
        HBRUSH hChroma = CreateSolidBrush(CHROMA_KEY);
        FillRect(hdc, &rcFull, hChroma);
        DeleteObject(hChroma);

        float s = m_s;
        float cut = 11.0f * s;
        float pad = 2.0f * s;
        float bw = (float)m_w - pad * 2.0f;
        float bh = (float)m_h - pad * 2.0f;
        COLORREF frameAcc = m_alarmRinging ? RGB(255, 206, 110) : RGB(135, 225, 255);

        {
            Gdiplus::Graphics g(hdc);
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);

            // 2. Pahlı Elf Tableti gövdesi + üst cam parlama + iç çizgi + dış Ithildin çerçeve
            Gdiplus::GraphicsPath bgP;
            MoriaUI::AddChamferPath(bgP, pad, pad, bw, bh, cut);

            Gdiplus::LinearGradientBrush bgBr(
                Gdiplus::PointF(pad, pad), Gdiplus::PointF(pad, pad + bh),
                Gdiplus::Color(255, 16, 28, 41),
                Gdiplus::Color(255, 8, 14, 22)
            );
            Gdiplus::Color stops[3] = {
                Gdiplus::Color(255, 21, 37, 54),
                Gdiplus::Color(255, 12, 21, 32),
                Gdiplus::Color(255, 8, 14, 22)
            };
            Gdiplus::REAL pos[3] = { 0.0f, 0.24f, 1.0f };
            bgBr.SetInterpolationColors(stops, pos, 3);
            g.FillPath(&bgBr, &bgP);

            // İç ince kristal hat
            Gdiplus::GraphicsPath inP;
            MoriaUI::AddChamferPath(inP, pad + 3.0f * s, pad + 3.0f * s, bw - 6.0f * s, bh - 6.0f * s, cut - 2.0f * s);
            Gdiplus::Pen inPen(MoriaUI::ToGd(frameAcc, 0.20f), 0.9f * s);
            g.DrawPath(&inPen, &inP);

            // Dış ışıltılı çerçeve
            Gdiplus::Pen auraPen(MoriaUI::ToGd(frameAcc, 0.26f), 3.6f * s);
            auraPen.SetLineJoin(Gdiplus::LineJoinRound);
            g.DrawPath(&auraPen, &bgP);

            Gdiplus::Pen rimPen(MoriaUI::ToGd(frameAcc, 0.86f), 1.25f * s);
            rimPen.SetLineJoin(Gdiplus::LineJoinRound);
            g.DrawPath(&rimPen, &bgP);

            // 4 kenar elmas aksanı
            Gdiplus::Color dFill = MoriaUI::ToGd(MoriaUI::MixRGB(frameAcc, RGB(245, 253, 255), 0.55f), 0.95f);
            Gdiplus::Color dRim  = MoriaUI::ToGd(frameAcc, 0.96f);
            float dr = 2.4f * s;
            MoriaUI::DrawDiamond(g, (float)m_w * 0.5f, pad, dr, dr, dFill, &dRim, 0.85f * s);
            MoriaUI::DrawDiamond(g, (float)m_w * 0.5f, pad + bh, dr, dr, dFill, &dRim, 0.85f * s);

            // 3. Başlık altı degrade ayırıcı + orta elmas
            float sepY = (float)m_headerH + 1.0f * s;
            {
                Gdiplus::LinearGradientBrush sBr(
                    Gdiplus::PointF(16.0f * s, sepY), Gdiplus::PointF((float)m_w - 16.0f * s, sepY),
                    Gdiplus::Color(0, 90, 165, 210), Gdiplus::Color(0, 90, 165, 210)
                );
                Gdiplus::Color sc[3] = {
                    MoriaUI::ToGd(frameAcc, 0.0f),
                    MoriaUI::ToGd(frameAcc, 0.58f),
                    MoriaUI::ToGd(frameAcc, 0.0f)
                };
                Gdiplus::REAL sp[3] = { 0.0f, 0.5f, 1.0f };
                sBr.SetInterpolationColors(sc, sp, 3);
                Gdiplus::Pen sPen(&sBr, 1.0f * s);
                g.DrawLine(&sPen, 16.0f * s, sepY, (float)m_w - 16.0f * s, sepY);
                MoriaUI::DrawDiamond(g, (float)m_w * 0.5f, sepY, 2.2f * s, 2.2f * s, dFill);
            }

            // 4. Menü satırları & ayırıcılar
            for (size_t i = 0; i < m_items.size(); i++) {
                const MenuItem& it = m_items[i];
                const RECT& r = m_itemRects[i];
                if (it.id == 0) {
                    float ly = (r.top + r.bottom) * 0.5f;
                    Gdiplus::LinearGradientBrush lBr(
                        Gdiplus::PointF((float)r.left + 8.0f * s, ly),
                        Gdiplus::PointF((float)r.right - 8.0f * s, ly),
                        Gdiplus::Color(0, 80, 130, 165), Gdiplus::Color(0, 80, 130, 165)
                    );
                    Gdiplus::Color lc[3] = {
                        Gdiplus::Color(0, 80, 130, 165),
                        Gdiplus::Color(92, 118, 192, 232),
                        Gdiplus::Color(0, 80, 130, 165)
                    };
                    Gdiplus::REAL lp[3] = { 0.0f, 0.5f, 1.0f };
                    lBr.SetInterpolationColors(lc, lp, 3);
                    Gdiplus::Pen lPen(&lBr, 0.9f * s);
                    g.DrawLine(&lPen, (float)r.left + 8.0f * s, ly, (float)r.right - 8.0f * s, ly);
                    continue;
                }

                float hv = (i < m_hoverBlend.size()) ? m_hoverBlend[i] : 0.0f;
                bool prs = ((int)i == m_pressedIdx);
                COLORREF acc = it.isDanger ? RGB(255, 96, 86) : it.accent;

                float ix = (float)r.left;
                float iy = (float)r.top + (prs ? 0.8f * s : 0.0f);
                float iw = (float)(r.right - r.left);
                float ih = (float)(r.bottom - r.top);

                if (hv > 0.02f || it.isHighlight) {
                    float aFill = it.isHighlight ? (0.18f + 0.22f * hv) : (0.24f * hv);
                    float aRim  = it.isHighlight ? (0.52f + 0.42f * hv) : (0.78f * hv);
                    Gdiplus::GraphicsPath hp;
                    MoriaUI::AddChamferPath(hp, ix, iy, iw, ih, 6.0f * s);

                    Gdiplus::LinearGradientBrush hBr(
                        Gdiplus::PointF(ix, iy), Gdiplus::PointF(ix + iw, iy),
                        MoriaUI::ToGd(acc, aFill * 1.15f),
                        MoriaUI::ToGd(acc, aFill * 0.42f)
                    );
                    g.FillPath(&hBr, &hp);

                    Gdiplus::Pen hPen(MoriaUI::ToGd(acc, aRim), 1.05f * s);
                    g.DrawPath(&hPen, &hp);

                    if (hv > 0.08f) {
                        MoriaUI::DrawDiamond(g, ix + 1.0f * s, iy + ih * 0.5f, 2.2f * s, 2.2f * s,
                                             MoriaUI::ToGd(MoriaUI::MixRGB(acc, RGB(248, 253, 255), 0.5f), hv));
                    }
                }

                // Sol vektör ikon
                COLORREF iconCol = it.isDanger
                    ? MoriaUI::MixRGB(RGB(218, 118, 112), RGB(255, 138, 128), hv)
                    : MoriaUI::MixRGB(MoriaUI::MixRGB(RGB(122, 184, 216), acc, 0.55f), RGB(242, 252, 255), hv * 0.65f);
                DrawGlyph(g, it.icon, ix + 15.0f * s, iy + ih * 0.5f, s, iconCol, 0.94f);
            }
        }

        // 5. Keskin ClearType Metinler
        SetBkMode(hdc, TRANSPARENT);
        SelectObject(hdc, m_fHeader);
        SetTextColor(hdc, frameAcc);
        RECT rHdr = { 0, (LONG)(7.0f * s), m_w, (LONG)(26.0f * s) };
        DrawTextW(hdc, L"M.O.R.I.A.", -1, &rHdr, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        SelectObject(hdc, m_fSub);
        SetTextColor(hdc, m_alarmRinging ? RGB(255, 224, 152) : RGB(132, 182, 212));
        RECT rSub = { (LONG)(10.0f * s), (LONG)(25.0f * s), m_w - (LONG)(10.0f * s), (LONG)(42.0f * s) };
        DrawTextW(hdc, m_statusSub.c_str(), -1, &rSub, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

        for (size_t i = 0; i < m_items.size(); i++) {
            const MenuItem& it = m_items[i];
            if (it.id == 0) continue;
            const RECT& r = m_itemRects[i];
            float hv = (i < m_hoverBlend.size()) ? m_hoverBlend[i] : 0.0f;
            bool prs = ((int)i == m_pressedIdx);
            SelectObject(hdc, (hv > 0.35f || it.isHighlight) ? m_fItemBold : m_fItem);

            COLORREF baseTxt = it.isDanger
                ? MoriaUI::MixRGB(RGB(238, 156, 148), RGB(255, 214, 208), hv)
                : (it.isHighlight
                    ? MoriaUI::MixRGB(it.accent, RGB(255, 250, 232), hv * 0.5f)
                    : MoriaUI::MixRGB(RGB(206, 232, 248), RGB(248, 253, 255), hv));
            SetTextColor(hdc, baseTxt);
            RECT rTxt = {
                r.left + (LONG)(28.0f * s),
                r.top + (prs ? (LONG)(1.0f * s) : 0),
                r.right - (LONG)(8.0f * s),
                r.bottom + (prs ? (LONG)(1.0f * s) : 0)
            };
            DrawTextW(hdc, it.text.c_str(), -1, &rTxt, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        }

        SelectObject(hdc, origFont);

        // LWA_COLORKEY delik koruması: pahlı tablet iç bölgesinde CHROMA_KEY oluşmasın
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
            case WM_ERASEBKGND:
                return 1;

            case WM_ACTIVATE:
                if (LOWORD(wp) == WA_INACTIVE && m_visible) {
                    Hide();
                }
                return 0;

            case WM_CLOSE:
                Hide();
                return 0;

            case WM_TIMER: {
                if (wp == TIMER_ANIM && m_visible) {
                    bool dirty = false;
                    if (m_animMode == 1) {
                        double t = (double)(GetTickCount64() - m_animStartTick) / 115.0;
                        if (t >= 1.0) { t = 1.0; m_animMode = 0; }
                        float u = 1.0f - (float)t;
                        float e = 1.0f - u * u * u;
                        m_alpha = 0.08f + 0.92f * e;
                        ApplyAlpha();
                        int curY = m_targetY + (int)((1.0f - e) * m_slideOffY);
                        SetWindowPos(hwnd, NULL, m_targetX, curY, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
                        dirty = true;
                    }
                    for (size_t i = 0; i < m_hoverBlend.size(); i++) {
                        float tgt = ((int)i == m_hoverIdx) ? 1.0f : 0.0f;
                        float nxt = MoriaUI::SmoothExp(m_hoverBlend[i], tgt, 18.0f, 0.012f);
                        if (fabsf(nxt - m_hoverBlend[i]) > 0.002f) {
                            m_hoverBlend[i] = nxt;
                            dirty = true;
                        } else if (m_hoverBlend[i] != tgt) {
                            m_hoverBlend[i] = tgt;
                            dirty = true;
                        }
                    }
                    if (dirty) InvalidateRect(hwnd, NULL, FALSE);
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
                int hit = HitTest(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
                if (hit != m_hoverIdx) {
                    m_hoverIdx = hit;
                    InvalidateRect(hwnd, NULL, FALSE);
                }
                return 0;
            }

            case WM_MOUSELEAVE:
                m_mouseTracked = false;
                if (m_hoverIdx != -1) {
                    m_hoverIdx = -1;
                    InvalidateRect(hwnd, NULL, FALSE);
                }
                return 0;

            case WM_SETCURSOR:
                if (LOWORD(lp) == HTCLIENT && m_hoverIdx >= 0) {
                    SetCursor(LoadCursor(NULL, IDC_HAND));
                    return TRUE;
                }
                return DefWindowProcW(hwnd, msg, wp, lp);

            case WM_LBUTTONDOWN:
            case WM_RBUTTONDOWN: {
                int hit = HitTest(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
                m_pressedIdx = hit;
                if (hit >= 0) SetCapture(hwnd);
                InvalidateRect(hwnd, NULL, FALSE);
                return 0;
            }

            case WM_LBUTTONUP:
            case WM_RBUTTONUP: {
                int hit = HitTest(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
                int prs = m_pressedIdx;
                m_pressedIdx = -1;
                if (GetCapture() == hwnd) ReleaseCapture();
                if (hit >= 0 && hit == prs) {
                    InvokeItem(hit);
                } else {
                    InvalidateRect(hwnd, NULL, FALSE);
                }
                return 0;
            }

            case WM_CAPTURECHANGED:
                m_pressedIdx = -1;
                break;

            case WM_KEYDOWN:
                if (wp == VK_ESCAPE) { Hide(); return 0; }
                if (wp == VK_DOWN)   { MoveKeyboardFocus(1); return 0; }
                if (wp == VK_UP)     { MoveKeyboardFocus(-1); return 0; }
                if (wp == VK_RETURN || wp == VK_SPACE) {
                    if (m_hoverIdx >= 0) InvokeItem(m_hoverIdx);
                    return 0;
                }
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

    HINSTANCE m_hInst = NULL;
    HWND m_hOwner = NULL;
    HWND m_hwnd = NULL;
    CommandFn m_onCmd = NULL;

    std::vector<MenuItem> m_items;
    std::vector<RECT> m_itemRects;
    std::vector<float> m_hoverBlend;
    std::wstring m_statusSub;
    bool m_haveRingbearer = false;
    bool m_alarmRinging = false;
    float m_s = 1.0f;
    int m_w = 240, m_h = 200, m_headerH = 44;
    int m_targetX = 0, m_targetY = 0, m_slideOffY = 0;

    bool m_visible = false;
    int m_animMode = 0;
    float m_alpha = 0.0f;
    ULONGLONG m_animStartTick = 0;
    int m_hoverIdx = -1;
    int m_pressedIdx = -1;
    bool m_mouseTracked = false;

    HFONT m_fHeader = NULL, m_fSub = NULL, m_fItem = NULL, m_fItemBold = NULL;
    HDC m_backDC = NULL; HBITMAP m_backBmp = NULL; HGDIOBJ m_backOld = NULL;
    DWORD* m_backBits = NULL;
    int m_backW = 0, m_backH = 0;
};

} // namespace MoriaTrayMenu
