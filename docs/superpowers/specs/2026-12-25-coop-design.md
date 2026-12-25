# Co-op altyapısı

**Durum:** Yol ve yapım sırası 25 Aralık 2026'da onaylandı ("onaylıyorum başla"). Dayanağı `design/game-brief.md`: "1-4 kişilik ekip" ve "Steam için ... gerçek co-op". Her adımın sonunda rapor verilir, commit ayrıca sorulur. Onay, karşılaştırmayı ve beş adımı kapsıyordu; **(karar)** diye işaretli yerler ilk kez bu notta yazıldı ve ilk adımın raporunda ayrıca söylenir.

**1. adım yapıldı ve denendi (25 Aralık 2026).** Sonuçlar yapım sırasında yazılı.

## Ne istiyoruz
- 4 kişiye kadar, kendi sunucumuz olmadan: biri oyunu kurar, öbürleri katılır.
- Sonradan katılan, çukuru ve makineleri o anki hâliyle bulur.
- Herkes aynı çukuru görür. Bir fark oluşursa oyun bunu kendisi bulur ve düzeltir.
- Tek başına oynayanın oyunu değişmez: beklemez, ağa kapı açmaz.
- Kazı yalnızca oyunu kuranda kaydedilir.

## Karşılaştırılan yollar

### Kazılan zemin
Bu bilgisayarda, motorla kurulu ayrı bir deneme projesinde ölçüldü. Son sütundan önceki değer en yoğun kamp içindir (saniyede yaklaşık 40 ısırık) ve ölçülen boyutlardan hesaplandı.

| Yol | Bir ısırık | Arkadaş başına | Sonuç |
|---|---|---|---|
| Değişen vokselleri göndermek | 96 bayt, çukur büyüyünce 303 | 11,8 KB/sn | Toz ve kristaller ayrıca gönderilmeli. Teardown denedi, bağlantı tıkandı |
| Her oyunun her şeyi kendisi hesaplaması | yok | yalnızca tuşlar | Factorio'nun yolu. Bütün makineler kare süresiyle çalışıyor, hepsi baştan yazılırdı. Tek sapma oyuncuyu düşürür |
| **Kazı komutunu göndermek** | yaklaşık 33 bayt | 1,2 KB/sn | **Seçildi.** Teardown'ın da son yolu |

Komut her bilgisayarda aynı çukuru açmalı. Denendi: sinüsleri başka işlemci yoluyla hesaplatınca milyonda 9.588 sinüs son basamakta değişti, ama 10.720 ısırık sonunda tek voksel, tek kristal farklı çıkmadı. Sinüsler bilerek trilyonda bir bozulunca 1 voksel, milyarda bir bozulunca 477 voksel değişti; fark 0,008 mm'yi aşmadı ve büyümedi. Buna rağmen oyunlar arada bir zeminin özetini karşılaştırır.

### Sonradan katılan
- **Bütün komutları baştan oynatmak (Teardown):** kayıttan sürdürülen kazının komutları yoktur, uzun kazıda bekletir.
- **Kayıttaki zemin bloğunu göndermek:** **seçildi.** Başta 124 KB, ortada 1.063 KB, dolu kampta 1,5 MB.

### Makineler
- **Kayıttaki hâlini göndermek:** bir kez yeter, sonra her değişiklik için ikinci bir yol gerekir.
- **Unreal'ın paylaşılan nesneleri:** **seçildi.** Yeni gelene o anki hâli motor kendisi gönderir, değişeni de.

### Motorun ağ sistemi
- **Iris:** daha büyük dünyalar ve daha çok oyuncu için. 5.8 sürüm notları üretime hazır diyor, kurulu motorda eklentisi hâlâ beta işaretli.
- **Varsayılan sistem:** **seçildi.** 4 kişiye yeter. Sonradan geçiş zor olmasın diye özel paketleme yazılmaz.

## Yapı

| Parça | İşi |
|---|---|
| `AKraterPitGameMode::BuildCamp` | Kampı kurar: zemin, gökyüzü, fırın, tezgâh, satıcı, bant. İki oyunda da aynı yerden çağrılır, bu yüzden kamp gönderilmez |
| `UKraterWire` | Oyunu kuran ile bir arkadaş arasındaki hat: zemin, sonraki değişiklikler, denetim. Oyuncu denetleyicisinin (`AKraterPitController`) parçasıdır |
| `FKraterChange` | Zemindeki tek değişiklik: ısırık ya da gevşetme, yeri, yarıçapı, en sert katmanı |
| `FKraterField::Hash` | Zeminin özeti: vokseller, gevşek yerler, alınmış kristaller |
| `AKraterMachine`, `TKraterEase` | Makinelerin ortak temeli: ne zaman paylaşılacağı, arkadaşın oyununda listeye girip çıkması. İkincisi saniyede 10 kez söylenen bir değeri sıçratmadan gösterir |
| `AKraterGameState` | Para, yükseltmeler, eldeki makineler, gün: motor paylaşır |

