# Arayüz: açılış menüsü, ayarlar ve göstergeler

**Durum:** 27 Aralık 2026'da onaylandı. Göstergeler: "oyun için hud hoşuma gitti". Menü: "kesit" taslağı "marjinal ama hoşuma gitmedi" diye elendi, yerine iki sade taslaktan "A" (kamp) seçildi. Menü ve göstergeler şimdilik böyle kalır. Kalıcı tasarım en sona bırakıldı: önce oyunun hikâyesi ve sonu kesinleşir, sonra ad bulunur, en son menü ile göstergeler hikâyeye ve ada göre birlikte tasarlanır.

## Ne istiyoruz
- Oyun açılınca Başla, Ayarlar, Çık. Bugün doğrudan kazıya düşülüyor, ayar ekranı da yok.
- Göstergeler hazır kalıp gibi durmasın: koyu kutular, çubuklar ve orta noktalar gitsin, bilgi oyunun kendi eşyalarında dursun.
- Menü sade olsun, ilk bakışta anlaşılsın. Alışılmadık olan göstergelerdir.

## Karşılaştırılan yollar

| Konu | Yollar | Seçilen |
|---|---|---|
| Göstergeler | Köşelerde çubuk ve sayı; [Deep Rock Galactic](https://deeprockgalactic.wiki.gg/wiki/HUD) gibi yalnız gerekince beliren ekler; [Firewatch](https://gamedeveloper.com/design/how-firewatch-s-ui-enhances-player-immersion) gibi karakterin taşıdığı eşyalar | Robotun taşıdıkları: karot, sırt çantası, alet kemeri |
| Menü | Toprağın kesiti (elendi); kampta asılı tabelalar; [Borderlands 2](https://www.pcgamer.com/our-favorite-title-screens-and-main-menus-in-pc-gaming) gibi oyuncunun kendi karakteri | Oyuncunun kendi kampı ve kendi robotu, üstünde düz yazı |
| Çizim | Canvas (bugünkü): çizgileri kırık, yazıya kenar veremez; UMG: `.uasset` ister, betikten incelenemez; Slate | Slate. Çizimler SVG dosyası (`FSlateVectorImageBrush`), her çözünürlükte keskin |
| Ekran ayarları | Kendi dosyamız; motorun `UGameUserSettings` sınıfı | Ekran, kalite ve eşitleme motorun. Ses, fare, görüş açısı ve gösterge boyutu `[Krater]` bölümünde, bugünkü ses gibi |

## Menü
- Kamera kampta, kazılamayan şeritte duran robota bakar. Kamp canlıdır: saat, makineler, fırın oyunun kendisi. Robot oyuncunun kendi tasarımını ve elindeki aleti taşır. Sahnenin kendi lambası var (`AKraterStage`), yoksa sabah güneşi arkada kalıp yüzünü karartıyor.
- İlk kareler ışık oturana kadar fazla parlak; menü bir saniyede karanlıktan açılır.
- **Başla** kayıtlı kazıyı sürdürür; altında kazının özeti yazar. **Ayarlar**. **Çık** kaydedip kapatır.
- Menü açıkken oyuncunun kendi yakıtı ve feneri harcanmaz.
- Bir kez, oyun yeni açılınca gelir. Şunlarda gelmez: ortak oyun kurarken, birine katılırken, bölüm yeniden başlayınca, arkadaşın oyunundan dönünce, kendini oynayan turlarda. Steam daveti menüyü kapatıp gider.
- Fare, klavye (yön tuşları ya da W S, Enter, Escape) ve oyun kolu ile gezilir. Seçilenin önünde göstergelerdeki turuncu uç durur.

## Escape
- Oyunda aynı tarzda Devam, Ayarlar, Çık açar. Tek başına oynayanın oyunu durur; kapısı açık olanın ya da misafirin oyunu sürer.
- Ekranlar açıkken Escape bugünkü gibi ekranı kapatır.

## Ayarlar

| Satır | Değerler |
|---|---|
| Ses | %0 - %100 |
| Fare hızı | 0,2 - 3,0; `LookSpeed` ile çarpılır |
| Görüş açısı | 70 - 110 derece |
| Gösterge boyutu | %70 - %125 (`GaugeScales`). Oyunun üstündeki bütün göstergeleri, yazıları ve kutuları birlikte büyütür; daha büyüğünde üst üste binerler |
| Ekran | Tam ekran, Pencere |
| Görüntü kalitesi | Düşük, Orta, Yüksek, En yüksek |
| Dikey eşitleme | Açık, Kapalı |
| Baştan başla | İki kez basınca yeni kazı açar. Misafirde yoktur |

Her değişiklik anında uygulanır ve saklanır.

## Göstergeler
- **Karot (sol üst):** delinip çıkarılmış toprak silindiri. Çukurun kendi boyasıyla çizilir ve ekibin indiği en derin yere kadar uzar (en az 4 m, yoksa karota benzemiyor): aşağıda ne olduğunu göstermez. Turuncu uç oyuncunun derinliği, küçük uçlar arkadaşlar. Üstünde saat.
- **Sırt çantası (sol alt):** penceresinde kazılan toprak kendi renkleriyle, içinde çıkan kristaller. Yanlardaki tüpler yakıt; eve dönüş payı çentikle durur, altına inince kırmızı. Üstteki dört göz fenerin pili. Yanında kilo.
- **Alet kemeri (alt orta):** 1-4 gözleri. Eldekinin ilmiği turuncu, kendisi yukarıda.
- **Sağ üst:** para, sıradaki hedef, arkadaşlar.
- **Tuşlar** çizilmiş kapaklardır. Uyarılar nişangâhın üstünde, kutusuz.
- En derin yer (`AKraterGameState::Deepest`) kayda girer ve arkadaşlara gider. Bu değer olmayan eski kayıtta zeminden okunur.

## Adım rehberi

Yeni kazıda ekranın üst ortasındaki kart ne yapılacağını söyler: numara, başlık, tuş ve yön, altında adım noktaları. Dokuz adım: kaz, sat, vinç için biriktir, vinç al, vinci kur, küreğini geliştir, bant için biriktir, bant al, bandı kur. Bant kurulunca 7 saniye kapanış kartı durur, sonra bir daha gelmez.

- Adım kayıtta tutulmaz, ekibin o anki durumundan çıkar (`FKraterGuide`). Erken yapılan adım atlanır.
- Başka bir makinenin kilidi açılmışsa, ayda ve labirentte görünmez.
- Kart varken sağ üstteki hedef yazısı susar. Yakıt ve pil uyarısı kalır.
- Dükkânların tabelası olmadığı için kart fırının ve makine satıcısının yönünü, uzaklığını yazar.

## Yazı tipi
[Geologica](https://fontsource.org/fonts/geologica/about), OFL 1.1: `Content/Krater/Interface` içinde üç kalınlık ve lisansı. `tools/asset-pipeline/make_letters.py` değişken dosyadan keser. Dükkân ekranlarının da yazı tipi değişir, düzenleri değişmez. Harfler daha geniş olduğu için orada biraz küçültüldü.

## Deneme
`Krater.Menu.` testleri; `-KraterDemo -KraterMenu` turu menüyü, ayarları, Escape'i, göstergeleri ve her ekranı gezer, sonunda "Çık" düğmesiyle kapatır. Resimler: `production/qa/evidence/unreal-menu-*.png`.
