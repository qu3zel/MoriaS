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
    if (w <= 0.1f || h <= 0.1f) return;
    float maxCut = (w < h ? w : h) * 0.45f;
    if (cut < 0.0f) cut = 0.0f;
    if (cut > maxCut) cut = maxCut;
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
    if (w <= 0.1f || h <= 0.1f) return;
    float maxCut = (w < h ? w : h) * 0.42f;
    if (cut < 0.0f) cut = 0.0f;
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
    if (w <= 0.1f || h <= 0.1f) return;
    float maxR = (w < h ? w : h) * 0.5f;
    if (r < 0.0f) r = 0.0f;
    if (r > maxR) r = maxR;
    float d = r * 2.0f;
    if (d < 0.2f) {
        p.AddRectangle(Gdiplus::RectF(x, y, w, h));
        return;
    }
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
                                         double timeMs, float pulse, float modeBlend = 0.0f) {
    // Fiziksel hover genişlemesi ve basma çökmesi
    float scale = 1.0f + st.hover * 0.016f - st.press * 0.032f;
    float yShift = st.press * 1.4f * s - st.hover * 0.6f * s;
    float nw = w * scale;
    float nh = h * scale;
    float nx = x + (w - nw) * 0.5f;
    float ny = y + (h - nh) * 0.5f + yShift;
    float cut = 12.0f * s;

    // Telperion Camgöbeği (Uyku) <-> Laurelin Altını (Alarm) <-> Kor Kızılı (aktif iptal)
    COLORREF idleAcc     = MixRGB(RGB(135, 225, 255), RGB(255, 206, 110), modeBlend);
    COLORREF idleAccDeep = MixRGB(RGB(36, 118, 165),  RGB(168, 118, 36),  modeBlend);
    COLORREF idleTop0    = MixRGB(RGB(15, 28, 40),    RGB(34, 28, 16),    modeBlend);
    COLORREF idleTop1    = MixRGB(RGB(26, 52, 74),    RGB(58, 46, 22),    modeBlend);
    COLORREF idleBot0    = MixRGB(RGB(9, 17, 25),     RGB(20, 16, 10),    modeBlend);
    COLORREF idleBot1    = MixRGB(RGB(14, 30, 44),    RGB(34, 26, 14),    modeBlend);

    COLORREF accent     = MixRGB(idleAcc,     RGB(255, 92, 82),  activeBlend);
    COLORREF accentDeep = MixRGB(idleAccDeep, RGB(175, 38, 36),  activeBlend);
    COLORREF topFill    = MixRGB(
        MixRGB(idleTop0, idleTop1, st.hover),
        MixRGB(RGB(34, 16, 20), RGB(56, 24, 28), st.hover),
        activeBlend
    );
    COLORREF botFill    = MixRGB(
        MixRGB(idleBot0, idleBot1, st.hover),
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
        float head0 = (totalLen > 0.001f) ? (float)fmod((timeMs * 0.001) * (double)speed, (double)totalLen) : 0.0f;
        COLORREF sparkTailCol = MixRGB(accent, RGB(228, 250, 255), 0.28f);
        for (int k = 0; totalLen > 0.001f && k < 2; k++) {
            float head = head0 + k * (totalLen * 0.5f);
            float sparkAlpha = (k == 0 ? 0.88f : 0.52f) * (0.65f + 0.35f * st.hover);
            Gdiplus::PointF tp[4] = {
                SamplePoly(head),
                SamplePoly(head - 8.0f * s),
                SamplePoly(head - 17.0f * s),
                SamplePoly(head - 26.0f * s)
            };
            Gdiplus::Pen tPen1(Gdiplus::Color(ClampB(155.0f * sparkAlpha), 240, 250, 255), 2.0f * s);
            Gdiplus::Pen tPen2(ToGd(sparkTailCol, 0.30f * sparkAlpha), 1.3f * s);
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

// Kayan Seçim Halosu (Sliding Ithildin / Laurelin Pill Indicator)
static inline void DrawSlidingChipIndicator(Gdiplus::Graphics& g, float x, float y, float w, float h, float s,
                                            float alpha01, bool disabled, float modeBlend = 0.0f) {
    if (alpha01 <= 0.01f) return;
    float a = alpha01 * (disabled ? 0.35f : 1.0f);
    Gdiplus::GraphicsPath p;
    AddChamferPath(p, x, y, w, h, 5.5f * s);

    COLORREF cGlow = MixRGB(RGB(95, 210, 255),  RGB(255, 198, 92),  modeBlend);
    COLORREF cTop  = MixRGB(RGB(36, 94, 132),   RGB(122, 84, 28),   modeBlend);
    COLORREF cBot  = MixRGB(RGB(18, 52, 78),    RGB(68, 44, 14),    modeBlend);
    COLORREF cRim  = MixRGB(RGB(155, 232, 255), RGB(255, 218, 132), modeBlend);

    // Dış hafif bloom
    Gdiplus::Pen glowPen(ToGd(cGlow, 0.28f * a), 3.6f * s);
    glowPen.SetLineJoin(Gdiplus::LineJoinRound);
    g.DrawPath(&glowPen, &p);

    // İç parlak degrade
    Gdiplus::LinearGradientBrush fillBr(
        Gdiplus::PointF(x, y), Gdiplus::PointF(x, y + h),
        ToGd(cTop, 0.61f * a),
        ToGd(cBot, 0.69f * a)
    );
    g.FillPath(&fillBr, &p);

    Gdiplus::Pen borderPen(ToGd(cRim, 0.92f * a), 1.25f * s);
    g.DrawPath(&borderPen, &p);
}

static inline void DrawPresetChipSurface(Gdiplus::Graphics& g, float x, float y, float w, float h, float s,
                                         const AnimButtonState& st, bool isSelected, bool isFocused, bool disabled,
                                         float modeBlend = 0.0f) {
    float scale = 1.0f + (disabled ? 0.0f : (st.hover * 0.03f - st.press * 0.05f));
    float yShift = disabled ? 0.0f : (st.press * 1.0f * s - st.hover * 0.6f * s);
    float nw = w * scale;
    float nh = h * scale;
    float nx = x + (w - nw) * 0.5f;
    float ny = y + (h - nh) * 0.5f + yShift;

    Gdiplus::GraphicsPath chipP;
    AddChamferPath(chipP, nx, ny, nw, nh, 5.5f * s);

    COLORREF cAcc = MixRGB(RGB(135, 225, 255), RGB(255, 206, 110), modeBlend);

    if (!isSelected && !disabled && st.hover > 0.01f) {
        COLORREF hTop = MixRGB(RGB(30, 66, 94), RGB(84, 62, 24), modeBlend);
        COLORREF hBot = MixRGB(RGB(16, 36, 54), RGB(46, 34, 14), modeBlend);
        Gdiplus::LinearGradientBrush hoverBr(
            Gdiplus::PointF(nx, ny), Gdiplus::PointF(nx, ny + nh),
            ToGd(hTop, 0.43f * st.hover),
            ToGd(hBot, 0.49f * st.hover)
        );
        g.FillPath(&hoverBr, &chipP);

        Gdiplus::Pen hBorder(ToGd(cAcc, 0.67f * st.hover), 1.0f * s);
        g.DrawPath(&hBorder, &chipP);
    } else if (!isSelected) {
        // İnce kristal yuva çizgisi
        Gdiplus::Pen idleRim(Gdiplus::Color(disabled ? 40 : 65, 80, 128, 162), 0.85f * s);
        g.DrawPath(&idleRim, &chipP);
    }

    if (!disabled) {
        DrawButtonFXInsideClip(g, chipP, nx, ny, nw, nh, s, st, cAcc, 0.9f);
    }

    if (isFocused && !disabled) {
        Gdiplus::Pen fPen(ToGd(cAcc, 0.70f), 1.0f * s);
        fPen.SetDashStyle(Gdiplus::DashStyleDot);
        g.DrawPath(&fPen, &chipP);
    }
}

// =====================================================================
//  3. DAKİKA GİRİŞ MADALYONU (Fëanor Yıldızı Üzerindeki Pahlı Çerçeve)
// =====================================================================
static inline void DrawInputMedallion(Gdiplus::Graphics& g, float x, float y, float w, float h, float s,
                                      float focusBlend, bool isMellon, bool disabled, float pulse,
                                      float modeBlend = 0.0f) {
    float cut = 8.0f * s;
    Gdiplus::GraphicsPath p;
    AddChamferPath(p, x, y, w, h, cut);

    COLORREF baseAcc = MixRGB(RGB(135, 225, 255), RGB(255, 206, 110), modeBlend);
    COLORREF accent = isMellon
        ? RGB(180, 245, 255)
        : (disabled ? RGB(72, 102, 128) : baseAcc);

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
                                       float& outNx, float& outNy, float& outNw, float& outNh,
                                       COLORREF accentCol = RGB(135, 225, 255), bool showDiamonds = false) {
    float scale = 1.0f + st.hover * 0.014f - st.press * 0.024f;
    float yShift = st.press * 1.0f * s - st.hover * 0.35f * s;
    outNw = w * scale;
    outNh = h * scale;
    outNx = x + (w - outNw) * 0.5f;
    outNy = y + (h - outNh) * 0.5f + yShift;

    Gdiplus::GraphicsPath p;
    AddChamferPath(p, outNx, outNy, outNw, outNh, 7.0f * s);

    if (st.hover > 0.02f) {
        Gdiplus::Pen glowP(ToGd(accentCol, 0.28f * st.hover * alpha01), 3.6f * s);
        glowP.SetLineJoin(Gdiplus::LineJoinRound);
        g.DrawPath(&glowP, &p);
    }

    COLORREF topHov = MixRGB(RGB(20, 38, 56), accentCol, 0.16f);
    COLORREF botHov = MixRGB(RGB(13, 26, 40), accentCol, 0.08f);
    Gdiplus::LinearGradientBrush bg(
        Gdiplus::PointF(outNx, outNy), Gdiplus::PointF(outNx, outNy + outNh),
        ToGd(MixRGB(RGB(14, 24, 35), topHov, st.hover), 0.86f * alpha01),
        ToGd(MixRGB(RGB(10, 18, 27), botHov, st.hover), 0.92f * alpha01)
    );
    g.FillPath(&bg, &p);

    DrawButtonFXInsideClip(g, p, outNx, outNy, outNw, outNh, s, st, accentCol, alpha01);

    Gdiplus::Pen rim(ToGd(MixRGB(RGB(68, 108, 140), accentCol, 0.28f + 0.72f * st.hover), 0.88f * alpha01), (1.05f + 0.25f * st.hover) * s);
    g.DrawPath(&rim, &p);

    if (showDiamonds) {
        float dr = (2.0f + 0.5f * st.hover) * s;
        Gdiplus::Color dCol = ToGd(MixRGB(accentCol, RGB(240, 252, 255), 0.45f * st.hover), (0.65f + 0.35f * st.hover) * alpha01);
        DrawDiamond(g, outNx + 0.5f * s,          outNy + outNh * 0.5f, dr, dr, dCol);
        DrawDiamond(g, outNx + outNw - 0.5f * s,  outNy + outNh * 0.5f, dr, dr, dCol);
    }

    if (isFocused) {
        Gdiplus::GraphicsPath fp;
        AddChamferPath(fp, outNx - 2.0f * s, outNy - 2.0f * s, outNw + 4.0f * s, outNh + 4.0f * s, 8.0f * s);
        Gdiplus::Pen fPen(ToGd(accentCol, 0.65f * alpha01), 1.0f * s);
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

// Animasyonlu Ithildin / Kehribar Toggle Switch (ortada kristal elmas çekirdekli)
static inline void DrawStartupToggleSwitch(Gdiplus::Graphics& g, float rowX, float rowY, float rowW, float rowH,
                                           float s, float onBlend, float alpha01,
                                           COLORREF accentCol = RGB(135, 225, 255)) {
    float sw = 36.0f * s;
    float sh = 18.0f * s;
    float sx = rowX + rowW - sw - 12.0f * s;
    float sy = rowY + (rowH - sh) * 0.5f;

    Gdiplus::GraphicsPath track;
    AddPillPath(track, sx, sy, sw, sh, sh * 0.5f);

    if (onBlend > 0.05f) {
        Gdiplus::Pen gPen(ToGd(accentCol, 0.30f * onBlend * alpha01), 3.2f * s);
        g.DrawPath(&gPen, &track);
    }

    COLORREF onTrack = MixRGB(RGB(22, 54, 76), accentCol, 0.45f);
    COLORREF trackCol = MixRGB(RGB(16, 28, 40), onTrack, onBlend);
    Gdiplus::SolidBrush tBg(ToGd(trackCol, 0.92f * alpha01));
    g.FillPath(&tBg, &track);

    COLORREF rimCol = MixRGB(RGB(75, 112, 142), accentCol, onBlend);
    Gdiplus::Pen tRim(ToGd(rimCol, 0.90f * alpha01), 1.0f * s);
    g.DrawPath(&tRim, &track);

    // Kayan kristal başparmak (thumb) + elmas çekirdek
    float r = (sh - 5.0f * s) * 0.5f;
    float cx = (sx + 2.5f * s + r) + (sw - 5.0f * s - r * 2.0f) * onBlend;
    float cy = sy + sh * 0.5f;
    COLORREF thumbCol = MixRGB(RGB(145, 178, 204), MixRGB(RGB(235, 252, 255), accentCol, 0.15f), onBlend);
    Gdiplus::SolidBrush thBr(ToGd(thumbCol, 0.98f * alpha01));
    g.FillEllipse(&thBr, cx - r, cy - r, r * 2.0f, r * 2.0f);
    if (onBlend > 0.15f) {
        DrawDiamond(g, cx, cy, 1.8f * s * onBlend, 1.8f * s * onBlend, ToGd(accentCol, 0.85f * onBlend * alpha01));
    }
}

// =====================================================================
//  6. İLERLEME ÇUBUĞU (Kristal Oluk + Parlayan Elmas Uç)
// =====================================================================
static inline void DrawProgressBarGdip(Gdiplus::Graphics& g, float x1, float x2, float cy, float s,
                                       float progress, bool isActive, bool isUrgent, double timeMs,
                                       float modeBlend = 0.0f) {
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
    COLORREF endCol = MixRGB(RGB(95, 165, 205), RGB(215, 168, 78), modeBlend);
    DrawDiamond(g, x1 - 3.5f * s, cy, 2.0f * s, 2.0f * s, ToGd(endCol, 0.59f));
    DrawDiamond(g, x2 + 3.5f * s, cy, 2.0f * s, 2.0f * s, ToGd(endCol, 0.59f));

    if (isActive && progress > 0.002f) {
        float p = ClampF(progress, 0.0f, 1.0f);
        float fw = w * p;
        if (fw < h) fw = h;

        COLORREF normStart = MixRGB(RGB(48, 145, 205),  RGB(196, 134, 42),  modeBlend);
        COLORREF normEnd   = MixRGB(RGB(175, 240, 255), RGB(255, 222, 132), modeBlend);
        COLORREF cStart = isUrgent ? RGB(205, 52, 48)  : normStart;
        COLORREF cEnd   = isUrgent ? RGB(255, 125, 105) : normEnd;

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

// =====================================================================
//  8. MOD SEÇİCİ (Uyku / Alarm — Pahlı Elf Kristal Rayı + Sheen & Ripple)
// =====================================================================
static inline void DrawModeSwitcher(Gdiplus::Graphics& g, float x, float y, float w, float h, float s,
                                    float modeBlend, float hoverSleep, float hoverAlarm,
                                    bool sleepRunning, bool alarmRunning, bool alarmRinging, double timeMs,
                                    const AnimButtonState* stSleep = NULL, const AnimButtonState* stAlarm = NULL,
                                    bool focusSleep = false, bool focusAlarm = false) {
    modeBlend = ClampF(modeBlend, 0.0f, 1.0f);
    float cut = 6.5f * s;
    Gdiplus::GraphicsPath rail;
    AddChamferPath(rail, x, y, w, h, cut);

    Gdiplus::SolidBrush railBg(Gdiplus::Color(200, 9, 16, 24));
    g.FillPath(&railBg, &rail);

    COLORREF railRimCol = MixRGB(RGB(68, 116, 152), RGB(165, 128, 58), modeBlend);
    Gdiplus::Pen railRim(ToGd(railRimCol, 0.78f), 1.0f * s);
    g.DrawPath(&railRim, &rail);

    // Sol ve sağ uçta minik elmas aksanları
    COLORREF accCol = MixRGB(RGB(135, 225, 255), RGB(255, 206, 110), modeBlend);
    DrawDiamond(g, x,     y + h * 0.5f, 2.1f * s, 2.1f * s, ToGd(accCol, 0.78f));
    DrawDiamond(g, x + w, y + h * 0.5f, 2.1f * s, 2.1f * s, ToGd(accCol, 0.78f));

    // Kayan aktif pahlı kristal seçim tableti (spring-glide)
    float pad = 2.0f * s;
    float segW = (w - pad * 2.0f) * 0.5f;
    float segH = h - pad * 2.0f;
    float kx = x + pad + segW * modeBlend;
    float ky = y + pad;
    float kCut = 5.0f * s;

    Gdiplus::GraphicsPath knob;
    AddChamferPath(knob, kx, ky, segW, segH, kCut);

    COLORREF kGlow = MixRGB(RGB(95, 210, 255),  RGB(255, 198, 92),  modeBlend);
    COLORREF kTop  = MixRGB(RGB(36, 98, 138),   RGB(132, 90, 28),   modeBlend);
    COLORREF kBot  = MixRGB(RGB(16, 50, 76),    RGB(72, 46, 14),    modeBlend);
    COLORREF kRim  = MixRGB(RGB(165, 236, 255), RGB(255, 222, 138), modeBlend);

    Gdiplus::Pen gPen(ToGd(kGlow, 0.32f), 3.4f * s);
    gPen.SetLineJoin(Gdiplus::LineJoinRound);
    g.DrawPath(&gPen, &knob);

    Gdiplus::LinearGradientBrush kBr(
        Gdiplus::PointF(kx, ky), Gdiplus::PointF(kx, ky + segH),
        ToGd(kTop, 0.88f), ToGd(kBot, 0.92f)
    );
    g.FillPath(&kBr, &knob);

    Gdiplus::Pen rimP(ToGd(kRim, 0.94f), 1.15f * s);
    g.DrawPath(&rimP, &knob);

    // Pasif tarafta yumuşak pahlı hover parlaklığı + her iki sekme için Sheen & Ripple FX
    {
        Gdiplus::GraphicsPath sp, ap;
        AddChamferPath(sp, x + pad,        ky, segW, segH, kCut);
        AddChamferPath(ap, x + pad + segW, ky, segW, segH, kCut);

        if (hoverSleep > 0.02f && modeBlend > 0.5f) {
            Gdiplus::SolidBrush hbr(Gdiplus::Color(ClampB(52.0f * hoverSleep), 120, 215, 255));
            g.FillPath(&hbr, &sp);
            Gdiplus::Pen hrim(Gdiplus::Color(ClampB(155.0f * hoverSleep), 145, 228, 255), 0.9f * s);
            g.DrawPath(&hrim, &sp);
        }
        if (hoverAlarm > 0.02f && modeBlend < 0.5f) {
            Gdiplus::SolidBrush hbr(Gdiplus::Color(ClampB(52.0f * hoverAlarm), 255, 200, 105));
            g.FillPath(&hbr, &ap);
            Gdiplus::Pen hrim(Gdiplus::Color(ClampB(155.0f * hoverAlarm), 255, 212, 122), 0.9f * s);
            g.DrawPath(&hrim, &ap);
        }
        if (stSleep) DrawButtonFXInsideClip(g, sp, x + pad, ky, segW, segH, s, *stSleep, RGB(135, 225, 255), 0.95f);
        if (stAlarm) DrawButtonFXInsideClip(g, ap, x + pad + segW, ky, segW, segH, s, *stAlarm, RGB(255, 206, 110), 0.95f);

        if (focusSleep) {
            Gdiplus::Pen fp(ToGd(RGB(135, 225, 255), 0.72f), 1.0f * s);
            fp.SetDashStyle(Gdiplus::DashStyleDot);
            g.DrawPath(&fp, &sp);
        }
        if (focusAlarm) {
            Gdiplus::Pen fp(ToGd(RGB(255, 206, 110), 0.72f), 1.0f * s);
            fp.SetDashStyle(Gdiplus::DashStyleDot);
            g.DrawPath(&fp, &ap);
        }
    }

    // Sol ikon: Hilal Ay (Uyku)
    {
        float icx = x + pad + 13.0f * s;
        float icy = y + h * 0.5f;
        float r = 4.2f * s;
        COLORREF mc = MixRGB(RGB(220, 248, 255), RGB(115, 148, 175), modeBlend);
        Gdiplus::GraphicsPath moon;
        moon.AddArc(icx - r, icy - r, r * 2.0f, r * 2.0f, 35.0f, 290.0f);
        Gdiplus::Pen mp(ToGd(mc, 0.95f), 1.45f * s);
        mp.SetStartCap(Gdiplus::LineCapRound); mp.SetEndCap(Gdiplus::LineCapRound);
        g.DrawPath(&mp, &moon);
    }

    // Sağ ikon: Zarif Elf Çanı (Alarm)
    {
        float icx = x + pad + segW + 13.0f * s;
        float icy = y + h * 0.5f;
        float r = 3.8f * s;
        float ringShake = alarmRinging ? (float)sin(timeMs * 0.042) * 1.4f * s : 0.0f;
        COLORREF bc = alarmRinging
            ? RGB(255, 232, 150)
            : MixRGB(RGB(125, 148, 168), RGB(255, 230, 158), modeBlend);
        Gdiplus::Pen bp(ToGd(bc, 0.95f), 1.3f * s);
        bp.SetStartCap(Gdiplus::LineCapRound); bp.SetEndCap(Gdiplus::LineCapRound);
        g.DrawArc(&bp, icx - r + ringShake * 0.4f, icy - r - 0.6f * s, r * 2.0f, r * 2.0f, 180.0f, 180.0f);
        g.DrawLine(&bp, icx - r + ringShake * 0.4f, icy - 0.6f * s, icx - r - 1.1f * s + ringShake, icy + 2.4f * s);
        g.DrawLine(&bp, icx + r + ringShake * 0.4f, icy - 0.6f * s, icx + r + 1.1f * s + ringShake, icy + 2.4f * s);
        g.DrawLine(&bp, icx - r - 1.3f * s + ringShake, icy + 2.4f * s, icx + r + 1.3f * s + ringShake, icy + 2.4f * s);
        Gdiplus::SolidBrush clapper(ToGd(bc, 0.95f));
        g.FillEllipse(&clapper, icx - 1.1f * s + ringShake * 0.8f, icy + 2.6f * s, 2.2f * s, 2.2f * s);
    }

    // Arka planda çalışan diğer mod için minik parlayan nokta göstergesi
    float dotPulse = 0.65f + 0.35f * (float)sin(timeMs * 0.006);
    if (sleepRunning) {
        float dx = x + pad + segW - 7.5f * s;
        float dy = y + h * 0.5f;
        Gdiplus::SolidBrush dbr(ToGd(RGB(135, 232, 255), dotPulse));
        g.FillEllipse(&dbr, dx - 2.1f * s, dy - 2.1f * s, 4.2f * s, 4.2f * s);
    }
    if (alarmRunning || alarmRinging) {
        float dx = x + w - pad - 7.5f * s;
        float dy = y + h * 0.5f;
        COLORREF dc = alarmRinging ? RGB(255, 110, 88) : RGB(255, 208, 108);
        Gdiplus::SolidBrush dbr(ToGd(dc, alarmRinging ? 1.0f : dotPulse));
        g.FillEllipse(&dbr, dx - 2.1f * s, dy - 2.1f * s, 4.2f * s, 4.2f * s);
    }
}

// =====================================================================
//  9. ALARM ÇALARKEN BÖLÜNMÜŞ ELF KALKANI BUTONLARI (Sustur | +5 dk)
// =====================================================================
static inline void DrawRingingButton(Gdiplus::Graphics& g, float x, float y, float w, float h, float s,
                                     const AnimButtonState& st, bool isDismiss, bool isFocused, double timeMs) {
    float scale = 1.0f + st.hover * 0.02f - st.press * 0.035f;
    float yShift = st.press * 1.2f * s - st.hover * 0.5f * s;
    float nw = w * scale, nh = h * scale;
    float nx = x + (w - nw) * 0.5f, ny = y + (h - nh) * 0.5f + yShift;
    float cut = 10.5f * s;

    float ringPulse = 0.55f + 0.45f * (float)sin(timeMs * 0.009);
    COLORREF accent = isDismiss ? RGB(255, 102, 84) : RGB(255, 206, 110);
    COLORREF topC   = isDismiss
        ? MixRGB(RGB(56, 20, 22), RGB(84, 30, 30), st.hover)
        : MixRGB(RGB(44, 34, 16), RGB(70, 54, 24), st.hover);
    COLORREF botC   = isDismiss
        ? MixRGB(RGB(26, 11, 14), RGB(44, 18, 20), st.hover)
        : MixRGB(RGB(22, 16, 10), RGB(40, 30, 14), st.hover);

    Gdiplus::GraphicsPath p;
    AddElvenCrestPath(p, nx, ny, nw, nh, cut);

    // Dış nabız halesi
    Gdiplus::Pen aura(ToGd(accent, (isDismiss ? (0.30f + 0.36f * ringPulse) : 0.25f) + 0.28f * st.hover), 5.2f * s);
    aura.SetLineJoin(Gdiplus::LineJoinRound);
    g.DrawPath(&aura, &p);

    // 3-duraklı üst cam parlama dolgusu (v1.1.0 Ana Aksiyon Butonu ile birebir dil)
    {
        Gdiplus::LinearGradientBrush bg(
            Gdiplus::PointF(nx, ny), Gdiplus::PointF(nx, ny + nh),
            ToGd(topC, 0.92f), ToGd(botC, 0.95f)
        );
        COLORREF glazeTop = MixRGB(topC, RGB(255, 244, 224), 0.16f + 0.12f * st.hover);
        Gdiplus::Color stops[3] = { ToGd(glazeTop, 0.92f), ToGd(topC, 0.92f), ToGd(botC, 0.96f) };
        Gdiplus::REAL pos[3] = { 0.0f, 0.36f, 1.0f };
        bg.SetInterpolationColors(stops, pos, 3);
        g.FillPath(&bg, &p);
    }

    // İnce iç pahlı Elf çerçevesi
    {
        Gdiplus::GraphicsPath ip;
        AddElvenCrestPath(ip, nx + 2.2f * s, ny + 2.2f * s, nw - 4.4f * s, nh - 4.4f * s, cut * 0.82f);
        Gdiplus::Pen ipen(ToGd(accent, 0.24f + 0.28f * st.hover), 0.9f * s);
        g.DrawPath(&ipen, &ip);
    }

    DrawButtonFXInsideClip(g, p, nx, ny, nw, nh, s, st, accent, 1.0f);

    Gdiplus::Pen rim(ToGd(accent, 0.88f + 0.12f * st.hover), (1.35f + 0.4f * st.hover) * s);
    rim.SetLineJoin(Gdiplus::LineJoinRound);
    g.DrawPath(&rim, &p);

    // Sol ve sağ uç elmas mücevherleri
    float dr = (2.3f + 0.6f * st.hover) * s;
    Gdiplus::Color dFill = Gdiplus::Color(ClampB(195.0f + 60.0f * st.hover), 255, 242, 220);
    Gdiplus::Color dRim  = ToGd(accent, 0.95f);
    DrawDiamond(g, nx + 0.5f * s,      ny + nh * 0.5f, dr, dr, dFill, &dRim, 0.95f * s);
    DrawDiamond(g, nx + nw - 0.5f * s, ny + nh * 0.5f, dr, dr, dFill, &dRim, 0.95f * s);

    if (isFocused) {
        Gdiplus::GraphicsPath fp;
        AddElvenCrestPath(fp, nx - 2.5f * s, ny - 2.5f * s, nw + 5.0f * s, nh + 5.0f * s, cut + 1.0f * s);
        Gdiplus::Pen fPen(ToGd(accent, 0.68f), 1.0f * s);
        fPen.SetDashStyle(Gdiplus::DashStyleDot);
        g.DrawPath(&fPen, &fp);
    }
}

// =====================================================================
//  10. ÇOKLU PAHLI KRİSTAL SEKME / MOD RAYI (Ayarlar Sekmeleri, Yağmur, Tema)
// =====================================================================
static inline void DrawSegmentedBar(Gdiplus::Graphics& g, float x, float y, float w, float h, float s,
                                    int count, float activePosF, int hoverIdx, float alpha01,
                                    COLORREF accentCol = RGB(135, 225, 255),
                                    const AnimButtonState* segAnims = NULL, int focusedIdx = -1) {
    if (count < 2 || alpha01 <= 0.01f) return;
    float railCut = 6.5f * s;
    Gdiplus::GraphicsPath rail;
    AddChamferPath(rail, x, y, w, h, railCut);

    Gdiplus::SolidBrush rBg(Gdiplus::Color(ClampB(198.0f * alpha01), 9, 16, 24));
    g.FillPath(&rBg, &rail);
    Gdiplus::Pen rRim(Gdiplus::Color(ClampB(132.0f * alpha01), 68, 112, 148), 0.95f * s);
    g.DrawPath(&rRim, &rail);

    // İki uçta minik elmas süsü
    DrawDiamond(g, x,     y + h * 0.5f, 1.9f * s, 1.9f * s, ToGd(accentCol, 0.62f * alpha01));
    DrawDiamond(g, x + w, y + h * 0.5f, 1.9f * s, 1.9f * s, ToGd(accentCol, 0.62f * alpha01));

    float pad = 2.0f * s;
    float segW = (w - pad * 2.0f) / (float)count;
    float segH = h - pad * 2.0f;
    float segCut = 5.0f * s;

    // Pasif segmentlerin hover parlaklığı
    int activeIdx = (int)(activePosF + 0.5f);
    if (hoverIdx >= 0 && hoverIdx < count && hoverIdx != activeIdx) {
        float hx = x + pad + hoverIdx * segW;
        Gdiplus::GraphicsPath hp;
        AddChamferPath(hp, hx, y + pad, segW, segH, segCut);
        Gdiplus::SolidBrush hbr(ToGd(accentCol, 0.16f * alpha01));
        g.FillPath(&hbr, &hp);
        Gdiplus::Pen hrim(ToGd(accentCol, 0.45f * alpha01), 0.85f * s);
        g.DrawPath(&hrim, &hp);
    }

    // Kayan aktif pahlı kristal seçim tableti (spring-glide + dış bloom)
    float kx = x + pad + ClampF(activePosF, 0.0f, (float)(count - 1)) * segW;
    float ky = y + pad;
    Gdiplus::GraphicsPath knob;
    AddChamferPath(knob, kx, ky, segW, segH, segCut);

    Gdiplus::Pen glowP(ToGd(accentCol, 0.28f * alpha01), 3.2f * s);
    glowP.SetLineJoin(Gdiplus::LineJoinRound);
    g.DrawPath(&glowP, &knob);

    Gdiplus::LinearGradientBrush kBr(
        Gdiplus::PointF(kx, ky), Gdiplus::PointF(kx, ky + segH),
        ToGd(MixRGB(RGB(30, 82, 118), accentCol, 0.26f), 0.86f * alpha01),
        ToGd(MixRGB(RGB(14, 44, 68),  accentCol, 0.12f), 0.93f * alpha01)
    );
    g.FillPath(&kBr, &knob);
    Gdiplus::Pen kRim(ToGd(accentCol, 0.92f * alpha01), 1.1f * s);
    g.DrawPath(&kRim, &knob);

    // Her segment için hover sheen + click ripple + klavye odak halkası
    for (int i = 0; i < count; i++) {
        float sx = x + pad + i * segW;
        if (segAnims && (segAnims[i].sheen < 1.0f || segAnims[i].ripple < 1.0f)) {
            Gdiplus::GraphicsPath sp;
            AddChamferPath(sp, sx, ky, segW, segH, segCut);
            DrawButtonFXInsideClip(g, sp, sx, ky, segW, segH, s, segAnims[i], accentCol, alpha01);
        }
        if (focusedIdx == i) {
            Gdiplus::GraphicsPath fp;
            AddChamferPath(fp, sx, ky, segW, segH, segCut);
            Gdiplus::Pen fPen(ToGd(accentCol, 0.72f * alpha01), 1.0f * s);
            fPen.SetDashStyle(Gdiplus::DashStyleDot);
            g.DrawPath(&fPen, &fp);
        }
    }
}

// =====================================================================
//  11. SATIR İÇİ KRİSTAL ELMAS TUTAMAÇLI SES / KARARTMA KAYDIRICISI
// =====================================================================
static inline void DrawInlineVolumeSlider(Gdiplus::Graphics& g, float x1, float x2, float cy, float s,
                                          float normVal, bool enabled, float activeBlend01, float alpha01,
                                          COLORREF accentCol = RGB(135, 225, 255)) {
    if (alpha01 <= 0.01f) return;
    float w = x2 - x1;
    float h = 5.0f * s;
    float y = cy - h * 0.5f;
    float p = ClampF(normVal, 0.0f, 1.0f);
    float thumbX = x1 + w * p;
    float enF = enabled ? 1.0f : 0.38f;
    float act = ClampF(activeBlend01, 0.0f, 1.0f);

    Gdiplus::GraphicsPath tr;
    AddPillPath(tr, x1, y, w, h, h * 0.5f);
    Gdiplus::SolidBrush bg(Gdiplus::Color(ClampB(195.0f * alpha01), 8, 15, 23));
    g.FillPath(&bg, &tr);
    Gdiplus::Pen rim(Gdiplus::Color(ClampB(125.0f * alpha01 * enF), 68, 112, 146), 0.85f * s);
    g.DrawPath(&rim, &tr);

    float fw = w * p;
    if (fw > 1.5f * s) {
        Gdiplus::GraphicsPath fp;
        AddPillPath(fp, x1, y, fw < h ? h : fw, h, h * 0.5f);
        COLORREF cLo = MixRGB(RGB(26, 62, 88), accentCol, 0.45f);
        Gdiplus::LinearGradientBrush fb(
            Gdiplus::PointF(x1, cy), Gdiplus::PointF(x2, cy),
            ToGd(cLo, 0.85f * alpha01 * enF),
            ToGd(accentCol, 0.96f * alpha01 * enF)
        );
        g.FillPath(&fb, &fp);
    }

    // v1.1.0 Opacity Slider ile aynı kristal tutamaç: dış aura + koyu gövde + parlak halka + elmas çekirdek
    float r = (4.8f + 1.4f * act) * s;
    if (act > 0.02f && enabled) {
        float auraR = r + 3.6f * s * act;
        Gdiplus::SolidBrush auraBr(ToGd(accentCol, 0.32f * act * alpha01));
        g.FillEllipse(&auraBr, thumbX - auraR, cy - auraR, auraR * 2.0f, auraR * 2.0f);
    }

    Gdiplus::SolidBrush thFill(ToGd(enabled ? RGB(20, 42, 60) : RGB(18, 28, 38), 0.96f * alpha01));
    g.FillEllipse(&thFill, thumbX - r, cy - r, r * 2.0f, r * 2.0f);

    Gdiplus::Pen thRim(ToGd(enabled ? accentCol : RGB(115, 142, 165), 0.95f * alpha01), (1.35f + 0.35f * act) * s);
    g.DrawEllipse(&thRim, thumbX - r, cy - r, r * 2.0f, r * 2.0f);

    float coreR = (2.0f + 0.5f * act) * s;
    DrawDiamond(g, thumbX, cy, coreR, coreR,
                ToGd(enabled ? RGB(238, 252, 255) : RGB(130, 155, 175), 0.96f * alpha01));
}

// =====================================================================
//  12. TAM EKRAN SIĞINAK DOCK BUTONU (Pahlı Elf Kristali + Sheen & Ripple)
// =====================================================================
static inline void DrawDockCrystalButton(Gdiplus::Graphics& g, float x, float y, float w, float h, float s,
                                         const AnimButtonState& st, bool active, COLORREF accentCol,
                                         float alpha01, bool isCrest = false) {
    if (alpha01 <= 0.01f) return;
    float scale = 1.0f + st.hover * 0.028f - st.press * 0.042f;
    float yShift = st.press * 1.1f * s - st.hover * 0.5f * s;
    float nw = w * scale, nh = h * scale;
    float nx = x + (w - nw) * 0.5f, ny = y + (h - nh) * 0.5f + yShift;
    float cut = (isCrest ? 8.0f : 6.5f) * s;

    Gdiplus::GraphicsPath bp;
    if (isCrest) AddElvenCrestPath(bp, nx, ny, nw, nh, cut);
    else         AddChamferPath(bp, nx, ny, nw, nh, cut);

    if (active || st.hover > 0.02f) {
        float auraA = (active ? 0.22f : 0.0f) + 0.30f * st.hover;
        Gdiplus::Pen aura(ToGd(accentCol, auraA * alpha01), 3.8f * s);
        aura.SetLineJoin(Gdiplus::LineJoinRound);
        g.DrawPath(&aura, &bp);
    }

    COLORREF topC = active
        ? MixRGB(RGB(22, 52, 76), accentCol, 0.24f + 0.16f * st.hover)
        : MixRGB(RGB(14, 26, 38), accentCol, 0.18f * st.hover);
    COLORREF botC = active
        ? MixRGB(RGB(11, 28, 44), accentCol, 0.12f + 0.08f * st.hover)
        : MixRGB(RGB(9, 16, 25),  accentCol, 0.08f * st.hover);
    COLORREF glaze = MixRGB(topC, RGB(230, 250, 255), 0.14f + 0.12f * st.hover);

    Gdiplus::LinearGradientBrush fbr(
        Gdiplus::PointF(nx, ny), Gdiplus::PointF(nx, ny + nh),
        ToGd(glaze, 0.90f * alpha01), ToGd(botC, 0.94f * alpha01)
    );
    Gdiplus::Color stops[3] = { ToGd(glaze, 0.90f * alpha01), ToGd(topC, 0.90f * alpha01), ToGd(botC, 0.95f * alpha01) };
    Gdiplus::REAL pos[3] = { 0.0f, 0.36f, 1.0f };
    fbr.SetInterpolationColors(stops, pos, 3);
    g.FillPath(&fbr, &bp);

    DrawButtonFXInsideClip(g, bp, nx, ny, nw, nh, s, st, accentCol, alpha01);

    COLORREF rimCol = (active || st.hover > 0.05f)
        ? MixRGB(RGB(90, 140, 175), accentCol, active ? (0.80f + 0.20f * st.hover) : st.hover)
        : RGB(72, 110, 142);
    Gdiplus::Pen bpen(ToGd(rimCol, (active ? 0.94f : (0.62f + 0.32f * st.hover)) * alpha01), (1.05f + 0.35f * st.hover) * s);
    bpen.SetLineJoin(Gdiplus::LineJoinRound);
    g.DrawPath(&bpen, &bp);

    if (active || isCrest) {
        float dr = (1.8f + 0.5f * st.hover) * s;
        Gdiplus::Color dFill = ToGd(MixRGB(accentCol, RGB(240, 252, 255), 0.45f), 0.88f * alpha01);
        DrawDiamond(g, nx + 0.5f * s,      ny + nh * 0.5f, dr, dr, dFill);
        DrawDiamond(g, nx + nw - 0.5f * s, ny + nh * 0.5f, dr, dr, dFill);
    }
}

} // namespace MoriaUI
