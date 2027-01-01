<div align="center">

# M O R I A S

### *Durin'in Kapıları — Uyku Zamanlayıcısı, Ortam Alarmı ve Tam Ekran Sığınak*

*Söyle dost ve dinlen.*<br>
Monitörünün doğal yenileme hızında saf C++17 ve GDI+ ile çizilen hafif Windows tepsi sığınağı — Uyku zamanlayıcısı, ortam Alarmları, gerçek zamanlı 44.1 kHz Şömine + 3 Modlu Yağmur DSP ve Tam Ekran Durin Kapıları bir arada.

<br>

[![Platform](https://img.shields.io/badge/platform-Windows%207--11-87E1FF?style=flat-square&labelColor=0D1520&logo=data%3Aimage%2Fsvg%2Bxml%3Bbase64%2CPHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCAyNCAyNCIgZmlsbD0ibm9uZSIgc3Ryb2tlPSIjODdFMUZGIiBzdHJva2Utd2lkdGg9IjIiIHN0cm9rZS1saW5lY2FwPSJyb3VuZCIgc3Ryb2tlLWxpbmVqb2luPSJyb3VuZCI%2BPHJlY3QgeD0iMiIgeT0iMyIgd2lkdGg9IjIwIiBoZWlnaHQ9IjE0IiByeD0iMiIvPjxwYXRoIGQ9Ik04IDIxaDhNMTIgMTd2NCIvPjwvc3ZnPg%3D%3D)](#-indirme-ve-kurulum)
[![C++17](https://img.shields.io/badge/C%2B%2B-17%20%C2%B7%20Win32%2FGDI%2B-87E1FF?style=flat-square&labelColor=0D1520&logo=cplusplus&logoColor=87E1FF)](#-kaynaktan-derleme)
[![Lisans](https://img.shields.io/badge/lisans-MIT-87E1FF?style=flat-square&labelColor=0D1520&logo=opensourceinitiative&logoColor=87E1FF)](LICENSE)
[![İndir](https://img.shields.io/badge/indir-v1.2.0-F5C96B?style=flat-square&labelColor=0D1520&logo=github&logoColor=F5C96B)](https://github.com/qu3zel/MoriaS/releases/tag/v1.2.0)
[![Canlı Demo](https://img.shields.io/badge/canl%C4%B1%20demo-web%20s%C4%B1%C4%9F%C4%B1na%C4%9F%C4%B1-87E1FF?style=flat-square&labelColor=0D1520&logo=googlechrome&logoColor=87E1FF)](https://qu3zel.github.io/MoriaS/)
[![Derleme](https://img.shields.io/github/actions/workflow/status/qu3zel/MoriaS/build.yml?branch=main&style=flat-square&label=derleme&labelColor=0D1520&color=87E1FF&logo=githubactions&logoColor=87E1FF)](https://github.com/qu3zel/MoriaS/actions/workflows/build.yml)

<br>

[English](README.md) &nbsp;|&nbsp; **Türkçe**

[Canlı İnteraktif Demo](https://qu3zel.github.io/MoriaS/) &nbsp;·&nbsp;
[v1.2.0 İndir](https://github.com/qu3zel/MoriaS/releases/tag/v1.2.0) &nbsp;·&nbsp;
[Özellikler](#-özellikler) &nbsp;·&nbsp;
[Ses Motoru](#-gerçek-zamanlı-441-khz-prosedürel-ses-motoru) &nbsp;·&nbsp;
[Kullanım](#-kullanım-ve-kısayollar) &nbsp;·&nbsp;
[Derleme](#-kaynaktan-derleme) &nbsp;·&nbsp;
[Mimari](#-mimari-ve-proje-yapısı)

<br>

<img src="res/preview.png" alt="M.O.R.I.A. Durin'in Kapıları Tepsi Paneli" width="380">

<sub><i>Tamamen prosedürel Win32 / GDI+ çizimi — sıfır görsel dosyası, sıfır ses dosyası, ~728 KB tek taşınabilir çalıştırılabilir dosya.</i></sub>

</div>

---

> [!WARNING]
> ### ⚠️ ÖNEMLİ — Orijinal `M.O.R.I.A.` Başlığı İçin `Ringbearer` Yazı Tipi Gerekir
>
> Yazı tipi lisansı nedeniyle **`ringbearer.ttf` / `RINGM__.TTF` Windows sürüm paketine eklenmemiştir**.
> **`ringbearer.ttf` dosyasını indirip kurmazsanız veya `MoriaS.exe` ile aynı klasöre koymazsanız, `M.O.R.I.A.` başlık fontu *Georgia* fontuna düşer.**
>
> **Orijinal görünüm için (10 saniye):**
> 1. **Ringbearer** fontunu indirin (Pete Klassen): [dafont.com/ringbearer.font](https://www.dafont.com/ringbearer.font)
> 2. Arşivden çıkan **`ringbearer.ttf`** (veya **`RINGM__.TTF`**) dosyasını **`MoriaS.exe` ile aynı klasöre koyun** veya sağ tıklayıp Windows'a **Yükle** deyin.

---

## Neden M.O.R.I.A.?

Çoğu uyku zamanlayıcısı ya sade bir komut satırı aracıdır ya da gece boyunca RAM ve CPU tüketen 150 MB'lık Electron uygulamalarıdır. **M.O.R.I.A.** tam tersi yaklaşımı benimser: her kaya damarı, parlayan Elf rünü, uçuşan Ithildin tozu, kuru meşe çıtırtısı ve araç tavanına vuran yağmur damlası yerleşik Windows API'leri ve saf C++17 ile gerçek zamanlı hesaplanır.

| Özellik | M.O.R.I.A. (`v1.2.0`) | Klasik Web / Electron Araçları |
| :--- | :--- | :--- |
| **Dosya Boyutu** | **~728 KB** tek taşınabilir `.exe` | 80 – 200 MB kurulum paketi |
| **Çalışma Bağımlılıkları** | **Sıfır** (yerleşik Win32, GDI+, DWM, WinMM) | Gömülü Chromium + Node.js |
| **Boşta / Tepsi CPU Kullanımı** | **%0** (VSync ve ses iş parçacıkları uyur) | Arka planda çalışan motorlar |
| **Animasyon Akıcılığı** | **Doğal Monitör Hz** (`DwmFlush` 60–360+ Hz) | Sabit 60 Hz veya zamanlayıcı titremesi |
| **Ses Dosyası Boyutu** | **0 KB** (44.1 kHz canlı fiziksel DSP sentezi) | Döngü ek yeri belli olan MP3/OGG kayıtları |
| **Gizlilik ve Telemetri** | **%100 Çevrimdışı** (sıfır ağ isteği, sıfır izleme) | Güncelleme / analitik sunucu çağrıları |

---

## Özellikler

### 1. Çift Protokol: Uyku ↔ Alarm
Durin'in Kapıları tepsi paneli içinde **Telperion Camgöbeği** (**Uyku**) ile **Laurelin Altını** (**Alarm**) arasında pürüzsüz renk geçişiyle çalışır:

- **4 Güç Eylemi (`Ayarlar → Güç`):**
  | Eylem | Davranış |
  | :--- | :--- |
  | **Kapat** *(varsayılan)* | `%SystemRoot%\System32\shutdown.exe -s -t <sn>` komutunu arka plan kuyruğuyla arayüzü dondurmadan planlar. |
  | **Uyku (Suspend)** | Bilgisayarı `powrprof.dll` (`SetSuspendState`) üzerinden uyku moduna geçirir. |
  | **Hazırda Beklet (Hibernate)** | `SE_SHUTDOWN_NAME` yetkisiyle hazırda bekletir (kapalıysa güvenle Uyku moduna düşer). |
  | **Ekran + Ses Kapat** | Bilgisayarı kapatmadan ekranları kapatır (`SC_MONITORPOWER`) ve ortam sesini susturur. |
- **Akıllı Uyku Özellikleri:**
  - **Son 3 dk Ses Sönümü** *(opsiyonel, varsayılan AÇIK)* — uykunun son 3 dakikasında (kısa sayaçlarda orantılı) ortam sesini karesel eğriyle yumuşakça sıfıra indirir.
  - **Medyayı Otomatik Duraklat** *(opsiyonel, varsayılan AÇIK)* — süre dolduğunda `VK_MEDIA_PLAY_PAUSE` ile açık video veya müziği duraklatır.
  - **Tek Tık `+15 dk` Uzatma** — aktif uyku sayacına ana Elf kalkanı butonundan, Tam Ekran Sığınak çubuğundan veya tepsi sağ tık menüsünden anında 15 dakika ekler.
- **Entegre Alarm Modu:**
  - Dakika (`5 / 15 / 30 / 45 / 60 dk`) veya doğrudan hedef saat (`SS:DD`, yaz saati güvenli) kabul eder.
  - Fare tekerleği ve yön tuşlarıyla hem dakika hem `SS:DD` saatini adımlar (`±5 dk`, `Shift` ile `±1 dk`).
  - Ayarlanabilir ses düzeyi (`%0–%100`), otomatik ortam kısma (`%15`'e düşürme), nabız atan arayüz, **Sustur (`Esc`)** ve **+5 dk Ertele** ile **3 prosedürel alarm melodisi** çalar.
- **`mellon` Sürprizi:**
  - Uyku dakika kutusuna `mellon` yazıp **Enter**'a basarak Durin'in Kapılarını açabilir ve bekleyen tüm Windows kapatma protokollerini (`shutdown.exe -a`) anında iptal edebilirsin.

### 2. Tam Ekran Uyku Sığınağı ve Durin Partikülleri
- **Yerel Çözünürlüklü Durin'in Kapıları** veya saat okunurluğunu koruyan yumuşak kozmik haleli **Özel Görsel** modu.
- **Gece Karartma Perdesi (`%0–%75`)** — Ayarlar çekmecesinden veya Tam Ekran alt çubuğundan anlık ayarlanabilir.
- **Çoklu Monitör Gece Karartması** *(opsiyonel, varsayılan AÇIK)* — Sığınak açıldığında diğer tüm ekranları senkronize karartır (`Alt+Tab` ve `Esc` uyumlu).
- **Gizlenen Cam Kontrol Çubuğu (Dock)** — 3.5 sn fare hareketsizliğinden sonra gizlenir; `+15 dk` uzatma, Şömine/Yağmur kontrolleri, karartma sürgüsü ve hızlı çıkış (`Esc`, çift tık, `Alt+F4`) sunar.
- **Doğal Hz Durin Partikülleri (`src/particles.h`)** — uçuşan Ithildin tozları, 4 köşeli yıldız parıltıları, yükselen şömine korları ve dış yağmur çizgileri.

### 3. Doğal Hz DWM VSync ve Elf Kristali Arayüzü
- **Gerçek Monitör Yenileme Hızı (`DwmFlush`)**: Win32'nin 10 ms'lik zamanlayıcısı yerine doğrudan monitör VBlank sinyaline kilitlenen `DwmFlush()` iş parçacığı ile 60–360+ Hz ekranlarda sıfır titreme.
- **Sıfır Flicker Birleşik Canvas (`src/door_art.h`, `src/ui_widgets.h`)**: Önbellekli 32-bit DIB tamponları, pahlı sekizgen madalyonlar, ay ışığı süpürmeli Elf kalkanı butonu, yay fizikli süre çipleri ve kristal elmas kaydırıcılar.
- **Özel Temalı Tepsi Menüsü ve Diyaloglar (`src/tray_menu.h`, `src/moria_dialog.h`)**: Standart Windows pencereleri yerine pahlı M.O.R.I.A. kristal menü ve onay diyalogları (`Tab / Ok / Enter / Esc` ve **Per-Monitor DPI v2** destekli).
- **Küresel Kısayol (`Ctrl+Alt+M`)** *(opsiyonel, varsayılan AÇIK)*: Herhangi bir uygulamadan paneli açıp kapatır veya Tam Ekran Sığınağı kapatır.

---

## Gerçek Zamanlı 44.1 kHz Prosedürel Ses Motoru

M.O.R.I.A. içinde **hiçbir `.wav`, `.mp3` veya `.ogg` dosyası yoktur**. Tüm sesler üçlü tamponlu WinMM `waveOut` üzerinden **44.1 kHz 16-bit stereo** olarak canlı sentezlenir; aygıt değişikliklerinden otomatik toparlanır ve sessizken **%0 CPU** kullanır.

> Ses motorunun tarayıcı demosunu **[M.O.R.I.A. Canlı Web Sitesi](https://qu3zel.github.io/MoriaS/#soundscape)** üzerinden hemen dinleyebilirsin.

### 4 Katmanlı Fiziksel Şömine (`src/fireplace_synth.h`)

`v1.2.0` sürümünde rüzgâr uğultusunu, patlama/kliplemeyi, klavye tıkırtısını ve sabit parazit hışırtısını tamamen yok etmek için sıfırdan inşa edildi:

```mermaid
flowchart LR
    State["FireState\n(yavaş canlılık ±%8 + yumuşak harlama)"] --> C["CrackleLayer\n3 ölçekli çok-lifli kuru meşe\n310 Hz – 6.0 kHz"]
    C -- "Feed(amount, pan)" --> State
    State --> B["FireBedLayer\nSıcak ocak gövdesi\n220 – 550 Hz"]
    State --> F["FlameLayer\n24 kaotik-aperiodik alev dili\n350 – 1060 Hz"]
    State --> E["EmberLayer\n8 yerel reçine cızırtısı\n1.35 – 3.1 kHz"]
    C --> Mix["Stereo Miks"]
    B --> Mix
    F --> Mix
    E --> Mix
    Mix --> Bus["FireMasterBus\nDC Engelleyici → 4. Derece 185 Hz HPF\n→ 1.45 ms İleri-Bakış Yumuşak Sınırlayıcı"]
    Bus --> Out["WinMM 44.1 kHz Stereo Çıkış"]
```

- **Sıfır Uğultu (`<200 Hz = %2.4`)**: 4. derece `185 Hz` Butterworth yüksek geçiren kalkanı ve sabit taramasız filtreler rüzgâr/baca uğultusunu tamamen önler.
- **Sıfır Patlama (`0 Clip`, `Pop>26dB = 0.00/sn`)**: 64 örneklik (~1.45 ms) stereo-bağlı ileri-bakışlı yumuşak diz sınırlayıcı, `%100` seste bile kuru meşe çıtırtılarını patlatmadan korur.
- **Doğal Canlı Hareket**: Periyodik sinüs LFO yerine 2. derece alçak geçirilmiş beyaz gürültüyle gerçek kaotik-aperiodik alev kırpışması üretir.

### 3 Modlu Yağmur ve Alarm Melodileri (`src/audio_engine.h`)

| Motor | Modlar / Melodiler | Akustik Model |
| :--- | :--- | :--- |
| **Yağmur** | **Araç İçi** *(varsayılan)* | Granüler Poisson kabin mikro-tıpırtı yatağı + 4 bölgeli darbeli damla fiziği (keçe sönümlü çelik tavan, PVB lamine ön cam, yan camlar, kaput) + 2.4 m³ sedan kabin yansımaları. |
| **Yağmur** | **Hafif Yağmur** | Açık hava yaprak/pervaz tıpırtısı ve narin Minnaert su kabarcığı rezonansı. |
| **Yağmur** | **Fırtına** | Stereo savrulan sağanak perdesi, yoğun su çarpmaları ve uzak kanyon yankılı gök gürültüsü. |
| **Sahneler** | **Gece Yolu** · **Ocak** · **Fırtına** | *Ayarlar → Ses* altında 180 ms yumuşak çapraz geçişli tek tık ortam profilleri. |
| **Alarm** | **Mithril Çan** *(varsayılan)* · **Elf Arpı** · **Khazad-dûm Borusu** | Sıfır-`sinf` kompleks döndürücülü harmonik sentez, 4 sn yumuşak uyanış rampası ve otomatik ortam kısma. |

---

## Kullanım ve Kısayollar

| İşlem | Nasıl |
| :--- | :--- |
| **Paneli Aç / Kapat** | Tepsi simgesine sol tık veya `Ctrl+Alt+M` (*Ayarlar → Genel*) |
| **Mod Değiştir** | Kapının üstündeki **Uyku** / **Alarm** anahtarına tıkla |
| **Süreyi Hızlı Ayarla** | Hazır çip seç (`15 / 30 / 45 / 60 / 90 dk`) veya fare tekerleğini kaydır (`±5 dk`, `Shift + Tekerlek` ile `±1 dk`) |
| **Başlat** | Dakika (veya Alarm'da `SS:DD`) gir → **Enter** ya da Elf Kalkanı butonuna tıkla |
| **Aktif Uykuyu Uzat** | Ana panel, Tam Ekran dock veya tepsi sağ tık menüsünde **`+15 dk`** tıkla |
| **Bekleyen Kapatmayı İptal Et** | Uyku kutusuna `mellon` yazıp **Enter**'a bas |
| **Güç Eylemi ve Alarm Tonu** | *Ayarlar → Güç* altından Kapat/Uyku/Hazırda/Ekran, Son 3 dk Sönüm, Medya Duraklat, Alarm Sesi ve Melodisi seç |
| **Ses ve Sahneler** | *Ayarlar → Ses* altından Şömine, Yağmur modları, ses sürgüleri ve hazır sahneleri yönet |
| **Tam Ekran Sığınak** | *Ayarlar → Ekran* içinden etkinleştir veya **Tam Ekranı Önizle** tıkla (`Esc` / çift tık / `Alt+F4` ile çık) |
| **Çalan Alarmı Sustur** | `Esc`, `Enter` veya **Sustur** (ya da **+5 dk Ertele**) |
| **Uygulamadan Çık** | Tepsi sağ tık → **Çıkış** (aktif uyku veya alarm varsa M.O.R.I.A. onay penceresi açılır) |

> [!CAUTION]
> **Güç Eylemi** varsayılan olarak **Kapat** seçiliyken Uyku modu `shutdown.exe -s -t <saniye>` çalıştırır. Süre dolduğunda Windows açık uygulamaları **kaydetmeyi sormadan** kapatır — kapatma zamanlayıcısını başlatmadan önce çalışmalarını kaydet veya **Uyku (Suspend)** / **Ekran + Ses Kapat** seçeneğini kullan.

---

## İndirme ve Kurulum

1. Güncel **`MoriaS.exe`** dosyasını **[GitHub Releases (v1.2.0)](https://github.com/qu3zel/MoriaS/releases/tag/v1.2.0)** sayfasından indir.
2. *(Önerilen)* [dafont.com/ringbearer.font](https://www.dafont.com/ringbearer.font) adresinden **`ringbearer.ttf`** dosyasını indirip `MoriaS.exe` yanına koy veya Windows'a yükle.
3. `MoriaS.exe` dosyasına çift tıkla — kurulum veya yönetici izni gerekmeden sistem tepsisinde açılır.

---

## Kaynaktan Derleme

### Gereksinimler
- **Windows 7 / 8 / 10 / 11**
- **CMake ≥ 3.15**
- **Visual Studio 2019 / 2022 (MSVC)** *veya* **MinGW-w64 (GCC 9+, C++17)**

### Seçenek A — MSVC (x64)
```bat
cmake -S . -B build -A x64
cmake --build build --config Release
:: Çıktı: build\Release\moria.exe
```

### Seçenek B — MinGW-w64 (CMake)
```bash
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
# Çıktı: build/moria.exe
```

### Seçenek C — Tek Komutla Sıkı MinGW-w64 Derlemesi
```powershell
windres res/moria.rc -O coff -o moria_res.o
g++ -std=c++17 -O2 -s -Wall -Wextra -Werror -Wshadow -Wundef -mwindows -static -static-libgcc -static-libstdc++ src/main.cpp moria_res.o -o MoriaS.exe -luser32 -lgdi32 -lshell32 -ladvapi32 -lole32 -lgdiplus -ldwmapi -lwinmm -lcomdlg32 -lshlwapi -lmsimg32 -lcomctl32
```

Tüm kaynak dosyalar UTF-8'dir; `CMakeLists.txt`, MSVC'ye `/utf-8` bayrağını otomatik geçirir.

---

## Mimari ve Proje Yapısı

```text
MoriaS/
├── src/
│   ├── main.cpp              Uygulama çekirdeği: flyout pencere, Uyku/Alarm protokolü, DWM VSync, tepsi
│   ├── door_art.h            Prosedürel Durin'in Kapıları çizimi (FBM kaya dokusu, GDI+ Ithildin ışıması)
│   ├── ui_widgets.h          Pahlı Elf kristali butonlar, halolar, anahtarlar, kaydırıcılar ve dalgalar
│   ├── audio_engine.h        44.1 kHz stereo WinMM motoru, 3 modlu Yağmur DSP ve 3 Alarm melodisi
│   ├── fireplace_synth.h     4 katmanlı fiziksel Şömine motoru (ocak, alev, çıtırtı, köz, sınırlayıcı)
│   ├── particles.h           Doğal Hz Durin partikül sistemi (Ithildin tozları, yıldız, kor, yağmur)
│   ├── fullscreen_mode.h     Tam Ekran Uyku Sığınağı, çoklu monitör karartma ve gizlenen cam dock
│   ├── tray_menu.h           Özel M.O.R.I.A. temalı tepsi sağ tık bağlam menüsü
│   └── moria_dialog.h        Özel M.O.R.I.A. temalı onay diyalogları
├── res/
│   ├── moria.ico             Çoklu çözünürlüklü uygulama ve tepsi simgesi
│   ├── moria.manifest        Per-Monitor DPI v2 ve Windows uyumluluk manifesti
│   ├── moria.rc              Sürüm bilgisi ve gömülü kaynaklar
│   └── preview.png           Arayüz önizleme görseli
├── docs/                     GitHub Pages interaktif web sitesi ve canlı Web Audio demosu
├── tools/
│   └── make_icon.py          res/moria.ico dosyasını yeniden üretir (Pillow gerekir)
├── .github/workflows/
│   └── build.yml             Otomatik MSVC x64 CI derleme ve GitHub Release yayını
├── CMakeLists.txt            Çapraz derleyici CMake yapılandırması (MSVC ve MinGW-w64)
└── CHANGELOG.md              Tam sürüm geçmişi
```

### Arka Planda Nasıl Çalışır?
- **Duvar Saati Doğruluğu:** Geri sayım gerçek sistem saatinden hesaplanır; zamanlayıcı gecikmesi veya uyku/uyanma kayma oluşturmaz.
- **Yeniden Başlatma Güvenliği:** Ayarlar ve aktif sayaç `HKCU\Software\MORIA` altında tutulur (diske ayar dosyası yazılmaz). Kayıtlı sayaç yalnızca sistem açılış zamanı eşleşirse sürdürülür; yeniden başlatma sonrası sürpriz kapanma olmaz.
- **Windows ile Başla:** `HKCU\Software\Microsoft\Windows\CurrentVersion\Run\MORIA` anahtarıyla tırnaklı dosya yolu kullanarak temizce yönetilir.
- **Tek Örnek ve Explorer Kurtarma:** Tek örnek kilidiyle çift pencere açılmasını engeller; Explorer yeniden başlarsa (`TaskbarCreated`) tepsi simgesini otomatik geri getirir.

---

## Gizlilik ve Kaldırma

- **Sıfır ağ isteği, sıfır telemetri, sıfır arka plan servisi.**
- **Kaldırmak için:** Ayarlardan *Windows ile Başla*'yı kapat, tepsi simgesine sağ tıklayıp **Çıkış** de ve `MoriaS.exe` dosyasını sil. İstersen `HKCU\Software\MORIA` kayıt defteri anahtarını da silebilirsin.

---

## Katkı ve Sürüm Geçmişi

Tam sürüm geçmişi için [CHANGELOG.md](CHANGELOG.md) dosyasına bakabilirsin. Issue ve pull request'ler memnuniyetle karşılanır — lütfen Windows çekirdeğini harici bağımlılıksız (yalnızca yerleşik Win32 / GDI+ / DWM / WinMM API'leri) ve `-Wall -Wextra -Werror -Wshadow -Wundef` bayraklarıyla sıfır uyarılı tut.

---

## Lisans ve Uyarı

Kod **[MIT Lisansı](LICENSE)** ile yayınlanmıştır.

Bu, resmî olmayan ve ticari amaç taşımayan bir hayran projesidir; Tolkien Estate'e veya *Yüzüklerin Efendisi*'nin herhangi bir hak sahibine bağlı değildir, onlarca onaylanmamıştır. *Moria*, *Durin'in Kapıları*, *Ithildin*, *Telperion*, *Laurelin* ve *mellon* gibi adlar saygı duruşu olarak kullanılmıştır; uygulamadaki tüm görseller ve sesler kod ile prosedürel olarak üretilmiştir.
