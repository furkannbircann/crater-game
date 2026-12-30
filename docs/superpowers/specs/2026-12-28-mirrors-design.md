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
   - Mühür çekirdek bulununca, onun tam altında sönük durur ve yıldız doğunca ayrıca ortaya çıkmaz (kullanıcının isteği, 30 Aralık 2026). Uğultusu yıldızla başlar. Çekirdeği odasından çıkmış eski kazılarda odanın tabanına serilir. O oda yoksa açılır. Üstünde makine duran oda seçilmez.
   - Işık mührün 1,5 m yakınına düşünce mühür uyanır ve hep uyanık kalır; aynalar sonradan sökülebilir. Nişan mühre de oturur.
   - Mühür 3,5 saniyede dolar, on altın çizgi 16 saniyede ışığın yolu boyunca krater tabanına çıkar (`SealFills`, `SealClimbs`). Çizgiler kazılan zemine yeniden oturur.
   - Kurallar `FKraterSealWork`, görünüş `AKraterSeal`. Işığın yolu kaydedilir ve arkadaşlara gider; çizgileri her oyun kendi çizer.
3. **Yapıldı (28 Aralık).** Göğün açılması ve arkası dönük dev.
   - [S] Yüzeye çıkan altın çizgiler bütün haritaya dağılır ve açılışı tetikler. On çizgi üçer kola ayrılıp dağların sırtına koşar (14 saniye), oradan gökte kaburga olarak tepeye çıkar (6 saniye). Sonra gök çatlar ve 14 saniyede 72 derece açılır (`SealScatters`, `SealRises`, `SkyOpens`, `SkyWide`).
   - Kapağın menteşesi yıldızın altındadır: yıldız ve hilal hep kapağın önünde kalır, ışığı kesilmez.
   - Dev 1.300 m boyunda, 620 m uzaktadır (`GiantTall`, `GiantFar`). Oyuncunun robot tasarımını giyer. Sırtı 38 derece yana dönüktür, kazdığı kürek böyle görünür.
   - Işığın ışını artık yıldızın kendisinden başlar. Boşlukta biten ışık incelerek söner. Gök açılınca 30 metre sınırı kalkar.
   - Kurallar `FKraterSealWork` (`Scatter`, `GetRise`, `GetOpening`) ve `AKraterLid` (`GetAngle`, `Covers`), malzemeler `M_SkyVault` ve `M_SkyGiant`. Yeni kayıt alanı yoktur: her şey mührün uyandığı andan hesaplanır.
   - Dolu kampta ortanca kare (ikişer koşu): önce 13,8 ve 12,5 ms, gök açıkken 13,8 ve 13,9 ms.
4. **Yapıldı (28 Aralık).** Kürek, dönüş, yüz, "Aa.", düşen kristal.
   - Işık küreğin 3 derece yakınında 0,7 saniye kalınca dev parıltıyı görür. Küreğini toprağa saplar, sapından elini çeker, döner: hepsi 9 saniye (`GiantTurns`). Kürek saplandığı yerde durur. Sonra ışık yüzünde aynı süre kalınca bizi görür. Nişan ikisine de kendiliğinden oturur.
   - [S] Dev hikâye resmindeki gibi çok yaklaşır: 6 saniyede (`GiantComes`) dağların üstünden eğilir, yüzü 430 m uzağa ve 280 m yükseğe, solda bir yere gelir. Sol eli yüzünün sağında, 200 m uzakta ve 155 m yüksekte durur: yüzünü örtmez, bütünü görünür.
   - [S] Kristali başparmağıyla işaret parmağının arasında tutar. Eli hafifçe bize doğru sallanır, parmakları açılır, kristal 3,5 saniyede (`CrystalFalls`) düşer, krater zemininde 22 m boyunda durur. Yeri devin tarafında, merkezden 37,5 m uzaktadır: kazılan alanın dışında, bayrakların içinde.
   - [S] Düşeceği yerde makine, ayna ya da fener varsa dev bizi gördüğü anda en yakın boş yeri seçer, eli de oraya göre durur (`FKraterGiantWork::FindLanding`). Kristal alınana kadar oraya bir şey kurulamaz. Hiç boş yer kalmamışsa en geniş aralığa düşer.
   - [S] Yanında `E` (`CrystalReach`, 7,5 m): kristal küçülüp alana uçar, kemerde beşinci cepte görünür. Bütün ekibindir, herkesin kemerinde durur. Dev başını sallar, doğrulur, döner, saplı küreğini iki eliyle tutup çeker ve yeniden kazar.
   - Kristal alınana kadar dev eğik bekler. Süre ve kaybetme yoktur.
   - Kurallar `FKraterGiantWork` (`Crew.Giant`, kaydedilir, sürüm 19), devin hareketi `AKraterLid::MoveGiant`, kristal `AKraterGift`, malzeme `M_GiftCrystal`. Kristali veren el ayrı bir modeldir (`UKraterGiantHand`, `make_giant_hand.py`): robotun kendi eli tek parçadır, parmakları açılmaz.
   - Kare süresi, dolu kampta tek başına: ortanca dev uzaktayken 13,6 ms, eğikken 13,4 ms. Karelerin yüzde 99'u 28,4 ve 23,9 ms'nin altında.
5. **Yapıldı (28 Aralık).** İki oyunlu tur, bütün testler, kare süresi.
   - Ev sahibi aynayı tuttu, arkadaşı kristali aldı. İkisi de sahneyi aynı anda gördü.
   - Turda bulunan hata düzeldi: oyunu birkaç saniye takılan arkadaş sahneyi 4 ile 9 saniye geç görüyordu. Paylaşılan saat artık hemen yerine gelir (`AKraterGameState::OnRep_ReplicatedWorldTimeSecondsDouble`).

## Riskler

- Dar ve kıvrımlı çukurda ayna sayısı artar.
- Dar bir kuyunun dibinden dev görünmez: başı ufuktan yaklaşık 60 derece yukarıdadır. Geniş çukurun dibinden görünmesi denenmedi.
