# Yakıt

**Durum:** 26 Aralık 2026'da onaylandı ("Onaylıyorum"). Dolum aynı gün değişti: tank artık kendiliğinden değil, pompadan dolar (`2026-12-26-stations-design.md`). Dayanağı `design/game-brief.md`: "Yakıt ve çanta göstergesi; yakıt bitince yük kaybı".

## Ne istiyoruz
- Çukurda geçen süre sınırlı olsun: derine inmek ve jetpack bu süreyi kısaltsın, daha büyük tank uzatsın.
- Dönme kararı oyuncunun olsun. Uyarı, dönmeye yetecek yakıt varken gelsin.
- Yakıtın bitmesi can yaksın ama oyunu bitirmesin: para, makineler ve çukur kalır.
- Co-op'ta herkes kendi yakıtını taşısın, tankı birlikte büyütsünler.

## Karşılaştırılan yollar

### Yakıtı ne yakar, bitince ne olur

| Yol | Kim yapıyor | Sonucu |
|---|---|---|
| Yalnızca geçen zaman; bitince oyun biter | [Motherload](https://www.cyberly.org/game-cheats/pc-walkthroughs/motherload.html) | Uzun bir kazıyı tek hata siler; kayıtla süren bir oyuna uymaz |
| Her kazı vuruşu ve uçuş; bitince yükün tamamı gider | [A Game About Digging A Hole](https://gertlushgaming.co.uk/a-game-about-digging-a-hole-review-steam/) | Kazmayı cezalandırır; hızlı aletler yakıtı daha çabuk bitirir |
| **Zaman, derinlikle artar, uçuş ek yakar; bitince yükün yarısı gider** | Kendi prototipimiz | **Seçildi:** oynanıp ayarlanmış sayıları var, kazma hızından bağımsız |

### Ne zaman uyarmalı

| Yol | Sonucu |
|---|---|
| Sabit pay (prototipte tankın %25'i) | İlk tankla 18 m ve altında geç kalıyor: uyarıyı duyar duymaz dimdik yukarı uçan da yolda kalıyor. Büyük tankta ise gereksiz erken |
| **Dönüş payı:** bulunduğun derinlikten, elindeki jetpack ve tankla dimdik yukarı uçmanın yakacağı pay | **Seçildi.** Her tank, jetpack ve derinlik için denendi: uyarıda dönen çıkıyor |

Bir oyuncu A Game About Digging A Hole için ["the low battery warning isn't sufficient to get you out of the hole with your jetpack"](https://steamcommunity.com/id/2020Gamer/recommended/3244220) diye yazmış; tek bir yorum, ama bizim sayılarımızda da aynı sorun çıkıyor.

### Co-op'ta yakıtı kim sayar

| Yol | Sonucu |
|---|---|
| Arkadaşın oyunu sayar, kuranınkine bildirir | Hızlı görünür, ama iki sayı ayrışabilir ve kayıt kuranda |
| Arkadaşın oyunu önden tahmin eder | Yanlış tahminde "bittin, bitmedin" gidip gelmesi; kazancı saniyenin onda biri |
| **Kuranın oyunu sayar, arkadaşınki gösterir** | **Seçildi:** çantayla aynı yol |

## Kurallar
Sayılar `KraterTuning.h` içinde, "Fuel" bölümünde.

- **Yakma:** krater tabanının 1 m altından (`FuelBelow`) derinde saniyede `FuelUse × (1 + derinlik × FuelDepth)`, jetpack çalışırken `FuelJet` fazlası. Dokunulmamış taban hiçbir yerde bu kadar alçak değil (`NothingBurnsOnTheUntouchedCraterFloor`).
- **Dolum:** yalnızca yakıt istasyonunda, E ile (`2026-12-26-stations-design.md`).
- **Tank:** tezgâhta 8 seviye; ilki 100 birim, her seviye 1,35 katı. İlk fiyat 180 para, her seviye 3 katı.
- **Dönüş payı:** `min(1, FuelSpare × dimdik uçuşun yakacağı ÷ tank + FuelReserve)`. Pay 1,25 kat ve %5 fazlası; dolambaçlı tünel için bu fazlalık var, ama uzun bir köstebek tüneline yetmeyebilir.
- **Uyarı:** yakıt dönüş payının altına inince ses ve yazı; ses önce 8 saniyede bir, yakıt azaldıkça 1 saniyeye kadar sıklaşır. Tank o derinliğe hiç yetmiyorsa yazı tankı büyütmeyi söyler.
- **Bitince:** lamba söner, tuşlar bırakılır, açık ekran kapanır, 2,4 saniyelik uykunun (`FuelSleep`) ortasında ekran tam karanlıkken oyuncu yakıt istasyonunun önüne konur. Tank boş kalır, çantanın yarısı (`FuelLost`) gider.
- **Hile:** "Bitmeyen yakıt" herkesin tankını ve kafa fenerini dolu tutar.
- **Sesler:** uyarı (`Reserve`), kapanma (`PowerDown`), dolum (`Refuel`). Üçü de üretildi; dolum gerçek bir benzin pompası kaydı örnek verilerek. Dolum sesi hortum takılınca çalar.

| | 6 m | 14 m | 24 m | 36 m | 62 m |
|---|---|---|---|---|---|
| İlk tank ne kadar dayanır | 2,3 dk | 1,6 dk | 1,1 dk | 0,9 dk | 0,6 dk |
| İlk tank ve jetpackle dönüş payı | %14 | %30 | %50 | %77 | yetmez |
| Son tank ne kadar dayanır | 18 dk | 13 dk | 9,3 dk | 7 dk | 4,6 dk |

## Yapı

| Parça | İşi |
|---|---|
| `FKraterFuel` | Kuralın kendisi: yakma, pompadan dolum, uyku, karanlık, dönüş payı, uyarı aralığı. Oyundan bağımsız, birim testli |
| `AKraterDigger::Burn` | Kuranın oyununda her oyuncunun tankını işletir, biteni eve götürür |
| `AKraterDigger::WatchFuel` | Oyuncunun kendi oyununda uyarı, uykuda tuşların kapanması |
| `AKraterDigger::GoHome` | Yakıt istasyonunun önü; hile ekranındaki "Kamp" da bunu kullanır. Orada biri duruyorsa yanına |
| `EKraterUpgrade::Tank` | Listenin sonunda: kayıtlar seviyeleri sıraya göre tutar |

Tank **dolu payı** (0-1) olarak tutulur, birim olarak değil. Böylece yeni gelen oyuncu ve tankı olmayan eski kayıt kendiliğinden dolu başlar, tank büyütülünce de pay aynı kalır. Kayıt biçimi 3. sürüm: eski kazılar açılır, eski oyun yeni kaydı açamaz.
