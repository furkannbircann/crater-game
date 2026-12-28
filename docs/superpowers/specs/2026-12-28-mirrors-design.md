# 6. ve 7. sahne: ışık dibe iner, gök açılır

**Durum:** 28 Aralık 2026'da onaylandı ("bak ve çevir başla"). Oyunun sonunun (`2026-12-27-ending-design.md`) 6. ve 7. sahnesidir ve oradaki eski anlatımın yerini alır. [S] kullanıcının isteği, [Ö] öneri olarak onaylanan.

## Oyuncu ne yaşar

1. **Aynalar.** [S] Yıldızın ışığı aynalarla çukurun dibine indirilir.
2. **Mühür.** [Ö] Hedef, çekirdeğin asılı durduğu derinlikte (58 m) altın bir mühürdür. [S] Işık değince zemin parlar. [Ö] Altın çizgiler duvarlardan yukarı koşar.
3. **Kapak.** [S] Çekirdeğinki gibi bir kapak açılır. (Seçildi.) Kapak **göktedir**: minik dünyaya yukarıdan bakılır, büyük dünya da yukarıdadır.
4. **Dev.** [S] Bir üst boyutun robotu görünür, arkası dönüktür. [Ö] Minik dünyaya eğilen oyuncu gibi tepede durur: kamptan gövdesi, dipten başı ve omuzları görünür.
5. **Işık deve.** [S] Aynalarla yüzüne ışık tutulur, bizi görür. (Seçildi.) Arkası dönükken ışık yüzüne gelmez: önce omzundaki küreğe tutulur, parıltıyı görüp döner, sonra yüzüne tutulur. "Aa."
6. **Kristal.** [Ö] Dev bir kristal bırakır, kazmaya döner. Kristali minik dünyaya bırakmak 8. sahnedir, ayrı planla gelir.

## Aynanın kuralları

- **Bak ve çevir.** (Seçildi.) Aynanın yanında `E`: ışık bakılan yere gider. Tekrar `E`: kilitlenir. Başka aynanın ya da hedefin yakınına bakınca ışık kendiliğinden oraya oturur.
- Aynalar yıldız doğunca gereç dükkânına gelir. Fener gibi duvara ya da zemine asılır, geri alınır, toprağı giderse düşüp depoya döner.
- Yıldızı gören ayna ışığı ondan alır. Işık 30 metrede söner, her ayna onu tazeler. Gök açıldıktan sonra bu sınır kalkar.
- Işığı yalnızca toprak keser: oyuncu, makine ve bant kesmez.
- Süre, kaybetme ve yanlış ayna yoktur. Co-op'ta herkes ayrı ayna çevirebilir; bir aynayı aynı anda tek kişi çevirir.

## Karşılaştırılan yollar

| Yol | Sonuç |
|---|---|
| Bak ve çevir | **Seçildi.** İnce ayar istemez, zorluk yer bulmakta kalır |
| Açıyı tuşla ayarlamak | Oyuncuların şikâyet ettiği yol: ince ayar, yavaş dönme, deneme yanılma |
| İki aynayı seçip bağlamak | Kolay, ama ayna hissi az |

Şikâyetler arama özetinden, sayfaların tamamı okunmadı; tek tek oyuncu görüşleridir: [BLIK](https://www.newgamenetwork.com/article/1855/blik-review/), [Jotunnslayer](https://steamcommunity.com/app/2820820/discussions/0/797842245107617041/), [Robin Hood](https://steamcommunity.com/app/1159420/discussions/0/4309453072036716052).

## Adımlar

1. **Yapıldı (28 Aralık).** Ayna: satış, asma, çevirme, ışık. Bir ayna 5.000 para, en çok 12 tane. Çevirme mesafesi 4 m, iki ayna arası en az 1,5 m. Sayılar `KraterTuning.h` içinde (`GearPrice`, `MirrorReach`, `MirrorApart`, `LightReach`). Kurallar `FKraterLight` ve `FKraterGear`, görünüş `AKraterMirrors`.
2. **Yapıldı (28 Aralık).** Mühür, parlayan zemin, duvarlardan çıkan altın çizgiler.
   - Mühür yıldızla birlikte gelir, çekirdeğin odasının tabanına oturur. O oda yoksa açılır. Üstünde makine duran oda seçilmez.
   - Işık mührün 1,5 m yakınına düşünce mühür uyanır ve hep uyanık kalır; aynalar sonradan sökülebilir. Nişan mühre de oturur.
   - Mühür 3,5 saniyede dolar, on altın çizgi 16 saniyede ışığın yolu boyunca krater tabanına çıkar (`SealFills`, `SealClimbs`). Çizgiler kazılan zemine yeniden oturur.
   - Kurallar `FKraterSealWork`, görünüş `AKraterSeal`. Işığın yolu kaydedilir ve arkadaşlara gider; çizgileri her oyun kendi çizer.
3. Göğün açılması ve arkası dönük dev.
4. Kürek, dönüş, yüz, "Aa.", düşen kristal.
5. İki oyunlu tur, bütün testler, kare süresi.

## Riskler

- Dar ve kıvrımlı çukurda ayna sayısı artar.
- Devin kare süresi 3. adımda ölçülür.
