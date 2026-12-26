// audio_engine.h - M.O.R.I.A. Gerçek Zamanlı Prosedürel Akustik DSP Motoru
// 44.1 kHz 16-bit Stereo PCM (WinMM waveOut — sıfır harici bağımlılık, Windows 7-11 uyumlu)
// - Şömine (Fireplace): fireplace_synth.h içinde, sıfırdan yeniden yazılıyor (katmanlı iskelet)
// - Yağmur (Rain) 3 Mod:
//     0 (Varsayılan): Araç İçi Yağmur (granüler Poisson tavan/cam mikro-tıpırtı yatağı + 4 bölgeli
//       akışkan-yapı darbeli damlalar [keçe sönümlü çelik tavan, PVB lamine ön cam, temperli yan camlar,
//       kaput/gövde] + 2.4m³ döşemeli sedan kabin izolasyonu ve erken yansımaları — sıfır saf sinüs çınlaması)
//     1: Hafif Yağmur (açık hava yaprak tıpırtısı + doğal seyrek Minnaert su kabarcığı damlaları)
//     2: Fırtına ve Sağanak (stereo rüzgar salınımlı sağanak perdesi + yoğun su çarpmaları + uzak kanyon gök gürültüsü)
// - Alarm Melodisi: Harmonik Mithril Çan / Elf Arpi (4 sn yumuşak uyanış rampası)
#pragma once

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#include <windows.h>
#include <mmsystem.h>
#include <math.h>
#include <stdint.h>
#include <string.h>
#include <atomic>

namespace MoriaAudio {

enum RainMode {
    RAIN_CAR   = 0,  // Varsayılan: Araç içi (tavan + ön/yan camlara vuran yağmur)
    RAIN_LIGHT = 1,  // Hafif yağmur (yapraklar + Minnaert su birikintisi damlaları)
    RAIN_STORM = 2   // Fırtına ve sağanak (rüzgar + uzak gök gürültüsü)
};

enum AlarmMelody {
    MELODY_MITHRIL_BELL = 0, // Varsayılan: Kristal Mithril Çanı (D Dorian)
    MELODY_ELVEN_HARP   = 1, // Elf Arpı (sıcak arpejli tel harmonikleri)
    MELODY_KHAZAD_HORN  = 2  // Khazad-dûm Borusu (derin, yankılı dağ borusu beşlileri)
};

static const int SAMPLE_RATE = 44100;
static const int NUM_BUFFERS = 3;
static const int FRAMES_PER_BUF = 2048; // ~46.4 ms: sıfır kesinti + düşük gecikme
static const float PI_F = 3.14159265359f;
static const float TWO_PI = 6.28318530718f;
static const float HALF_PI = 1.57079632679f;

// =====================================================================
//  TEMEL DSP PRİMİTİFLERİ
// =====================================================================
struct Rng {
    uint32_t s;
    explicit Rng(uint32_t seed = 0x9E3779B9u) : s(seed ? seed : 0x12345678u) {}
    inline uint32_t NextU32() {
        uint32_t x = s;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        s = x;
        return x;
    }
    inline float Uni01() { return (NextU32() & 0x00FFFFFFu) * (1.0f / 16777216.0f); }
    inline float White() { return Uni01() * 2.0f - 1.0f; }
    inline float Range(float lo, float hi) { return lo + (hi - lo) * Uni01(); }
};

// Paul Kellet'in yüksek doğruluklu -3 dB/oktav pembe gürültü filtresi
struct PinkNoise {
    float b0 = 0, b1 = 0, b2 = 0, b3 = 0, b4 = 0, b5 = 0, b6 = 0;
    inline float Next(Rng& r) {
        float w = r.White();
        b0 = 0.99886f * b0 + w * 0.0555179f;
        b1 = 0.99332f * b1 + w * 0.0750759f;
        b2 = 0.96900f * b2 + w * 0.1538520f;
        b3 = 0.86650f * b3 + w * 0.3104856f;
        b4 = 0.55000f * b4 + w * 0.5329522f;
        b5 = -0.7616f * b5 - w * 0.0168980f;
        float out = (b0 + b1 + b2 + b3 + b4 + b5 + b6 + w * 0.5362f) * 0.11f;
        b6 = w * 0.115926f;
        return out;
    }
};

// Sıfır Gecikme Geri-Beslemeli Trapezoidal SVF (Andy Simper / Cytomic)
// Kesim frekansı modülasyonunda %100 kararlı ve sıfır katsayı-sıçrama tıkırtılı!
struct Svf {
    float ic1eq = 0.0f, ic2eq = 0.0f;
    float g = 0.1f, k = 1.0f, a1 = 0.5f, a2 = 0.05f, a3 = 0.005f;

    void Reset() { ic1eq = 0.0f; ic2eq = 0.0f; }

    void Set(float fc, float Q) {
        if (fc < 16.0f) fc = 16.0f;
        if (fc > SAMPLE_RATE * 0.44f) fc = SAMPLE_RATE * 0.44f;
        if (Q < 0.5f) Q = 0.5f;
        g = tanf(PI_F * fc / (float)SAMPLE_RATE);
        k = 1.0f / Q;
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }

    inline void Process(float v0, float& lp, float& bpNorm, float& hp) {
        float v3 = v0 - ic2eq;
        float v1 = a1 * ic1eq + a2 * v3;
        float v2 = ic2eq + a2 * ic1eq + a3 * v3;
        ic1eq = 2.0f * v1 - ic1eq;
        ic2eq = 2.0f * v2 - ic2eq;
        if (fabsf(ic1eq) < 1e-20f) ic1eq = 0.0f;
        if (fabsf(ic2eq) < 1e-20f) ic2eq = 0.0f;
        lp = v2;
        bpNorm = k * v1; // fc'de tam 0 dB (birim kazanç) normalize bant-geçiren
        hp = v0 - bpNorm - v2;
    }

    inline float ProcessLP(float v0) {
        float lp, bp, hp;
        Process(v0, lp, bp, hp);
        return lp;
    }

    inline float ProcessBP(float v0) {
        float lp, bp, hp;
        Process(v0, lp, bp, hp);
        return bp;
    }

    inline float ProcessHP(float v0) {
        float lp, bp, hp;
        Process(v0, lp, bp, hp);
        return hp;
    }
};

// RBJ Audio EQ Cookbook Biquad Filtresi (sabit kabin/oda EQ şekillendirme için)
struct Biquad {
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    float z1 = 0, z2 = 0;

    void Reset() { z1 = 0; z2 = 0; }

    void SetLowPass(float fc, float Q) {
        if (fc < 15.0f) fc = 15.0f;
        if (fc > SAMPLE_RATE * 0.45f) fc = SAMPLE_RATE * 0.45f;
        float w0 = TWO_PI * fc / (float)SAMPLE_RATE;
        float cw = cosf(w0), sw = sinf(w0);
        float alpha = sw / (2.0f * Q);
        float a0 = 1.0f + alpha;
        b0 = ((1.0f - cw) * 0.5f) / a0;
        b1 = (1.0f - cw) / a0;
        b2 = b0;
        a1 = (-2.0f * cw) / a0;
        a2 = (1.0f - alpha) / a0;
    }

    void SetHighPass(float fc, float Q) {
        if (fc < 15.0f) fc = 15.0f;
        if (fc > SAMPLE_RATE * 0.45f) fc = SAMPLE_RATE * 0.45f;
        float w0 = TWO_PI * fc / (float)SAMPLE_RATE;
        float cw = cosf(w0), sw = sinf(w0);
        float alpha = sw / (2.0f * Q);
        float a0 = 1.0f + alpha;
        b0 = ((1.0f + cw) * 0.5f) / a0;
        b1 = -(1.0f + cw) / a0;
        b2 = b0;
        a1 = (-2.0f * cw) / a0;
        a2 = (1.0f - alpha) / a0;
    }

