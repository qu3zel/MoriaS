// fireplace_synth.h - M.O.R.I.A. Şömine Motoru (4 Katmanlı Fiziksel Yanma & Kırılma Sentezleyicisi)
//
// Bu dosya yalnızca audio_engine.h içinden, temel DSP primitifleri (Rng, PinkNoise, Svf,
// Biquad, OnePole, SmoothOU, EqualPowerPan, SAMPLE_RATE, PI_F, TWO_PI, HALF_PI) tanımlandıktan
// sonra dahil edilir. Doğrudan dahil etmeyin.
//
// ---------------------------------------------------------------------------------------------
//  MİMARİ (sinyal akışı)
// ---------------------------------------------------------------------------------------------
//
//    FireState (ortak yavaş "yanma yoğunluğu" + olay geri beslemesi: çatlak -> alev harlaması)
//        |
//        +--> [1] FireBedLayer      : sürekli yanma gövdesi (220-550 Hz sakin ocak parıltısı)
//        +--> [2] FlameLayer        : 24 sesli kaotik-aperiodik sıcak alev dilleri (350-1060 Hz)
//        +--> [3] CrackleLayer      : 3 ölçekli çok-lifli kuru meşe çıtırtıları (310-6000 Hz)
//        +--> [4] EmberLayer        : 8 sesli yamalı yerel köz / reçine cızırtısı (1.35-3.1 kHz)
//                    |
//                    v
//        FireMasterBus : DC engelleyici -> 4. derece 185 Hz uğultu kalkanı -> 1.45 ms
//                        ileri-bakışlı yumuşak diz sınırlayıcı -> çıkış kazancı
//
//  Motor arayüzü (Engine tarafından kullanılan):
//      void FireplaceSynth::Init();
//      void FireplaceSynth::ProcessSample(float& outL, float& outR);   // 44.1 kHz, örnek başına
//  Motor çıkışı ölçekleme (audio_engine.h): fg = g*(0.35+0.65g)*ambEnv, ardından tanh(sum*0.92).
// ---------------------------------------------------------------------------------------------
#pragma once

#ifndef MORIA_AUDIO_PRIMITIVES_READY
#error "fireplace_synth.h yalnızca audio_engine.h içinden dahil edilmelidir."
#endif

namespace MoriaAudio {

// =============================================================================================
//  PARAMETRELER & OPSİYONEL KARAKTER ÖN AYARLARI
// =============================================================================================
enum FirePreset {
    FIRE_PRESET_COZY   = 0, // Varsayılan: dengeli, sıcak şömine (uyku & odak)
    FIRE_PRESET_CALM   = 1, // Daha sakin kor & yumuşak alev, seyrek çıtırtı
    FIRE_PRESET_LIVELY = 2  // Daha canlı yalaz & belirgin meşe çıtırtısı
};

struct FireParams {
    // Katman kazançları (Faz 4A kalibrasyonu)
    float bedGain     = 0.92f;
    float flameGain   = 0.96f;
    float crackleGain = 1.08f;
    float emberGain   = 1.05f;

    // Olay oranları (olay/sn) — FlameLayer / CrackleLayer / EmberLayer zamanlayıcıları
    float flameLickRate    = 27.0f;  // üst üste binen canlı alev dilleri
    float crackleSmallRate = 11.5f;  // ince çıra / köz çıtırtısı
    float crackleMidRate   = 2.3f;   // kuru kabuk çıtırtısı
    float crackleLargeRate = 0.34f;  // meşe kütük yarılması
    float emberRate        = 4.2f;   // köz/reçine cızırtı fısıltısı

    // FireState
    float intensityHz    = 0.12f;    // yavaş yanma yoğunluğu dalgalanması (sığ tutulmalı!)
    float intensityDepth = 0.08f;    // ±%8 — derin şişme = uğultu hissi
    float flareDecaySec  = 0.35f;    // çatlak sonrası alev harlamasının sönüm süresi
    float flareAttackSec = 0.035f;   // harlama yükselişi (basamaksız; >= 25 ms)

