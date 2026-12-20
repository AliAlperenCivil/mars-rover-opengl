# Mars Keşif Aracı (Rover) 3B OpenGL Sahnesi

İleri Bilgisayar Grafikleri dersi için **C / OpenGL (GLUT + GLU)** ile geliştirilmiş, harici dosya bağımlılığı olmayan tek `.c` dosyalık ([mars_rover.c](mars_rover.c)) etkileşimli 3B Mars Keşif Aracı ve Kızıl Gezegen Üssü sahnesi.

> **Teslim Notu:** Ders sistemine yalnızca tek başına derlenebilen **`mars_rover.c`** dosyasını yüklemeniz yeterlidir.

---

## Karşılanan Ödev Özellikleri

- **3B Nesne Modelleme:** Küp (`glutSolidCube`), küre (`glutSolidSphere`), silindir (`gluCylinder` + `gluDisk`), koni (`glutSolidCone`) ve çizgi (`GL_LINES`) geometrileri birleştirilerek hiyerarşik Mars Rover ve üs sahnesi oluşturulmuştur.
- **Bağımsız Parça Animasyonu (7 alt parça):**
  1. 6 tekerlek dönüşü (hıza orantılı)
  2. Ön/arka tekerlek direksiyon açısı
  3. 3 eklemli robotik kol (omuz dönüşü, kol kaldırma, kıskaç aç/kapa)
  4. Dönen kamera direği başlığı
  5. Açılıp katlanan sol/sağ güneş panelleri
  6. Bağımsız dönen radar/anten çanağı
  7. Animasyonlu lazer tarama ışını (`GL_LINES`)
- **Klavye ve Fare Kontrolü:** Akıcı `W/A/S/D` sürüşü, her parça için ayrı klavye tuşları, 3 kamera modu, fare/ok tuşu orbit kontrolü ve tek tuş otomatik demo şovu.
- **Arka Plan Tasarımı:** 80×80 segmentli Mars arazisi, keşif kılavuz çizgileri, kraterler, kayalar, ufuk dağları, yıldızlar, yörüngede dönen Phobos/Deimos uyduları, yaşam kubbeli Mars üssü ve atmosfer sisi (`GL_FOG`).
- **Çoklu Aydınlatma (3 Bağımsız OpenGL Işığı):**
  - `GL_LIGHT0`: Mars Güneşi (yönlü ana ışık; Gece/Gündüz geçişli)
  - `GL_LIGHT1`: Rover Ön Spot Farı (araçla birlikte hareket edip dönen spot ışık)
  - `GL_LIGHT2`: Mars Üssü Sinyal Feneri (nabızlı yanıp sönen camgöbeği noktasal ışık)

---

## Derleme ve Çalıştırma

### Windows (VS Code / PowerShell + MSYS2 UCRT64)
`C:\msys64\ucrt64\bin` yolunun `Path` ortam değişkeninde olduğundan emin olun (ekledikten sonra terminali yeniden başlatın):

```powershell
gcc mars_rover.c -o mars_rover.exe -Wall -Wextra -lfreeglut -lopengl32 -lglu32 -lm
.\mars_rover.exe
```

### Linux (GCC + FreeGLUT)
```bash
gcc mars_rover.c -o mars_rover -Wall -Wextra -lglut -lGL -lGLU -lm
./mars_rover
```

---

## Klavye ve Fare Kontrolleri

| Tuş | İşlev |
| :--- | :--- |
| `W` / `S` | Rover ileri / geri sürüş (6 tekerlek hıza bağlı döner) |
| `A` / `D` | Rover sola / sağa yönlendirme (ön-arka tekerlekler açılanır) |
| `J` / `L` | Robotik kol omuz sola / sağa dönüş |
| `I` / `K` | Robotik kol yukarı / aşağı kaldırma |
| `U` / `O` | Robotik kol kıskaç aç / kapa |
| `Q` / `E` | Kamera direği başlığı sola / sağa dönüş |
| `P` | Güneş panellerini aç / katla (yumuşak animasyon) |
| `T` | Radar çanağı dönüşünü başlat / durdur |
| `F` | Lazer tarama ışınını (`GL_LINES`) aç / kapa |
| `1` / `2` / `3` | Işıkları bağımsız aç / kapa (`1`: Güneş, `2`: Spot Far, `3`: Üs Feneri) |
| `N` | Gece / Gündüz atmosfer ve ışık geçişi |
| `C` | Kamera modu değiştir (`ORBIT` / `FOLLOW` / `OVERVIEW`) |
| `Ok Tuşları` / `Sol Fare Sürükle` | Orbit kamerasını döndür |
| `+` / `-` / `Fare Tekerleği` | Yakınlaş / uzaklaş |
| `Space` | Otomatik Demo / Parça Şovu aç / kapa |
| `H` | Ekran üstü HUD rehberini göster / gizle |
| `R` | Sahneyi başlangıç konumuna sıfırla |
| `ESC` | Çıkış |

---

## 2 Dakikalık Canlı Sunum Akışı

1. **0:00 – 0:25 (Genel Sahne & Sürüş):** Uygulamayı aç, fareyle rover etrafında dönerek 3B geometrileri (küp, silindir, küre, koni, çizgi) ve arka plandaki Mars üssünü/kraterleri göster. `W/A/S/D` ile aracı sürerek 6 tekerleğin dönüşünü ve direksiyon açısını göster.
2. **0:25 – 0:55 (Bağımsız Parça Animasyonları):** `J/L`, `I/K`, `U/O` ile robotik kolu, `Q/E` ile kamera başlığını, `P` ile güneş panellerini, `T` ile radarı ve `F` ile lazer tarama çizgisini tek tek hareket ettir (veya `Space` ile hepsini aynı anda çalıştır).
3. **0:55 – 1:25 (Çoklu Işık & Atmosfer):** `N` ile **Gece Modu**'na geç; rover'ı `A/D` ile çevirerek zeminde dönen Spot Farı (`GL_LIGHT1`) ve üs kulesindeki yanıp sönen camgöbeği Feneri (`GL_LIGHT2`) göster. `1`, `2`, `3` tuşlarıyla her ışığı tek tek kapatıp aç.
4. **1:25 – 2:00 (Kamera & Kod İncelemesi):** `C` ile Takip/Genel Bakış kameralarını, `H` ile temiz ekranı göster. Ardından `mars_rover.c` içinde **Bölüm 4** (`setupLightingAndAtmosphere`) ve **Bölüm 6** (`drawRover` hiyerarşik `glPushMatrix`/`glPopMatrix` ağacı) kısımlarını hocaya kısaca gezdir.
