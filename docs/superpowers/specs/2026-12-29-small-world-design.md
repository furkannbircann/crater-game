# 8. sahne: kristali minik dünyaya bırak

**Durum:** 29 Aralık 2026'da onaylandı ("başla"), devin göğe bakışı dahil. Oyunun sonunun (`2026-12-27-ending-design.md`) son sahnesi. [S] kullanıcının seçtiği hikâyeden, [Ö] öneri olarak onaylanan.

## Oyuncu ne yaşar

1. **Yol.** [Ö] Kristal kuşaktayken hedef yazısı "Devin kristali sende: sunaktaki minik dünyaya götür" olur.
2. **Bırakma.** [S] Sunakta `E` basılır. [Ö] Robotun sol eli kâsenin üstüne uzanır, parmaklar açılır, kristal düşer: devin hareketinin aynısı. Kamera oyuncudan alınmaz.
3. **Düşüş.** [Ö] Kristal, büyük dünyada düştüğü yerin minik dünyadaki karşılığına toz kaldırarak saplanır ve orada kalır. Boyu minik robotun yaklaşık iki katıdır.
4. **Minik fırın yanar.** [S] [Ö] Ağzında ateş, bacasında duman, çevresinde sıcak ışık. Bir daha sönmez.
5. **Minik robot bakar.** [S] [Ö] Hepsi kazmayı bırakır, başını bırakana kaldırır, yaklaşık 3 saniye sonra başını sallar ve kazmaya döner.
6. **Halka kapanır.** [Ö] Gökteki dev de küreğini toprağa saplar, bırakır ve yan durur. Sonra yalnızca başı kalkar ve kendi göğüne bakar: onun da üstünde biri vardır.
   Sunaktaki oyuncunun arkasında kaldığı için minik robotlar baş salladıktan sonra başlar, sesi ve hafif bir titremesi vardır, 14 saniye sürer. (İlk hali 6 saniyeydi ve robotlarla aynı andaydı: kullanıcı görmedi.)
7. **Son.** [S] Dev hâlâ göğe bakarken "Son." yazar, ardından kazının özeti gelir. Kart kapanınca dev döner, dağların üstünden eğilir ve oyuncuyu yakından izler. Orada kalır, kayıtta da. Oyun durmaz. Hedef yazısı kalkar.

## Son yazısı ve kart

Kullanıcı 29 Aralık 2026'da seçti: "Son." ve kazının özeti. Önceki "yazı yok" kararının yerini alır.

- Önce yalnız "Son.", 3 saniye sonra kart: süre (gün), kazılan toprak, en derin nokta, birden çok kişi varsa ekip. Altında "Kazı sürüyor."
- `Enter` kapatır, dokunulmazsa 60 saniyede gider. Fare ve tuşlar oyunda kalır: kart açıkken kazılır.
- Bir kez çıkar. Oyuncu o anda bir ekrandaysa, çıkınca görür. Kayıttan açılan oyunda yeniden çıkmaz.
- Dev, herkes kartı kapatınca döner. Kapatmayan ya da menüde kalan varsa en geç 65 saniyede. Bitmiş eski bir kayıtta açılınca döner.
- Yan durması baş içindir: arkası dönükken sırt çantası, aşağıdan bakana başını kapatır.
- Karşılaştırılanlar: yalnız "Son." (emek görünmez), tam jenerik (co-op'ta herkesi durdurur, son kare kazı olmaz). Yapımcı adları en sonda ana menüye konabilir.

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
| Arkadaşın gördüğü el | Robotun yumruk eli o sırada gizlenir, yerine aynı parmaklı el gelir; kristal parmak uçlarında durur (`AKraterDigger::GiveByHand`) |
| Uzanan kol | `UKraterArm`: giyilen robotun kendi kolu, ucunda devin parmaklı eli (`UKraterGiantHand`) |
| Düşen kristal, toz | `AKraterGift::PassOn` |
| Fırın, bakan robotlar | `AKraterCore::Burn` ve `Play`, `FKraterTinyDigger::Watch` |
| Devin bakışı | `AKraterLid`, `FKraterGiantPose::Wonders` |
| Son yazısı ve kart | `FKraterEnding` (kural, sayılar), `SKraterEnding` (çizim), `FKraterGiantWork::GetOver` (ne zaman), `AKraterHUD::ShowEnding` |
| Devin dönüp izlemesi | `FKraterGiantWork::Watches` ve `Watch`, `AKraterDigger::ServerReadTheEnd` |

Duman için ayrı malzeme vardır (`M_SmallPuff`): büyüğü göze 25 cm'den yakınken ve toprağa 40 cm'den yakınken silinir, minik dünyada ise her şey bu kadar yakındır.

## Bu tasarımda yok

Satışla minik dünyaya kristal düşmesi, orada makineler ve ikinci ay; jenerik; kepçe. Her biri ayrı plandır.
