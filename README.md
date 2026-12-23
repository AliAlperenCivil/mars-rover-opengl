# Witcher 3: Geralt of Rivia & Kaer Morhen Avlusu — 3B OpenGL Sahnesi

Bu branch (`geralt-witcher`), İleri Bilgisayar Grafikleri dersi için **C / OpenGL (GLUT + GLU)** ile geliştirilmiş, harici dosya bağımlılığı olmayan tek `.c` dosyalık ([geralt_witcher.c](geralt_witcher.c)) etkileşimli 3B **Geralt of Rivia & Kaer Morhen** sahnesini içerir. Önceki Mars Rover sahnesi ([mars_rover.c](mars_rover.c)) karşılaştırma amacıyla korunmuştur.

> **Teslim Notu:** Ders sistemine yalnızca seçtiğiniz tek `.c` dosyasını (ör. **`geralt_witcher.c`**) yüklemeniz yeterlidir.

---

## Geralt Sahnesi — Karşılanan Ödev Özellikleri

- **3B Nesne Modelleme:** Küp (`glutSolidCube`), küre (`glutSolidSphere`), silindir (`gluCylinder` + `gluDisk`), koni (`glutSolidCone`), tel kafes (`glutWireSphere`) ve çizgi (`GL_LINES`) geometrileriyle Kaer Morhen zırhlı Geralt (beyaz at kuyruklu saç, sarı kedi gözleri, sol göz yarası, kırmızı gözlü Kurt madalyonu, kupa kancası, sağ omuzda paralel Çelik ve Gümüş kılıçlar) modellenmiştir.
- **Bağımsız Parça Animasyonu:**
  1. 2 eklemli bacaklar (kalça + diz) ve karşıt kol salınımıyla yürüyüş döngüsü
  2. Sırttaki kınlardan bağımsız çekilip sağ ele geçen Çelik (`Z`) ve Gümüş (`X`) kılıçlar + çapraz savurma (`F`)
  3. Bağımsız kafa (`Q/E`), gövde (`Y/B`), sağ omuz (`I/K`), sağ dirsek (`U/O`), sol kol (`J/L`) kontrolleri
  4. Sol elden fışkıran **Igni** ateş konisi (`G`), dönen yarı saydam **Quen** altın kalkanı (`V`), savaş duruşu (`P`) ve titreşen Kurt madalyonu (`T`)
  5. Kılıçla yakında vurulunca sallanan ahşap talim mankeni ve yükselen köz parçacıkları
- **Arka Plan Tasarımı:** Taş döşeli Kaer Morhen avlusu, mazgallı kale surları, meşaleli kemerli kapı, gözetleme kulesi, taş çemberli titreşen kamp ateşi, 12 çam ağacı, kayalar, ufukta Mavi Dağlar, 180 yıldız, dolunay ve atmosfer sisi (`GL_FOG`).
- **Çoklu Aydınlatma (3 Bağımsız OpenGL Işığı):**
  - `GL_LIGHT0` (`1`): Dolunay / Alacakaranlık güneşi (yönlü ana ışık; `N` ile geçiş)
  - `GL_LIGHT1` (`2`): Titreşen sıcak turuncu Kamp Ateşi (mesafe zayıflamalı noktasal ışık)
  - `GL_LIGHT2` (`3`): Geralt'a bağlı dinamik Witcher İşareti / Madalyon ışığı (Igni'de turuncu, Quen'de altın, madalyon uyarısında kırmızı)

### Derleme ve Çalıştırma (`geralt_witcher.c`)

#### Windows (VS Code / PowerShell + MSYS2 UCRT64)
```powershell
gcc geralt_witcher.c -o geralt_witcher.exe -Wall -Wextra -lfreeglut -lopengl32 -lglu32 -lm
.\geralt_witcher.exe
```

#### Linux (GCC + FreeGLUT)
```bash
gcc geralt_witcher.c -o geralt_witcher -Wall -Wextra -lglut -lGL -lGLU -lm
./geralt_witcher
```

### Klavye ve Fare Kontrolleri (`geralt_witcher.c`)

| Tuş | İşlev |
| :--- | :--- |
| `W` / `S` | İleri / geri yürüyüş |
| `A` / `D` | Sola / sağa dönüş |
| `Z` / `X` | **Çelik Kılıç** / **Gümüş Kılıç** çek veya kınına koy |
| `F` | Kılıç savurma (slash) animasyonu (talim mankeni yakınında mankeni sallar) |
| `G` / `V` | **Igni** alev işareti / **Quen** altın kalkan aç-kapa |
| `Q` / `E` · `Y` / `B` | Kafa çevirme · gövde döndürme |
| `I` / `K` · `U` / `O` · `J` / `L` | Sağ omuz · sağ dirsek · sol kol bağımsız kontrol |
| `P` / `T` | Savaş duruşu · Kurt madalyonu titreşim/parlama |
| `1` / `2` / `3` · `N` | Işık anahtarları (`1`: Ay, `2`: Kamp Ateşi, `3`: İşaret) · Gece/Alacakaranlık |
| `C` · `Oklar` / `Fare` · `+`/`-` | 3 kamera modu (`ORBIT`/`PORTRAIT`/`COURTYARD`) · Orbit · Zoom |
| `Space` · `H` · `R` · `ESC` | Otomatik demo · HUD aç/kapa · Sıfırla · Çıkış |

---

# Mars Keşif Aracı (Rover) 3B OpenGL Sahnesi (Korunan Alternatif)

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
