# M.O.R.I.A. — Durin'in Kapıları Uyku ve Alarm Sığınağı

*Söyle dost ve gir.* · 🌐 **[Canlı Web Sitesi ve İnteraktif Demo](https://qu3zel.github.io/MoriaS/)** · 🇬🇧 [English README](README.md)

![Moria Tepsi Arayüzü](res/preview.png)

Bilgisayarı geri sayımla kapatan uyku zamanlayıcısını (**Uyku** modu), entegre **Alarm** protokolünü, gerçek zamanlı stereo **Şömine + 3 Modlu Yağmur** ses motorunu, Durin partiküllerini ve tam ekran **Uyku Sığınağı**'nı tamamen Win32 / GDI+ kodunda birleştiren hafif Windows tepsi uygulaması.

> **Durum:** Windows 7 / 8 / 10 / 11. Tek `.exe`, kurulum yok, harici bağımlılık yok, yönetici hakkı gerekmez.

> [!WARNING]
> ### ⚠️ ÖNEMLİ — Orijinal `M.O.R.I.A.` Başlığı İçin `Ringbearer` Yazı Tipi Gerekir!
>
> Yazı tipi lisansı nedeniyle **`ringbearer.ttf` / `RINGM__.TTF` bu depoya ve GitHub Releases bölümüne eklenmemiştir**.
> **`ringbearer.ttf` (veya `RINGM__.TTF`) dosyasını indirip kurmazsanız / uygulamanın yanına koymazsanız, `M.O.R.I.A.` başlık fontu yanlış görünecektir** (standart *Georgia* fontuna düşer).
>
> **Orijinal görünüm için (10 saniye):**
> 1. **Ringbearer** fontunu indirin (Pete Klassen): [dafont.com/ringbearer.font](https://www.dafont.com/ringbearer.font)
> 2. Arşivden çıkan **`ringbearer.ttf`** (veya **`RINGM__.TTF`**) dosyasını **`MoriaS.exe` ile aynı klasöre koyun** veya sağ tıklayıp Windows'a **Yükle** deyin.

## Özellikler

- **Tepsi paneli ve Modlar (`Uyku` ↔ `Alarm`)** — simgenin yanında veya isteğe bağlı küresel kısayolla (`Ctrl+Alt+M`) açılır, *Telperion* camgöbeği (**Uyku**) ve *Laurelin* altını (**Alarm**) arasında akıcı renk geçişi yapar; aktif uyku sırasında tek tık **`+15 dk` uzatma** sunar, başka yere tıklayınca veya `Esc` ile kapanır.
- **Güç Eylemleri ve Akıllı Uyku (`Ayarlar → Güç`)** — **Kapat** (*Varsayılan*), **Uyku (Suspend)**, **Hazırda Beklet (Hibernate)** veya **Ekran + Ses Kapat** arasında seçim; ayrıca isteğe bağlı **Son 3 dk Ses Sönümü** (*Varsayılan: AÇIK*) ve **Medyayı Duraklat** (*Varsayılan: AÇIK*).
- **Alarm Protokolü** — dakika (`5/15/30/45/60 dk`) veya hedef saat (`SS:DD`) kabul eder; fare tekerleği/yön tuşlarıyla hem dakika hem `SS:DD` saatini adımlar, süre dolunca ortam sesini kısarak **3 prosedürel melodiden** (**Mithril Çan**, **Elf Arpı**, **Khazad-dûm Borusu**) seçileni ayarlanabilir **Alarm Sesi** (`%0–%100`) ile çalar (**Sustur (`Esc`)** ve **+5 dk**).
- **Gerçek Zamanlı 44.1 kHz Stereo Fiziksel DSP Ses Motoru** — sıfır gömülü ses dosyası; kapalıyken %0 CPU tüketir, tek tık hazır sahneler (**Gece Yolu**, **Ocak**, **Fırtına**) içerir:
  - **Şömine (`src/fireplace_synth.h`)**: 4 katmanlı fiziksel yanma motoru — uğultusuz sıcak ocak gövdesi, 24 sesli kaotik-aperiodik alev dilleri, 3 ölçekli çok-lifli kuru meşe çıtırtıları, yerel köz/reçine cızırtısı ve 1.45 ms stereo ileri-bakışlı yumuşak sınırlayıcı (sıfır klipleme, sıfır patlama, sıfır uğultu).
  - **Yağmur (3 Mod)**: **Araç İçi** (*Varsayılan* — granüler mikro-tıpırtı, 4 bölgeli keçe sönümlü tavan/ön cam/yan cam/kaput damlaları, 2.4 m³ kabin akustiği), **Hafif Yağmur** ve **Fırtına** (rüzgâr + uzak gök gürültüsü).
- **Tam Ekran Uyku Sığınağı ve Çoklu Monitör Karartma** — isteğe bağlı tam çözünürlüklü *Durin'in Kapıları* veya özel görsel modu (okunurluk halesi destekli), gece ekran karartması (`%0–%75`), çoklu monitörlerde **Diğer Ekranları Karart** (*Varsayılan: AÇIK*) ve `+15 dk` uzatmalı, 3.5 sn sonra gizlenen cam kontrol çubuğu. `Esc`, çift tık, `Alt+F4` veya çubuktan çıkılabilir.
- **Ekran Hz hızında akıcı animasyonlar ve Durin partikülleri** — DWM `DwmFlush` VSync zamanlamasıyla 60–360+ Hz monitörlerde çalışan 4 sekmeli (`Genel | Güç | Ses | Ekran`) kristal arayüz, Ithildin tozları, yıldız parıltıları, korlar ve yağmur çizgileri.
- **Sağlam ve hafif** — duruma göre değişen tepsi simgesi, canlı kalan süre, uygulama kapanıp açılınca süren uyku zamanlayıcısı, tek örnek, **Per-Monitor DPI v2** uyumu ve sıfır GDI sızıntısı.

## Kullanım

| İşlem | Nasıl |
|---|---|
| Paneli aç / kapat | Tepsi simgesine sol tık veya `Ctrl+Alt+M` (*Ayarlar → Genel*) |
| Mod değiştir | Üstteki **Uyku** / **Alarm** anahtarına tıkla |
| Başlat | Dakikayı (veya Alarm'da `SS:DD` saatini) seç → büyük düğme ya da `Enter` |
| Aktif uykuyu uzat | Ana panelde, tam ekran dock'ta veya tepsi menüsünde **`+15 dk`** tıkla |
| Güç eylemi ve Alarm sesi | *Ayarlar → Güç* içinden Kapat/Uyku/Hazırda/Ekran, Ses Sönümü, Medya Duraklat, Alarm Sesi ve Melodisi seç |
| İptal / Sustur | Aktifken ana düğmeye bas, çalarken `Esc` ile sustur veya sağ tık menüsü |
| Bekleyen kapatmayı iptal et | Uyku kutusuna `mellon` yazıp düğmeye bas |
| Tam Ekran Sığınak | *Ayarlar → Ekran* içinden aç (*Diğer Ekranları Karart* dahil) veya **Tam Ekranı Önizle** (`Esc` ile çık) |
| Ses kontrolü ve Sahneler | *Ayarlar → Ses* veya tam ekran alt çubuğundan Şömine/Yağmur/Mod ve hazır sahneleri (*Gece Yolu / Ocak / Fırtına*) seç |
| Çıkış | Tepsi sağ tık → *Çıkış* (aktif uyku veya alarm varsa sorulur) |

> ⚠️ **Dikkat:** Uyku modu `shutdown.exe -s -t <saniye>` kullanır. Süre dolunca Windows açık uygulamaları
> **kaydetmeden** kapatır. Uyku zamanlayıcısını başlatmadan önce işlerini kaydet.

## İndir / Derle

`MoriaS.exe` dosyasını [Releases](../../releases) sayfasından ya da son CI çıktısından alabilir veya kendin derleyebilirsin.

### Gereksinimler
- CMake ≥ 3.15
- Visual Studio 2019/2022 (MSVC) **veya** MinGW-w64 (GCC 9+)

### MSVC
```bat
cmake -S . -B build -A x64
cmake --build build --config Release
:: -> build\Release\moria.exe
```

### MinGW-w64
```bash
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build
# -> build/moria.exe
```

Kaynaklar UTF-8'dir; CMake, MSVC'ye `/utf-8` bayrağını otomatik verir. MSVC ile elle derlerken `/utf-8` ekle.

### Gerekli başlık fontu (`ringbearer.ttf`)
> [!IMPORTANT]
> `M.O.R.I.A.` başlığı **Ringbearer** (Pete Klassen) fontunu kullanır. Ayrı yazı tipi lisansı nedeniyle bu depoya veya Releases bölümüne **eklenmemiştir**. **`ringbearer.ttf` indirilmediği takdirde `M.O.R.I.A.` başlık fontu yanlış görünecektir** (*Georgia* fontuna düşer).
>
> [dafont.com/ringbearer.font](https://www.dafont.com/ringbearer.font) adresinden indirip `ringbearer.ttf` dosyasını `MoriaS.exe`'nin yanına koyun (veya Windows'a yükleyin).

## Nasıl çalışır

- Başlatınca `%SystemRoot%\System32\shutdown.exe -a`, ardından `-s -t <saniye>` çalışır; iptal `-a` çalıştırır.
- Ekrandaki geri sayım duvar saatine göre hesaplanır, kayma yapmaz.
- Ayarlar ve çalışan zamanlayıcı kullanıcıya özel `HKCU\Software\MORIA` altında tutulur; "Windows ile başla"
  `HKCU\Software\Microsoft\Windows\CurrentVersion\Run\MORIA` anahtarıdır. Hiçbir dosya yazılmaz.
- Kayıtlı zamanlayıcı yalnızca sistem açılış zamanı eşleşirse sürdürülür; yeniden başlatma sonrası sürpriz kapanma olmaz.

## Kaldırma
Panelin ayarlarından *Windows ile Başla*'yı kapat, tepsi menüsünden çık, `MoriaS.exe`'yi sil.
İstersen `HKCU\Software\MORIA` anahtarını da sil.

## Proje yapısı
```
src/main.cpp             uygulama: pencere, tepsi, modlar, DWM VSync, protokol mantığı
src/door_art.h           Durin Kapısı çizimleri (GDI / GDI+)
src/ui_widgets.h         Elf kristali düğmeler, anahtarlar, kaydırıcılar ve animasyonlar
src/audio_engine.h       44.1 kHz stereo DSP ses motoru (3 Mod Yağmur, 3 Alarm Melodisi, WinMM)
src/fireplace_synth.h    4 katmanlı fiziksel Şömine motoru (ocak, alev, çıtırtı, köz, sınırlayıcı)
src/particles.h          Durin tema partikülleri (Ithildin, yıldız, kor, yağmur)
src/fullscreen_mode.h    Tam Ekran Uyku Sığınağı ve cam kontrol çubuğu
src/tray_menu.h          M.O.R.I.A. temalı Elf kristali sistem tepsisi sağ tık menüsü
src/moria_dialog.h       M.O.R.I.A. temalı Elf kristali onay diyalogları
res/                     ikon, manifest, sürüm kaynağı, önizleme görseli
tools/make_icon.py  res/moria.ico dosyasını yeniden üretir (Pillow gerekir)
```

## Katkı
Issue ve pull request'ler memnuniyetle karşılanır. Lütfen harici bağımlılıksız kalsın (yalnızca yerleşik Windows Win32 + GDI / GDI+ / DWM API'leri).

## Lisans ve uyarı
Kod: [MIT](LICENSE).

Bu, resmî olmayan ve ticari amaç taşımayan bir hayran projesidir; Tolkien Estate'e veya *Yüzüklerin
Efendisi*'nin herhangi bir hak sahibine bağlı değildir, onlarca onaylanmamıştır. *Moria*, *Durin'in
Kapıları*, *ithildin* ve *mellon* gibi adlar saygı duruşu olarak kullanılmıştır; tüm görseller özgündür
ve kodla çizilmiştir. Yazı tipleri bu depoyla dağıtılmaz.