### Zemin hattı
1. Arkadaşın oyunu kampı kurar ve zemini ister. Dokunulmamış zemin bekleme ekranının arkasında kalır.
2. Oyunu kuran zemini o an kopyalar, arka planda paketler ve parça parça gönderir. İlk parça gidene kadar değişiklik göndermez: arkadaş, zeminde olmayan değişiklikleri ilk parçadan sonra gelenler olarak tanır.
3. O andan sonraki her değişiklik aynı sırayla arkasından gider. Zemin henüz yoldayken gelenler bekletilir, zemin açılınca üstüne işlenir. Oyunu kuran kimseyi beklemez.
4. Arkadaş "hazır" der ve bedeni o zaman doğar. Makineler beklemez, motor onları hemen gönderir.
5. 30 saniyede bir özet gönderilir **(karar)**. Tutmazsa arkadaşın oyunu zemini yeniden ister; oyun sürer.

Motor 512'den çok onaylanmamış mesajda bağlantıyı kapatır ve büyük mesaj öbür her şeyi durdurur. Bu yüzden zemin 900 baytlık parçalarla, bağlantının en çok yarısını kullanarak, en çok 64'ü yoldayken gider **(karar)**. Motorun hazır sınırı saniyede 100 KB; 512 KB'a çıkarılır **(karar)**: orta zemin 11 yerine yaklaşık 4 saniyede gelir (hesap). Ölçülen: dolu kampın 1,4 MB zemini bu bilgisayarda 7,5 saniyede, 80 ms gecikme ve %2 kayıpla 11,6 saniyede geldi.

### Makineler
- Oyunu kuran çalıştırır: yük, karar, kazma, para onda. Arkadaşın oyunu yalnızca gösterir: hareket, toz, ses, ışık.
- Durum saniyede 10 kez gider. Arkadaşın oyunu iki haber arasını düz geçer ve en çok 0,15 saniye geriden gösterir. Yalnızca sarsıcı ve bantlar aynı kuralla kendileri işler: sarsıcının düşüşleri sayılarak söylenir, yoksa hızlı düşüş kaçardı. Paylaşılan alanlara hiç yazılmaz, yoksa motor yanlış değeri düzeltmez.
- Ölçülen: 6 vinç, 4 sarsıcı, 8 matkap, 4 köstebek ve iki bantla dolu kamp, kazılar dahil arkadaş başına saniyede yaklaşık 10 KB.
- Hız hilesi açıkken arkadaşın bandı ve sarsıcısı normal hızda görünür. Matkap ya da sarsıcı yere otururken çıkan ses arkadaşta yok.
- Kurulacak yeri gösteren hayalet makine paylaşılmaz.
- Bandın uzunluğu paylaşılır. Üstündeki yük arkadaş hazır olunca bir kez gönderilir, sonra iki oyunda aynı kuralla akar **(karar)**. Arkadaşın bandı para kazandırmaz.

### Arkadaşın oyunu
- Zemin gelene kadar koyu bir bekleme ekranı ve yüzde görür **(karar)**.
- Kaydetmez, kaydı açmaz.
- Oyuncu bastığı makineye ya da zemine bağlanmaz (`SetBase`): zemin parçalarının ağda adı yok, motor her adımda yer düzeltirdi.
- Hileler yalnızca oyunu kuranda çalışır. "Baştan başla" ve "Önceki kazıya dön" 4. adıma kadar paylaşılan oyunda kapalıdır **(karar)**: motor paylaşılan oyunu aynı yolla yeniden başlatamıyor, kazı kaydedilmeden sürerdi.
- 2. ve 3. adım bitene kadar arkadaş yürür ve bakar; kazamaz, uçamaz, satamaz, kuramaz. Denerse bunu söyleyen bir yazı görür **(karar)**.

