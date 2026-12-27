# Kayıt sistemi ve hile ekranı

**Durum:** 25 Aralık 2026'da onaylandı ("en iyi yöntemi seç ve başla"). Dayanağı `design/game-brief.md`: "Otomatik kayıt" ve "Hile ekranı". Önce kayıt yapılır, sonra hile ekranı. Her birinin sonunda rapor verilir, commit ayrıca sorulur. Kayıt (1-5. adımlar) ve hile ekranı (6. adım) bitti ve denendi.

## Ne istiyoruz
- Oyun kendi kendine kaydeder, açılınca kaldığı yerden sürer. Kapalıyken makineler çalışmaz.
- Güncelleme eski kaydı bozmaz. Bozuk bir dosya bütün kazıyı götürmez.
- Denemek için hile ekranı olur, yayınlanan oyunda olmaz.
- Yeni makine eklemek kaydı yeniden yazmayı gerektirmez.
- Aynı zemin verisi ileride co-op'ta katılan oyuncuya gönderilebilir.

## Karşılaştırılan yollar

### Zemin (1.364.305 voksel)
Zeminin %19'u değişmişken (10.720 ısırık), bu bilgisayarda, tek başına, ortanca:

| Yol | Boyut | Süre | Sonuç |
|---|---|---|---|
| Kayıt nesnesine düz alan | 6.664 KB | 84 ms, oyunu durdurur | Her kayıtta takılır |
| Her değeri sıkıştırmak | 3.202 KB | 15 ms | Boş zemin bile 2,9 MB |
| 16 bite yuvarlamak | 521 KB | 5 ms | Küçük, ama zemin birebir dönmez |
| Isırıkları yeniden oynatmak | 209 KB | açılışta 2,7 sn, 47.720 ısırıkta 12 sn | Kazdıkça uzar; kazı kuralı değişirse eski kayıt bozulur |
| **Dokunulmamış zeminden farkı sıkıştırmak** | 963 KB, boş zeminde 1,2 KB | 6 ms, arka planda | **Seçildi:** birebir döner, açılış 2,4 ms |

Oyun yalnızca kopyalarken durur: tek başına 0,3 ms, bütün makineler çalışan oyunda 1,2-3,1 ms (ortanca 1,6). 2 saniyede bir kaydederken bile kalabalık turun ortanca karesi değişmedi (12,2 ms, kayıtsız 12,1).

### Makineler ve oyuncu
- **Elle yazılan alan listesi:** kısa ve hızlı. Alan eklenince eski dosya yanlış okunur, sürüm sürüm elle düzeltmek gerekir.
- **Unreal'ın kayıt nesnesi (`USaveGame`):** her değer oraya bir kez daha yazılır ve geri kopyalanır. Biri unutulursa kaybolduğu anlaşılmaz.
- **Alanın kendisini işaretlemek (`SaveGame`):** **seçildi.** Dosyaya adıyla yazılır. Sonradan alan eklenen, silinen ve dizisi uzayan bir denemede eski dosya hatasız açıldı. Satisfactory de bu yolu kullanıyor.

### Dosya
Unreal'ın kendi kaydı doğrudan hedef dosyanın üstüne yazar; tam o anda kapanan bir oyun kaydı bozar. **Seçilen:** yanına yaz, diske indir, geri okuyup denetle, sonra yer değiştir; bir önceki kayıt da kalır.

### Hileler
Ekran bizim, işlevler Unreal'ın hile yöneticisinde (`UCheatManager`): yayın sürümüne derlenmez, ileride co-op'ta yalnızca oyunu kuran kullanabilir. Kendi yöneticimizi yazmak aynı korumaları yeniden yazmak olurdu.

## Yapı

| Parça | İşi |
|---|---|
| `FKraterField::Pack` / `Unpack` | Zemini baytlara çevirir ve geri kurar |
| `FKraterSave` | Dosya: başlık, denetim, yer değiştirme, bir öncekine dönüş |
| `AKraterKeeper` | Ne zaman ve neyin kaydedileceği; yalnızca oyunu kuranda vardır |
| Makinelerde `Resume()` | Okunan alanlarla kaldığı yerden çalışır |
| `UKraterCheats` | Hilelerin işlevleri; oyuncu denetleyicisi (`AKraterPitController`) onu motora tanıtır |
| `SKraterCheats` | Hile ekranı. Dükkân ekranıyla ortak görünümü ve kapatma tuşları `SKraterScreen` içinde |
| `FKraterWord` | Basılan tuşların harfleri arasında `hile` sözcüğünü duyar |

**Zemin bloğu:** boyutlar, dokunulmamış yükseklikler, kristaller, fark, gevşek yerler. Yükseklikler ve kristaller blokta durduğu için zemin formülü, tohum ya da kristal oranı değişse de eski kazı aynı kalır. Bu ikisi yüzünden dokunulmamış zeminin bloğu 92 KB tutar; yukarıdaki 1,2 KB yalnızca farktır.

**Geri kalanı:** adı ve uzunluğu olan kayıtlar (ekip, oyuncu, makinelerin her biri). Tanınmayan ad atlanır, eksik olan başlangıç değerinde kalır. Unreal'ın sürüm bilgisi de yazılır; motor yükselince eski dosya okunabilsin diye.