    void SetBandPass(float fc, float Q) {
        if (fc < 20.0f) fc = 20.0f;
        if (fc > SAMPLE_RATE * 0.45f) fc = SAMPLE_RATE * 0.45f;
        float w0 = TWO_PI * fc / (float)SAMPLE_RATE;
        float cw = cosf(w0), sw = sinf(w0);
        float alpha = sw / (2.0f * Q);
        float a0 = 1.0f + alpha;
        b0 = alpha / a0;
        b1 = 0.0f;
        b2 = -alpha / a0;
        a1 = (-2.0f * cw) / a0;
        a2 = (1.0f - alpha) / a0;
    }

    void SetPeaking(float fc, float Q, float gainDb) {
        if (fc < 20.0f) fc = 20.0f;
        if (fc > SAMPLE_RATE * 0.45f) fc = SAMPLE_RATE * 0.45f;
        float A = powf(10.0f, gainDb / 40.0f);
        float w0 = TWO_PI * fc / (float)SAMPLE_RATE;
        float cw = cosf(w0), sw = sinf(w0);
        float alpha = sw / (2.0f * Q);
        float a0 = 1.0f + alpha / A;
        b0 = (1.0f + alpha * A) / a0;
        b1 = (-2.0f * cw) / a0;
        b2 = (1.0f - alpha * A) / a0;
        a1 = (-2.0f * cw) / a0;
        a2 = (1.0f - alpha / A) / a0;
    }

    inline float Process(float x) {
        float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        if (fabsf(z1) < 1e-20f) z1 = 0.0f;
        if (fabsf(z2) < 1e-20f) z2 = 0.0f;
        return y;
    }
};

// Tek kutuplu hızlı alçak geçiren
struct OnePole {
    float y = 0.0f;
    void Reset() { y = 0.0f; }
    inline float Process(float x, float coeff) {
        y += coeff * (x - y);
        if (fabsf(y) < 1e-20f) y = 0.0f;
        return y;
    }
};

// Analitik Birim-Varyanslı (sigma = 1.0) 2-Kutuplu Yumuşak Ornstein-Uhlenbeck Türbülans Üreteci
// Keskin Brownian kırılmaları olmadan doğal akışkan/konveksiyon dalgalanması üretir.
struct SmoothOU {
    float y1 = 0.0f, y2 = 0.0f;
    float c = 0.001f, g1 = 0.01f;

    void Init(float fcHz) {
        y1 = 0.0f;
        y2 = 0.0f;
        if (fcHz < 0.02f) fcHz = 0.02f;
        if (fcHz > 200.0f) fcHz = 200.0f;
        c = 1.0f - expf(-TWO_PI * fcHz / (float)SAMPLE_RATE);
        // Var(White) = 1/3 => Var(y1) = g1^2 / (3 * c * (2 - c)) == 1
        g1 = sqrtf(3.0f * c * (2.0f - c));
    }

    inline float Next(Rng& r) {
        y1 += c * (-y1) + g1 * r.White();
        y2 += c * (y1 - y2);
        if (fabsf(y1) < 1e-20f) y1 = 0.0f;
        if (fabsf(y2) < 1e-20f) y2 = 0.0f;
        return y2 * 1.41421356f; // 2. kutup gürültü bant genişliği telafisi (sigma_out == 1.0)
    }
};

// Eşit güç stereo pan (pan in [-1, +1])
static inline void EqualPowerPan(float pan, float& gL, float& gR) {
    float t = (pan + 1.0f) * 0.5f;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    gL = cosf(t * HALF_PI);
    gR = sinf(t * HALF_PI);
}

// =====================================================================
//  1. ŞÖMİNE MOTORU — ayrı dosyada: fireplace_synth.h (sıfırdan yeniden yazım)
//     Motor arayüzü değişmedi: FireplaceSynth::Init() / ProcessSample(L, R)
// =====================================================================
} // namespace MoriaAudio (fireplace_synth.h için geçici kapanış)
#define MORIA_AUDIO_PRIMITIVES_READY 1
#include "fireplace_synth.h"
namespace MoriaAudio {

// =====================================================================
//  2. GERÇEKÇİ YAĞMUR MOTORU — 3 MOD
//     Mod 0 (Varsayılan): Araç İçi Yağmur (4 Bölgeli Fiziksel Kabin Akustiği)
//       - Granüler Poisson mikro-damla tıpırtı yatağı (sabit klima uğultusu yerine
//         saniyede yüzlerce küçük damlanın tavan ve ön cama çarpan canlı dokusu)
//       - 48 sesli akışkan-yapı darbeli damlalar (SIFIR saf sinüs çınlaması!):
//         * Bölge 0: Keçe/köpük döşemeli çelik tavan (baş üstü tok-yumuşak "düp/tıp")
//         * Bölge 1: PVB lamine eğimli ön cam (ıslak net "tık/ptk")
//         * Bölge 2: Sol/sağ temperli yan camlar (kulak yanı yakın stereo damlalar)
//         * Bölge 3: Kaput / dış gövde (ön göğüsten süzülen derinlik damlaları)
//       - 2.4 m³ koltuk/halı sönümlü sedan kabin erken yansımaları ve kapı fitili yalıtımı
//     Mod 1: Hafif Yağmur (Organik yaprak/pervaz tıpırtısı + seyrek Minnaert kabarcığı)
//     Mod 2: Fırtına ve Sağanak (Rüzgar perdesi + geniş bant su çarpmaları + uzak gök gürültüsü)
// =====================================================================

// Araç yüzeylerine çarpan su damlası: yarım-sinüs su-çekici (water-hammer) darbesi + 2 sönümlü panel SVF modu
struct CarDropVoice {
    bool active = false;
    uint8_t zone = 0;        // 0=Tavan, 1=Ön Cam, 2=Yan Cam, 3=Kaput/Gövde
    int age = 0;
    int maxAge = 0;
    int contactLen = 14;     // Damla çarpışma temas süresi (D / v_terminal: 0.16 - 0.52 ms)
    float lpWeight = 0.0f;   // Gövde LP katkısı (yalnızca tavan/kaput tok darbesi için)
    float bodyWeight = 0.5f; // Panel esneme modu katkısı
    float surfWeight = 0.5f; // Yüzey ıslak temas modu katkısı
    float splashAmt = 0.38f; // Su filmi saçılma türbülansı oranı
    float amp = 0.0f;
    float gL = 0.7f, gR = 0.7f;
    Svf svfBody;
    Svf svfSurf;
};

// Hafif yağmur: geniş-bant yaprak/pervaz damlası + narin Minnaert su kabarcığı
struct LightDropVoice {
    bool active = false;
    bool isBubble = false;
    int age = 0, maxAge = 0;
    int contactLen = 12;
    float phase = 0.0f;
    float fCur = 1500.0f, fTarget = 1950.0f, fRate = 0.008f;
    float env = 0.0f, decay = 0.99f;
    float amp = 0.0f;
    float gL = 0.7f, gR = 0.7f;
    Svf svfLeaf;
};

// Fırtına: geniş-bantlı su şapırtısı (saf sinüs çınlaması olmadan SVF sönümlü darbe)
struct StormDropVoice {
    bool active = false;
    int age = 0, maxAge = 0;
    int contactLen = 12;
    float amp = 0.0f;
    float gL = 0.7f, gR = 0.7f;
    Svf svfSplat;
};

// Uzaktan yuvarlanan gök gürültüsü (kanyon yankılı)
struct DistantThunder {
    bool active = false;
    int age = 0;
    int totalSamples = 0;
    int nextTriggerSamples = 7 * SAMPLE_RATE;
    float panStart = -0.35f, panEnd = 0.35f;
    float peakAmp = 0.55f;
    int burstTimes[4] = {};
    float burstAmps[4] = {};
    float burstEnv = 0.0f;
    Biquad hpL, hpR;
    Svf lpL, lpR;
    uint32_t updCnt = 0;

    void Init() {
        hpL.SetHighPass(34.0f, 0.707f);
        hpR.SetHighPass(34.0f, 0.707f);
        lpL.Set(140.0f, 0.78f);
        lpR.Set(140.0f, 0.78f);
    }