    // Master bus
    float rumbleHpHz  = 185.0f;      // 4. derece uğultu kalkanı kesim frekansı
    float limiterThr  = 0.30f;       // ileri-bakışlı sınırlayıcı tavanı (ProcessSample çıkış ölçeğinde)
    float outputGain  = 1.26f;
};

static inline FireParams MakeFirePreset(FirePreset preset) {
    FireParams p;
    if (preset == FIRE_PRESET_CALM) {
        p.bedGain = 0.88f; p.flameGain = 0.80f; p.crackleGain = 0.78f; p.emberGain = 0.80f;
        p.crackleSmallRate = 7.5f; p.crackleMidRate = 1.3f; p.crackleLargeRate = 0.18f;
        p.emberRate = 2.8f;
    } else if (preset == FIRE_PRESET_LIVELY) {
        p.bedGain = 0.98f; p.flameGain = 1.12f; p.crackleGain = 1.22f; p.emberGain = 1.18f;
        p.flameLickRate = 32.0f;
        p.crackleSmallRate = 15.0f; p.crackleMidRate = 3.1f; p.crackleLargeRate = 0.45f;
        p.emberRate = 5.4f;
    }
    return p;
}

// Katman maskesi (solo dinleme / ölçüm için)
enum FireLayerBits : uint32_t {
    FIRE_LAYER_BED     = 1u << 0,
    FIRE_LAYER_FLAME   = 1u << 1,
    FIRE_LAYER_CRACKLE = 1u << 2,
    FIRE_LAYER_EMBER   = 1u << 3,
    FIRE_LAYER_ALL     = 0xFu
};

// =============================================================================================
//  ALTYAPI (ÇALIŞIR) — zamanlayıcı, ses havuzu, ortak durum
// =============================================================================================

// Poisson olay zamanlayıcısı: üstel dağılımlı aralıklar + minimum boşluk (aşırı yığılmayı önler)
struct PoissonScheduler {
    int countdown = 0;
    int minGap = 0;

    void Init(Rng& r, float ratePerSec, float minGapSec) {
        minGap = (int)(minGapSec * (float)SAMPLE_RATE);
        Schedule(r, ratePerSec);
    }

    void Schedule(Rng& r, float ratePerSec) {
        if (ratePerSec < 1e-4f) { countdown = 0x7FFFFFFF; return; }
        float u = r.Uni01();
        if (u < 1e-4f) u = 1e-4f;
        int n = (int)((-logf(u) / ratePerSec) * (float)SAMPLE_RATE);
        countdown = (n < minGap) ? minGap : n;
    }

    // Örnek başına çağrılır; olay zamanı geldiyse true döner ve bir sonrakini planlar.
    inline bool Tick(Rng& r, float ratePerSec) {
        if (--countdown > 0) return false;
        Schedule(r, ratePerSec);
        return true;
    }
};

// Sabit boyutlu ses havuzu (dinamik bellek yok, ses iş parçacığında güvenli)
// V tipinin `bool active` alanı olmalıdır.
template <typename V, int N>
struct VoicePool {
    V voices[N];

    void Reset() { for (int i = 0; i < N; i++) voices[i].active = false; }

    V* Acquire() {
        for (int i = 0; i < N; i++) if (!voices[i].active) return &voices[i];
        return nullptr; // havuz dolu: olay sessizce düşürülür (patlama/yığılma yerine)
    }

    int ActiveCount() const {
        int c = 0;
        for (int i = 0; i < N; i++) if (voices[i].active) c++;
        return c;
    }

    static int Capacity() { return N; }
};

// Katmanlar arası ortak yanma durumu
struct FireState {
    float intensity = 1.0f;   // ~[1-depth, 1+depth] yavaş yanma canlılığı
    float flare = 0.0f;       // [0..1] çatlak/gaz kaynaklı yerel alev harlaması (pürüzsüz)
    float flarePan = 0.0f;    // harlamanın stereo konumu [-1..1]

    SmoothOU ouIntensity;
    float flareTarget = 0.0f;
    float flareAtk = 0.001f;
    float flareRel = 0.9999f;
    float depth = 0.08f;

    void Init(const FireParams& p) {
        ouIntensity.Init(p.intensityHz);
        depth = p.intensityDepth;
        flareAtk = 1.0f - expf(-1.0f / (p.flareAttackSec * (float)SAMPLE_RATE));
        flareRel = expf(-1.0f / (p.flareDecaySec * (float)SAMPLE_RATE));
        intensity = 1.0f;
        flare = 0.0f;
        flareTarget = 0.0f;
        flarePan = 0.0f;
    }

    // Olaylar (örn. büyük çatlak) alevi besler — hedef basamaklı, çıkış yumuşak (pof yok)
    void Feed(float amount, float pan) {
        flareTarget = fminf(flareTarget + amount, 1.0f);
        flarePan = pan;
    }

