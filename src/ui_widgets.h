// ui_widgets.h - M.O.R.I.A. Estetik Elf/Cüce Ithildin Cam Arayüz Bileşenleri ve Animasyon Çizicisi
// Not: Ana Moria kapısı mimarisine (door_art.h) dokunmaz; yalnızca arayüz butonları,
// çipler, giriş madalyonu, toggle anahtarlar, ilerleme çubuğu ve kaydırıcı için vektörel
// GDI+ çizim ve animasyon efektleri sağlar.
#pragma once

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <math.h>

namespace MoriaUI {

static inline float ClampF(float v, float lo, float hi) {
    return (v < lo) ? lo : ((v > hi) ? hi : v);
}

static inline BYTE ClampB(float v) {
    if (v <= 0.0f) return 0;
    if (v >= 255.0f) return 255;
    return (BYTE)(v + 0.5f);
}

static inline float SmoothExp(float cur, float target, float speed, float dt) {
    if (fabsf(target - cur) < 0.0005f) return target;
    float k = 1.0f - expf(-speed * dt);
    return cur + (target - cur) * k;
}

static inline COLORREF MixRGB(COLORREF a, COLORREF b, float t) {
    t = ClampF(t, 0.0f, 1.0f);
    return RGB(
        ClampB(GetRValue(a) + (GetRValue(b) - GetRValue(a)) * t),
        ClampB(GetGValue(a) + (GetGValue(b) - GetGValue(a)) * t),
        ClampB(GetBValue(a) + (GetBValue(b) - GetBValue(a)) * t)
    );
}

static inline Gdiplus::Color ToGd(COLORREF c, float alpha01) {
    return Gdiplus::Color(ClampB(alpha01 * 255.0f), GetRValue(c), GetGValue(c), GetBValue(c));
}

// =====================================================================
//  VEKTÖREL ŞEKİL YOLLARI (Dikdörtgen Olmayan Elf / Cüce Geometri)
// =====================================================================

// Pahlı sekizgen kristal tablet yolu (chamfered octagon)
static inline void AddChamferPath(Gdiplus::GraphicsPath& p, float x, float y, float w, float h, float cut) {
    float maxCut = (w < h ? w : h) * 0.45f;
    if (cut > maxCut) cut = maxCut;
    if (cut < 1.0f) cut = 1.0f;
    Gdiplus::PointF pts[8] = {
        { x + cut,     y },
        { x + w - cut, y },
        { x + w,       y + cut },
        { x + w,       y + h - cut },
        { x + w - cut, y + h },
        { x + cut,     y + h },
        { x,           y + h - cut },
        { x,           y + cut }
    };
    p.AddPolygon(pts, 8);
}

// Yanları hafif sivri pahlı Elf kalkanı / mühür yolu (Ana Aksiyon Butonu için)
static inline void AddElvenCrestPath(Gdiplus::GraphicsPath& p, float x, float y, float w, float h, float cut) {
    float maxCut = (w < h ? w : h) * 0.42f;
    if (cut > maxCut) cut = maxCut;
    float wing = cut * 0.55f;
    float midY = y + h * 0.5f;
    Gdiplus::PointF pts[10] = {
        { x + cut,          y },
        { x + w - cut,      y },
        { x + w - wing,     y + cut * 0.45f },
        { x + w,            midY },
        { x + w - wing,     y + h - cut * 0.45f },
        { x + w - cut,      y + h },
        { x + cut,          y + h },
        { x + wing,         y + h - cut * 0.45f },
        { x,                midY },
        { x + wing,         y + cut * 0.45f }
    };
    p.AddPolygon(pts, 10);
}

// Pürüzsüz yuvarlatılmış kapsül / hap yolu
static inline void AddPillPath(Gdiplus::GraphicsPath& p, float x, float y, float w, float h, float r) {
    float maxR = (w < h ? w : h) * 0.5f;
    if (r > maxR) r = maxR;
    if (r < 1.0f) r = 1.0f;
    float d = r * 2.0f;
    p.AddArc(x,         y,         d, d, 180.0f, 90.0f);
    p.AddArc(x + w - d, y,         d, d, 270.0f, 90.0f);
    p.AddArc(x + w - d, y + h - d, d, d, 0.0f,   90.0f);
    p.AddArc(x,         y + h - d, d, d, 90.0f,  90.0f);
    p.CloseFigure();
}

// Küçük parlayan elmas süsü
static inline void DrawDiamond(Gdiplus::Graphics& g, float cx, float cy, float rx, float ry,
                               const Gdiplus::Color& fillCol, const Gdiplus::Color* strokeCol = NULL, float sw = 1.0f) {
    Gdiplus::PointF pts[4] = {
        { cx,      cy - ry },
        { cx + rx, cy },
        { cx,      cy + ry },
        { cx - rx, cy }
    };
    Gdiplus::SolidBrush br(fillCol);
    g.FillPolygon(&br, pts, 4);
    if (strokeCol) {
        Gdiplus::Pen pen(*strokeCol, sw);
        g.DrawPolygon(&pen, pts, 4);
    }
}

// =====================================================================
//  BUTON ANİMASYON DURUMU
// =====================================================================
struct AnimButtonState {
    float hover = 0.0f;        // 0..1 yumuşak hover geçişi
    float press = 0.0f;        // 0..1 basılı tutma esnemesi
    float sheen = 1.0f;        // 0..1 çapraz ışık süpürmesi (1 = bitti)
    float ripple = 1.0f;       // 0..1 tıklama şok dalgası (1 = bitti)
    float rippleX = 0.5f;      // 0..1 tıklama noktası X (göreceli)
    float rippleY = 0.5f;      // 0..1 tıklama noktası Y (göreceli)
    bool  wasHovered = false;
};

static inline void TriggerRipple(AnimButtonState& st, float relX, float relY) {
    st.ripple = 0.0f;
    st.rippleX = ClampF(relX, 0.05f, 0.95f);
    st.rippleY = ClampF(relY, 0.05f, 0.95f);
    st.sheen = 0.0f;
}

static inline void UpdateButtonAnim(AnimButtonState& st, bool isHovered, bool isPressed, float dt) {
    if (isHovered && !st.wasHovered) {
        st.sheen = 0.0f; // Yeni hover girişinde kristal ışık süpürmesini tetikle
    }
    st.wasHovered = isHovered;

    st.hover = SmoothExp(st.hover, isHovered ? 1.0f : 0.0f, isHovered ? 14.0f : 10.0f, dt);
    st.press = SmoothExp(st.press, isPressed ? 1.0f : 0.0f, isPressed ? 28.0f : 16.0f, dt);

    if (st.sheen < 1.0f) {
        st.sheen += dt * 1.95f;
        if (st.sheen > 1.0f) st.sheen = 1.0f;
    }
    if (st.ripple < 1.0f) {
        st.ripple += dt * 2.25f;
        if (st.ripple > 1.0f) st.ripple = 1.0f;
    }
}

// Kırpılmış buton yüzeyi içine çapraz kristal ışık süpürmesi + radyal tıklama dalgası çizer
static inline void DrawButtonFXInsideClip(Gdiplus::Graphics& g, const Gdiplus::GraphicsPath& clipPath,
                                          float x, float y, float w, float h, float s,
                                          const AnimButtonState& st, COLORREF accentCol, float alphaScale) {
    if (st.sheen >= 1.0f && st.ripple >= 1.0f) return;

    Gdiplus::GraphicsState saved = g.Save();
    g.SetClip(&clipPath, Gdiplus::CombineModeIntersect);

    // 1. Çapraz ay ışığı süpürmesi (Specular Sheen)
    if (st.sheen < 1.0f) {
        float t = st.sheen;
        float env = sinf(t * 3.14159265f);
        float beamW = 28.0f * s;
        float skew = h * 0.45f;
        float cx = (x - beamW - skew) + (w + beamW * 2.0f + skew * 2.0f) * t;
        Gdiplus::PointF quad[4] = {
            { cx - beamW * 0.5f + skew, y - 2.0f },
            { cx + beamW * 0.5f + skew, y - 2.0f },
            { cx + beamW * 0.5f - skew, y + h + 2.0f },
            { cx - beamW * 0.5f - skew, y + h + 2.0f }
        };
        Gdiplus::LinearGradientBrush sheenBr(
            Gdiplus::PointF(cx - beamW * 0.6f, y),
            Gdiplus::PointF(cx + beamW * 0.6f, y + h * 0.3f),
            Gdiplus::Color(0, 210, 245, 255),
            Gdiplus::Color(0, 210, 245, 255)
        );
        Gdiplus::Color cols[3] = {
            Gdiplus::Color(0, GetRValue(accentCol), GetGValue(accentCol), GetBValue(accentCol)),
            Gdiplus::Color(ClampB(78.0f * env * alphaScale), 230, 250, 255),
            Gdiplus::Color(0, GetRValue(accentCol), GetGValue(accentCol), GetBValue(accentCol))
        };
        Gdiplus::REAL pos[3] = { 0.0f, 0.5f, 1.0f };
        sheenBr.SetInterpolationColors(cols, pos, 3);
        g.FillPolygon(&sheenBr, quad, 4);
    }

    // 2. Tıklama şok dalgası (Radial Click Ripple)
    if (st.ripple < 1.0f) {
        float t = st.ripple;
        float ease = 1.0f - powf(1.0f - t, 2.4f);
        float fade = (1.0f - t) * (1.0f - t) * alphaScale;
        float rx = x + w * st.rippleX;
        float ry = y + h * st.rippleY;
        float maxRad = sqrtf(w * w + h * h) * 0.78f;
        float rad = 4.0f * s + maxRad * ease;

        Gdiplus::SolidBrush fillBr(ToGd(accentCol, 0.24f * fade));
        g.FillEllipse(&fillBr, rx - rad, ry - rad, rad * 2.0f, rad * 2.0f);

        Gdiplus::Pen ringPen(Gdiplus::Color(ClampB(210.0f * fade), 225, 250, 255), 1.6f * s);
        g.DrawEllipse(&ringPen, rx - rad, ry - rad, rad * 2.0f, rad * 2.0f);
    }

    g.Restore(saved);
}

// =====================================================================
//  1. ANA AKSİYON BUTONU (Elf Kalkanı / Kristal Mühür)
// =====================================================================
static inline void DrawActionCrestButton(Gdiplus::Graphics& g, float x, float y, float w, float h, float s,
                                         const AnimButtonState& st, float activeBlend, bool isFocused,
                                         double timeMs, float pulse) {
    // Fiziksel hover genişlemesi ve basma çökmesi
    float scale = 1.0f + st.hover * 0.016f - st.press * 0.032f;
    float yShift = st.press * 1.4f * s - st.hover * 0.6f * s;
    float nw = w * scale;
    float nh = h * scale;
    float nx = x + (w - nw) * 0.5f;
    float ny = y + (h - nh) * 0.5f + yShift;
    float cut = 12.0f * s;

    // İthildin Camgöbeği <-> Kor Kızılı (aktif iptal modu) renk harmanı
    COLORREF accent     = MixRGB(RGB(135, 225, 255), RGB(255, 92, 82),  activeBlend);
    COLORREF accentDeep = MixRGB(RGB(36, 118, 165),  RGB(175, 38, 36),  activeBlend);
    COLORREF topFill    = MixRGB(
        MixRGB(RGB(15, 28, 40), RGB(26, 52, 74), st.hover),
        MixRGB(RGB(34, 16, 20), RGB(56, 24, 28), st.hover),
        activeBlend
    );
    COLORREF botFill    = MixRGB(
        MixRGB(RGB(9, 17, 25),  RGB(14, 30, 44), st.hover),
        MixRGB(RGB(18, 10, 13), RGB(32, 14, 18), st.hover),
        activeBlend
    );

    Gdiplus::GraphicsPath crest;
    AddElvenCrestPath(crest, nx, ny, nw, nh, cut);

    // 1. Dış Ithildin / Kor Hale (Bloom — tek optimize yumuşak katman)
    float bloomStr = 0.24f + 0.14f * pulse + st.hover * 0.44f + (isFocused ? 0.18f : 0.0f);
    {
        Gdiplus::Pen pAura(ToGd(accent, 0.34f * bloomStr), 5.8f * s);
        pAura.SetLineJoin(Gdiplus::LineJoinRound);
        g.DrawPath(&pAura, &crest);
    }

    // 2. Yarı-saydam Obsidyen Kristal Cam Dolgu + Üst Cam Parlama (tek geçişli 3-duraklı degrade, SetClip yok!)
    {
        Gdiplus::LinearGradientBrush bgBr(
            Gdiplus::PointF(nx, ny), Gdiplus::PointF(nx, ny + nh),
            ToGd(topFill, 0.88f), ToGd(botFill, 0.92f)
        );
        COLORREF glazeTop = MixRGB(topFill, RGB(210, 245, 255), 0.16f + 0.12f * st.hover);
        Gdiplus::Color stops[3] = {
            ToGd(glazeTop, 0.88f),
            ToGd(topFill,  0.88f),
            ToGd(botFill,  0.93f)
        };
        Gdiplus::REAL pos[3] = { 0.0f, 0.36f, 1.0f };
        bgBr.SetInterpolationColors(stops, pos, 3);
        g.FillPath(&bgBr, &crest);
    }

    // 3. İçerideki İnce Pahlı Çerçeve
    {
        Gdiplus::GraphicsPath innerCrest;
        AddElvenCrestPath(innerCrest, nx + 2.4f * s, ny + 2.4f * s, nw - 4.8f * s, nh - 4.8f * s, cut * 0.84f);
        Gdiplus::Pen innerPen(ToGd(accent, 0.22f + 0.30f * st.hover), 0.9f * s);
        g.DrawPath(&innerPen, &innerCrest);
    }

    // 4. Hover Işık Süpürmesi & Tıklama Dalgaları (yalnızca aktifken clip açar)
    DrawButtonFXInsideClip(g, crest, nx, ny, nw, nh, s, st, accent, 1.0f);

    // 5. Ana Keskin Kristal Çerçeve
    {
        Gdiplus::Pen borderPen(ToGd(MixRGB(accentDeep, accent, 0.55f + 0.45f * st.hover), 0.92f), (1.35f + 0.45f * st.hover) * s);
        borderPen.SetLineJoin(Gdiplus::LineJoinRound);
        g.DrawPath(&borderPen, &crest);
    }

    // 6. Çevre Hattında Dolaşan İnce Yıldız Işığı Kıvılcımı (200Hz/360Hz için hafifletilmiş kuyruk)
    {
        float wing = cut * 0.55f;
        float midY = ny + nh * 0.5f;
        Gdiplus::PointF poly[11] = {
            { nx + cut,          ny },
            { nx + nw - cut,     ny },
            { nx + nw - wing,    ny + cut * 0.45f },
            { nx + nw,           midY },
            { nx + nw - wing,    ny + nh - cut * 0.45f },
            { nx + nw - cut,     ny + nh },
            { nx + cut,          ny + nh },
            { nx + wing,         ny + nh - cut * 0.45f },
            { nx,                midY },
            { nx + wing,         ny + cut * 0.45f },
            { nx + cut,          ny }
        };
        float segLen[10];
        float totalLen = 0.0f;
        for (int i = 0; i < 10; i++) {
            float dx = poly[i + 1].X - poly[i].X;
            float dy = poly[i + 1].Y - poly[i].Y;
            segLen[i] = sqrtf(dx * dx + dy * dy);
            totalLen += segLen[i];
        }
        auto SamplePoly = [&](float dist) -> Gdiplus::PointF {
            float d = fmodf(dist, totalLen);
            if (d < 0.0f) d += totalLen;
            for (int i = 0; i < 10; i++) {
                if (d <= segLen[i] || i == 9) {
                    float f = (segLen[i] > 0.001f) ? (d / segLen[i]) : 0.0f;
                    return Gdiplus::PointF(
                        poly[i].X + (poly[i + 1].X - poly[i].X) * f,
                        poly[i].Y + (poly[i + 1].Y - poly[i].Y) * f
                    );
                }
                d -= segLen[i];
            }
            return poly[0];
        };

        float speed = 58.0f * s;
        float head0 = (float)fmod((timeMs * 0.001) * (double)speed, (double)totalLen);
        for (int k = 0; k < 2; k++) {
            float head = head0 + k * (totalLen * 0.5f);
            float sparkAlpha = (k == 0 ? 0.88f : 0.52f) * (0.65f + 0.35f * st.hover);
            Gdiplus::PointF tp[4] = {
                SamplePoly(head),
                SamplePoly(head - 8.0f * s),
                SamplePoly(head - 17.0f * s),
                SamplePoly(head - 26.0f * s)
            };
            Gdiplus::Pen tPen1(Gdiplus::Color(ClampB(155.0f * sparkAlpha), 228, 250, 255), 2.0f * s);
            Gdiplus::Pen tPen2(Gdiplus::Color(ClampB(75.0f * sparkAlpha), 165, 232, 255), 1.3f * s);
            tPen1.SetStartCap(Gdiplus::LineCapRound); tPen1.SetEndCap(Gdiplus::LineCapRound);
            tPen2.SetStartCap(Gdiplus::LineCapRound); tPen2.SetEndCap(Gdiplus::LineCapRound);
            g.DrawLine(&tPen1, tp[0], tp[1]);
            g.DrawLine(&tPen2, tp[1], tp[2]);
            g.DrawLine(&tPen2, tp[2], tp[3]);

            Gdiplus::SolidBrush dotGlow(ToGd(accent, 0.45f * sparkAlpha));
            Gdiplus::SolidBrush dotCore(Gdiplus::Color(ClampB(240.0f * sparkAlpha), 245, 254, 255));
            g.FillEllipse(&dotGlow, tp[0].X - 3.6f * s, tp[0].Y - 3.6f * s, 7.2f * s, 7.2f * s);
            g.FillEllipse(&dotCore, tp[0].X - 1.6f * s, tp[0].Y - 1.6f * s, 3.2f * s, 3.2f * s);
        }
    }

    // 8. Sol ve Sağ Uçlardaki Elmas Klips Mücevherleri
    {
        float dr = (2.6f + 0.7f * st.hover) * s;
        Gdiplus::Color dFill = Gdiplus::Color(ClampB(190.0f + 65.0f * st.hover), 225, 250, 255);
        Gdiplus::Color dRim  = ToGd(accent, 0.95f);
        DrawDiamond(g, nx + 0.5f * s,      ny + nh * 0.5f, dr, dr, dFill, &dRim, 1.0f * s);
        DrawDiamond(g, nx + nw - 0.5f * s, ny + nh * 0.5f, dr, dr, dFill, &dRim, 1.0f * s);
    }

    // 9. Klavye Odağı (Tab) İnce Dış Çizgisi
    if (isFocused) {
        Gdiplus::GraphicsPath focusP;
        AddElvenCrestPath(focusP, nx - 3.0f * s, ny - 3.0f * s, nw + 6.0f * s, nh + 6.0f * s, cut + 1.5f * s);
        Gdiplus::Pen fPen(ToGd(accent, 0.55f), 1.0f * s);
        fPen.SetDashStyle(Gdiplus::DashStyleDot);
        g.DrawPath(&fPen, &focusP);
    }
}

// =====================================================================
//  2. HAZIR SÜRE RAYI VE MÜCEVHER ÇİPLERİ (15 / 30 / 45 / 60 / 90 dk)
// =====================================================================
static inline void DrawPresetRail(Gdiplus::Graphics& g, float x, float y, float w, float h, float s,
                                  bool disabled) {
    Gdiplus::GraphicsPath rail;
    AddChamferPath(rail, x, y, w, h, 7.0f * s);

    Gdiplus::SolidBrush fillBr(Gdiplus::Color(disabled ? 135 : 175, 9, 16, 24));
    g.FillPath(&fillBr, &rail);

    Gdiplus::Pen rimPen(Gdiplus::Color(disabled ? 75 : 125, 68, 112, 148), 1.0f * s);
    g.DrawPath(&rimPen, &rail);
}

// Kayan Seçim Halosu (Sliding Ithildin Pill Indicator)
static inline void DrawSlidingChipIndicator(Gdiplus::Graphics& g, float x, float y, float w, float h, float s,
                                            float alpha01, bool disabled) {
    if (alpha01 <= 0.01f) return;
    float a = alpha01 * (disabled ? 0.35f : 1.0f);
    Gdiplus::GraphicsPath p;
    AddChamferPath(p, x, y, w, h, 5.5f * s);

    // Dış hafif bloom
    Gdiplus::Pen glowPen(Gdiplus::Color(ClampB(72.0f * a), 95, 210, 255), 3.6f * s);
    glowPen.SetLineJoin(Gdiplus::LineJoinRound);
    g.DrawPath(&glowPen, &p);

    // İç parlak camgöbeği degrade
    Gdiplus::LinearGradientBrush fillBr(
        Gdiplus::PointF(x, y), Gdiplus::PointF(x, y + h),
        Gdiplus::Color(ClampB(155.0f * a), 36, 94, 132),
        Gdiplus::Color(ClampB(175.0f * a), 18, 52, 78)
    );
    g.FillPath(&fillBr, &p);

    Gdiplus::Pen borderPen(Gdiplus::Color(ClampB(235.0f * a), 155, 232, 255), 1.25f * s);
    g.DrawPath(&borderPen, &p);
}

static inline void DrawPresetChipSurface(Gdiplus::Graphics& g, float x, float y, float w, float h, float s,
                                         const AnimButtonState& st, bool isSelected, bool isFocused, bool disabled) {
    float scale = 1.0f + (disabled ? 0.0f : (st.hover * 0.03f - st.press * 0.05f));
    float yShift = disabled ? 0.0f : (st.press * 1.0f * s - st.hover * 0.6f * s);
    float nw = w * scale;
    float nh = h * scale;
    float nx = x + (w - nw) * 0.5f;
    float ny = y + (h - nh) * 0.5f + yShift;

    Gdiplus::GraphicsPath chipP;
    AddChamferPath(chipP, nx, ny, nw, nh, 5.5f * s);

    if (!isSelected && !disabled && st.hover > 0.01f) {
        Gdiplus::LinearGradientBrush hoverBr(
            Gdiplus::PointF(nx, ny), Gdiplus::PointF(nx, ny + nh),
            Gdiplus::Color(ClampB(110.0f * st.hover), 30, 66, 94),
            Gdiplus::Color(ClampB(125.0f * st.hover), 16, 36, 54)
        );
        g.FillPath(&hoverBr, &chipP);

        Gdiplus::Pen hBorder(Gdiplus::Color(ClampB(170.0f * st.hover), 130, 215, 250), 1.0f * s);
        g.DrawPath(&hBorder, &chipP);
    } else if (!isSelected) {
        // İnce kristal yuva çizgisi
        Gdiplus::Pen idleRim(Gdiplus::Color(disabled ? 40 : 65, 80, 128, 162), 0.85f * s);
        g.DrawPath(&idleRim, &chipP);
    }

    if (!disabled) {
        DrawButtonFXInsideClip(g, chipP, nx, ny, nw, nh, s, st, RGB(135, 225, 255), 0.9f);
    }

    if (isFocused && !disabled) {
        Gdiplus::Pen fPen(Gdiplus::Color(175, 165, 235, 255), 1.0f * s);
        fPen.SetDashStyle(Gdiplus::DashStyleDot);
        g.DrawPath(&fPen, &chipP);
    }
}

// =====================================================================
//  3. DAKİKA GİRİŞ MADALYONU (Fëanor Yıldızı Üzerindeki Pahlı Çerçeve)
// =====================================================================
static inline void DrawInputMedallion(Gdiplus::Graphics& g, float x, float y, float w, float h, float s,
                                      float focusBlend, bool isMellon, bool disabled, float pulse) {
    float cut = 8.0f * s;
    Gdiplus::GraphicsPath p;
    AddChamferPath(p, x, y, w, h, cut);

    COLORREF accent = isMellon
        ? RGB(180, 245, 255)
        : (disabled ? RGB(72, 102, 128) : RGB(135, 225, 255));

    // Dış yumuşak odak halosu
    float glow = (disabled ? 0.10f : (0.20f + 0.10f * pulse + focusBlend * 0.55f + (isMellon ? 0.45f : 0.0f)));
    {
        Gdiplus::Pen pAura(ToGd(accent, 0.34f * glow), 5.5f * s);
        pAura.SetLineJoin(Gdiplus::LineJoinRound);
        g.DrawPath(&pAura, &p);
    }

    // İç koyu cam dolgu (Win32 EDIT kontrolünün arka plan rengiyle birebir uyumlu: RGB(12, 20, 29))
    {
        Gdiplus::SolidBrush bgBr(Gdiplus::Color(248, 12, 20, 29));
        g.FillPath(&bgBr, &p);
    }

    // Çerçeve
    {
        Gdiplus::Pen rimPen(ToGd(accent, disabled ? 0.45f : (0.68f + 0.32f * focusBlend)), (1.15f + 0.45f * focusBlend) * s);
        g.DrawPath(&rimPen, &p);
    }

    // Sol ve sağ kanat elmas düğmeleri
    float dr = (2.4f + 0.6f * focusBlend) * s;
    Gdiplus::Color dCol = ToGd(accent, disabled ? 0.45f : (0.75f + 0.25f * focusBlend));
    DrawDiamond(g, x,     y + h * 0.5f, dr, dr, dCol);
    DrawDiamond(g, x + w, y + h * 0.5f, dr, dr, dCol);
}

// =====================================================================
//  4. AYARLAR KAPSÜL BUTONU (Dönen Ok + Dekoratif Kanat Çizgileri)
// =====================================================================
static inline void DrawSettingsPillButton(Gdiplus::Graphics& g, float x, float y, float w, float h, float s,
                                          const AnimButtonState& st, float chevronAngleDeg, bool isFocused,
                                          float railLeftX, float railRightX) {
    float scale = 1.0f + st.hover * 0.024f - st.press * 0.036f;
    float yShift = st.press * 1.0f * s - st.hover * 0.4f * s;
    float nw = w * scale;
    float nh = h * scale;
    float nx = x + (w - nw) * 0.5f;
    float ny = y + (h - nh) * 0.5f + yShift;
    float midY = ny + nh * 0.5f;

    // İki yana doğru soluklaşan ince dekoratif kanat çizgileri
    {
        float wingAlpha = 115.0f + 75.0f * st.hover;
        Gdiplus::LinearGradientBrush lWing(
            Gdiplus::PointF(railLeftX, midY), Gdiplus::PointF(nx - 4.0f * s, midY),
            Gdiplus::Color(0, 95, 165, 210),
            Gdiplus::Color(ClampB(wingAlpha), 120, 210, 248)
        );
        Gdiplus::Pen lPen(&lWing, 1.0f * s);
        g.DrawLine(&lPen, railLeftX, midY, nx - 4.0f * s, midY);

        Gdiplus::LinearGradientBrush rWing(
            Gdiplus::PointF(nx + nw + 4.0f * s, midY), Gdiplus::PointF(railRightX, midY),
            Gdiplus::Color(ClampB(wingAlpha), 120, 210, 248),
            Gdiplus::Color(0, 95, 165, 210)
        );
        Gdiplus::Pen rPen(&rWing, 1.0f * s);
        g.DrawLine(&rPen, nx + nw + 4.0f * s, midY, railRightX, midY);
    }

    Gdiplus::GraphicsPath pill;
    AddPillPath(pill, nx, ny, nw, nh, nh * 0.5f);

    if (st.hover > 0.02f || isFocused) {
        Gdiplus::Pen glowPen(Gdiplus::Color(ClampB((75.0f * st.hover) + (isFocused ? 40.0f : 0.0f)), 110, 215, 255), 3.5f * s);
        g.DrawPath(&glowPen, &pill);
    }

    Gdiplus::LinearGradientBrush bgBr(
        Gdiplus::PointF(nx, ny), Gdiplus::PointF(nx, ny + nh),
        Gdiplus::Color(ClampB(185.0f + 35.0f * st.hover), 16, 30, 44),
        Gdiplus::Color(ClampB(210.0f + 25.0f * st.hover), 10, 20, 30)
    );
    g.FillPath(&bgBr, &pill);

    DrawButtonFXInsideClip(g, pill, nx, ny, nw, nh, s, st, RGB(135, 225, 255), 0.9f);

    Gdiplus::Pen rimPen(ToGd(MixRGB(RGB(75, 120, 155), RGB(150, 232, 255), 0.35f + 0.65f * st.hover), 0.90f), 1.1f * s);
    g.DrawPath(&rimPen, &pill);

    // Pürüzsüz dönen anti-aliased Chevron (0° aşağı -> 180° yukarı)
    {
        float cx = nx + nw - 18.0f * s;
        float cy = midY;
        float r = 3.8f * s;
        float rad = chevronAngleDeg * 3.14159265f / 180.0f;
        float cs = cosf(rad), sn = sinf(rad);
        auto Rot = [&](float px, float py) {
            return Gdiplus::PointF(cx + px * cs - py * sn, cy + px * sn + py * cs);
        };
        Gdiplus::PointF pts[3] = {
            Rot(-r, -r * 0.42f),
            Rot(0.0f, r * 0.52f),
            Rot(r, -r * 0.42f)
        };
        Gdiplus::Pen chevPen(ToGd(MixRGB(RGB(135, 225, 255), RGB(225, 250, 255), st.hover), 0.95f), 1.65f * s);
        chevPen.SetStartCap(Gdiplus::LineCapRound);
        chevPen.SetEndCap(Gdiplus::LineCapRound);
        chevPen.SetLineJoin(Gdiplus::LineJoinRound);
        g.DrawLines(&chevPen, pts, 3);
    }

    if (isFocused) {
        Gdiplus::GraphicsPath fp;
        AddPillPath(fp, nx - 2.5f * s, ny - 2.5f * s, nw + 5.0f * s, nh + 5.0f * s, (nh + 5.0f * s) * 0.5f);
        Gdiplus::Pen fPen(Gdiplus::Color(165, 150, 230, 255), 1.0f * s);
        fPen.SetDashStyle(Gdiplus::DashStyleDot);
        g.DrawPath(&fPen, &fp);
    }
}

// =====================================================================
//  5. AYARLAR ÇEKMECESİ SATIRLARI (Dil Rozeti + Animasyonlu Toggle Switch)
// =====================================================================
static inline void DrawSettingsRowBase(Gdiplus::Graphics& g, float x, float y, float w, float h, float s,
                                       const AnimButtonState& st, bool isFocused, float alpha01,
                                       float& outNx, float& outNy, float& outNw, float& outNh) {
    float scale = 1.0f + st.hover * 0.012f - st.press * 0.022f;
    float yShift = st.press * 1.0f * s;
    outNw = w * scale;
    outNh = h * scale;
    outNx = x + (w - outNw) * 0.5f;
    outNy = y + (h - outNh) * 0.5f + yShift;

    Gdiplus::GraphicsPath p;
    AddChamferPath(p, outNx, outNy, outNw, outNh, 7.0f * s);

    if (st.hover > 0.02f) {
        Gdiplus::Pen glowP(Gdiplus::Color(ClampB(65.0f * st.hover * alpha01), 105, 212, 255), 3.5f * s);
        g.DrawPath(&glowP, &p);
    }

    Gdiplus::LinearGradientBrush bg(
        Gdiplus::PointF(outNx, outNy), Gdiplus::PointF(outNx, outNy + outNh),
        ToGd(MixRGB(RGB(14, 24, 35), RGB(22, 42, 60), st.hover), 0.84f * alpha01),
        ToGd(MixRGB(RGB(10, 18, 27), RGB(15, 30, 44), st.hover), 0.90f * alpha01)
    );
    g.FillPath(&bg, &p);

    DrawButtonFXInsideClip(g, p, outNx, outNy, outNw, outNh, s, st, RGB(135, 225, 255), alpha01);

    Gdiplus::Pen rim(ToGd(MixRGB(RGB(68, 108, 140), RGB(145, 230, 255), 0.25f + 0.75f * st.hover), 0.85f * alpha01), 1.05f * s);
    g.DrawPath(&rim, &p);

    if (isFocused) {
        Gdiplus::GraphicsPath fp;
        AddChamferPath(fp, outNx - 2.0f * s, outNy - 2.0f * s, outNw + 4.0f * s, outNh + 4.0f * s, 8.0f * s);
        Gdiplus::Pen fPen(Gdiplus::Color(ClampB(160.0f * alpha01), 150, 230, 255), 1.0f * s);
        fPen.SetDashStyle(Gdiplus::DashStyleDot);
        g.DrawPath(&fPen, &fp);
    }
}

// Dil seçici: Sağ tarafta kayan TR | EN bölünmüş cam kapsülü
static inline void DrawLangSegmentedBadge(Gdiplus::Graphics& g, float rowX, float rowY, float rowW, float rowH,
                                          float s, float engBlend, float alpha01) {
    float bw = 54.0f * s;
    float bh = 18.0f * s;
    float bx = rowX + rowW - bw - 10.0f * s;
    float by = rowY + (rowH - bh) * 0.5f;

    Gdiplus::GraphicsPath track;
    AddPillPath(track, bx, by, bw, bh, bh * 0.5f);
    Gdiplus::SolidBrush tBg(Gdiplus::Color(ClampB(200.0f * alpha01), 8, 14, 22));
    g.FillPath(&tBg, &track);
    Gdiplus::Pen tRim(Gdiplus::Color(ClampB(120.0f * alpha01), 72, 118, 152), 0.9f * s);
    g.DrawPath(&tRim, &track);

    // Kayan aktif seçim kapsülü (sol: TR, sağ: EN)
    float knobW = bw * 0.5f - 2.0f * s;
    float knobH = bh - 3.0f * s;
    float kx = bx + 1.5f * s + (bw * 0.5f - 1.0f * s) * engBlend;
    float ky = by + 1.5f * s;
    Gdiplus::GraphicsPath knob;
    AddPillPath(knob, kx, ky, knobW, knobH, knobH * 0.5f);
    Gdiplus::LinearGradientBrush kBr(
        Gdiplus::PointF(kx, ky), Gdiplus::PointF(kx, ky + knobH),
        Gdiplus::Color(ClampB(215.0f * alpha01), 62, 162, 212),
        Gdiplus::Color(ClampB(225.0f * alpha01), 36, 108, 152)
    );
    g.FillPath(&kBr, &knob);
    Gdiplus::Pen kRim(Gdiplus::Color(ClampB(230.0f * alpha01), 165, 236, 255), 0.85f * s);
    g.DrawPath(&kRim, &knob);
}

// Windows ile Başla: Sağ tarafta animasyonlu Ithildin Toggle Switch
static inline void DrawStartupToggleSwitch(Gdiplus::Graphics& g, float rowX, float rowY, float rowW, float rowH,
                                           float s, float onBlend, float alpha01) {
    float sw = 36.0f * s;
    float sh = 18.0f * s;
    float sx = rowX + rowW - sw - 12.0f * s;
    float sy = rowY + (rowH - sh) * 0.5f;

    Gdiplus::GraphicsPath track;
    AddPillPath(track, sx, sy, sw, sh, sh * 0.5f);

    if (onBlend > 0.05f) {
        Gdiplus::Pen gPen(Gdiplus::Color(ClampB(72.0f * onBlend * alpha01), 105, 220, 255), 3.2f * s);
        g.DrawPath(&gPen, &track);
    }

    COLORREF trackCol = MixRGB(RGB(16, 28, 40), RGB(38, 128, 175), onBlend);
    Gdiplus::SolidBrush tBg(ToGd(trackCol, 0.92f * alpha01));
    g.FillPath(&tBg, &track);

    COLORREF rimCol = MixRGB(RGB(75, 112, 142), RGB(145, 232, 255), onBlend);
    Gdiplus::Pen tRim(ToGd(rimCol, 0.90f * alpha01), 1.0f * s);
    g.DrawPath(&tRim, &track);

    // Kayan kristal başparmak (thumb)
    float r = (sh - 5.0f * s) * 0.5f;
    float cx = (sx + 2.5f * s + r) + (sw - 5.0f * s - r * 2.0f) * onBlend;
    float cy = sy + sh * 0.5f;
    COLORREF thumbCol = MixRGB(RGB(145, 178, 204), RGB(230, 252, 255), onBlend);
    Gdiplus::SolidBrush thBr(ToGd(thumbCol, 0.98f * alpha01));
    g.FillEllipse(&thBr, cx - r, cy - r, r * 2.0f, r * 2.0f);
}

// =====================================================================
//  6. İLERLEME ÇUBUĞU (Kristal Oluk + Parlayan Elmas Uç)
// =====================================================================
static inline void DrawProgressBarGdip(Gdiplus::Graphics& g, float x1, float x2, float cy, float s,
                                       float progress, bool isActive, bool isUrgent, double timeMs) {
    float w = x2 - x1;
    float h = 5.0f * s;
    float y = cy - h * 0.5f;

    Gdiplus::GraphicsPath track;
    AddPillPath(track, x1, y, w, h, h * 0.5f);

    Gdiplus::SolidBrush tBg(Gdiplus::Color(185, 10, 18, 28));
    g.FillPath(&tBg, &track);
    Gdiplus::Pen tRim(Gdiplus::Color(115, 68, 112, 145), 0.9f * s);
    g.DrawPath(&tRim, &track);

    // İki uçta minik elmas sonlandırıcı
    DrawDiamond(g, x1 - 3.5f * s, cy, 2.0f * s, 2.0f * s, Gdiplus::Color(150, 95, 165, 205));
    DrawDiamond(g, x2 + 3.5f * s, cy, 2.0f * s, 2.0f * s, Gdiplus::Color(150, 95, 165, 205));

    if (isActive && progress > 0.002f) {
        float p = ClampF(progress, 0.0f, 1.0f);
        float fw = w * p;
        if (fw < h) fw = h;

        COLORREF cStart = isUrgent ? RGB(205, 52, 48)  : RGB(48, 145, 205);
        COLORREF cEnd   = isUrgent ? RGB(255, 125, 105) : RGB(175, 240, 255);

        Gdiplus::GraphicsPath fillP;
        AddPillPath(fillP, x1, y, fw, h, h * 0.5f);

        // Dış ışıma
        Gdiplus::Pen glowP(ToGd(cEnd, 0.34f), 4.5f * s);
        g.DrawPath(&glowP, &fillP);

        Gdiplus::LinearGradientBrush fBr(
            Gdiplus::PointF(x1, cy), Gdiplus::PointF(x1 + fw, cy),
            ToGd(cStart, 0.95f), ToGd(cEnd, 0.98f)
        );
        g.FillPath(&fBr, &fillP);

        // İlerleme çubuğu üzerinde akan hafif parıltı (SetClip maliyeti olmadan)
        if (fw > 16.0f * s) {
            float shimmerT = (float)fmod(timeMs * 0.00055, 1.0);
            float sx = x1 + 6.0f * s + (fw - 12.0f * s) * shimmerT;
            Gdiplus::SolidBrush shBr(Gdiplus::Color(115, 240, 252, 255));
            g.FillEllipse(&shBr, sx - 6.0f * s, y + 0.5f * s, 12.0f * s, h - 1.0f * s);
        }

        // Lider uçtaki parlayan elmas kıvılcımı
        float tipX = x1 + fw;
        Gdiplus::SolidBrush halo(ToGd(cEnd, 0.45f));
        g.FillEllipse(&halo, tipX - 5.5f * s, cy - 5.5f * s, 11.0f * s, 11.0f * s);
        DrawDiamond(g, tipX, cy, 3.4f * s, 3.4f * s, Gdiplus::Color(245, 240, 253, 255));
    }
}

// =====================================================================
//  7. OPAKLIĞA DUYARLI ITHILDIN KAYDIRICISI (Opacity Slider)
// =====================================================================
static inline void DrawOpacitySliderGdip(Gdiplus::Graphics& g, float x1, float x2, float cy, float s,
                                         float normVal, float hoverBlend, bool isDragging, float alpha01) {
    float w = x2 - x1;
    float h = 6.0f * s;
    float y = cy - h * 0.5f;
    float p = ClampF(normVal, 0.0f, 1.0f);
    float thumbX = x1 + w * p;

    Gdiplus::GraphicsPath track;
    AddPillPath(track, x1, y, w, h, h * 0.5f);

    Gdiplus::SolidBrush tBg(Gdiplus::Color(ClampB(195.0f * alpha01), 9, 16, 24));
    g.FillPath(&tBg, &track);
    Gdiplus::Pen tRim(Gdiplus::Color(ClampB(135.0f * alpha01), 68, 110, 145), 0.9f * s);
    g.DrawPath(&tRim, &track);

    // Dolu parlayan kısım
    float fw = w * p;
    if (fw > 2.0f * s) {
        Gdiplus::GraphicsPath fillP;
        AddPillPath(fillP, x1, y, fw < h ? h : fw, h, h * 0.5f);
        Gdiplus::LinearGradientBrush fBr(
            Gdiplus::PointF(x1, cy), Gdiplus::PointF(x2, cy),
            Gdiplus::Color(ClampB(220.0f * alpha01), 46, 138, 192),
            Gdiplus::Color(ClampB(245.0f * alpha01), 155, 235, 255)
        );
        g.FillPath(&fBr, &fillP);
    }

    // Kristal tutamaç (hover/drag ile büyür ve parlar)
    float activeF = isDragging ? 1.0f : hoverBlend;
    float rad = (6.6f + 1.8f * activeF) * s;

    if (activeF > 0.02f) {
        float auraR = rad + 4.8f * s * activeF;
        Gdiplus::SolidBrush auraBr(Gdiplus::Color(ClampB(78.0f * activeF * alpha01), 120, 224, 255));
        g.FillEllipse(&auraBr, thumbX - auraR, cy - auraR, auraR * 2.0f, auraR * 2.0f);
    }

    Gdiplus::SolidBrush thFill(Gdiplus::Color(ClampB(245.0f * alpha01), 22, 46, 66));
    g.FillEllipse(&thFill, thumbX - rad, cy - rad, rad * 2.0f, rad * 2.0f);

    Gdiplus::Pen thRim(Gdiplus::Color(ClampB(245.0f * alpha01), 165, 236, 255), 1.7f * s);
    g.DrawEllipse(&thRim, thumbX - rad, cy - rad, rad * 2.0f, rad * 2.0f);

    // Tutamaç ortasındaki parlak elmas çekirdek
    float coreR = (2.6f + 0.6f * activeF) * s;
    DrawDiamond(g, thumbX, cy, coreR, coreR, Gdiplus::Color(ClampB(245.0f * alpha01), 232, 252, 255));
}

} // namespace MoriaUI
