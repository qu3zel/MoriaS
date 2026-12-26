// particles.h - M.O.R.I.A. Durin Tema Partikül Sistemi (Native Hz / dt tabanlı)
// 1. Ithildin Ay Işığı Tozları (yavaşça yükselen gümüş-camgöbeği zerrecikler)
// 2. 4-Uçlu Elf Yıldız Parıltıları (kemer ve ağaç çevresinde yanıp sönen kıvılcımlar)
// 3. Şömine Korları (şömine sesi aktifken alttan yükselen sıcak altın-kehribar kıvılcımlar)
// 4. Gece Yağmur Çizgileri (tam ekran dış karanlık taş kenarlarında yağmur moduna duyarlı parıltılar)
#pragma once

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <math.h>
#include <stdint.h>

namespace MoriaParticles {

enum ParticleKind {
    PK_ITHILDIN  = 0,
    PK_STARGLINT = 1,
    PK_EMBER     = 2
};

struct Particle {
    float x = 0, y = 0;         // Normalize [0..1] konum (pencere boyutundan bağımsız)
    float vx = 0, vy = 0;       // Normalize hız / sn
    float size = 2.0f;          // Taban yarıçap
    float phase = 0.0f;         // Salınım & titreşim fazı
    float freq = 1.8f;          // Titreşim hızı
    float life = 0.0f;          // 0..1 yaşam döngüsü
    float lifeSpeed = 0.12f;    // Yaşam hızı (1/süre)
    float baseAlpha = 0.55f;
    uint8_t kind = PK_ITHILDIN;
};

struct RainStreak {
    float x = 0, y = 0;
    float speed = 0.85f;
    float len = 0.035f;
    float alpha = 0.14f;
    bool leftSide = true;
};

class System {
public:
    static const int MAX_PARTICLES = 128;
    static const int MAX_RAIN = 48;

    void Init(int moteCount, int glintCount, int emberCount, int rainCount, uint32_t seed = 0xD041417u) {
        m_seed = seed ? seed : 0x13579BDFu;
        m_moteCount  = Clamp(moteCount, 0, 80);
        m_glintCount = Clamp(glintCount, 0, 24);
        m_emberCount = Clamp(emberCount, 0, 24);
        m_total      = m_moteCount + m_glintCount + m_emberCount;
        if (m_total > MAX_PARTICLES) m_total = MAX_PARTICLES;
        m_rainCount  = Clamp(rainCount, 0, MAX_RAIN);

        for (int i = 0; i < m_total; i++) {
            uint8_t k = PK_ITHILDIN;
            if (i >= m_moteCount + m_glintCount) k = PK_EMBER;
            else if (i >= m_moteCount) k = PK_STARGLINT;
            Respawn(m_p[i], k, true);
        }
        for (int i = 0; i < m_rainCount; i++) {
            RespawnRain(m_r[i], true);
        }
        m_initialized = true;
    }

    void Update(float dt, float emberIntensity, float rainIntensity, int rainMode) {
        if (!m_initialized) return;
        if (dt > 0.05f) dt = 0.05f;
        if (dt < 0.0002f) dt = 0.0002f;

        for (int i = 0; i < m_total; i++) {
            Particle& p = m_p[i];
            if (p.kind == PK_EMBER && emberIntensity <= 0.01f) continue;

            p.life += p.lifeSpeed * dt;
            p.phase += p.freq * dt;

            if (p.kind == PK_ITHILDIN) {
                p.x += (p.vx + sinf(p.phase) * 0.011f) * dt;
                p.y += p.vy * dt;
            } else if (p.kind == PK_STARGLINT) {
                p.y += p.vy * dt;
            } else {
                // Şömine koru: türbülanslı yukarı kıvrım
                p.x += (p.vx + sinf(p.phase * 1.9f) * 0.026f) * dt;
                p.y += p.vy * (0.75f + 0.45f * emberIntensity) * dt;
            }

            if (p.life >= 1.0f || p.y < -0.04f || p.y > 1.06f || p.x < -0.05f || p.x > 1.05f) {
                Respawn(p, p.kind, false);
            }
        }

        if (m_rainCount > 0 && rainIntensity > 0.01f) {
            float speedMul = (rainMode == 2) ? 1.55f : ((rainMode == 1) ? 0.85f : 1.05f);
            float driftX   = (rainMode == 2) ? -0.22f : -0.07f;
            for (int i = 0; i < m_rainCount; i++) {
                RainStreak& r = m_r[i];
                r.y += r.speed * speedMul * dt;
                r.x += driftX * r.speed * dt;
                if (r.y > 1.08f || r.x < -0.05f || r.x > 1.05f) {
                    RespawnRain(r, false);
                }
            }
        }
    }

