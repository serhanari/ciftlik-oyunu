# ciftlik-oyunu

Pamukkale Üniversitesi Bilgisayar Mühendisliği Bölümü 1. Sınıf Algoritmalar ve Programlama dersi için hazırladığımız dönem projesi.

C programlama dili ve **Raylib** kütüphanesi kullanılarak geliştirilmiş, 8x8 ızgara tabanlı 2D çiftlik ve kaynak yönetimi simülasyon oyunudur.

![Oynanış](gameplay.gif)

## 🎮 Oyun Hakkında

Oyuncu; `100 TL` başlangıç sermayesi ve günlük `10` enerji hakkı ile tarlasında boş parsellere farklı türde ürünler eker, bitkilerini sular, günleri ilerleterek büyümelerini sağlar ve hasat ettiği ürünleri pazar yerinde satarak 10 gün sonunda sermayesini büyütmeye çalışır.

## ⚙️ Temel Mekanikler

- **Arazi Yapısı:** Harita; ekilebilir toprak (`0`), taş/engel (`1`) ve su kanalı (`2`) olmak üzere 3 farklı zemin tipinden oluşur ve her yeni oyunda rastgele oluşturulur.
- **Enerji Sistemi:** Her gün `10` enerji hakkı bulunur. Ekim, sulama ve hasat işlemleri `1` enerji harcar; enerjiyi yenilemek ve büyümeyi ilerletmek için sonraki güne geçilmelidir.
- **Büyüme Aşamaları:** Ekilen tohumlar **Tohum → Filiz → Olgun** olmak üzere 3 aşamadan geçer. Bitkilerin bir sonraki güne geçerken büyüyebilmesi için o gün sulanmış olmaları gerekir.
- **Ekonomi ve Pazar Yeri:** Her ürünün ayrı tohum alış ve ürün satış fiyatı vardır. Ekim yaparken seçili üründen ambarda varsa öncelikle ambardan kullanılır, yoksa sermayeden tohum satın alınır. Hasat edilen ürünler ambara eklenir; pazar yerinde miktara göre sıralı listelenir ve tekil (`1-5`) veya toplu halde (`S`) satılabilir.
- **Oyun Sonu Koşulu:** Oyun `10` gün tamamlandığında veya en ucuz tohumu alacak bakiye kalmayıp tarlada ve ambarda da hiç ürün bulunmadığında sona erer.
- **Kalıcılık ve Oyun Geçmişi:** Oyun sonu istatistikleri, sıralı ürün dökümü ve gün gün sermaye takibi `ciftlik_defteri.txt` dosyasına kaydedilir. Açılış ekranında `I` tuşu ile geçmiş oyunlar arasında sayfalandırma yapılabilir.
- **Otomatik Dosya Kontrolü:** Oyun açıldığında `arazi.txt`, `fiyatlar.txt` ve `ciftlik_defteri.txt` dosyaları mevcut değilse varsayılan içerikleriyle otomatik olarak oluşturulur.

## 🕹️ Kontroller

| Tuş             | İşlev                                                                                       |
| :-------------- | :------------------------------------------------------------------------------------------ |
| **Yön Tuşları** | Tarla üzerinde imleci hareket ettirme / Geçmiş oyunlar menüsünde (`←` `→`) sayfa değiştirme |
| **1 - 5**       | Ekim için tohum seçme / Pazar yerinde ilgili ürünü tekil satma                              |
| **E**           | Seçili parsele tohum ekme veya olgunlaşmış ürünü hasat etme                                 |
| **S**           | Ekili bitkiyi sulama / Pazar yerinde tüm ürünleri toplu satma                               |
| **SPACE**       | Günü sonlandırma ve sonraki güne geçme                                                      |
| **P**           | Pazar yerini açma / kapatma                                                                 |
| **I**           | Açılış ekranında oyun geçmişi / istatistikler menüsünü açma / kapatma                       |
| **ESC**         | Oyunu duraklatma / duraklatmadan çıkma                                                      |
| **ENTER**       | Oyunu başlatma (Açılış ekranı) / Yeni oyun başlatma (Duraklatma ve Oyun Bitti ekranları)    |

## 📂 Veri Dosyaları

- **`arazi.txt`:** 8x8 boyutunda zemin tiplerini (`0`: Toprak, `1`: Taş/Engel, `2`: Su Kanalı) tutar.
- **`fiyatlar.txt`:** Varsayılan 5 ürünün (Buğday, Mısır, Domates, Patates, Çilek) bilgilerini `UrunID UrunAdi TohumAlisFiyati UrunSatisFiyati` formatında tutar.
- **`ciftlik_defteri.txt`:** Oynanan oyun sayısı, en yüksek sermaye, son oyunda oynanan gün/sermaye bilgilerini ve her oyun için sıralı ürün dökümü ile 10 günlük sermaye geçmişini saklar.

## 🛠️ Derleme ve Çalıştırma

Gereksinimler: **GCC / MinGW-w64** ve **raylib 5.x**

**Linux:**

```bash
gcc main.c -o main -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
./main
```

**Windows:**

```bash
gcc main.c -o main.exe -I"C:/raylib/w64devkit/include" -L"C:/raylib/w64devkit/lib" -lraylib -lopengl32 -lgdi32 -lwinmm
main.exe
```

# Geliştirenler

- [@serhanari](https://github.com/serhanari) İsmail Serhan Arı
- [@Bilal-newuser](https://github.com/Bilal-newuser) Ahmet Bilal Kurt