    inline void Update(Rng& r) {
        intensity = 1.0f + depth * tanhf(0.7f * ouIntensity.Next(r));
        flareTarget *= flareRel;
        flare += flareAtk * (flareTarget - flare);
        if (flare < 1e-6f) flare = 0.0f;
    }
};

// =============================================================================================
//  KATMANLAR (İSKELET — şimdilik sessiz; Faz 3'te doldurulacak)
// =============================================================================================

// [1] Sürekli yanma gövdesi: alevin kesintisiz, sakin, sıcak "nefesi".
//     205-540 Hz sabit geniş filtre (frekans taraması YOK = rüzgâr uğultusu SIFIR),
//     sığ kaotik mikro-hareket (7-20 Hz) ve FireState::flare ile yumuşak ocak harlaması.
struct FireBedLayer {
    PinkNoise pinkL, pinkR, pinkC;
    Biquad hp1L, hp2L, hp1R, hp2R;
    Biquad lpL, lpR;
    SmoothOU ouMidL, ouMidR;
    SmoothOU ouFlutL, ouFlutR;

    void Init(Rng& r, const FireParams& p) {
        (void)r; (void)p;
        hp1L.SetHighPass(220.0f, 0.5412f); hp2L.SetHighPass(220.0f, 1.3066f);
        hp1R.SetHighPass(226.0f, 0.5412f); hp2R.SetHighPass(226.0f, 1.3066f);
        lpL.SetLowPass(550.0f, 0.62f);     lpR.SetLowPass(535.0f, 0.62f);
        ouMidL.Init(7.2f);   ouMidR.Init(8.8f);
        ouFlutL.Init(15.5f); ouFlutR.Init(19.5f);
    }

    inline void Process(Rng& r, const FireState& st, float& l, float& r_) {
        float mL = tanhf(0.85f * ouMidL.Next(r));
        float mR = tanhf(0.85f * ouMidR.Next(r));
        float fL = tanhf(0.85f * ouFlutL.Next(r));
        float fR = tanhf(0.85f * ouFlutR.Next(r));

        // Büyük çatlak sonrası FireState::flare ilgili tarafa hafifçe sıcaklık katar (basamaksız)
        float flPanL, flPanR;
        EqualPowerPan(st.flarePan, flPanL, flPanR);
        float flareBoostL = 1.0f + 0.35f * st.flare * (0.5f + 0.7f * flPanL);
        float flareBoostR = 1.0f + 0.35f * st.flare * (0.5f + 0.7f * flPanR);

        // Sığ, pürüzsüz kaotik zarf (~0.66..1.14) -> ne ölü statik ne rüzgâr şişmesi
        float envL = (0.88f + 0.12f * mL + 0.08f * fL) * st.intensity * flareBoostL;
        float envR = (0.88f + 0.12f * mR + 0.08f * fR) * st.intensity * flareBoostR;

        float pc = pinkC.Next(r);
        float pL = 0.72f * pinkL.Next(r) + 0.28f * pc;
        float pR = 0.72f * pinkR.Next(r) + 0.28f * pc;

        const float normGain = 0.21f;
        l  = lpL.Process(hp2L.Process(hp1L.Process(pL))) * (normGain * envL);
        r_ = lpR.Process(hp2R.Process(hp1R.Process(pR))) * (normGain * envR);
    }
};

// [2] Alev dilleri: üst üste binen 24 sesli kaotik-aperiodik sıcak yalaz dokusu (340-1150 Hz).
//     Her alev dili kendi 2. derece alçak geçirilmiş beyaz gürültü zarfıyla kırpışır
//     (sinüs LFO/motor tınısı ve düz şelale hışırtısı SIFIR).
struct FlameVoice {
    bool active = false;
    int age = 0, dur = 0;
    float amp = 0.0f;
    float gL = 0.7f, gR = 0.7f;
    float flut1 = 0.0f, flut2 = 0.0f;
    float flutAlpha = 0.002f;
    float flutDepth = 0.45f;
    PinkNoise pink;
    Biquad bpFlame;
};

struct FlameLayer {
    static const int MAX_VOICES = 24;
    VoicePool<FlameVoice, MAX_VOICES> pool;
    PoissonScheduler sched;
    Biquad lpOutL, lpOutR;

    void Init(Rng& r, const FireParams& p) {
        pool.Reset();
        sched.Init(r, p.flameLickRate, 0.007f);
        lpOutL.SetLowPass(2850.0f, 0.62f);
        lpOutR.SetLowPass(2750.0f, 0.62f);
    }