    // GDI+ ile hızlı, yumuşak anti-aliased çizim
    // modeBlend: 0 = Uyku Camgöbeği (Telperion), 1 = Alarm Altını (Laurelin)
    void Render(Gdiplus::Graphics& g, float w, float h, float s,
                float globalAlpha, float modeBlend,
                float emberIntensity, float rainIntensity, int rainMode) const {
        if (!m_initialized || globalAlpha <= 0.01f) return;
        if (modeBlend < 0.0f) modeBlend = 0.0f;
        if (modeBlend > 1.0f) modeBlend = 1.0f;

        Gdiplus::SolidBrush brush(Gdiplus::Color(0, 255, 255, 255));
        Gdiplus::Pen pen(Gdiplus::Color(0, 255, 255, 255), 1.0f * s);

        // 1. Dış Kenar Ay Işığı Yağmur Çizgileri (sadece tam ekranda m_rainCount > 0 iken)
        if (m_rainCount > 0 && rainIntensity > 0.02f) {
            int activeRain = (rainMode == 2) ? m_rainCount : ((rainMode == 1) ? (m_rainCount / 2) : (m_rainCount * 2 / 3));
            float skewX = (rainMode == 2) ? -14.0f * s : -4.5f * s;
            float rAlphaMul = rainIntensity * globalAlpha * ((rainMode == 2) ? 1.25f : 0.90f);
            for (int i = 0; i < activeRain; i++) {
                const RainStreak& r = m_r[i];
                BYTE a = ClampB(r.alpha * 255.0f * rAlphaMul);
                if (a < 4) continue;
                float x0 = r.x * w;
                float y0 = r.y * h;
                float dy = r.len * h;
                pen.SetColor(Gdiplus::Color(a, 165, 222, 250));
                g.DrawLine(&pen, x0, y0, x0 + skewX, y0 + dy);
            }
        }

        // 2. Durin Partikülleri (Ithildin Tozları + 4-Uçlu Parıltılar + Şömine Korları)
        const BYTE rI = ClampB(148.0f + (255.0f - 148.0f) * modeBlend);
        const BYTE gI = ClampB(230.0f + (212.0f - 230.0f) * modeBlend);
        const BYTE bI = ClampB(255.0f + (125.0f - 255.0f) * modeBlend);

        for (int i = 0; i < m_total; i++) {
            const Particle& p = m_p[i];
            if (p.kind == PK_EMBER && emberIntensity <= 0.02f) continue;

            // Yumuşak doğum/ölüm zarfı (sin(pi * life)) + titreşim
            float env = sinf(p.life * 3.14159265f);
            if (env <= 0.01f) continue;
            float tw = 0.62f + 0.38f * sinf(p.phase * 1.7f);
            float alpha = p.baseAlpha * env * tw * globalAlpha;

            float px = p.x * w;
            float py = p.y * h;
            float rad = p.size * s;

            if (p.kind == PK_ITHILDIN) {
                BYTE aHalo = ClampB(alpha * 78.0f);
                BYTE aCore = ClampB(alpha * 225.0f);
                if (aCore < 4) continue;
                float hr = rad * 2.5f;
                brush.SetColor(Gdiplus::Color(aHalo, rI, gI, bI));
                g.FillEllipse(&brush, px - hr, py - hr, hr * 2.0f, hr * 2.0f);
                brush.SetColor(Gdiplus::Color(aCore, 236, 250, 255));
                g.FillEllipse(&brush, px - rad, py - rad, rad * 2.0f, rad * 2.0f);
            } else if (p.kind == PK_STARGLINT) {
                float arm = rad * (1.8f + 1.4f * tw);
                BYTE aArm = ClampB(alpha * 205.0f);
                if (aArm < 5) continue;
                pen.SetColor(Gdiplus::Color(aArm, rI, gI, bI));
                g.DrawLine(&pen, px - arm, py, px + arm, py);
                g.DrawLine(&pen, px, py - arm, px, py + arm);
                brush.SetColor(Gdiplus::Color(ClampB(alpha * 245.0f), 245, 253, 255));
                g.FillEllipse(&brush, px - rad * 0.65f, py - rad * 0.65f, rad * 1.3f, rad * 1.3f);
            } else {
                // Şömine Koru: sıcak kehribar/altın-turuncu kıvılcım
                float ea = alpha * emberIntensity;
                BYTE aHalo = ClampB(ea * 95.0f);
                BYTE aCore = ClampB(ea * 235.0f);
                if (aCore < 5) continue;
                float hr = rad * 2.4f;
                brush.SetColor(Gdiplus::Color(aHalo, 255, 118, 36));
                g.FillEllipse(&brush, px - hr, py - hr, hr * 2.0f, hr * 2.0f);
                brush.SetColor(Gdiplus::Color(aCore, 255, 224, 142));
                g.FillEllipse(&brush, px - rad, py - rad, rad * 2.0f, rad * 2.0f);
            }
        }
    }

private:
    static inline int Clamp(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
    static inline BYTE ClampB(float v) { return v <= 0.0f ? 0 : (v >= 255.0f ? 255 : (BYTE)(v + 0.5f)); }

    inline float Rand01() {
        uint32_t x = m_seed;
        x ^= x << 13; x ^= x >> 17; x ^= x << 5;
        m_seed = x;
        return (x & 0x00FFFFFFu) * (1.0f / 16777216.0f);
    }
    inline float RandRange(float lo, float hi) { return lo + (hi - lo) * Rand01(); }

    void Respawn(Particle& p, uint8_t kind, bool initialSpread) {
        p.kind = kind;
        p.phase = RandRange(0.0f, 6.28318f);
        p.life = initialSpread ? RandRange(0.0f, 0.95f) : 0.0f;

        if (kind == PK_ITHILDIN) {
            p.x = RandRange(0.06f, 0.94f);
            p.y = initialSpread ? RandRange(0.05f, 0.96f) : RandRange(0.68f, 1.02f);
            p.vx = RandRange(-0.008f, 0.008f);
            p.vy = -RandRange(0.016f, 0.044f);
            p.size = RandRange(1.0f, 2.3f);
            p.freq = RandRange(1.1f, 2.4f);
            p.lifeSpeed = RandRange(0.08f, 0.16f);
            p.baseAlpha = RandRange(0.32f, 0.68f);
        } else if (kind == PK_STARGLINT) {
            // Daha çok üst kemer ve kenar ağaçların çevresinde parıltı
            p.x = RandRange(0.08f, 0.92f);
            p.y = RandRange(0.06f, 0.72f);
            p.vx = 0.0f;
            p.vy = -RandRange(0.003f, 0.010f);
            p.size = RandRange(1.4f, 2.6f);
            p.freq = RandRange(2.0f, 3.8f);
            p.lifeSpeed = RandRange(0.18f, 0.34f);
            p.baseAlpha = RandRange(0.36f, 0.78f);
        } else {
            // Şömine koru: alt ocak bölgesinden yukarı süzülür
            p.x = RandRange(0.14f, 0.86f);
            p.y = initialSpread ? RandRange(0.45f, 0.98f) : RandRange(0.92f, 1.02f);
            p.vx = RandRange(-0.012f, 0.012f);
            p.vy = -RandRange(0.045f, 0.105f);
            p.size = RandRange(1.0f, 2.1f);
            p.freq = RandRange(1.8f, 3.4f);
            p.lifeSpeed = RandRange(0.18f, 0.35f);
            p.baseAlpha = RandRange(0.48f, 0.88f);
        }
    }

    void RespawnRain(RainStreak& r, bool initialSpread) {
        r.leftSide = (Rand01() < 0.5f);
        // Tam ekranda orta kapıyı kapatmadan dış karanlık kenarlarda zarif yağmur parıltıları
        r.x = r.leftSide ? RandRange(0.01f, 0.30f) : RandRange(0.70f, 0.99f);
        r.y = initialSpread ? RandRange(0.0f, 1.0f) : RandRange(-0.10f, -0.01f);
        r.speed = RandRange(0.65f, 1.15f);
        r.len = RandRange(0.024f, 0.052f);
        r.alpha = RandRange(0.06f, 0.16f);
    }

    Particle m_p[MAX_PARTICLES];
    RainStreak m_r[MAX_RAIN];
    int m_moteCount = 0, m_glintCount = 0, m_emberCount = 0, m_total = 0, m_rainCount = 0;
    uint32_t m_seed = 0xD041417u;
    bool m_initialized = false;
};

} // namespace MoriaParticles
