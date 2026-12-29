# Asteroit yakalayıcı ve yörünge lazeri

**Durum:** 27 Aralık 2026'da onaylandı ("bu planla başla"). `design/game-brief.md` içindeki uzay makinelerinin son ikisi; geçit ve dron yuvası daha önce yapıldı.

## Ne istiyoruz
- Oyun bitirilebilsin. Bugün toprak paradan önce tükeniyor (aşağıda ölçüldü).
- İkisi de gökten gelsin ve uzaktan okunsun: taşın nereye düştüğü, ışının nereyi kestiği bakınca anlaşılsın.
- Çukurun şekli oyuncunun kararı kalsın.
- Yakalayıcının haznesinde gerçek bir yük dursun: planlanan parça hırsızı uzaylının çalacağı bir şey olsun.

## Ölçülen sorun
Kazı alanının tamamı, kristalleriyle ve fırın geliştirilmeden (27 Aralık 2026):

| Katman | Ton | Değeri | Kilosu |
|---|---|---|---|
| Toz | 76 | 29 bin | 0,4 |
| Kil | 102 | 88 bin | 0,9 |
| Mavi kaya | 127 | 338 bin | 2,7 |
| Bazalt | 152 | 1,12 milyon | 7,3 |
| Meteor demiri | 152 | 2,85 milyon | 18,7 |
| Boşluk camı | 178 | 8,05 milyon | 45,2 |

Toplam 12,5 milyon, en iyi fırınla (×3,2) 40 milyon. Bütün satın almalar 87 milyon, bunun 44 milyonu son alet. Zemini tüketmeyen bir gelir olmadan oyun bitirilemez.

## Karşılaştırılan yollar

### Asteroit nasıl kazandırsın