    void SpawnVoice(Rng& r, const FireState& st) {
        FlameVoice* v = pool.Acquire();
        if (!v) return;
        v->active = true;
        v->age = 0;
        v->dur = (int)(r.Range(0.110f, 0.250f) * (float)SAMPLE_RATE);
        float boost = st.intensity * (1.0f + 0.35f * st.flare);
        v->amp = r.Range(0.095f, 0.165f) * boost;
        v->flut1 = r.Range(-0.2f, 0.2f);
        v->flut2 = v->flut1;
        float fHz = r.Range(10.5f, 20.5f);
        v->flutAlpha = 1.0f - expf(-TWO_PI * fHz / (float)SAMPLE_RATE);
        v->flutDepth = r.Range(0.32f, 0.52f);

        v->bpFlame.Reset();
        v->bpFlame.SetBandPass(r.Range(350.0f, 1060.0f), r.Range(0.50f, 0.60f));

        // Büyük çatlak sonrası yeni alev dilleri hafifçe çatlak konumuna çekilir
        float pan = r.Range(-0.46f, 0.46f);
        if (st.flare > 0.05f && r.Uni01() < 0.55f) {
            pan = st.flarePan + r.Range(-0.14f, 0.14f);
        }
        if (pan < -0.68f) pan = -0.68f;
        if (pan >  0.68f) pan =  0.68f;
        EqualPowerPan(pan, v->gL, v->gR);
    }

    inline void Process(Rng& r, const FireState& st, const FireParams& p, float& l, float& r_) {
        float rate = p.flameLickRate * (0.90f + 0.18f * st.intensity + 0.35f * st.flare);
        if (sched.Tick(r, rate)) SpawnVoice(r, st);

        float sumL = 0.0f, sumR = 0.0f;
        for (int i = 0; i < MAX_VOICES; i++) {
            FlameVoice& v = pool.voices[i];
            if (!v.active) continue;
            float ph = (float)v.age / (float)v.dur;
            float w = sinf(PI_F * powf(ph, 0.75f));
            float baseEnv = w * w;

            // 2. derece kaotik-aperiodik türbülans zarfı (periyodik tremolo yok)
            v.flut1 += v.flutAlpha * (r.White() * 3.2f - v.flut1);
            v.flut2 += v.flutAlpha * (v.flut1 - v.flut2);
            float ch = 0.5f + 0.5f * tanhf(v.flut2 * 2.2f);
            float flut = (1.0f - v.flutDepth) + v.flutDepth * ch;

            float s = v.bpFlame.Process(v.pink.Next(r)) * (baseEnv * flut * v.amp);
            sumL += s * v.gL;
            sumR += s * v.gR;
            if (++v.age >= v.dur) v.active = false;
        }

        const float normGain = 1.38f;
        l  = lpOutL.Process(sumL * normGain);
        r_ = lpOutR.Process(sumR * normGain);
    }
};

// [3] Kuru odun çıtırtıları: 3 ölçekli çok-lifli kırılma piramidi (küçük / orta / büyük).
//     Her çatlama 2..8 kritik sönümlü (Q=0.56-0.76) selüloz lifi kopması + Friedlander N-dalgası
//     mikro-şokundan oluşur. Orta ve büyük çatlaklar FireState::Feed() ile alevi besler.
struct CrackleFiber {
    bool active = false;
    int age = 0, pulseLen = 6, maxAge = 28;
    float env = 1.0f, decay = 0.9f, amp = 0.0f;
    float popMix = 0.0f, bodyMix = 0.8f, airMix = 0.28f;
    float sign = 1.0f;
    float gL = 0.7f, gR = 0.7f;
    Biquad bpPop;   // Kuru odun orta-gövde çatlaması (540-940 Hz; <500 Hz küt bası yok)
    Biquad bpBody;  // Kritik sönümlü sıcak odun lifi (680-3900 Hz)
    Biquad hpAir;   // Yumuşak gevrek selüloz havası (1850-6000 Hz)
};

struct CrackleCluster {
    bool active = false;
    int kind = 0;            // 0: ince köz/çıra, 1: kuru kabuk, 2: meşe kütük yarılması
    int fibersLeft = 0;
    int nextFiber = 0;
    bool isFirst = true;
    float pan = 0.0f;
    float baseAmp = 0.0f;
    float curAmp = 0.0f;
    float woodFc = 1400.0f;
};

struct CrackleLayer {
    static const int MAX_FIBERS = 48;
    static const int MAX_CLUSTERS = 12;
    VoicePool<CrackleFiber, MAX_FIBERS> fibers;
    VoicePool<CrackleCluster, MAX_CLUSTERS> clusters;
    PoissonScheduler schedSmall, schedMid, schedLarge;
    Biquad hpOutL, hpOutR, lpOutL, lpOutR;