**Kurallar**
- Arkadaşın oyunu istekte bulunur, sonucu oyunu kuran hesaplar.
- Oyunu kuran çıkarsa oyun herkes için biter; kazı onun kaydında kalır.
- En çok 4 oyuncu (`MaxPlayers`).
- Adresle katılmak yalnızca geliştirme sürümünde vardır, motor yayın sürümünde kapatıyor. Oradaki yol 5. adımda Steam'dir.

## Yapım sırası
1. **Bağlanma ve sonradan katılma.** Kamp iki oyunda, zemin hattı, makineler, ekip, bekleme ekranı. *Test:* hat hangi boyda bölünürse bölünsün ve değişiklikler zemin yoldayken gelse de iki zemin aynı; kazılmış, her makineden biri kurulu çukura sonradan katılan arkadaşta zemin özeti, makineler, para ve bant aynı; hayalet makine gitmez. *Denetim:* bu bilgisayarda iki pencere, aynı yerden iki ekran görüntüsü; tek kişilik bütün testler.
   **Yapıldı:** 12 ağ testi ve öbür 59 test geçiyor; bilerek yapılan 11 yanlışın 10'u bir testi düşürdü, kalanı gereksiz çıkan bir satırdı. İki pencerede dolu kampla altı tur, biri kötü bağlantıda, ikisi kayıttan açılan kazıda: zemin özeti 146 kez karşılaştırıldı, hepsi aynı. Tek kişilik kalabalık sahnenin kare süresi artmadı (ortanca 11,0 ms, bir koşu). Görüntüler `production/qa/evidence/unreal-coop-*.png`. Tur: `-KraterDemo -KraterCoop` (`KraterDemo.h`).
2. **Oyuncular.** Birbirini görme (beden, elindeki alet, lamba), koşma ve jetpack, birlikte kazma: arkadaş yalnızca nereden nereye baktığını gönderir, oyunu kuran sıklığı ve menzili denetler; alet, ses ve toz arkadaşta hemen oynar, çukur gecikme kadar sonra açılır. *Test:* iki oyuncu birlikte kazınca zeminler aynı; menzil dışı ve çok sık ısırık reddedilir. Karakter modeli bu adımın başında sorulur.
3. **Ortak kamp.** Satma, dükkânlar, kurma ve sökme, yük aktarma, köstebeği gönderme arkadaştan istek olarak gider. *Test:* aynı anda iki kişi son parayla iki şey alamaz; bir makineyi iki kişi sökemez.
4. **Kopma, geri gelme, kayıt.** Kopan arkadaşın çantası ve yeri, oyunu kuran çıkınca yazı, yeniden başlatan hileler, farklı sürümün katılamaması. *Test:* zemin yoldayken kopma, geri gelen arkadaş, kayıttan açılan oyuna katılma.
5. **Steam.** Motorla gelen eklentilerle arkadaş listesi, davet ve bağlantı; oyunu açma ekranı. *Denetim:* ikinci bir hesap ve bilgisayar ister.

İlk dört adım bu bilgisayarda iki pencereyle denenir. İnternet üzerinden hız ve kopma ancak 5. adımda görülür.

## Kapsam dışı
Roller, kişi başı fiyat, bot ekip, ayrı sunucu, oyunu kuran çıkınca başkasına geçme, arkadaşın kendi bilgisayarında hile yapmasına karşı koruma (istekler yine de denetlenir), sesli konuşma, Mac.

## Kaynaklar
- Teardown co-op, komut akışı ve sonradan katılma: https://blog.voxagon.se/2026/03/13/teardown-multiplayer.html
- Factorio, sapma: https://wiki.factorio.com/Desynchronization
- Astroneer, zemini oyunu kuran yönetir: https://blog.astroneer.space/?p=205
- Unreal'da büyük veri göndermenin tıkadığı bağlantı: https://www.stevestreeting.com/2025/05/12/problems-with-unreal-network-saturation/
- Sonradan katılana durumun paylaşılan alanlarla gitmesi: https://forums.unrealengine.com/t/initial-network-replication-for-join-in-progress/303180
- Steam bağlantısı: https://dev.epicgames.com/documentation/en-us/unreal-engine/using-steam-sockets-in-unreal-engine
- Motor kaynağı, 5.8.4: `NetConnection.h` onaylanmamış mesaj sınırı 512; `DataChannel.cpp` tek mesaj en çok 64 KB; `World.cpp` hızı iki tarafın ayarının küçüğü belirler; `PlayerController.cpp` `RestartLevel` yalnızca tek kişilik oyunda çalışır; `GameInstance.cpp` komut satırındaki adresi yayın sürümünde yok sayar