**Kurallar**
- 20 saniyede bir ve oyun kapanırken kaydeder (`SaveSeconds`). Paketleme ve yazma arka plandadır, iki yazma üst üste binmez.
- Dosya `Saved/SaveGames/Krater.sav`, bir önceki `Krater.before.sav`.
- Açılmayan dosya silinmez, tarihli bir adla kenara alınır (`Krater.sav.<tarih>.broken`); oyuncuya söylenir. Daha yeni sürümün dosyası da böyledir.
- Dosya ne okunabiliyor ne kenara alınabiliyorsa (başka program tutuyordur) o oyun hiç kaydetmez, yoksa eskisi ezilirdi; oyuncuya söylenir.
- Yazılamazsa oyuncuya söylenir.
- Kendi kendine oynayan turlar, başında kimse olmayan çalıştırmalar ve testler ne okur ne yazar. `-KraterSave=<ad>` denemeler için başka dosya kullanır.
- Kayıt yükseltme, makine, katman ve kristalleri listedeki sırasıyla tutar: yenileri sona eklenir. Araya ekleyen kod derlenmez.

## Hile ekranı
Oyunda `hile` yazınca açılır, `E` kapatır.

| Aç / kapat | Bir kerelik | Işınlan |
|---|---|---|
| Sınırsız para | Para ver (1 mn) | Kamp |
| Dolmayan çanta | Bütün kilitleri aç | Kil |
| Süper kazma | Her makineden bir tane | Mavi kaya |
| Hızlı makineler (10x) | Bütün seviyeler en üste | Bazalt |
| | Saati 6 saat ileri al | Meteor demiri |
| | Baştan başla | Boşluk camı |
| | Önceki kazıya dön | Yıldız labirenti |
| | Ay | Çekirdek |

- Aç / kapat hileleri kaydedilmez.
- İlk hile ve "Baştan başla" kazının kopyasını saklar (`Krater.clean.sav`), "Önceki kazıya dön" onu geri getirir. Bu iki düğme ancak ikinci basışta çalışır.
- Kopya varsa üstüne yazılmaz: baştan başlanan kazıda yapılan hile de asıl kazıya dokunmaz. Geri dönünce kopya asıl kayıt olur, sonraki ilk hile yenisini alır.
- Geri dönerken bırakılan kazı silinmez, tarihli bir adla kenara alınır (`Krater.sav.<tarih>.left`).
- Kopya yazılamazsa hile yapılmaz ve oyuncuya söylenir.
- Sınırsız parada ekibin kendi parası durur ve satışlarla artmaya devam eder; hile kapanınca o para görünür.
- Hızlı makineler zamanı uzatmaz: makineler her karede 10 kez çalıştırılır. Uzun bir adım, makinelerin kendi 0,1 saniyelik sınırına takılırdı. Bu yüzden pahalıdır: en dolu kampta (22 makine, son seviye) kare ortanca 12 ms'den 27 ms'ye çıkar.
- Işınlanma katmanın üst sınırının 3 m altında küçük bir oyuk açar. Orası daha önce kazılmışsa çevresinde zemini duran en yakın yeri seçer.
- Sözcük tuşun harfinden duyulur, `I`, `ı`, `i` ve `İ` kabul edilir. Son harf olan `E` oyuna gitmez, yoksa oyuncunun önündeki tezgâh açılırdı.
- "Ay" aya 100 ton toprak ekler ve çekirdeği, ayağının önünde, oyuncunun eline verir.
- Prototipteki çatlak, yıldız ve ekip hileleri kendi özellikleriyle gelir.
- `Krater Baslat.bat` artık para sormaz.

## Yapım sırası
1. Kaydedilecek alanlar işaretlenir. *Denetim:* var olan 43 test.
2. Zemin bloğu. *Test:* kazılmış ve gevşetilmiş zemin birebir döner; tohum değişse de kristaller kalır.
3. Dosya. *Test:* bozuk, yarım ve daha yeni dosya reddedilir; bir öncekinden sürer; açılmayan dosya silinmez.
4. `AKraterKeeper` ve `Resume()`. *Test:* her makineden biri kurulu bir kamp kapatılıp açılır, işaretli her alan aynı döner.
5. Gerçek oyunda deneme: kaz, kur, kapat, aç; önce ve sonra ekran görüntüsü. Kalabalık tur kayıt açıkken ölçülür. Rapor, commit onayı.
6. Hile işlevleri ve testleri, ekran, `hile` sözcüğü, ekran görüntüleri, `Krater Baslat.bat`. Rapor, commit onayı.

## Kapsam dışı
Başlangıç menüsü, birden çok kayıt yeri, bulut, kapalıyken kazanç, co-op'ta katılan oyuncunun kendi kaydı.

## Kaynaklar
- Satisfactory: işaretli alanlar, https://docs.ficsit.app/satisfactory-modding/v3.9.1/Development/Satisfactory/Savegame.html (sayfa kendini eski sürüm olarak işaretliyor)
- Unreal'da C++ kayıt sistemi: https://tomlooman.com/unreal-engine-cpp-save-system/
- Yalnızca değişen bloğu saklayan voksel eklentisi: https://voxel-tools.readthedocs.io/en/latest/streams/
- Teardown co-op, katılana değişikliklerin gönderilmesi: https://blog.voxagon.se/2026/03/13/teardown-multiplayer.html
- Unreal kayıt belgesi: https://dev.epicgames.com/documentation/en-us/unreal-engine/saving-and-loading-your-game-in-unreal-engine
- `UCheatManager`: https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/UCheatManager
- Steam Cloud: https://partner.steamgames.com/doc/features/cloud
- Motor kaynağı, 5.8.4: `GenericSaveGameSystem` hedefin üstüne yazıyor; `UGameEngine::PreExit` dünyayı sökmeden önce `OnWorldBeginTearDown` yayınlıyor