    void Init(Rng& r, const FireParams& p) {
        fibers.Reset();
        clusters.Reset();
        schedSmall.Init(r, p.crackleSmallRate, 0.008f);
        schedMid.Init(r,   p.crackleMidRate,   0.045f);
        schedLarge.Init(r, p.crackleLargeRate, 0.550f);
        // Sıcak, yuvarlak kuru meşe bandı (310 Hz - 6.0 kHz: küt bas ve sert statik yok)
        hpOutL.SetHighPass(310.0f, 0.65f); hpOutR.SetHighPass(310.0f, 0.65f);
        lpOutL.SetLowPass(6000.0f, 0.707f); lpOutR.SetLowPass(5850.0f, 0.707f);
    }

    void SpawnFiber(Rng& r, float pan, float amp, float popFc, float popMix,
                    float bodyFc, float bodyMix, float airHp, float airMix, float tauSec) {
        CrackleFiber* f = fibers.Acquire();
        if (!f) return;
        f->active = true;
        f->age = 0;
        f->env = 1.0f;
        f->sign = (r.Uni01() < 0.5f) ? 1.0f : -1.0f;
        f->pulseLen = 5 + (int)(r.Uni01() * 6.0f);
        f->decay = expf(-1.0f / (tauSec * (float)SAMPLE_RATE));
        f->amp = amp;
        f->popMix = popMix;
        f->bodyMix = bodyMix;
        f->airMix = airMix;
        f->maxAge = (int)(tauSec * 6.2f * (float)SAMPLE_RATE) + f->pulseLen + 6;
        f->bpPop.Reset(); f->bpBody.Reset(); f->hpAir.Reset();
        if (popMix > 0.0f) f->bpPop.SetBandPass(popFc, 0.58f);
        f->bpBody.SetBandPass(bodyFc, r.Range(0.56f, 0.76f));
        f->hpAir.SetHighPass(airHp, 0.65f);
        if (pan < -0.72f) pan = -0.72f;
        if (pan >  0.72f) pan =  0.72f;
        EqualPowerPan(pan, f->gL, f->gR);
    }

    void StartCluster(Rng& r, FireState& st, int kind) {
        CrackleCluster* c = clusters.Acquire();
        if (!c) return;
        c->active = true;
        c->kind = kind;
        c->isFirst = true;
        c->pan = r.Range(-0.54f, 0.54f);
        c->nextFiber = 0;
        float u = r.Uni01();
        if (kind == 0) {
            // İnce köz / çıra mikro-çıtırtısı
            c->fibersLeft = 1 + (int)(r.Uni01() * 2.4f);
            c->baseAmp = 0.024f + 0.044f * (u * u);
            c->woodFc = r.Range(1150.0f, 2850.0f);
        } else if (kind == 1) {
            // Gevrek kuru kabuk çıtırtısı ("çıtır-çrt!") + hafif alev beslemesi
            c->fibersLeft = 3 + (int)(r.Uni01() * 4.5f);
            c->baseAmp = 0.072f + 0.068f * (u * u);
            c->woodFc = r.Range(860.0f, 2000.0f);
            st.Feed(0.16f + 0.14f * u, c->pan);
        } else {
            // Sıcak kuru meşe kütük yarılması ("çat-çrıt!") + güçlü ama yumuşak alev beslemesi
            c->fibersLeft = 4 + (int)(r.Uni01() * 5.5f);
            c->baseAmp = 0.115f + 0.055f * u;
            c->woodFc = r.Range(680.0f, 1420.0f);
            st.Feed(0.42f + 0.28f * u, c->pan);
        }
        c->curAmp = c->baseAmp;
    }

