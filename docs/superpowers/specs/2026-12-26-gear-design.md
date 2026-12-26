# Gereç dükkânı, fenerler, cevher tarayıcı

**Durum:** 26 Aralık 2026'da onaylandı ("Onaylıyorum"). Dayanağı `design/game-brief.md`: "Cevher tarayıcı: yakındaki cevherler zeminin içinden parlar" ve "Alet kemeri (1-4): kazma aleti, cevher tarayıcı, duvara takılan 24 fener, satın alınıp kurulmayı bekleyen makineler".

## Ne istiyoruz
- Karanlık çukuru oyuncu aydınlatsın. Fenerler satın alınsın, kendi dükkânında satılsın.
- Dükkân ileride dinamit gibi başka gereçler de satacak. Bugün yalnızca fener satıyor; liste yeni gerece hazır, dinamitin kuralı yazılmadı.
- Nereye kazacağına oyuncu tahminle değil bilgiyle karar versin: tarayıcı yakındaki cevheri gösterir, ama sürekli açık kalmaz.
- Eldekiler tek bakışta görülsün: alet kemeri.

## Karşılaştırılan yollar

### Fenerler nereden gelir

| Yol | Kim yapıyor | Sonucu |
|---|---|---|
| Baştan 24 tane verilir | Kendi prototipimiz | Kullanıcı satın alınsın istedi |
| **Yükseltmelerden ayrı satılan, sayıyla alınan gereç** | [A Game About Digging A Hole](https://jovixie.pages.dev/posts/what-to-upgrade-in-a-game-about-digging-a-hole): lamba ve dinamit böyle satılıyor | **Seçildi** |
| Fener kırılabilir | [Aynı oyunun wiki'si](https://diggingahole.org/wiki/upgrades/) | Alınmadı: fener kaybolmaz, tutunduğu zemin kazılırsa stoğa döner |

### Işık nasıl verilir
24 fener oyuncunun çevresinde yanarken ölçüldü (`crowd` turu, tek başına, RX 6600 XT; ortanca kare / en yavaş %1 / ekran kartı, ms):

| Yol | Ölçüm | Sonucu |
|---|---|---|
| Fener yok | 11,0 / 17,1 / 9,6 | karşılaştırma için |
| **24 gölgesiz ışık** | 12,2 / 17,7 / 10,7 | **Seçildi** |
| 48 gölgesiz ışık | 13,6 / 18,4 / 11,9 | 24 yetiyor |
| 24 MegaLights, gölgeli | 13,3 / 19,8 / 11,8 | Gölgesiz ışık duvardan sızıp rahatsız ederse sıradaki seçenek ([Epic](https://dev.epicgames.com/documentation/en-us/unreal-engine/megalights-in-unreal-engine), [5.8'de kullanıma hazır](https://tomlooman.com/unreal-engine-5-8-performance-highlights/)) |
| 24 gölgeli (VSM) | 23,5 / 28,7 / 21,3 | Kareyi iki katına çıkarıyor |

Bitince denendi: ince bir duvarın öbür yanındaki tünelde üç fenerin ışığı ancak yan yana iki resimde seçiliyor, MegaLights'a gerek kalmadı. Dükkân ile alet kemerinin ölçülebilir bir maliyeti yok (gizliyken 11,9 ve 12,0 ms, açıkken 11,4-12,2 ms).

### Cevher nasıl bulunur

| Yol | Kim yapıyor | Sonucu |
|---|---|---|
| Tuşla açılan üç boyutlu harita | [Deep Rock Galactic](https://gamerant.com/deep-rock-galactic-terrain-scanner-3d-map-icons-exploration/) | Orada mağara hazır; burada tünelleri oyuncu kazıyor |
| **Tuşla bir kez bakmak: yakındaki cevher birkaç saniye zeminin içinden parlar** | Kendi prototipimiz | **Seçildi** |

## Kurallar
Sayılar `KraterTuning.h` içinde, "Gear" ve "Scanner" bölümlerinde.

- **Dükkân:** kampta, fırının solunda. Yalnızca fener satar: tanesi 10 para, en çok 24 (`GearPrice`). Takılı olanlar da sayılır.
- **Fener takmak (3):** sol tık, baktığın yere takar; en çok 5,4 m uzağa (`LampReach`), başka bir fenere en az 1 m (`LampApart`). Elde kaldıkça bir sonrakini takar. Önünde bir makine ya da bina varsa takılmaz.
- **Fener sökmek (X):** baktığın feneri söker; fener makineden önce gelir. Duvarın arkasındaki fener sökülmez.
- **Fener kaybolmaz:** dikenlerinin tutunduğu zemin (`LampGrip`) kazılırsa stoğa döner, kazan kim olursa olsun.
- **Işık:** 12 cd, 12 m, sıcak renk, gölgesiz (`LampGlow`, `LampLight`).
- **Tarayıcı (2 ya da Q):** baştan elinde. 9 m içindeki, kazılmamış en yakın 120 cevheri gösterir. Işık oyuncudan dışarı bir dalga gibi yayılır, 7 saniye sonra söner. Bir taramadan sonraki taramaya kadar 25 saniye geçer; süre taramanın başından sayılır.
- **Tarayıcıyı geliştirmek:** tezgâhta 6 seviye. İlk fiyat 320 para, her seviye 3,5 katı; her seviye 3 m uzağı görür ve bekleme 0,85 katına iner.

| Seviye | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|
| Menzil | 9 m | 12 m | 15 m | 18 m | 21 m | 24 m |
| İki tarama arası | 25 sn | 21 sn | 18 sn | 15 sn | 13 sn | 11 sn |

- **Alet kemeri:** ekranın altında 1 alet, 2 tarayıcı (hazır olana dek dolan çizgiyle), 3 fener ve sayısı, 4 kurulmayı bekleyen makineler.
- **Sesler:** tarama (`Scan`), takma (`LampOn`), sökme (`LampOff`).

### Co-op
Fener stoğu ve takılı fenerler ortaktır, herkes hepsini görür. Alma, takma ve sökme kuranın oyununda olur; iki kişi aynı feneri sökerse ikincisine nedeni söylenir. Taramayı yalnızca tarayan görür: arkadaşın oyunu bütün zemini zaten bildiği için ağdan bir şey istemez.

## Yapı

| Parça | İşi |
|---|---|
| `FKraterGear` | Gereçlerin fiyatı, sayısı; fenerin yeri, sökülmesi, zeminini yitirmesi. Oyundan bağımsız, birim testli |
| `FKraterScan`, `FKraterScanPower` | Neyin bulunduğu, dalga ve sönme, bekleme. Oyundan bağımsız, birim testli |
| `AKraterLamps` | Takılı fenerleri ortak listeden çizer; kuranın oyununda zemini kazılanı stoğa döndürür |
| `UKraterScanner` | Oyuncunun kendi oyununda bulunan cevheri zeminin içinden çizer |
| `UKraterBuilder` | Fener, elde tutulan makineyle aynı yoldan gösterilir ve takılır |
| `AKraterGearShop` | Dükkânın kendisi, tableti ve tabelası |
| `EKraterUpgrade::Scanner`, `EKraterGear` | Listelerin sonuna eklenir: kayıtlar sıraya göre tutar |

Kayıt biçimi 4. sürüm: eski kazılar açılır, eski oyun yeni kaydı açamaz.