    void ResetIdle(Rng& rng) {
        if (active) {
            active = false;
            burstEnv = 0.0f;
            age = 0;
            nextTriggerSamples = (int)(rng.Range(6.0f, 16.0f) * SAMPLE_RATE);
        }
    }

    void Trigger(Rng& rng) {
        active = true;
        age = 0;
        totalSamples = (int)(rng.Range(4.8f, 7.6f) * SAMPLE_RATE);
        panStart = rng.Range(-0.65f, 0.65f);
        panEnd = panStart + rng.Range(-0.45f, 0.45f);
        if (panEnd < -0.75f) panEnd = -0.75f;
        if (panEnd > 0.75f) panEnd = 0.75f;
        peakAmp = rng.Range(0.45f, 0.70f);
        burstTimes[0] = 0;
        burstTimes[1] = (int)(rng.Range(0.16f, 0.36f) * SAMPLE_RATE);
        burstTimes[2] = (int)(rng.Range(0.55f, 1.05f) * SAMPLE_RATE);
        burstTimes[3] = (int)(rng.Range(1.25f, 2.05f) * SAMPLE_RATE);
        burstAmps[0] = 0.85f;
        burstAmps[1] = 1.00f;
        burstAmps[2] = 0.68f;
        burstAmps[3] = 0.42f;
        burstEnv = 0.0f;
        hpL.Reset(); hpR.Reset();
        lpL.Reset(); lpR.Reset();
        lpL.Set(250.0f, 0.82f);
        lpR.Set(238.0f, 0.82f);
    }

    inline void Process(Rng& rng, float pinkL, float pinkR, float& outL, float& outR) {
        if (!active) {
            if (--nextTriggerSamples <= 0) {
                Trigger(rng);
                nextTriggerSamples = (int)(rng.Range(18.0f, 40.0f) * SAMPLE_RATE);
            }
            outL = 0.0f; outR = 0.0f;
            return;
        }

        for (int b = 0; b < 4; b++) {
            if (age == burstTimes[b]) {
                burstEnv += burstAmps[b];
                if (burstEnv > 1.35f) burstEnv = 1.35f;
            }
        }

        float normT = (float)age / (float)totalSamples;
        if ((++updCnt & 127) == 0) {
            float fc = 245.0f * expf(-normT * 2.4f) + 46.0f;
            lpL.Set(fc, 0.84f);
            lpR.Set(fc * 0.94f, 0.84f);
        }

        float tailFade = (normT > 0.72f) ? ((1.0f - normT) / 0.28f) : 1.0f;
        float atkFade = (age < 900) ? ((float)age / 900.0f) : 1.0f;
        float env = burstEnv * atkFade * tailFade * peakAmp;
        burstEnv *= 0.999962f;

        float tL = hpL.Process(lpL.ProcessLP(pinkL * env * 2.1f));
        float tR = hpR.Process(lpR.ProcessLP(pinkR * env * 2.1f));

        float pan = panStart + (panEnd - panStart) * normT;
        float gL, gR;
        EqualPowerPan(pan, gL, gR);
        outL = tanhf(tL * gL * 1.35f) * 0.56f;
        outR = tanhf(tR * gR * 1.35f) * 0.56f;

        if (++age >= totalSamples) {
            active = false;
        }
    }
};

struct RainSynth {
    Rng rng{ 0x52A14C0Du };
    PinkNoise pinkL, pinkR;
    float swellPhase1 = 0.0f, swellPhase2 = 2.1f;
    float windPanPhase = 0.0f;
    uint32_t updCnt = 0;

    // --- MOD 0: ARAÇ İÇİ YAĞMUR (Varsayılan — Gerçekçi Kapalı Kabin Modeli) ---
    static const int MAX_CAR_DROPS = 40;
    CarDropVoice carDrops[MAX_CAR_DROPS];
    int nextCarDropSample = 350;

    // Yağmur bulutu sağanak dalgası ve rüzgar yönü (SmoothOU)
    SmoothOU carSquallOU;    // ~0.065 Hz yağmur yoğunluğu dalgası
    SmoothOU carGustOU;      // ~0.24 Hz camlara vuran rüzgar sağanağı
    SmoothOU carAngleOU;     // ~0.11 Hz rüzgarın sol/sağ cam yatışı

    // Sıcak, ipeksi kapalı kabin yağmur yatağı (tavan + cam + fitil + kabin EQ)
    Biquad carRoofHpL, carRoofHpR, carRoofLpL, carRoofLpR;
    Biquad carGlassBpL, carGlassBpR, carGlassLpL, carGlassLpR;
    Biquad carRoadWashLpL, carRoadWashLpR;
    Biquad carHpL, carHpR;
    Biquad carCabinBodyL, carCabinBodyR;

    // 2.4 m³ döşemeli sedan kabin erken yansıma gecikme hatları (2.8ms, 4.4ms, 7.2ms, 9.6ms)
    static const int CABIN_DLY_MAX = 512;
    float cabBufL[CABIN_DLY_MAX] = {};
    float cabBufR[CABIN_DLY_MAX] = {};
    int cabIdx = 0;
    OnePole cabDampL, cabDampR;

    // --- MOD 1: HAFİF YAĞMUR ---
    static const int MAX_LIGHT_DROPS = 24;
    LightDropVoice lightDrops[MAX_LIGHT_DROPS];
    int nextLightDropSample = 1400;
    Biquad lightHpL, lightHpR, lightLpL, lightLpR, lightAirL, lightAirR;

    // --- MOD 2: FIRTINA VE SAĞANAK ---
    static const int MAX_STORM_DROPS = 30;
    StormDropVoice stormDrops[MAX_STORM_DROPS];
    int nextStormDropSample = 380;
    Biquad stormHpL, stormHpR;
    Svf stormLpL, stormLpR, windBpL, windBpR;
    DistantThunder thunder;

    void Init() {
        // Araç içi türbülans & kapalı kabin filtreleri
        carSquallOU.Init(0.065f);
        carGustOU.Init(0.24f);
        carAngleOU.Init(0.11f);

        // Tavan döşemesi yalıtımlı ipeksi yağmur yatağı (165..1060 Hz)
        carRoofHpL.SetHighPass(165.0f, 0.707f);
        carRoofHpR.SetHighPass(172.0f, 0.707f);
        carRoofLpL.SetLowPass(1060.0f, 0.707f);
        carRoofLpR.SetLowPass(1020.0f, 0.707f);

        // Ön cam / yan cam ıslak yağmur perdesi (850..2450 Hz — açık hava tıslaması olmadan)
        carGlassBpL.SetBandPass(1420.0f, 0.72f);
        carGlassBpR.SetBandPass(1510.0f, 0.72f);
        carGlassLpL.SetLowPass(2450.0f, 0.707f);
        carGlassLpR.SetLowPass(2380.0f, 0.707f);

        // Kapı fitillerinden hafifçe süzülen dış yağmur (<440 Hz)
        carRoadWashLpL.SetLowPass(440.0f, 0.707f);
        carRoadWashLpR.SetLowPass(425.0f, 0.707f);

        // Kabin akustik dengesi: 88 Hz altı uğultu kesilir, 210 Hz sıcak sedan gövdesi
        carHpL.SetHighPass(88.0f, 0.707f);
        carHpR.SetHighPass(88.0f, 0.707f);
        carCabinBodyL.SetPeaking(205.0f, 0.92f, 2.0f);
        carCabinBodyR.SetPeaking(215.0f, 0.92f, 2.0f);

        memset(cabBufL, 0, sizeof(cabBufL));
        memset(cabBufR, 0, sizeof(cabBufR));
        cabIdx = 0;
        cabDampL.Reset();
        cabDampR.Reset();
        for (int i = 0; i < MAX_CAR_DROPS; i++) carDrops[i].active = false;

        // Hafif yağmur filtreleri
        lightHpL.SetHighPass(230.0f, 0.707f);
        lightHpR.SetHighPass(230.0f, 0.707f);
        lightLpL.SetLowPass(4900.0f, 0.68f);
        lightLpR.SetLowPass(4750.0f, 0.68f);
        lightAirL.SetBandPass(2350.0f, 0.78f);
        lightAirR.SetBandPass(2500.0f, 0.78f);
        for (int i = 0; i < MAX_LIGHT_DROPS; i++) lightDrops[i].active = false;

        // Fırtına filtreleri
        stormHpL.SetHighPass(72.0f, 0.707f);
        stormHpR.SetHighPass(72.0f, 0.707f);
        stormLpL.Set(3100.0f, 0.72f);
        stormLpR.Set(3000.0f, 0.72f);
        windBpL.Set(340.0f, 2.2f);
        windBpR.Set(362.0f, 2.2f);
        for (int i = 0; i < MAX_STORM_DROPS; i++) stormDrops[i].active = false;
        thunder.Init();
    }

