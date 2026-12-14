# Changelog

## 1.1.0
- **Film Kalitesinde Durin'in Kapıları (Peter Jackson LOTR)**:
  - 4 oktavlı FBM gürültü ve arduvaz damarlarıyla prosedürel Moria kaya dokusu ve ay ışığı vinyeti (32-bit DIB).
  - 3 katmanlı sinematik Ithildin ışıması (turkuaz dış aura, camgöbeği ışıma, beyaz-buz çekirdek).
  - Sütunlara S-kıvrımlarıyla sarılan ve ortadaki arayüzü çerçeveleyen lir formunda Telperion ve Laurelin ağaçları.
  - Saat yönünde kesintisiz akan dış Tengwar rün koridoru ve iç kemer yazıtı ("Im Narvi hain echant...").
  - Elmas dilimli Durin Tacı, çekiç-örs, 7 parıldayan iğne yıldız, 8 köşeli Fëanor Yıldızı ve dinamik "C/J" Celebrimbor/Narvi usta mührü.
- **Estetik Elf/Cüce Kristal UI & Buton Animasyon Motoru (`src/ui_widgets.h`)**:
  - Dikdörtgen Win32 alt butonları kaldırılarak sıfır flicker, anti-aliased **Birleşik GDI+ Canvas UI Motoru**'na geçildi.
  - **Ana Aksiyon Butonu (Elf Kalkanı / Kristal Mühür):** Pahlı kanatlı form, yan elmas klipsler, çevre hattında dolaşan çift yıldız kıvılcımı, hover ay ışığı süpürmesi (*specular sheen*), basma esnemesi (*press squash*), radyal tıklama dalgası (*click ripple*) ve Başlat (camgöbeği) ↔ İptal (kor kızılı) yumuşak renk geçişi.
  - **Hazır Süre Çipleri (15/30/45/60/90 dk):** Obsidyen cam ray üzerinde yay fiziğiyle kayan Ithildin seçim halosu, pahlı mücevher çipler, hover ışığı ve tıklama dalgaları.
  - **Dakika Giriş Madalyonu:** Fëanor Yıldızı üzerinde odaklanınca parlayan pahlı Elf madalyonu ve `"mellon"` yazıldığında mistik saat önizlemesi.
  - **Ayarlar Kapsülü & Çekmece Kontrolleri:** 0° ↔ 180° pürüzsüz dönen ok, kanat çizgileri, kademeli kayarak belirme (*staggered reveal*), kayan **TR | EN** bölünmüş dil rozeti, animasyonlu Ithildin toggle switch ve kristal elmas tutamaçlı opaklık kaydırıcısı (fare tekerleği destekli).
  - **İlerleme Çubuğu & Durum Metni:** Yuvarlatılmış cam oluk, yumuşak interpolasyonlu dolgu, akan parıltı, lider uçta elmas kıvılcımı ve durum değişikliklerinde yumuşak belirme.
- **Gerçek Native Monitör Hz VSync Motoru (`DwmFlush`) & Performans**:
  - Win32 `SetTimer` (10ms / ~64Hz) sınırı kaldırılarak doğrudan DWM VBlank sinyaline kilitlenen özel `DwmFlush()` VSync zamanlayıcı iş parçacığına geçildi (60Hz / 120Hz / 144Hz / 165Hz / 240Hz / 360Hz+ sıfır judder).
  - Tüm animasyonlar delta-time (`dt`) tabanlı hale getirilerek her yenileme hızında birebir tutarlı tempo sağlandı.
  - Kalıcı arka tampon (`g_backDC`/`g_backBmp`), önbellekli kapı kırpma bölgesi (`g_clipRgn`) ve önbellekli başlık parıltı bölgesi (`g_titleClipRgn`) ile her karede kernel GDI tahsisi tamamen kaldırıldı.
  - DWM `WS_EX_LAYERED` gecikmesini önleyen donanımsal `COLORKEY` + RAM içi kırpma ile görev çubuğuna tam oturan sıfır takılmalı ayarlar açılış/kapanış animasyonu.
- **Bugfixler & Güvenilirlik**:
  - Arka plan FIFO `shutdown.exe` komut kuyruğu ile Başlat/İptal tıklandığında UI donması giderildi.
  - Panel açılış/kapanış ve ayarlar animasyonları tek döngüde birleştirildi; yumuşak kapanış solması eklendi.
  - Başka pencere üstteyken yanlış hover tetiklenmesi (`WindowFromPoint`), etkileşim anında `ID_AUTOHIDE` kesintisi, aktif sayaçta `Enter` ile yanlışlıkla iptal, 100+ saat taşması ve Bezier genişletici dikey çizgi hataları giderildi.
  - Klavye odak döngüsü (`Tab`/`Shift+Tab`, `Space`, `Enter`, `Yukarı/Aşağı`), `WM_DISPLAYCHANGE` desteği ve etkileşimli alanlarda `IDC_HAND` imleci eklendi.
  - MinGW ve MSVC için CMake derleme konfigürasyonu güncellendi (`gdiplus`, `comctl32`, `winmm`, `dwmapi`).

## 1.0.0
- Tepsi paneli (flyout) olarak yeniden tasarlandı: kapı kemeri biçimli, kayma/solma animasyonlu.
- Hazır süre düğmeleri (15/30/45/60/90), fare tekerleğiyle süre ayarı, ilerleme çubuğu, kapanış saati.
- Tepsi simgesi duruma göre değişir; tooltip'te kalan süre; sağ tık hızlı menüsü.
- Geri sayım uygulama yeniden başlasa da sürer (bilgisayar yeniden başlatıldıysa sürmez).
- Programatik Durin Kapısı süslemeleri: Elfçe yazıt şeridi, ağaçlar, yedi yıldız, taç, çekiç ve örs.
- Tek örnek, DPI desteği, küçük ekranlarda otomatik ölçekleme, Explorer yeniden başlarsa simgenin dönmesi.
- Düzeltmeler: GDI nesne sızıntısı, yanlış pencere boyutu, kaydırıcı titremesi, tırnaksız başlangıç yolu,
  `shutdown.exe` için tam yol, Enter ile yanlışlıkla iptal, yazı tipi yoksa yedek font.
