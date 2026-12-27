# Raylı köprü vinci

**Durum:** 27 Aralık 2026'da istendi ("raylı köprü vinci yapalım"). Üç seçenekten (bantlı platform, düz platform, raylı köprü vinci) bu seçildi.

## Amaç
Kovalı vincin kovası kenardan 14 m içeri iner, çukurun ortası boşta kalır. Köprü vinci kenardan karşı kenara uzanır ve kovasını hattın istenen yerine indirir.

## Oyuncu ne yaşar
- Makine satıcısından alınır. Baktığı kenara kurulur; hazne ve kumanda direği o kenardadır, köprünün öbür ayağı karşı kenara iner.
- Kumanda direğinde bir ileri/geri anahtarı ve bir hareket butonu vardır. Bakılanı `E` çalıştırır: buton kovayı bir adım (2 m) götürür, anahtar yönü çevirir. Yanan ok yönü gösterir. Hattın ucunda buton durur, anahtarın çevrilmesi gerekir.
- Kova durduğu yerde kovalı vinç gibi çalışır: yanındaki çantaları ve otomatik matkapları boşaltır, yükü kenara taşır ve hazneye döker.
- Haznenin altında fırın bandı varsa yükü o alır. Yoksa hazne dolar; oyuncu ya da dron boşaltır.
- Köprünün üstünde yürünür. Altı kazılabilir.

## Karşılaştırılan yollar

| Konu | Yollar | Seçilen |
|---|---|---|
| Kod | Ayrı makine; kovalı vincin bir türü | **Türü** (`AKraterBridge`, `AKraterHoist`'ten türer): bant, dron, kayıt, co-op ve hazne kuralları aynen geçerli olur |
| Ne ilerler | Bütün köprü yana kayar; köprü durur, araba üstünde ilerler | **Araba:** köprü yana kaysaydı hazne banttan ayrılır, öbür makinelere çarpardı |
| Zemin | Örneklenmiş parçalar; düz kutular | **Kutular:** [Epic forumunda](https://forums.unrealengine.com/t/animations-are-not-replicated-when-walking-in-instanced-static-meshes-does-anybody-have-a-workarround/724104) örneklenmiş parçada yürüyenlerin co-op'ta bozulduğu yazıyor |

## Kurallar
Sayılar `KraterTuning.h` içinde (`Bridge...`). Yer kuralları `FKraterBridgeWork` ve `FKraterSite` içindedir.

- En çok 2 tane. Kilidi 3.000, ilki 5.000 para; köstebekten sonra gelir.
- Kova sığası 500 kg, hızı 8 m/sn, her seviyede artar.
- Durak seçilirken altında sarsıcı, geçit, lazer kuyusu ya da matkabın kolu olan yerler atlanır. Matkabın tam üstü olur.
- Kova aşağıdayken butona basılırsa önce yukarı çıkar. İçinde yük varsa önce onu bırakır, sonra yeni durağa gider.
- İki ayak da öbür kenar makinelerinden 5 m, köşeden 4 m, fırından 8 m uzakta durur.
- Kovalı vincin kolu ile ya da başka bir köprü ile kesişmez. Lazerin dairesinden geçmez; lazer de köprünün altına kurulmaz.
- **Co-op:** direğe herkes basabilir, kuran oyun karar verir.
- Kayıt biçimi 11. sürüm: köprünün yeri, durağı, yönü ve yükü saklanır.
- Direğe bakarken eldeki alet iner, yoksa butonu kapatır.

## Ses ve model

| Ses | Kaynak | Denetim |
|---|---|---|
| `MadeBridgeStep` (buton, anahtar) | Astra | earshot: gerçek (0,96). Astra'nın kör hakemleri ikiye bölündü |
| `MadeBridgeRun` (arabanın yuvarlanması) | Astra, gerçek bir vagon kaydından ([BigSoundBank 2727](https://bigsoundbank.com/wagon-de-train-s2727.html), CC0) | earshot: gerçek (0,95); kayıtsız yapılan ilk deneme 0,17 almıştı. Kör hakemler bölündü, her biri ilk dinlediğini seçti |

Modeller `tools/asset-pipeline/make_bridge.py` ile yapılır: `SM_BridgeHead`, `SM_BridgeSpan`, `SM_BridgeFoot`, `SM_BridgePanel`, `SM_BridgeLever`, `SM_BridgeButton`. Kule, hazne, araba ve kova kovalı vincinkidir.

## Bilinen sınırlar
- Köprüye merdivenle değil jetpack ile çıkılır.
- Dronlar kirişin içinden geçebilir.

## Denetim
- Testler: `KraterBridgeTest.cpp` ve co-op testinde "bir arkadaş vinci ilerletir".
- Tur: `-KraterDemo -KraterBridge`, `StartMoney=8000` ile. Hız: `python tools/perf/measure.py bridge`.