    // 4 Bölgeli Fiziksel Araç Damlası (Tavan Döşemesi, Lamine Ön Cam, Temperli Yan Camlar, Kaput)
    void SpawnCarDrop(float gustNorm, float windBias) {
        int slot = -1;
        for (int i = 0; i < MAX_CAR_DROPS; i++) {
            if (!carDrops[i].active) { slot = i; break; }
        }
        if (slot < 0) return;

        CarDropVoice& v = carDrops[slot];
        v.active = true;
        v.age = 0;
        v.svfBody.Reset();
        v.svfSurf.Reset();

        // Doğal damla boyutu dağılımı (yumuşak tıpırtılar + belirgin iri damlalar)
        float size = powf(rng.Uni01(), 1.80f - 0.25f * gustNorm);
        float rZone = rng.Uni01();

        float pan = 0.0f;
        if (rZone < 0.44f) {
            // BÖLGE 0: ARAÇ TAVANI (sönümlü çelik sac + keçe döşeme -> sıcak, tok "püt / düt")
            v.zone = 0;
            float fBody = 350.0f - 125.0f * size + rng.Range(-24.0f, 24.0f); // 200..375 Hz
            float fSurf = 960.0f - 240.0f * size + rng.Range(-70.0f, 70.0f); // 650..1030 Hz
            v.svfBody.Set(fBody, 2.05f + 0.65f * size);
            v.svfSurf.Set(fSurf, 1.25f + 0.30f * size);
            v.contactLen = 17 + (int)(size * 16.0f);
            v.lpWeight   = 0.0f;
            v.bodyWeight = 1.05f;
            v.surfWeight = 0.50f;
            v.splashAmt  = 0.24f;
            v.amp = (0.095f + 0.215f * size) * rng.Range(0.80f, 1.22f);
            v.maxAge = 380 + (int)(size * 180.0f);
            pan = rng.Range(-0.76f, 0.76f);
        } else if (rZone < 0.78f) {
            // BÖLGE 1: LAMİNE ÖN CAM (net ıslak cam "pıt / tık", ön sahne)
            v.zone = 1;
            float fBody = 720.0f - 180.0f * size + rng.Range(-45.0f, 45.0f);    // 495..765 Hz
            float fSurf = 2280.0f - 580.0f * size + rng.Range(-220.0f, 220.0f); // 1480..2500 Hz
            v.svfBody.Set(fBody, 1.55f + 0.40f * size);
            v.svfSurf.Set(fSurf, 1.55f + 0.40f * size);
            v.contactLen = 11 + (int)(size * 9.0f);
            v.lpWeight   = 0.0f;
            v.bodyWeight = 0.56f;
            v.surfWeight = 0.85f;
            v.splashAmt  = 0.40f;
            v.amp = (0.080f + 0.190f * size) * rng.Range(0.80f, 1.22f);
            v.maxAge = 230 + (int)(size * 100.0f);
            pan = rng.Range(-0.50f, 0.50f) + windBias * 0.14f;
        } else if (rZone < 0.94f) {
            // BÖLGE 2: SOL / SAĞ YAN CAMLAR (kulağa yakın samimi stereo cam damlaları)
            v.zone = 2;
            bool rightSide = (rng.Uni01() < (0.5f + 0.22f * windBias));
            float fBody = 820.0f - 190.0f * size + rng.Range(-50.0f, 50.0f);
            float fSurf = 2680.0f - 620.0f * size + rng.Range(-240.0f, 240.0f);
            v.svfBody.Set(fBody, 1.60f + 0.40f * size);
            v.svfSurf.Set(fSurf, 1.60f + 0.40f * size);
            v.contactLen = 10 + (int)(size * 8.0f);
            v.lpWeight   = 0.0f;
            v.bodyWeight = 0.48f;
            v.surfWeight = 0.90f;
            v.splashAmt  = 0.42f;
            v.amp = (0.075f + 0.180f * size) * rng.Range(0.80f, 1.22f);
            v.maxAge = 210 + (int)(size * 90.0f);
            pan = (rightSide ? 1.0f : -1.0f) * rng.Range(0.68f, 0.92f);
        } else {
            // BÖLGE 3: KAPUT / DIŞ GÖVDE (boğuk derinlik damlaları)
            v.zone = 3;
            float fBody = 235.0f - 55.0f * size + rng.Range(-15.0f, 15.0f);
            float fSurf = 520.0f - 100.0f * size;
            v.svfBody.Set(fBody, 1.65f);
            v.svfSurf.Set(fSurf, 1.15f);
            v.contactLen = 20 + (int)(size * 14.0f);
            v.lpWeight   = 0.0f;
            v.bodyWeight = 0.92f;
            v.surfWeight = 0.30f;
            v.splashAmt  = 0.22f;
            v.amp = (0.075f + 0.160f * size) * rng.Range(0.80f, 1.18f);
            v.maxAge = 340 + (int)(size * 130.0f);
            pan = rng.Range(-0.42f, 0.42f);
        }

        if (pan < -0.94f) pan = -0.94f;
        if (pan >  0.94f) pan =  0.94f;
        EqualPowerPan(pan, v.gL, v.gR);
    }

    // Hafif yağmur: doğal geniş-bant yaprak/pervaz tıpırtısı (%90) + narin Minnaert su kabarcığı (%10)
    void SpawnLightDrop() {
        int slot = -1;
        for (int i = 0; i < MAX_LIGHT_DROPS; i++) {
            if (!lightDrops[i].active) { slot = i; break; }
        }
        if (slot < 0) return;

        LightDropVoice& v = lightDrops[slot];
        v.active = true;
        v.age = 0;
        v.phase = 0.0f;
        v.isBubble = (rng.Uni01() < 0.11f); // Saniyede ~1-2 doğal su birikintisi damlası (yapay cıvıltı önlendi)

        if (v.isBubble) {
            float f0 = rng.Range(1050.0f, 2350.0f);
            v.fCur = f0;
            v.fTarget = f0 * rng.Range(1.18f, 1.32f);
            v.fRate = 1.0f / (0.0040f * (float)SAMPLE_RATE);
            float tau = rng.Range(0.0038f, 0.0078f);
            v.decay = expf(-1.0f / (tau * (float)SAMPLE_RATE));
            v.env = 1.0f;
            v.amp = rng.Range(0.016f, 0.042f);
            v.maxAge = (int)(tau * 6.0f * SAMPLE_RATE) + 24;
        } else {
            v.svfLeaf.Reset();
            float fc = rng.Range(750.0f, 2400.0f);
            v.svfLeaf.Set(fc, rng.Range(0.90f, 1.45f));
            v.contactLen = 7 + (int)(rng.Uni01() * 8.0f);
            float size = powf(rng.Uni01(), 1.8f);
            v.amp = 0.036f + 0.088f * size;
            v.maxAge = 150;
        }
        EqualPowerPan(rng.Range(-0.88f, 0.88f), v.gL, v.gR);
    }

