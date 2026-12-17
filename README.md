# ciftlik-oyunu
Pamukkale Üniversitesi Bilgisayar Mühendisliği Bölümü 1. Sınıf Algoritma ve Programlama dersi için hazırladığımız final projesi.

C programlama dili ve **Raylib** kütüphanesi kullanılarak geliştirilmiş, 8x8 ızgara tabanlı 2D çiftlik ve kaynak yönetimi simülasyon oyunudur.

## 🎮 Oyun Hakkında
Oyuncu; belirli bir başlangıç sermayesi ve günlük enerji hakkı ile tarlasında boş parsellere farklı türde ürünler eker, bitkilerini sular, günleri ilerleterek büyümelerini sağlar ve hasat ettiği ürünleri pazar yerinde satarak sermayesini büyütmeye çalışır.

## ⚙️ Temel Mekanikler
* **Arazi Yapısı:** Harita; ekilebilir toprak (`0`), taş/engel (`1`) ve su kanalı (`2`) olmak üzere 3 farklı zemin tipinden oluşur.
* **Enerji Sistemi:** Her gün belirli bir enerji hakkı bulunur. Ekim, sulama ve hasat işlemleri enerji harcar; enerjiyi yenilemek ve büyümeyi ilerletmek için sonraki güne geçilmelidir.
* **Büyüme Aşamaları:** Ekilen tohumlar **Tohum → Filiz → Olgun** olmak üzere 3 aşamadan geçer. Bitkilerin bir sonraki güne geçerken büyüyebilmesi için o gün sulanmış olmaları gerekir.
* **Ekonomi ve Pazar Yeri:** Her ürünün ayrı tohum alış ve ürün satış fiyatı vardır. Hasat edilen ürünler ambara eklenir ve pazar yerinde tekil olarak (`1-5`) veya toplu halde (`S`) satılabilir.

## 🕹️ Kontroller
| Tuş | İşlev |
| :--- | :--- |
| **Yön Tuşları** | Tarla üzerinde imleci hareket ettirme |
| **1 - 5** | Ekim için tohum seçme / Pazar yerinde ilgili ürünü tekil satma |
| **E** | Seçili parsele tohum ekme veya olgunlaşmış ürünü hasat etme |
| **S** | Ekili bitkiyi sulama / Pazar yerinde tüm ürünleri toplu satma |
| **SPACE** | Günü sonlandırma ve sonraki güne geçme |
| **P** | Pazar yerini açma / kapatma |

# Yapılacaklar Listesi
- [x] Ana oyun altyapısı
- [x] Oyun rehberi ve filigranlar
- [x] Enum tabanlı oyun durum kontrolü
- [x] Kod tabanını fonksiyonlara ayırma
- [x] Pazar Yeri'ne Bubble Sort entegresi
- [x] İstenilen alana pointer parametreli fonksiyonun eklenmesi
- [x] Dosyaya yazma ve dosyadan okuma işlemleri ve Katalog typedef ile projeye entegresi

# Geliştirenler
- [@serhanari](https://github.com/serhanari) İsmail Serhan Arı
- [@Bilal-newuser](https://github.com/Bilal-newuser) Ahmet Bilal Kurt
