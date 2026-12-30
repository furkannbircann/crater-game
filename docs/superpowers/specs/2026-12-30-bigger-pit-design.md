# Kazı alanının büyümesi

30 Aralık 2026. Kullanıcının iki isteği: kazılan bölge hem ene hem derine büyüsün, dışındaki alan da genişlesin, çünkü makinelere yer kalmıyordu. Üç boydan küçüğü seçildi, eski kayıtların korunması istendi.

## Seçenekler

| Yol | En ve boy | Derinlik | Toprak | Sonucu |
|---|---|---|---|---|
| **Küçük** | 56 x 56 m | 70 m | 1,6 kat | **Seçildi** |
| Orta | 64 x 64 m | 78 m | 2,3 kat | Önerilmişti |
| Büyük | 72 x 72 m | 86 m | 3,2 kat | Kare süresi için en riskli |

Boylar zeminin 8 metrelik parçalarına göre seçildi.

## Kurallar

- Kazı 26,9 m'de durur (`FKraterField::Edge`). Vinç ve bant halkası, fırın, dükkânlar, sunak ve ay halkası 4 m dışarı kaydı.
- Düz taban 54 m'de biter (`FKraterField::FlatTo`), görünmez duvar 56 m'dedir (`BorderRadius`). İkisi de önce 12 m daha yakındı. Bandın arkasındaki yer böylece 8 m genişledi.
- Katmanlar aynı oranda kalınlaştı: 7, 16, 27, 41 ve 54 m'de başlarlar. Dip 70 m'de, çekirdeğin odası 66 m'dedir.
- Bir kilo toprak ve bir kristal, kendi katmanında bugünkü kadar eder: `DepthBonus` aynı oranda küçüldü. Toplam gelir toprakla birlikte artar. Fiyat dengesi sonra ele alınacak.
- `FuelDepth` de aynı oranda küçüldü: her katmanda tank eskisi kadar dayanır.

## Eski kayıtlar

Kayıt zemini dokunulmamış zeminden farkıyla tutar. Eski farklar yeni alanın ortasına konur, çevresi ve altı sıfırla doldurulur: çukur bit bit aynı kalır. Yeni zemine yeni kristaller dağılır.

- Vinçler, köprüler ve bantlar stoğa döner, üstlerindeki yük satılır: halkadaki yerleri kalmadı. Oyuncuya söylenir.
- Çukurun dışındaki her şey 4 m dışarı kayar: dron yuvaları, yakalayıcılar, geçidin kamptaki ucu, fenerler, yerde duran çekirdek, oyuncular. Çukurun içindekiler yerinde kalır. Aynalar da kaymaz: üstlerinden ışık geçiyor olabilir.
- Çekirdeği bulunmuş bir kazıda oda ve mühür eski derinliğinde (58 m) kalır.
- Açılan dosyanın bir kopyası yanına `.small` uzantısıyla bırakılır. Eski oyun yeni kaydı açmaz.

## Ölçüm

En dolu kamp (`tools/perf/measure.py crowd`), üçer koşu. Kullanıcıyla konan sınır: ortanca kare 1,5 ms'den çok yavaşlarsa durulup sorulur.

| | Ortanca kare | Karelerin %99'u |
|---|---|---|
| Önce | 13,6 / 13,8 / 15,8 ms | 26,3 / 23,9 / 49,7 ms |
| Sonra | 13,8 / 13,4 / 13,7 ms | 25,8 / 22,7 / 23,9 ms |

Zeminin arkadaşa gönderilmesi, tek bilgisayardaki iki oyunda: çekirdeğe inen bir kuyuyla 327 KB ve 3,4 saniye; dibe kadar kazılmış çukurla 2,4 MB ve 27 saniye (önce 1,4 MB ve 23 saniye). İnternet üzerinden denenmedi.