    void SpawnStormDrop() {
        int slot = -1;
        for (int i = 0; i < MAX_STORM_DROPS; i++) {
            if (!stormDrops[i].active) { slot = i; break; }
        }
        if (slot < 0) return;

        StormDropVoice& v = stormDrops[slot];
        v.active = true;
        v.age = 0;
        v.svfSplat.Reset();
        float fc = rng.Range(550.0f, 2500.0f);
        v.svfSplat.Set(fc, rng.Range(0.95f, 1.55f));
        v.contactLen = 7 + (int)(rng.Uni01() * 8.0f);
        float size = powf(rng.Uni01(), 1.7f);
        v.amp = 0.055f + 0.135f * size;
        v.maxAge = 165;
        EqualPowerPan(rng.Range(-0.92f, 0.92f), v.gL, v.gR);
    }

    inline void ProcessCarMode(float pL, float pR, float& outL, float& outR) {
        // Doğal sağanak dalgalanması (bulut geçişi + rüzgar yatışı)
        float sq = tanhf(0.55f * carSquallOU.Next(rng));
        float gs = tanhf(0.60f * carGustOU.Next(rng));
        float windBias = tanhf(0.55f * carAngleOU.Next(rng));
        float gustNorm = 0.5f + 0.5f * gs;
        float intensity = 0.86f + 0.14f * sq + 0.08f * gs;

        // 1. İPEKSİ KAPALI KABİN YAĞMUR YATAĞI (sıfır parazit / sıfır rüzgâr uğultusu)
        float srcL = pL * 0.84f + rng.White() * 0.16f;
        float srcR = pR * 0.84f + rng.White() * 0.16f;

        float roofBedL = carRoofLpL.Process(carRoofHpL.Process(srcL)) * (0.46f * intensity);
        float roofBedR = carRoofLpR.Process(carRoofHpR.Process(srcR)) * (0.46f * intensity);

        float glassBedL = carGlassLpL.Process(carGlassBpL.Process(srcL)) * (0.28f * intensity * (1.0f - 0.12f * windBias));
        float glassBedR = carGlassLpR.Process(carGlassBpR.Process(srcR)) * (0.28f * intensity * (1.0f + 0.12f * windBias));

        float roadWashL = carRoadWashLpL.Process(pL) * (0.14f * intensity);
        float roadWashR = carRoadWashLpR.Process(pR) * (0.14f * intensity);

        // 2. BELİRGİN TAVAN / ÖN CAM / YAN CAM DAMLALARI (Poisson ~38..60 damla/sn, 4 bölge)
        if (--nextCarDropSample <= 0) {
            SpawnCarDrop(gustNorm, windBias);
            float u = rng.Uni01();
            if (u < 0.002f) u = 0.002f;
            float dropRateHz = 38.0f + 22.0f * intensity;
            nextCarDropSample = (int)((-logf(u) / dropRateHz) * (float)SAMPLE_RATE);
            if (nextCarDropSample < 80) nextCarDropSample = 80;
        }

        float dropL = 0.0f, dropR = 0.0f;
        for (int i = 0; i < MAX_CAR_DROPS; i++) {
            CarDropVoice& v = carDrops[i];
            if (!v.active) continue;

            float force = 0.0f;
            if (v.age < v.contactLen) {
                // Yumuşak Hann darbe penceresi: sıfır tıklama, doğal su teması
                float ph = ((float)v.age + 0.5f) / (float)v.contactLen;
                float win = 0.5f * (1.0f - cosf(TWO_PI * ph));
                force = win * ((1.0f - v.splashAmt) + v.splashAmt * rng.White());
            }

            float bpB = v.svfBody.ProcessBP(force);
            float bpS = v.svfSurf.ProcessBP(force);

            float s = (bpB * v.bodyWeight + bpS * v.surfWeight) * v.amp * 2.15f;
            dropL += s * v.gL;
            dropR += s * v.gR;

            if (++v.age >= v.maxAge) v.active = false;
        }

        dropL = 0.32f * tanhf(dropL * (1.0f / 0.32f));
        dropR = 0.32f * tanhf(dropR * (1.0f / 0.32f));

        // 3. 2.4 m³ DÖŞEMELİ SEDAN KABİN AKUSTİĞİ VE ERKEN YANSIMALARI
        float mixL = roofBedL + glassBedL + roadWashL + dropL;
        float mixR = roofBedR + glassBedR + roadWashR + dropR;

        int iL1 = (cabIdx - 124 + CABIN_DLY_MAX) % CABIN_DLY_MAX;
        int iL2 = (cabIdx - 318 + CABIN_DLY_MAX) % CABIN_DLY_MAX;
        int iR1 = (cabIdx - 196 + CABIN_DLY_MAX) % CABIN_DLY_MAX;
        int iR2 = (cabIdx - 422 + CABIN_DLY_MAX) % CABIN_DLY_MAX;

        float erL = cabDampL.Process(cabBufL[iL1] * 0.56f + cabBufR[iL2] * 0.44f, 0.20f);
        float erR = cabDampR.Process(cabBufR[iR1] * 0.56f + cabBufL[iR2] * 0.44f, 0.20f);

        cabBufL[cabIdx] = (roofBedL + glassBedL + dropL) + erL * 0.14f;
        cabBufR[cabIdx] = (roofBedR + glassBedR + dropR) + erR * 0.14f;
        cabIdx = (cabIdx + 1) % CABIN_DLY_MAX;

        float cabL = mixL * 0.90f + erL * 0.18f;
        float cabR = mixR * 0.90f + erR * 0.18f;

        cabL = carCabinBodyL.Process(carHpL.Process(cabL));
        cabR = carCabinBodyR.Process(carHpR.Process(cabR));

        outL = cabL * 1.72f;
        outR = cabR * 1.72f;
    }

    inline void ProcessLightMode(float pL, float pR, float swell, float& outL, float& outR) {
        float wL = rng.White() * 0.14f + pL * 0.86f;
        float wR = rng.White() * 0.14f + pR * 0.86f;
        float bedL = lightLpL.Process(lightHpL.Process(wL)) * (0.56f + 0.11f * swell);
        float bedR = lightLpR.Process(lightHpR.Process(wR)) * (0.56f + 0.11f * swell);
        bedL += lightAirL.Process(pL) * 0.17f;
        bedR += lightAirR.Process(pR) * 0.17f;

        if (--nextLightDropSample <= 0) {
            SpawnLightDrop();
            float u = rng.Uni01(); if (u < 0.002f) u = 0.002f;
            float rate = 18.0f + swell * 8.0f;
            nextLightDropSample = (int)((-logf(u) / rate) * (float)SAMPLE_RATE);
            if (nextLightDropSample < 120) nextLightDropSample = 120;
        }

        float dL = 0.0f, dR = 0.0f;
        for (int i = 0; i < MAX_LIGHT_DROPS; i++) {
            LightDropVoice& v = lightDrops[i];
            if (!v.active) continue;
            float s = 0.0f;
            if (v.isBubble) {
                float atk = (v.age < 18) ? ((float)v.age * (1.0f / 18.0f)) : 1.0f;
                s = sinf(v.phase) * v.env * atk * v.amp;
                v.fCur += (v.fTarget - v.fCur) * v.fRate;
                v.phase += TWO_PI * v.fCur / (float)SAMPLE_RATE;
                v.env *= v.decay;
            } else {
                float force = 0.0f;
                if (v.age < v.contactLen) {
                    float win = sinf(PI_F * ((float)v.age + 0.5f) / (float)v.contactLen);
                    force = win * (0.45f + 0.55f * rng.White());
                }
                s = v.svfLeaf.ProcessBP(force) * v.amp * 1.40f;
            }
            dL += s * v.gL;
            dR += s * v.gR;
            if (++v.age >= v.maxAge) v.active = false;
        }

        outL = bedL + dL;
        outR = bedR + dR;
    }