    inline void Process(Rng& r, FireState& st, const FireParams& p, float& l, float& r_) {
        // 1) Ortak yanma canlılığıyla hafifçe ölçeklenen Poisson tetikleyicileri
        float rateScale = 0.85f + 0.15f * st.intensity;
        if (schedSmall.Tick(r, p.crackleSmallRate * rateScale)) StartCluster(r, st, 0);
        if (schedMid.Tick(r,   p.crackleMidRate   * rateScale)) StartCluster(r, st, 1);
        if (schedLarge.Tick(r, p.crackleLargeRate))             StartCluster(r, st, 2);

        // 2) Aktif kümelerde düzensiz lif-lif çatlak yayılımı (0.7..11 ms)
        for (int i = 0; i < MAX_CLUSTERS; i++) {
            CrackleCluster& c = clusters.voices[i];
            if (!c.active) continue;
            if (--c.nextFiber > 0) continue;

            bool first = c.isFirst;
            c.isFirst = false;
            float a = first ? c.baseAmp : fminf(c.curAmp * r.Range(0.32f, 1.02f), c.baseAmp);
            float fc = c.woodFc * r.Range(0.86f, 1.42f) * (first ? 1.0f : 1.14f);
            if (fc > 3900.0f) fc = 3900.0f;
            float pj = c.pan + r.Range(-0.045f, 0.045f);
            float dtSec;
            if (c.kind == 2) {
                float tau = first ? r.Range(0.00058f, 0.00108f) : r.Range(0.00025f, 0.00060f);
                SpawnFiber(r, pj, a, r.Range(540.0f, 880.0f), first ? 0.44f : 0.10f,
                           fc, first ? 0.96f : 0.78f, r.Range(1850.0f, 3000.0f), 0.30f, tau);
                dtSec = r.Range(0.0008f, 0.0080f) * (first ? 1.0f : 1.45f);
                c.curAmp *= r.Range(0.56f, 0.78f);
            } else if (c.kind == 1) {
                float tau = r.Range(0.00028f, 0.00068f);
                SpawnFiber(r, pj, a, r.Range(600.0f, 940.0f), first ? 0.24f : 0.0f,
                           fc, 0.90f, r.Range(2000.0f, 3300.0f), 0.30f, tau);
                dtSec = r.Range(0.0007f, 0.0064f);
                c.curAmp *= r.Range(0.55f, 0.80f);
            } else {
                float tau = r.Range(0.00018f, 0.00044f);
                SpawnFiber(r, pj, a, 760.0f, 0.0f,
                           fc, 0.82f, r.Range(2150.0f, 3700.0f), 0.25f, tau);
                dtSec = r.Range(0.0007f, 0.0048f);
                c.curAmp *= r.Range(0.57f, 0.83f);
            }
            c.nextFiber = (int)(dtSec * (float)SAMPLE_RATE);
            if (--c.fibersLeft <= 0) c.active = false;
        }

        // 3) Aktif liflerin Friedlander N-dalgası + gürültü uyarımı
        float rawL = 0.0f, rawR = 0.0f;
        for (int i = 0; i < MAX_FIBERS; i++) {
            CrackleFiber& f = fibers.voices[i];
            if (!f.active) continue;
            float nW = 0.0f;
            if (f.age < f.pulseLen) {
                nW = (1.0f - 2.0f * (float)f.age / (float)(f.pulseLen - 1)) * f.sign;
            }
            float noise = r.White() * f.env;
            float exc = noise * 0.88f + nW * 0.36f;
            float pop  = (f.popMix > 0.0f) ? (f.bpPop.Process(exc) * f.popMix) : 0.0f;
            float body = f.bpBody.Process(exc) * f.bodyMix;
            float air  = f.hpAir.Process(noise * 0.72f + nW * 0.38f) * f.airMix;
            float s = (pop + body + air) * f.amp;
            rawL += s * f.gL;
            rawR += s * f.gR;
            f.env *= f.decay;
            if (++f.age >= f.maxAge) f.active = false;
        }

        // 4) Sıcak bant şekillendirme + kendi hattında yumuşak tepe tavanı (master bus'ı pompalamaz)
        float yL = lpOutL.Process(hpOutL.Process(rawL)) * 9.5f;
        float yR = lpOutR.Process(hpOutR.Process(rawR)) * 9.5f;
        const float softCeil = 0.23f;
        l  = softCeil * tanhf(yL / softCeil);
        r_ = softCeil * tanhf(yR / softCeil);
    }
};

// [4] Köz / reçine cızırtısı: seyrek, yamalı, kaotik kırpışmalı sıcak cızırtı fısıltıları.
//     Sabit radyo/yağmur hışırtısı yerine kısa (95-245 ms) yerel köz/özsu fısıltıları üretir.
struct EmberVoice {
    bool active = false;
    int age = 0, dur = 0;
    float amp = 0.0f;
    float gL = 0.7f, gR = 0.7f;
    float flut1 = 0.0f, flut2 = 0.0f;
    float flutAlpha = 0.003f;
    float flutDepth = 0.60f;
    PinkNoise pink;
    Biquad bpWarm;    // 650-1180 Hz hafif sıcak gövde bağı
    Biquad bpSizzle;  // 1350-3100 Hz yerel reçine/köz cızırtısı (Q <= 0.92 -> su pingi SIFIR)
};

struct EmberLayer {
    static const int MAX_VOICES = 8;
    VoicePool<EmberVoice, MAX_VOICES> pool;
    PoissonScheduler sched;
    Biquad lpOutL, lpOutR;