| Yol | Sonucu |
|---|---|
| Prototipteki gibi doğrudan para | Basit; ama ortada taşınacak ve çalınacak bir şey yok |
| **Gerçek parça** ([Factorio: Space Age](https://factorio.com/blog/post/fff-385) taşı kolla yakalayıp içinde biriktirir) | **Seçildi:** haznede birikir, dron ya da oyuncu taşır, dolunca bekler |

### Lazer nereye ateş etsin

| Yol | Sonucu |
|---|---|
| Prototipteki gibi kendi yer değiştirir | Çukurun şekli oyuncunun elinden çıkar |
| **Oyuncu hedefler** ([Foundry](https://paradoxinteractive.com/games/foundry/news/dev-blog-62-belts-n-lasers) istasyon lazerine elde taşınan hedefleyici ekliyor) | **Seçildi:** hedef, çukura kurulan bir işaret direğidir |

### Işının altında biri varsa

| Yol | Sonucu |
|---|---|
| Zarar verir | Oyunda ölüm yok; tek ceza yakıtın bitmesi |
| **Bekler** | **Seçildi:** ışın söner, çember boşalınca yeniden nişan alır |

### Co-op'ta nasıl gösterilsin
Dronlarda seçilen yol: ne yaptığını ve ne zaman başladığını göndermek. Taşın yolu ve ışının gezdiği yer, ortak saatin bir fonksiyonudur; her oyun onları kendisi çizer.

## Asteroit yakalayıcı: kurallar
Sayılar `KraterTuning.h` içinde, "Catcher" bölümünde.

- **Satın alma:** kilidi 200 bin, ilki 250 bin, her yenisi 2,4 katı, en çok 3.
- **Yer:** dron yuvasınınki gibi: çukurun dışında, bandın arkasındaki düz zeminde, kampın olduğu yanda değil.
- **İş:** `CatchTime` (60) saniyede bir taş gelir. Son `CatchFall` (6) saniyede görünür ve gittikçe yavaşlar, üç pençe onu yakalar, kırıcı `CatchGrind` (3) saniyede ezer.
- **Yük:** her taş `CatchKg` (60) kilodur; değeri seviyeyle artar. Hazne `CatchStones` (3) taş alır. Bir taşlık yer kalmayınca yenisi gelmez; hazne boşalınca beklemeye baştan başlar.
- **Boşaltma:** dron haznesinin üstüne gelir; yakındaki oyuncu **E** ile çantasına alır. **X** söker, yükü fırına gider.
- **Zemin:** hiç tüketmez.

| Seviye | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|
| Taşın değeri (fırınsız) | 8 bin | 12,8 bin | 20,5 bin | 32,8 bin | 52,4 bin | 83,9 bin |
| Bir taş (sn) | 60 | 57 | 54,2 | 51,4 | 48,9 | 46,4 |
| Fiyatı | | 150 bin | 375 bin | 937,5 bin | 2,34 milyon | 5,86 milyon |

## Yörünge lazeri: kurallar
Sayılar `KraterTuning.h` içinde, "Laser" bölümünde.

- **Satın alma:** kilidi 1 milyon, ilki 1,3 milyon, ikincisi 1,9 katı, en çok 2.
- **Yer:** işaret direği çukurun içine, kenardan 3 m içeri kurulur. Işın bütün kuyuyu yukarıdan aşağı yaktığı için öbür makineler çemberin dışında kalmalıdır; sonradan da çemberin içine makine kurulmaz.
- **İş:** uydu `LaserCome` (4) saniyede yerine gelir, `LaserAim` (1,5) saniye nişan alır, sonra 6 m genişliğinde kuyu açar. Her ısırık çemberin o anki en yüksek yerinden gelir (duvar boyunca 12, direğin çevresinde 5 yer denenir); kuyunun dibi böyle düz iner. Direk zeminle birlikte iner.
- **Görünüş:** kuyu genişliğinde yumuşak bir ışık sütunu ve içinde, ortak saate göre gezinen parlak bir çekirdek. Işık, `M_SkyLight` malzemesidir; yakalayıcının frenleyen ışını ve taşın izi de odur.
- **Hız:** kiloyla ölçülür: sıradaki ısırık, öncekinin kilosu kadar beklenince gelir. Boş yerde beklemez.
- **Yük:** ışının içinden göğe çıkar, `LaserSell` (2,5) saniyede bir satılır. Taşımak gerekmez.
- **Bekleme:** biri çemberin içindeyse ışın söner. Çember boşalınca yeniden nişan alır.
- **Durma:** sert katmanda durur ve bunu söyler; lazer yükseltilince kendiliğinden sürer. Ana kayada işi biter: **X** ile sökülüp başka yere bedava kurulur; dron yuvası varsa dronlar onu kendiliğinden yeni yere taşır (30 Aralık 2026).

| Seviye | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|
| Saniyede kg | 25 | 30 | 36 | 43,2 | 51,8 | 62,2 |
| En sert katman | Meteor demiri | Meteor demiri | Boşluk camı | Boşluk camı | Boşluk camı | Boşluk camı |
| Fiyatı | | 400 bin | 800 bin | 1,6 milyon | 3,2 milyon | 6,4 milyon |

Ölçülen: 8. seviye matkap saniyede 8,4 kg keser. 1,1–1,6 m'lik bir ısırık ortalama 0,1–0,2 ms, çevresinin çizimi 0,2–0,5 ms sürer.

## Ölçülen kare süresi
`python tools/perf/measure.py crowd 1`: en dolu kamp, 3 yakalayıcı ve 2 lazerle (27 Aralık 2026, 1080p, RX 6600 XT). Ortanca 12,3 ms, karelerin %99'u 19,6 ms altında, en kötüsü 40 ms. En ağır yer gündüz kenardan bakış: ortanca 13,8 ms.

## İkisi için
- **Geliştirme:** makine satıcısında, 6 seviye.
- **Fener:** lazer zemini fenerin altından alırsa fener düşer, kazınca olduğu gibi.
- **Hile:** "Hızlı makineler" ikisini de hızlandırır.
- **Kayıt:** nerede durdukları ve satılmamış yükleri saklanır. Yolda olan taş saklanmaz: beklemeye baştan başlanır. Eski kazılar iki makine kilitli olarak açılır.
- **Sesler:** ışın ve düşen taş gerçek bir pürmüz kaydından kesildi ([BigSoundBank 0930](https://bigsoundbank.com/blowtorch-s0930.html), CC0); Astra'nın ürettikleri yapay duyuluyordu. Pençe, kırıcı ve nişan sesini Astra üretti; Steam'in içerik anketinde bildirilir.