    inline void ProcessStormMode(float pL, float pR, float swell, float& outL, float& outR) {
        float gustPan = sinf(windPanPhase);
        float gL, gR;
        EqualPowerPan(gustPan * 0.42f, gL, gR);

        float wL = pL * 0.72f + rng.White() * 0.28f;
        float wR = pR * 0.72f + rng.White() * 0.28f;
        float rainL = stormLpL.ProcessLP(stormHpL.Process(wL)) * (0.68f + 0.24f * swell) * (0.80f + 0.28f * gL);
        float rainR = stormLpR.ProcessLP(stormHpR.Process(wR)) * (0.68f + 0.24f * swell) * (0.80f + 0.28f * gR);

        float windEnv = 0.22f + 0.22f * (0.5f + 0.5f * sinf(swellPhase2));
        float wnL = windBpL.ProcessBP(pL) * windEnv * gL * 2.1f;
        float wnR = windBpR.ProcessBP(pR) * windEnv * gR * 2.1f;

        if (--nextStormDropSample <= 0) {
            SpawnStormDrop();
            float u = rng.Uni01(); if (u < 0.002f) u = 0.002f;
            float rate = 44.0f + swell * 24.0f;
            nextStormDropSample = (int)((-logf(u) / rate) * (float)SAMPLE_RATE);
            if (nextStormDropSample < 50) nextStormDropSample = 50;
        }
        float dL = 0.0f, dR = 0.0f;
        for (int i = 0; i < MAX_STORM_DROPS; i++) {
            StormDropVoice& v = stormDrops[i];
            if (!v.active) continue;
            float force = 0.0f;
            if (v.age < v.contactLen) {
                float win = sinf(PI_F * ((float)v.age + 0.5f) / (float)v.contactLen);
                force = win * (0.48f + 0.52f * rng.White());
            }
            float s = v.svfSplat.ProcessBP(force) * v.amp * 1.35f;
            dL += s * v.gL;
            dR += s * v.gR;
            if (++v.age >= v.maxAge) v.active = false;
        }

        float thL = 0.0f, thR = 0.0f;
        thunder.Process(rng, pL, pR, thL, thR);

        outL = rainL + wnL + dL + thL * 1.25f;
        outR = rainR + wnR + dR + thR * 1.25f;
    }

    inline void ProcessSample(const float modeW[3], float& outL, float& outR) {
        swellPhase1 += TWO_PI * 0.055f / (float)SAMPLE_RATE;
        swellPhase2 += TWO_PI * 0.135f / (float)SAMPLE_RATE;
        windPanPhase += TWO_PI * 0.19f / (float)SAMPLE_RATE;
        if (swellPhase1 > TWO_PI) swellPhase1 -= TWO_PI;
        if (swellPhase2 > TWO_PI) swellPhase2 -= TWO_PI;
        if (windPanPhase > TWO_PI) windPanPhase -= TWO_PI;

        float swell = 0.5f + 0.32f * sinf(swellPhase1) + 0.18f * sinf(swellPhase2);

        if ((++updCnt & 127) == 0) {
            if (modeW[RAIN_STORM] > 0.005f) {
                float sfc = 1900.0f + swell * 2400.0f;
                stormLpL.Set(sfc, 0.72f);
                stormLpR.Set(sfc * 0.96f, 0.72f);
                float wfc = 280.0f + swell * 200.0f;
                windBpL.Set(wfc, 2.2f);
                windBpR.Set(wfc * 1.07f, 2.2f);
            }
        }

        float pL = pinkL.Next(rng);
        float pR = pinkR.Next(rng);

        outL = 0.0f; outR = 0.0f;
        if (modeW[RAIN_CAR] > 0.001f) {
            float l, r;
            ProcessCarMode(pL, pR, l, r);
            outL += l * modeW[RAIN_CAR];
            outR += r * modeW[RAIN_CAR];
        }
        if (modeW[RAIN_LIGHT] > 0.001f) {
            float l, r;
            ProcessLightMode(pL, pR, swell, l, r);
            outL += l * modeW[RAIN_LIGHT];
            outR += r * modeW[RAIN_LIGHT];
        }
        if (modeW[RAIN_STORM] > 0.001f) {
            float l, r;
            ProcessStormMode(pL, pR, swell, l, r);
            outL += l * modeW[RAIN_STORM];
            outR += r * modeW[RAIN_STORM];
        } else {
            thunder.ResetIdle(rng);
        }
    }
};

// =====================================================================
//  3. ALARM MELODİLERİ (Mithril Çan / Elf Arpı / Khazad-dûm Borusu)
//     Sıfır-sinf Karmaşık Döndürücü + Tıklamasız Ses & Melodi Geçişi
// =====================================================================
struct BellVoice {
    bool active = false;
    float re[4] = {};
    float im[4] = {};
    float c[4] = {};
    float s[4] = {};
    float gL = 0.7f, gR = 0.7f;
    float gainScale = 0.48f;
    int attackLen = 220;
    int age = 0, maxAge = 0;
};

struct AlarmChimeSynth {
    static const int MAX_BELLS = 8;
    BellVoice bells[MAX_BELLS];
    int stepIdx = 0;
    int samplesUntilNext = 0;
    int activeMelody = MELODY_MITHRIL_BELL;
    float rampGain = 0.0f;
    float curVol = 0.85f;
    bool wasRinging = false;

    void Reset() {
        for (int i = 0; i < MAX_BELLS; i++) bells[i].active = false;
        stepIdx = 0;
        samplesUntilNext = 0;
        rampGain = 0.0f;
    }

    void TriggerVoice(float freq, float pan, const float ratios[4], const float amps[4],
                      const float taus[4], float durSec, int attackSamples, float gainScale) {
        int slot = 0;
        for (int i = 0; i < MAX_BELLS; i++) {
            if (!bells[i].active) { slot = i; break; }
            if (bells[i].age > bells[slot].age) slot = i;
        }
        BellVoice& b = bells[slot];
        b.active = true;
        b.age = 0;
        b.maxAge = (int)(durSec * (float)SAMPLE_RATE);
        b.attackLen = (attackSamples > 16) ? attackSamples : 16;
        b.gainScale = gainScale;
        for (int k = 0; k < 4; k++) {
            float f = freq * ratios[k];
            if (f > (float)SAMPLE_RATE * 0.44f) {
                b.re[k] = 0.0f; b.im[k] = 0.0f; b.c[k] = 1.0f; b.s[k] = 0.0f;
                continue;
            }
            float w = TWO_PI * f / (float)SAMPLE_RATE;
            float d = expf(-1.0f / (taus[k] * (float)SAMPLE_RATE));
            b.re[k] = amps[k];
            b.im[k] = 0.0f;
            b.c[k] = d * cosf(w);
            b.s[k] = d * sinf(w);
        }
        EqualPowerPan(pan, b.gL, b.gR);
    }

    void TriggerStep(int melody) {
        if (melody == MELODY_ELVEN_HARP) {
            // Elf Arpı: D Dorian sıcak tel arpeji (D4-A4-D5-E5-F5-A5-E5-D5)
            static const float notes[8] = { 293.66f, 440.00f, 587.33f, 659.25f, 698.46f, 880.00f, 659.25f, 587.33f };
            static const float pans[8]  = { -0.40f, -0.26f, -0.10f, 0.06f, 0.22f, 0.36f, 0.14f, -0.14f };
            static const int   gaps[8]  = { 7600, 7600, 7600, 7600, 9200, 14500, 14500, 48000 };
            static const float ratios[4] = { 1.0f, 2.0f, 3.0f, 4.0f };
            static const float amps[4]   = { 0.58f, 0.24f, 0.11f, 0.05f };
            static const float taus[4]   = { 1.75f, 0.92f, 0.48f, 0.24f };
            int idx = stepIdx % 8;
            TriggerVoice(notes[idx], pans[idx], ratios, amps, taus, 2.9f, 140, 0.36f);
            samplesUntilNext = gaps[idx];
            stepIdx = (idx + 1) % 8;
        } else if (melody == MELODY_KHAZAD_HORN) {
            // Khazad-dûm Borusu: derin, sıcak mağara yankılı dağ borusu (D3-A3-D4-F4-E4-D4)
            static const float notes[6] = { 146.83f, 220.00f, 293.66f, 349.23f, 329.63f, 293.66f };
            static const float pans[6]  = { -0.18f, 0.18f, -0.06f, 0.12f, -0.10f, 0.0f };
            static const int   gaps[6]  = { 26000, 26000, 42000, 24000, 24000, 68000 };
            static const float ratios[4] = { 1.0f, 2.0f, 3.0f, 4.0f };
            static const float amps[4]   = { 0.48f, 0.30f, 0.15f, 0.07f };
            static const float taus[4]   = { 2.20f, 1.85f, 1.30f, 0.80f };
            int idx = stepIdx % 6;
            TriggerVoice(notes[idx], pans[idx], ratios, amps, taus, 3.8f, 7800, 0.52f);
            samplesUntilNext = gaps[idx];
            stepIdx = (idx + 1) % 6;
        } else {
            // Mithril Çan (Varsayılan): kristal D Dorian çan motifi
            static const float notes[6] = { 587.33f, 698.46f, 880.00f, 1046.50f, 1174.66f, 880.00f };
            static const float pans[6]  = { -0.35f, -0.15f, 0.10f, 0.30f, 0.0f, -0.10f };
            static const int   gaps[6]  = { 14500, 14500, 15500, 16500, 26000, 62000 };
            static const float ratios[4] = { 1.0f, 2.0f, 2.756f, 4.07f };
            static const float amps[4]   = { 0.56f, 0.24f, 0.12f, 0.05f };
            static const float taus[4]   = { 1.35f, 0.65f, 0.34f, 0.16f };
            int idx = stepIdx % 6;
            TriggerVoice(notes[idx], pans[idx], ratios, amps, taus, 2.6f, 220, 0.48f);
            samplesUntilNext = gaps[idx];
            stepIdx = (idx + 1) % 6;
        }
    }