    void Init(Rng& r, const FireParams& p) {
        pool.Reset();
        sched.Init(r, p.emberRate, 0.045f);
        lpOutL.SetLowPass(3600.0f, 0.65f);
        lpOutR.SetLowPass(3500.0f, 0.65f);
    }

    void SpawnVoice(Rng& r, const FireState& st) {
        EmberVoice* v = pool.Acquire();
        if (!v) return;
        v->active = true;
        v->age = 0;
        v->dur = (int)(r.Range(0.095f, 0.245f) * (float)SAMPLE_RATE);
        float boost = st.intensity * (1.0f + 0.55f * st.flare);
        v->amp = r.Range(0.022f, 0.048f) * boost;
        v->flut1 = r.Range(-0.2f, 0.2f);
        v->flut2 = v->flut1;
        float fHz = r.Range(20.0f, 35.0f);
        v->flutAlpha = 1.0f - expf(-TWO_PI * fHz / (float)SAMPLE_RATE);
        v->flutDepth = r.Range(0.48f, 0.76f);

        v->bpWarm.Reset();
        v->bpSizzle.Reset();
        v->bpWarm.SetBandPass(r.Range(640.0f, 1180.0f), 0.65f);
        v->bpSizzle.SetBandPass(r.Range(1350.0f, 3100.0f), r.Range(0.72f, 0.92f));

        float pan = r.Range(-0.52f, 0.52f);
        if (st.flare > 0.06f && r.Uni01() < 0.60f) {
            pan = st.flarePan + r.Range(-0.10f, 0.10f);
        }
        if (pan < -0.70f) pan = -0.70f;
        if (pan >  0.70f) pan =  0.70f;
        EqualPowerPan(pan, v->gL, v->gR);
    }

    inline void Process(Rng& r, const FireState& st, const FireParams& p, float& l, float& r_) {
        float rate = p.emberRate * (0.90f + 0.15f * st.intensity + 0.65f * st.flare);
        if (sched.Tick(r, rate)) SpawnVoice(r, st);

        float sumL = 0.0f, sumR = 0.0f;
        for (int i = 0; i < MAX_VOICES; i++) {
            EmberVoice& v = pool.voices[i];
            if (!v.active) continue;
            float ph = (float)v.age / (float)v.dur;
            float w = sinf(PI_F * powf(ph, 0.78f));
            float baseEnv = w * w;

            // 2. derece kaotik cızırtı kırpışması (sabit beyaz statik değil, canlı reçine cızırtısı)
            v.flut1 += v.flutAlpha * (r.White() * 3.2f - v.flut1);
            v.flut2 += v.flutAlpha * (v.flut1 - v.flut2);
            float ch = 0.5f + 0.5f * tanhf(v.flut2 * 2.2f);
            float flut = (1.0f - v.flutDepth) + v.flutDepth * ch;

            float warm = v.bpWarm.Process(v.pink.Next(r)) * 0.28f;
            float siz  = v.bpSizzle.Process(r.White()) * 0.85f;
            float s = (warm + siz) * (baseEnv * flut * v.amp);
            sumL += s * v.gL;
            sumR += s * v.gR;
            if (++v.age >= v.dur) v.active = false;
        }

        const float normGain = 0.85f;
        l  = lpOutL.Process(sumL * normGain);
        r_ = lpOutR.Process(sumR * normGain);
    }
};

// =============================================================================================
//  MASTER BUS (ÇALIŞIR) — DC engelleme, uğultu kalkanı, ileri-bakışlı yumuşak sınırlayıcı
// =============================================================================================
struct FireMasterBus {
    static const int LA = 64; // ~1.45 ms ileri-bakış (2'nin kuvveti olmalı)

    // DC engelleyici (tek kutuplu ~8 Hz)
    float dcxL = 0.0f, dcyL = 0.0f, dcxR = 0.0f, dcyR = 0.0f, dcR = 0.9989f;
    // 4. derece Butterworth yüksek geçiren (2 x biquad)
    Biquad hp1L, hp2L, hp1R, hp2R;
    // İleri-bakışlı sınırlayıcı
    float bufL[LA] = {};
    float bufR[LA] = {};
    float pk[LA] = {};
    int idx = 0;
    float env = 0.0f, gain = 1.0f;
    float thr = 0.30f, outGain = 1.0f;

