# Dron yuvası

**Durum:** 26 Aralık 2026'da onaylandı ("Devam et" ile araştırma, ardından plana "Başla"). `design/game-brief.md` içindeki uzay makinelerinin ikincisi; asteroit yakalayıcı ve yörünge lazeri ayrı adımlardır.

## Ne istiyoruz
- Matkap çukurun her yerine kurulabilsin: bugün vinç kovasının altında olmayan matkap dolunca durur.
- Vinç ve bant değerini korusun. Vinç ucuz ve güçlü ama yeri sabit, dron zayıf ama her yere yetişir.
- Uçuş uzaktan okunsun: dronun nereye gittiği ve ne taşıdığı bakınca anlaşılsın.

## Karşılaştırılan yollar

### Dron ne kadar güçlü olsun

| Oyun | Ne yapmış | Sonucu |
|---|---|---|
| [Factorio](https://www.factorio.com/blog/post/fff-224) | Robotların taşıma sınırı yok denecek kadar yüksek | Geliştiriciler "çok güçlü" diyor: bant kurmayı anlamsızlaştırıyor. [Testlerinde](https://www.factorio.com/blog/post/fff-225) robotlar dakikada 16,4 bin, en hızlı bant 9,6 bin parça taşımış |
| [Satisfactory](https://satisfactory.wiki.gg/wiki/Drone_Port) | "Uzun menzil, düşük taşıma" | Bant değerini koruyor |
| Kendi prototipimiz | 90 kg ×1,6, 8 seviye, 5 dron | Hesaba göre son seviye tek yuva 30 matkap boşaltır; oyunda en çok 8 matkap var |
| **Seçilen** | 160 kg ×1,2, 6 seviye, 3 dron | Yuva, kendi döneminin bir ila dört matkabına yetişir |

### Nereden uçsun

| Yol | Sonucu |
|---|---|
| Tünellerin içinden yol bularak | Değişen zeminde her an yeniden hesap; duvara giren dron |
| **Düz yukarı, yatay, düz aşağı** | **Seçildi:** ucuz, takılmaz, herkesin oyununda aynı. Üstü kapalı yere inemez; bunu söyler |

### Co-op'ta nasıl gösterilsin

| Yol | Sonucu |
|---|---|
| Yerini sürekli göndermek | 9 dron için saniyede 90 yer; arada düzeltme ister |
| **Görevini ve kalkış saatini göndermek** | **Seçildi:** uçuş başına bir haber. Yol, saatin bir fonksiyonu olduğundan her oyun onu kendisi çizer |

## Kurallar
Sayılar `KraterTuning.h` içinde, "Nest" bölümünde. Oynandıktan sonra değişebilir.

- **Satın alma:** makine satıcısında, kilidi 30 bin, ilki 35 bin, her yenisi 5 katı, en çok 3 yuva.
- **Yer:** çukurun dışında, bandın arkasındaki düz zeminde; kampın olduğu yanda değil. İki yuva yan yana sığmıyorsa kurulmaz ve nedeni yazar. **X** söker, dronların taşıdığı yük fırına gider.
- **İş:** boştaki dron, haznesi en dolu olan makineye gider. Bir makineye aynı anda tek dron gider. Dronun ya da makinenin alabileceğinin en az yarısı (`DroneLeast`) birikmeden kalkmaz; durmuş matkabın kalanını da alır.
- **Nereden alır:** otomatik matkaptan, ve bandı olmayan vinç ile köstebek haznesinden. Bir vincin kovası matkaba yetişiyorsa ona gitmez.
- **Üstü kapalıysa:** gökyüzünü görmeyen matkaba inemez. Matkabın ve yuvanın yanında bu yazar.
- **Uçuş:** `DroneCruise` (9 m) yüksekliğe düz çıkar, yatay gider, düz iner. Her dronun yüksekliği ayrıdır: yan yana ya da üst üste uçmazlar. Yalnızca biri yükselirken bir başkasının hattından geçebilir; üç yuvayla ölçülen en yakın geçiş 63 cm, dakikada birkaç kez. Kalkışta hızlanır, varışta yavaşlar.
- **Alma ve boşaltma:** makineye konmaz. Üstünde `DroneHold` (2) saniye durur, toprağı ışıkla çeker; fırının önünde de böyle bırakır. Para bıraktığı anda gelir.
- **İşi bitince:** hemen yeni iş arar, yoksa yuvadaki yerine döner.
- **Geliştirme:** satıcıda 6 seviye, ilki 20 bin, her seviye 2,5 katı.
- **Co-op:** kuranın oyunu dronları çalıştırır, arkadaşların oyunu gösterir.
- **Hile:** "Hızlı makineler" dronları da hızlandırır.

| Seviye | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|
| Yuva başına dron | 1 | 1 | 2 | 2 | 3 | 3 |
| Dron başına kg | 160 | 192 | 230 | 276 | 332 | 398 |
| Hız (m/sn) | 9 | 9,9 | 10,9 | 12 | 13,2 | 14,5 |
| Fiyatı | | 20 bin | 50 bin | 125 bin | 312,5 bin | 781 bin |

Ölçülen: 1. seviyede tek dron, 20 m derindeki matkaptan saniyede 9,2 kg getirir. Aynı seviyedeki matkap 2,7 kg keser, yani bir dron üçüne yetişir. Dokuz dron uçarken bir kare, yuvasız kalabalığa göre yarım ila bir buçuk milisaniye uzar (12,1–12,9 yerine 13,5 ms).

Prototipten farkı: dibe inen matkabı dron taşımaz. Matkabın yeri oyuncunun kararıdır ve çukurun şeklini belirler.

## Yapı

| Parça | İşi |
|---|---|
| `FKraterFlight` | İki yer arasındaki yol: köşeleri yuvarlak, hızlanıp yavaşlayan. Verilen anda dronun nerede olduğunu söyler |
| `FKraterNestWork` | Dronların görevleri, iş seçimi, yükün alınıp verilmesi. Oyundan bağımsız, birim testli |
| `FKraterSite::PlaceNest` | Nereye kurulabileceği |
| `AKraterNest` | Yerde duran makine, dronlarıyla. Makineleri işe çevirir, fırına verir, her dronu gösterir |

Görevler yuvanın kendi saatine göre tutulur: herkesin paylaştığı saat, artı hızlandırılan makinelerin kazandığı süre. Kayıtta yalnızca dronların yükü durur; açılan kazıda dronlar yuvadan kalkar ve ellerindekini önce fırına götürür. Kayıt biçimi 7. sürüm: eski kazılar yuva kilitli açılır, eski oyun yeni kaydı açamaz.