    inline void ProcessSample(bool ringing, int melody, float targetVol, float& outL, float& outR) {
        if (melody < 0 || melody > 2) melody = MELODY_MITHRIL_BELL;
        if (targetVol < 0.0f) targetVol = 0.0f;
        else if (targetVol > 1.0f) targetVol = 1.0f;
        curVol += (targetVol - curVol) * 0.0005f;

        if (ringing && !wasRinging) {
            float prevRamp = rampGain;
            Reset();
            activeMelody = melody;
            // Önceki alarmın kuyruğu hâlâ sönümleniyorsa ambientDuck tıklamasını önle
            if (prevRamp > 0.001f && prevRamp < 1.0f) rampGain = prevRamp;
        } else if (ringing && melody != activeMelody) {
            // Çalarken melodi değiştirilirse mevcut kuyrukları kesmeden yeni melodiye geç
            activeMelody = melody;
            stepIdx = 0;
            samplesUntilNext = 0;
        }
        wasRinging = ringing;

        if (ringing) {
            if (rampGain < 1.0f) {
                rampGain += 1.0f / (4.0f * (float)SAMPLE_RATE);
                if (rampGain > 1.0f) rampGain = 1.0f;
            }
            if (--samplesUntilNext <= 0) {
                TriggerStep(activeMelody);
            }
        } else {
            rampGain *= 0.9993f;
        }

        outL = 0.0f; outR = 0.0f;
        float volGain = curVol * (0.28f + 0.72f * curVol);
        for (int i = 0; i < MAX_BELLS; i++) {
            BellVoice& b = bells[i];
            if (!b.active) continue;
            float atk = (b.age < b.attackLen) ? ((float)b.age / (float)b.attackLen) : 1.0f;
            // Yumuşak S-eğrisi atak (özellikle boru nefesinde sıfır tıkırtı)
            if (atk < 1.0f) atk = atk * atk * (3.0f - 2.0f * atk);
            float s = 0.0f;
            for (int k = 0; k < 4; k++) {
                s += b.im[k];
                float nr = b.c[k] * b.re[k] - b.s[k] * b.im[k];
                b.im[k]  = b.s[k] * b.re[k] + b.c[k] * b.im[k];
                b.re[k]  = nr;
            }
            float amp = s * atk * b.gainScale * rampGain * volGain;
            outL += amp * b.gL;
            outR += amp * b.gR;
            if (++b.age >= b.maxAge) b.active = false;
        }
    }
};

// =====================================================================
//  4. ANA GERÇEK ZAMANLI SES MOTORU (WinMM waveOut Triple-Buffered)
// =====================================================================
class Engine {
public:
    Engine() {
        m_fire.Init();
        m_rain.Init();
        m_chime.Reset();
    }

    void Start() {
        if (m_thread) return;
        m_stop.store(false);
        m_wakeEvent = CreateEventW(NULL, FALSE, FALSE, NULL);
        m_bufDoneEvent = CreateEventW(NULL, FALSE, FALSE, NULL);
        if (!m_wakeEvent || !m_bufDoneEvent) {
            if (m_wakeEvent) { CloseHandle(m_wakeEvent); m_wakeEvent = NULL; }
            if (m_bufDoneEvent) { CloseHandle(m_bufDoneEvent); m_bufDoneEvent = NULL; }
            return;
        }
        m_fire.Init();
        m_rain.Init();
        m_chime.Reset();
        m_thread = CreateThread(NULL, 0, ThreadProc, this, 0, NULL);
        if (m_thread) {
            SetThreadPriority(m_thread, THREAD_PRIORITY_HIGHEST);
        } else {
            CloseHandle(m_wakeEvent); m_wakeEvent = NULL;
            CloseHandle(m_bufDoneEvent); m_bufDoneEvent = NULL;
        }
    }

    void Stop() {
        if (!m_thread) return;
        m_stop.store(true);
        if (m_wakeEvent) SetEvent(m_wakeEvent);
        if (m_bufDoneEvent) SetEvent(m_bufDoneEvent);
        DWORD wr = WaitForSingleObject(m_thread, 4000);
        if (wr == WAIT_OBJECT_0) {
            CloseHandle(m_thread);
            m_thread = NULL;
            if (m_wakeEvent) { CloseHandle(m_wakeEvent); m_wakeEvent = NULL; }
            if (m_bufDoneEvent) { CloseHandle(m_bufDoneEvent); m_bufDoneEvent = NULL; }
        }
    }

    void SetAmbientPlaying(bool playing) {
        m_ambientPlaying.store(playing);
        if (playing && m_wakeEvent) SetEvent(m_wakeEvent);
    }

    void SetFireplace(bool enabled, float vol01) {
        m_fireEnabled.store(enabled);
        m_fireVol.store(vol01 < 0.0f ? 0.0f : (vol01 > 1.0f ? 1.0f : vol01));
        if (enabled && m_ambientPlaying.load() && m_wakeEvent) SetEvent(m_wakeEvent);
    }

    void SetRain(bool enabled, int mode, float vol01) {
        if (mode < 0 || mode > 2) mode = RAIN_CAR;
        m_rainEnabled.store(enabled);
        m_rainMode.store(mode);
        m_rainVol.store(vol01 < 0.0f ? 0.0f : (vol01 > 1.0f ? 1.0f : vol01));
        if (enabled && m_ambientPlaying.load() && m_wakeEvent) SetEvent(m_wakeEvent);
    }

    void SetAmbientFade(float fade01) {
        if (fade01 < 0.0f) fade01 = 0.0f;
        else if (fade01 > 1.0f) fade01 = 1.0f;
        m_ambientFade.store(fade01);
        if (fade01 > 0.005f && m_ambientPlaying.load() && m_wakeEvent) SetEvent(m_wakeEvent);
    }

    void SetAlarmConfig(int melody, float vol01) {
        if (melody < 0 || melody > 2) melody = MELODY_MITHRIL_BELL;
        if (vol01 < 0.0f) vol01 = 0.0f;
        else if (vol01 > 1.0f) vol01 = 1.0f;
        m_alarmMelody.store(melody);
        m_alarmVol.store(vol01);
    }

    void SetAlarmRinging(bool ringing) {
        m_alarmRinging.store(ringing);
        if (ringing && m_wakeEvent) SetEvent(m_wakeEvent);
    }

    bool IsAnyAudible() const {
        if (m_alarmRinging.load()) return true;
        if (!m_ambientPlaying.load()) return false;
        if (m_ambientFade.load() <= 0.002f) return false;
        return (m_fireEnabled.load() && m_fireVol.load() > 0.005f) ||
               (m_rainEnabled.load() && m_rainVol.load() > 0.005f);
    }

