# 8. sahne: kristali minik dünyaya bırak

**Durum:** 29 Aralık 2026'da onaylandı ("başla"), devin göğe bakışı dahil. Oyunun sonunun (`2026-12-27-ending-design.md`) son sahnesi. [S] kullanıcının seçtiği hikâyeden, [Ö] öneri olarak onaylanan.

## Oyuncu ne yaşar

1. **Yol.** [Ö] Kristal kuşaktayken hedef yazısı "Devin kristali sende: sunaktaki minik dünyaya götür" olur.
2. **Bırakma.** [S] Sunakta `E` basılır. [Ö] Robotun sol eli kâsenin üstüne uzanır, parmaklar açılır, kristal düşer: devin hareketinin aynısı. Kamera oyuncudan alınmaz.
3. **Düşüş.** [Ö] Kristal, büyük dünyada düştüğü yerin minik dünyadaki karşılığına toz kaldırarak saplanır ve orada kalır. Boyu minik robotun yaklaşık iki katıdır.
4. **Minik fırın yanar.** [S] [Ö] Ağzında ateş, bacasında duman, çevresinde sıcak ışık. Bir daha sönmez.
5. **Minik robot bakar.** [S] [Ö] Hepsi kazmayı bırakır, başını bırakana kaldırır, yaklaşık 3 saniye sonra başını sallar ve kazmaya döner.
6. **Halka kapanır.** [Ö] Gökteki dev de küreğini durdurur ve kendi göğüne bakar: onun da üstünde biri vardır. Sonra herkes kazar.
7. **Son.** [S] Yazı ve sahne kesmesi yoktur, oyun sürer. Hedef yazısı kalkar.

## Kurallar

- Kristal ekibindir: kim aldıysa alsın, sunağa gelen herkes bırakabilir. Bir kez bırakılır, geri alınmaz.
- Çekirdek ayağında değilse ya da oyuncunun yakıtı bittiyse bırakılamaz.
- `E` yalnızca kolun yetiştiği yerden çalışır: sunağın ortasına 1,15 m (`CoreHandReach`), kapağın arkasından değil. Daha uzaktan kol havada kopuk duruyordu.
- Kristali alınmış eski kayıt buradan devam eder. Kayıt sürümü 20.
- Dev o sırada hâlâ dönüyorsa göğe, yeniden kazmaya başlayınca bakar.

## Kodda nerede

| İş | Yer |
|---|---|
| Kural, saat, kim verdi | `FKraterGiantWork::PassOn` ve `Get...` süreleri (`Crew.Giant`, kaydedilir) |
| `E` ve sunucu | `AKraterDigger::IsAtSmallWorld`, `ServerPassOn` |
| Uzanan kol | `UKraterArm`: giyilen robotun kendi kolu, ucunda devin parmaklı eli (`UKraterGiantHand`) |
| Düşen kristal, toz | `AKraterGift::PassOn` |
| Fırın, bakan robotlar | `AKraterCore::Burn` ve `Play`, `FKraterTinyDigger::Watch` |
| Devin bakışı | `AKraterLid`, `FKraterGiantPose::Wonders` |

Duman için ayrı malzeme vardır (`M_SmallPuff`): büyüğü göze 25 cm'den yakınken ve toprağa 40 cm'den yakınken silinir, minik dünyada ise her şey bu kadar yakındır.

## Bu tasarımda yok

Satışla minik dünyaya kristal düşmesi, orada makineler ve ikinci ay; jenerik; kepçe. Her biri ayrı plandır.