    void Init(const FireParams& p) {
        dcR = expf(-TWO_PI * 8.0f / (float)SAMPLE_RATE);
        dcxL = dcyL = dcxR = dcyR = 0.0f;
        hp1L.SetHighPass(p.rumbleHpHz, 0.5412f); hp2L.SetHighPass(p.rumbleHpHz, 1.3066f);
        hp1R.SetHighPass(p.rumbleHpHz, 0.5412f); hp2R.SetHighPass(p.rumbleHpHz, 1.3066f);
        for (int i = 0; i < LA; i++) { bufL[i] = 0.0f; bufR[i] = 0.0f; pk[i] = 0.0f; }
        idx = 0; env = 0.0f; gain = 1.0f;
        thr = p.limiterThr;
        outGain = p.outputGain;
    }

    inline void Process(float inL, float inR, float& outL, float& outR) {
        // 1) DC engelleyici
        float yL = inL - dcxL + dcR * dcyL; dcxL = inL; dcyL = yL;
        float yR = inR - dcxR + dcR * dcyR; dcxR = inR; dcyR = yR;

        // 2) Uğultu kalkanı
        yL = hp2L.Process(hp1L.Process(yL)) * outGain;
        yR = hp2R.Process(hp1R.Process(yR)) * outGain;

        // 3) İleri-bakışlı yumuşak dizli sınırlayıcı (stereo bağlı)
        float dL = bufL[idx], dR = bufR[idx];
        bufL[idx] = yL; bufR[idx] = yR;
        pk[idx] = fmaxf(fabsf(yL), fabsf(yR));
        idx = (idx + 1) & (LA - 1);

        float winMax = 0.0f;
        for (int i = 0; i < LA; i++) if (pk[i] > winMax) winMax = pk[i];
        env = (winMax > env) ? winMax : env * 0.99935f; // ~35 ms toparlanma

        float tg = 1.0f;
        float knee0 = thr * 0.5f;
        if (env > knee0) {
            float kw = thr - knee0;
            tg = (knee0 + kw * tanhf((env - knee0) / kw)) / (env + 1e-9f);
        }
        gain += (tg < gain) ? (tg - gain) * 0.16f : (tg - gain) * 0.002f;

        float ceil_ = thr * 1.05f;
        outL = ceil_ * tanhf(dL * gain / ceil_);
        outR = ceil_ * tanhf(dR * gain / ceil_);
    }
};

// =============================================================================================
//  ŞÖMİNE SENTEZLEYİCİ — Engine'in kullandığı genel arayüz
// =============================================================================================
struct FireplaceSynth {
    Rng rng{ 0xF14E2026u };
    FireParams params;
    uint32_t layerMask = FIRE_LAYER_ALL; // test/solo için

    FireState    state;
    FireBedLayer bed;
    FlameLayer   flame;
    CrackleLayer crackle;
    EmberLayer   ember;
    FireMasterBus bus;

    void Init() {
        state.Init(params);
        bed.Init(rng, params);
        flame.Init(rng, params);
        crackle.Init(rng, params);
        ember.Init(rng, params);
        bus.Init(params);
    }

    inline void ProcessSample(float& outL, float& outR) {
        state.Update(rng);

        float sumL = 0.0f, sumR = 0.0f, l, r;

        // Çıtırtı önce işlenir: bu örnekteki büyük çatlak aynı örnekte FireState'i besleyebilir.
        crackle.Process(rng, state, params, l, r);
        if (layerMask & FIRE_LAYER_CRACKLE) { sumL += l * params.crackleGain; sumR += r * params.crackleGain; }

        bed.Process(rng, state, l, r);
        if (layerMask & FIRE_LAYER_BED)     { sumL += l * params.bedGain;     sumR += r * params.bedGain; }

        flame.Process(rng, state, params, l, r);
        if (layerMask & FIRE_LAYER_FLAME)   { sumL += l * params.flameGain;   sumR += r * params.flameGain; }

        ember.Process(rng, state, params, l, r);
        if (layerMask & FIRE_LAYER_EMBER)   { sumL += l * params.emberGain;   sumR += r * params.emberGain; }

        bus.Process(sumL, sumR, outL, outR);
    }
};

} // namespace MoriaAudio