    void RenderBlock(int16_t* dstInterleaved, int frames) {
        bool ambOn = m_ambientPlaying.load();
        float targetFire = (ambOn && m_fireEnabled.load()) ? m_fireVol.load() : 0.0f;
        float targetRain = (ambOn && m_rainEnabled.load()) ? m_rainVol.load() : 0.0f;
        float targetFade = m_ambientFade.load();
        int rMode = m_rainMode.load();
        bool ringing = m_alarmRinging.load();
        int alarmMelody = m_alarmMelody.load();
        float alarmVol = m_alarmVol.load();

        const float gainCoeff = 1.0f - expf(-1.0f / (0.065f * (float)SAMPLE_RATE));
        const float modeCoeff = 1.0f - expf(-1.0f / (0.180f * (float)SAMPLE_RATE));

        if (m_curRainGain < 0.001f && targetRain > 0.001f) {
            for (int m = 0; m < 3; m++) m_curRainModeW[m] = (m == rMode) ? 1.0f : 0.0f;
        }

        for (int i = 0; i < frames; i++) {
            m_curFireGain += gainCoeff * (targetFire - m_curFireGain);
            m_curRainGain += gainCoeff * (targetRain - m_curRainGain);
            m_curAmbientFade += gainCoeff * (targetFade - m_curAmbientFade);
            for (int m = 0; m < 3; m++) {
                float tm = (m == rMode) ? 1.0f : 0.0f;
                m_curRainModeW[m] += modeCoeff * (tm - m_curRainModeW[m]);
            }

            float sumL = 0.0f, sumR = 0.0f;
            float ambientDuck = 1.0f - 0.85f * m_chime.rampGain;
            float ambEnv = ambientDuck * m_curAmbientFade;

            if (m_curFireGain * m_curAmbientFade > 0.0005f) {
                float fl, fr;
                m_fire.ProcessSample(fl, fr);
                float fg = m_curFireGain * (0.35f + 0.65f * m_curFireGain) * ambEnv;
                sumL += fl * fg;
                sumR += fr * fg;
            }

            if (m_curRainGain * m_curAmbientFade > 0.0005f) {
                float rl, rr;
                m_rain.ProcessSample(m_curRainModeW, rl, rr);
                float rg = m_curRainGain * (0.35f + 0.65f * m_curRainGain) * ambEnv;
                sumL += rl * rg;
                sumR += rr * rg;
            }

            if (ringing || m_chime.rampGain > 0.001f) {
                float al, ar;
                m_chime.ProcessSample(ringing, alarmMelody, alarmVol, al, ar);
                sumL += al;
                sumR += ar;
            }

            sumL = tanhf(sumL * 0.92f);
            sumR = tanhf(sumR * 0.92f);

            int sL = (int)(sumL * 32000.0f);
            int sR = (int)(sumR * 32000.0f);
            if (sL < -32767) sL = -32767; else if (sL > 32767) sL = 32767;
            if (sR < -32767) sR = -32767; else if (sR > 32767) sR = 32767;
            dstInterleaved[i * 2]     = (int16_t)sL;
            dstInterleaved[i * 2 + 1] = (int16_t)sR;
        }
    }

private:
    static DWORD WINAPI ThreadProc(LPVOID param) {
        ((Engine*)param)->RunLoop();
        return 0;
    }

    void RunLoop() {
        while (!m_stop.load()) {
            if (!IsAnyAudible() &&
                (m_curFireGain * m_curAmbientFade) < 0.001f &&
                (m_curRainGain * m_curAmbientFade) < 0.001f &&
                m_chime.rampGain < 0.001f) {
                WaitForSingleObject(m_wakeEvent, 250);
                continue;
            }

            WAVEFORMATEX wfx = {};
            wfx.wFormatTag = WAVE_FORMAT_PCM;
            wfx.nChannels = 2;
            wfx.nSamplesPerSec = SAMPLE_RATE;
            wfx.wBitsPerSample = 16;
            wfx.nBlockAlign = 4;
            wfx.nAvgBytesPerSec = SAMPLE_RATE * 4;

            HWAVEOUT hwo = NULL;
            if (waveOutOpen(&hwo, WAVE_MAPPER, &wfx, (DWORD_PTR)m_bufDoneEvent, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) {
                Sleep(250);
                continue;
            }

            WAVEHDR hdrs[NUM_BUFFERS] = {};
            int16_t bufs[NUM_BUFFERS][FRAMES_PER_BUF * 2] = {};
            ResetEvent(m_bufDoneEvent);
            bool ioErr = false;
            for (int b = 0; b < NUM_BUFFERS; b++) {
                hdrs[b].lpData = (LPSTR)bufs[b];
                hdrs[b].dwBufferLength = FRAMES_PER_BUF * 4;
                if (waveOutPrepareHeader(hwo, &hdrs[b], sizeof(WAVEHDR)) != MMSYSERR_NOERROR) {
                    ioErr = true; break;
                }
                RenderBlock(bufs[b], FRAMES_PER_BUF);
                if (waveOutWrite(hwo, &hdrs[b], sizeof(WAVEHDR)) != MMSYSERR_NOERROR) {
                    ioErr = true; break;
                }
            }

            int silentBlocks = 0;
            int stalledTicks = 0;
            while (!ioErr && !m_stop.load()) {
                WaitForSingleObject(m_bufDoneEvent, 100);
                bool anyQueued = false;
                for (int b = 0; b < NUM_BUFFERS; b++) {
                    if (hdrs[b].dwFlags & WHDR_DONE) {
                        RenderBlock(bufs[b], FRAMES_PER_BUF);
                        if (waveOutWrite(hwo, &hdrs[b], sizeof(WAVEHDR)) != MMSYSERR_NOERROR) {
                            ioErr = true; break;
                        }
                        anyQueued = true;
                    }
                }
                if (ioErr) break;
                if (anyQueued) {
                    stalledTicks = 0;
                    if (!IsAnyAudible() &&
                        (m_curFireGain * m_curAmbientFade) < 0.0008f &&
                        (m_curRainGain * m_curAmbientFade) < 0.0008f &&
                        m_chime.rampGain < 0.0008f) {
                        if (++silentBlocks >= 8) break;
                    } else {
                        silentBlocks = 0;
                    }
                } else if (++stalledTicks >= 12) {
                    break;
                }
            }

            waveOutReset(hwo);
            for (int b = 0; b < NUM_BUFFERS; b++) {
                if (hdrs[b].dwFlags & WHDR_PREPARED) {
                    waveOutUnprepareHeader(hwo, &hdrs[b], sizeof(WAVEHDR));
                }
            }
            waveOutClose(hwo);
            if (ioErr && !m_stop.load()) Sleep(200);
        }
    }

    HANDLE m_thread = NULL;
    HANDLE m_wakeEvent = NULL;
    HANDLE m_bufDoneEvent = NULL;
    std::atomic<bool> m_stop{ false };
    std::atomic<bool> m_ambientPlaying{ false };
    std::atomic<bool> m_fireEnabled{ true };
    std::atomic<float> m_fireVol{ 0.55f };
    std::atomic<bool> m_rainEnabled{ true };
    std::atomic<int> m_rainMode{ RAIN_CAR };
    std::atomic<float> m_rainVol{ 0.68f };
    std::atomic<float> m_ambientFade{ 1.0f };
    std::atomic<bool> m_alarmRinging{ false };
    std::atomic<int> m_alarmMelody{ MELODY_MITHRIL_BELL };
    std::atomic<float> m_alarmVol{ 0.85f };

    float m_curFireGain = 0.0f;
    float m_curRainGain = 0.0f;
    float m_curAmbientFade = 1.0f;
    float m_curRainModeW[3] = { 1.0f, 0.0f, 0.0f };

    FireplaceSynth m_fire;
    RainSynth m_rain;
    AlarmChimeSynth m_chime;
};

} // namespace MoriaAudio
