# Co-op altyapısı

**Durum:** Yol ve yapım sırası 25 Aralık 2026'da onaylandı ("onaylıyorum başla"). Dayanağı `design/game-brief.md`: "1-4 kişilik ekip" ve "Steam için ... gerçek co-op". Her adımın sonunda rapor verilir, commit ayrıca sorulur. Onay, karşılaştırmayı ve beş adımı kapsıyordu; **(karar)** diye işaretli yerler ilk kez bu notta yazıldı ve ilk adımın raporunda ayrıca söylenir.

**İlk dört adım yapıldı ve denendi (25-26 Aralık 2026).** Sonuçlar yapım sırasında yazılı. 2. adımın planı, karakterin robot olması ve fırına satmanın 2. adıma alınması 25 Aralık'ta, 3. ve 4. adımın planları 26 Aralık'ta onaylandı.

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

### Arkadaşın hareketi
- **Motorun düzeltmesi:** oyunu kuran her adımı kendisi hesaplar, birkaç santim farkta arkadaşı geri çeker. Zemin iki oyunda aynı anda açılmadığı için ayağının altını kazan arkadaş her ısırıkta 10-12 cm sarsılır. Denendi: 100 ms gecikmede 4 saniyede 9 sarsıntı.
- **Arkadaşın kendi yerini kabul etmek:** **seçildi.** Oyunu kuran, arkadaşın söylediği yeri 2 m'ye kadar kabul eder (`FriendLeash`), daha uzaksa geri çeker. Aynı denemede tek sarsıntı var, o da ilk ısırığın açtığı basamak. Bedeli: hile yapan bir arkadaş biraz hızlı gidebilir; arkadaşlar arasında oynanan oyunda sorun sayılmadı.

### Köstebeğin yolu
Arkadaş köstebeği gönderirken yolu daha tıklamadan görür. Yol eski tünellerden geçer, bu yüzden hesaplayanın bütün tünelleri bilmesi gerekir.
- **Tünelleri paylaşılan alana koymak:** sonradan katılana hepsi tek mesajda gider. Motor 64 KB'tan büyük mesajı göndermez; bir tünel adımı yaklaşık 40 bayt olduğundan sınır 1.600 adımda, 800 m tünelde dolar (hesap).
- **Yolu oyunu kurana sormak:** çizgi her fare hareketinde gecikme kadar geride kalır, saniyede 60 KB'a varır (hesap).
- **Arkadaşın yolu kendisinin hesaplaması:** **seçildi.** Tünelleri yer seçmeye başlayınca (F), eksik kalan yerden başlayarak ister; 256 adımlık parçalarla gelir. Oyunu kuran, gönderme isteği gelince yolu yeniden hesaplar.

### Geri gelen arkadaşın eşyası
- **Motorun hazır listesi (`AGameMode`):** ayrılanı 5 dakika bellekte tutar, oyun kapanınca unutur.
- **Arkadaşın kendi bilgisayarında saklamak:** Sons of the Forest ve Enshrouded böyle yapıyor; oyuncular eşyanın kaybolduğunu ya da çoğaldığını bildiriyor.
- **Oyunu kuranın kaydında, arkadaşın kimliğiyle:** **seçildi.** Kazıyla aynı anda yazılır, bu yüzden biri öbüründen eski kalmaz.

### Paylaşılan oyunu yeniden başlatmak
- **Herkesi bağlı tutarak seviye değiştirmek (seamless travel):** Epic'in önerisi. Oyuncu denetleyicisi yaşamaya devam ettiği için zemin hattının yeniden kurulması ayrıca yazılmalıydı.
- **Bağlantıyı bırakıp yeniden kurmak (`ServerTravel`):** **seçildi.** Sonradan katılmanın yolu aynen çalışır. Forumlarda bazen arkadaşı düşürdüğü yazıyor; ayrı deneme projesinde üç, oyunun kendisinde iki yeniden başlatmanın hepsinde arkadaş geri geldi.

### Robotun yürüyüşü
- **Hazır insan animasyonları:** robotu insan gibi yürütür, her alet ve yön için ayrı animasyon ister.
- **Kendi yürüyüş kodumuz:** **seçildi** (kullanıcı: "robot gibi yürümeli"). Ayaklar bastığı yerde kalır, engebeyi bulur, eller aletin sapında durur. Yeni bir tasarım yeni animasyon istemez.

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
| `AKraterDigger` | Oyuncu: elleri, çantası, aleti. Arkadaşın elleri oyunu kurandan ister ve olacağı hemen gösterir |
| `AKraterKeeper` | Kayıt. Gelmiş her arkadaşın çantasını, yerini ve bakışını da saklar |
| `UKraterGuest` | Bu oyunun oyuncusu başkasının oyununda kim, ve son paylaşılan oyun neden bitti. Seviyeler değişirken yaşar |
| `UKraterMovement` | Oyuncunun bacakları: koşma ve jetpack, her adımla birlikte oyunu kurana gider |
| `UKraterRobot`, `FKraterGait` | Öbürlerinin gördüğü robot ve onun yürüyüşü |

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

### Oyuncular
- **Kazma:** arkadaşın aleti, sesi, sarsıntısı ve tozunun yarısı hemen oynar; oyunu kurana yalnızca gözün yeri ve baktığı yön gider. Oyunu kuran ısırığı kendi zemininde yapar, çukur gecikme kadar sonra açılır, çanta oradan dolar.
- **Denetim:** göz, bedenden 2 m'den uzaksa ısırık yapılmaz. Alet süresinden sık ısırık da yapılmaz; geciken bağlantı birkaçını birden getirebildiği için 0,4 saniyelik pay vardır (`BiteSlack`).
- **Satma:** arkadaş fırına kendi çantasını boşaltır, para ekibin olur.
- **Görünen:** öbürünün robotu, elindeki alet ve vuruşu, ışın, toz, ses, lamba, jet alevi. Oyuncu kendi bedenini görmez; onun için robot hiç kurulmaz.

### Ortak kamp
- Para, yükseltmeler, eldeki ve kurulu makineler ekibindir. Herkes her şeyi alabilir, kurabilir ve sökebilir; izin sistemi yok (varsayım, planla birlikte söylendi).
- **İstek:** arkadaşın oyunu yalnızca ne istediğini yollar: neyi, kaçıncı basamaktan satın aldığını; hangi makineyi, gözü nerede ve nereye bakarken kurduğunu. Fiyatı, parayı, stoğu, menzili ve kurulacak yeri oyunu kuran kendi oyununda yeniden hesaplar. Göz bedenden 2 m'den uzaksa kurmaz.
- **Aynı anda iki istek:** ilk gelen kazanır. Öbürü nedenini okur: "Para az önce harcandı", "Bu az önce alındı", "Bu makine az önce söküldü", "Yükü az önce alındı". Yazı dükkân açıkken ekranın son satırında durur **(karar)**.
- **Basamak numarası:** iki kişi aynı yükseltmeyi aynı anda alırsa ikinci istek bir sonraki, daha pahalı basamağı almaz.
- **İkinci tık:** arkadaş, yanıt gelmeden aynı şeye yeniden tıklarsa bu aynı tık sayılır, yeni istek gitmez **(karar)**. İstek reddedilirse yeniden sorabilir.
- Satın alınan makine, dükkân kapanınca ve stoğa düşmüşse arkadaşın eline gelir. Elindeki makineyi başkası kurarsa eli boşalır ve bunu okur.
- Makineden alınan yük, alanın kendi çantasına girer; sığmayan makinede kalır. Sökülen makinenin içindeki yük satılır.

### Robot
- Oyuncunun bedeni madenci robotudur: `tools/asset-pipeline/make_robot.py` çizer, `import_robot.py` oyuna alır.
- Tasarımlar ayarlarda bir listedir (`RobotDesigns`); oyuncunun tasarımının numarası paylaşılır. Yeni tasarım aynı kemikleri taşıyan yeni bir modeldir, kod istemez. Bilinmeyen numara ilk tasarımı gösterir. Satın alma ekranı ileriki bir aşamadır.
- Yürüyüş robotça: hareketi servolar yapar, hedefini biraz aşıp yerleşir. Dizler geniş açılır, ayak düz ve sert basar, kalça bakışın arkasından adım adım döner, baş dengede kalır.
- Alet elindeyken göğüs bakışın 36° sağına döner ve alet omuz hizasında tutulur: sol kol göğse girmeden ancak böyle yetişir. Dik aşağı bakışta alet 38°den fazla eğilmez: sol el sapa daha aşağıda yetişemez.
- Jet alevi her ağızda tek bir levhadır ve hep bakana döner: boyası tek yüzlü olduğu için duran bir levha bazı yönlerden görünmez. Yakıt yoktur, alev zıplama tuşu havada basılı kaldığı sürece yanar.
- Lambanın ışığı camının önünden çıkar. Camın arkasında kalırsa robot dururken arada bir kendi gölgesine düşer ve söner.
- Adım sesi (`MadeSandStep`) ayak yere değdiği an çalar: kuma gömülen ağır, yumuşak bir ayak, ardından kısa bir motor sesi. Oyuncu kendi adımlarını da böyle duyar. Sesi Astra üretti. İlk hâli (`MadeTread`) tahta zemin gibi duyuluyordu: 150 Hz çevresinde çınlayan boğuk bir vuruşu vardı. Oyunun kaydında, isimsiz 12 kıyasın 12'sini yeni ses kazandı (tahta 8/10'dan 1-2,5'e, kum 3-4'ten 7'ye). Kumlu sesin tepeleri yuvarlanmaz (`cut_made.py`), yoksa yırtık duyulur.

### Arkadaşın oyunu
- Zemin gelene kadar koyu bir bekleme ekranı ve yüzde görür **(karar)**.
- Kaydetmez, kaydı açmaz.
- Oyuncu bastığı makineye ya da zemine bağlanmaz (`SetBase`): zemin parçalarının ağda adı yok, motor her adımda yer düzeltirdi.
- Hileler yalnızca oyunu kuranda çalışır.

### Kopma ve geri gelme
- **Eşya:** arkadaş ayrılınca ve her kayıtta çantası, yeri ve bakışı oyunu kuranın kaydına yazılır. Geri gelince oradan sürer. Yerinde artık bir makine varsa hemen yanına konur, hiç yer yoksa arkadaşların başladığı yere.
- **Kimlik:** arkadaşın ayar dosyasında bir kez üretilen rastgele bir numara. Bilgisayar ya da kişi hakkında bir şey söylemez. Numarayı öğrenen biri o arkadaşın yerine geçebilir; 5. adımda yerini Steam hesabı alır.
- **Erken dönen:** eski bağlantı henüz düşmemişse oyunu kuran onu kapatır, eşya yeni bedene geçer. Aynı ayar dosyasıyla açılan ikinci bir arkadaş penceresi de bu yüzden birinciyi düşürür.
- **Kesilen hat:** 15 saniye haber gelmezse iki oyun da bağlantıyı bırakır (`ConnectionTimeout`; motorunki 60). O sırada kopan arkadaş yerinde donuk durur ve dört kişilik yerini tutar.
- **Yazı:** arkadaş kendi kazısına döner ve nedenini okur: "Oyunu kuran çıktı", "Bağlantı koptu", "Oyuna ulaşılamadı", "Oyun sürümleriniz farklı", "Oyun dolu" ya da "Oyuna girilemedi".
- **"Baştan başla" ve "Önceki kazıya dön":** kazı kaydedilir, 4 saniye sonra öbürü açılır (`ServerTravelPause`, haber herkese ulaşsın diye). Arkadaşların oyunu bekleme ekranını gösterir ve kendiliğinden gelir. Yeni kazıda çantaları boştur; eski kazıya dönünce o günkü hâli gelir. Bekleme sırasında başka hile yapılamaz.
- **Sürüm:** iki oyun ancak sürüm numarası (`ProjectVersion`) ve bütün ayar değerleri (`UKraterTuning::Sum`) aynıysa buluşur. **Her yayında `ProjectVersion` artırılır**, yoksa kodu değişmiş iki oyun birbirini aynı sanır.
- Kopunca kendiliğinden yeniden bağlanma ve "arkadaşın ayrıldı" yazısı yok.

**Kurallar**
- Arkadaşın oyunu istekte bulunur, sonucu oyunu kuran hesaplar.
- Oyunu kuran çıkarsa oyun herkes için biter; kazı onun kaydında kalır.
- En çok 4 oyuncu (`MaxPlayers`).
- Adresle katılmak yalnızca geliştirme sürümünde vardır, motor yayın sürümünde kapatıyor. Oradaki yol 5. adımda Steam'dir.

## Yapım sırası
1. **Bağlanma ve sonradan katılma.** Kamp iki oyunda, zemin hattı, makineler, ekip, bekleme ekranı. *Test:* hat hangi boyda bölünürse bölünsün ve değişiklikler zemin yoldayken gelse de iki zemin aynı; kazılmış, her makineden biri kurulu çukura sonradan katılan arkadaşta zemin özeti, makineler, para ve bant aynı; hayalet makine gitmez. *Denetim:* bu bilgisayarda iki pencere, aynı yerden iki ekran görüntüsü; tek kişilik bütün testler.
   **Yapıldı:** 12 ağ testi ve öbür 59 test geçiyor; bilerek yapılan 11 yanlışın 10'u bir testi düşürdü, kalanı gereksiz çıkan bir satırdı. İki pencerede dolu kampla altı tur, biri kötü bağlantıda, ikisi kayıttan açılan kazıda: zemin özeti 146 kez karşılaştırıldı, hepsi aynı. Tek kişilik kalabalık sahnenin kare süresi artmadı (ortanca 11,0 ms, bir koşu). Görüntüler `production/qa/evidence/unreal-coop-*.png`. Tur: `-KraterDemo -KraterCoop` (`KraterDemo.h`).
2. **Oyuncular.** Birbirini görme (beden, elindeki alet, lamba), koşma ve jetpack, birlikte kazma: arkadaş yalnızca nereden nereye baktığını gönderir, oyunu kuran sıklığı ve menzili denetler; alet, ses ve toz arkadaşta hemen oynar, çukur gecikme kadar sonra açılır. *Test:* iki oyuncu birlikte kazınca zeminler aynı; menzil dışı ve çok sık ısırık reddedilir. Fırına satma da bu adımda.
   **Yapıldı:** 19 co-op testi ve öbür 69 test geçiyor; bilerek yapılan 10 yanlışın hepsi bir testi düşürdü. İki pencerede dolu kampla üç tur, biri iki yönde 60 ms gecikme ve %2 kayıpla: herkes öbürünün robotunu kazarken ve uçarken gördü, zemin özeti 86 karşılaştırmanın hepsinde aynı. Robot, denenen içerik paketine giriyor; paketlenmiş oyun açılmadı. Bir robot, lambasıyla birlikte ekran kartına kare başına yaklaşık 0,3 ms ekliyor; tek kişilik kalabalık sahnenin kare süresi artmadı (ortanca 11,1 ms, bir koşu). Görüntüler `production/qa/evidence/robot-*.png` ve `unreal-coop-*.png`. Turlar: `-KraterDemo -KraterRobot`, `-KraterDemo -KraterCoop`.
   **Kullanıcı denedikten sonra dört düzeltme (26 Aralık 2026):** jet alevi her yönden görünür, öbür oyuncunun lambası titremez, aleti tutan kollar gövdeye girmez, adım sesi robotik. Bunlarla 19 co-op testi ve öbür 72 test geçiyor; iki pencerede iki tur daha atıldı, zemin özeti 60 karşılaştırmanın hepsinde aynı.
3. **Ortak kamp.** Dükkânlar, kurma ve sökme, yük aktarma, köstebeği gönderme arkadaştan istek olarak gider. *Test:* aynı anda iki kişi son parayla iki şey alamaz; bir makineyi iki kişi sökemez.
   **Yapıldı (26 Aralık 2026):** 30 co-op testi ve öbür 75 test geçiyor; gruplar hâlinde bilerek yapılan 15 yanlışın hepsi bir testi düşürdü. İki pencerede dört tur: arkadaş çanta, vinç ve bant aldı, ikisini kurdu, köstebek kurup gönderdi, vinci söktü; son parayı 0,6 saniye gecikmeyle isteyince alamadı ve nedenini gördü. Para, seviyeler, stok ve makine sayıları her durakta iki oyunda aynı, zemin özeti 109 karşılaştırmanın hepsinde aynı. İlk tur bir kusur buldu: yanıt gelmeden ikinci kez tıklayan arkadaş kendi satın aldığını başkası almış sanıyordu; ikinci tık kuralı buradan çıktı. Görüntüler `production/qa/evidence/unreal-coop-09-*.png` … `unreal-coop-15-*.png`. Tur: `-KraterDemo -KraterCoop -KraterCamp`.
4. **Kopma, geri gelme, kayıt.** Kopan arkadaşın çantası ve yeri, oyunu kuran çıkınca yazı, yeniden başlatan hileler, farklı sürümün katılamaması. *Test:* zemin yoldayken kopma, geri gelen arkadaş, kayıttan açılan oyuna katılma.
   **Yapıldı (26 Aralık 2026):** 37 co-op testi ve öbür 82 test geçiyor; bilerek yapılan 11 yanlışın hepsi bir testi düşürdü. Zemin yoldayken kopma testi yeni kod gerekmeden geçti. İki pencerede bir tur: hattı kesilen arkadaş 15 saniye sonra kendi kazısında nedenini okudu, yeniden açılınca 24,7 kg çantasıyla aynı yere döndü; "Baştan başla"da ve "Önceki kazıya dön"de hile basıldıktan yaklaşık 5 saniye sonra kendiliğinden geldi. Ayarı farklı arkadaş ve dolu oyuna gelen arkadaş iki ayrı denemede doğru yazıyı gördü. Görüntüler `production/qa/evidence/unreal-coop-16-*.png` … `unreal-coop-24-*.png`. Tur: `-KraterDemo -KraterCoop -KraterReturn` (`KraterDemo.h`).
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
- Sons of the Forest, konuk eşyasını kendisi kaydeder: https://steamcommunity.com/app/1326470/discussions/0/3770113547002986926
- Enshrouded, kopunca kaybolan ve çoğalan eşya: https://enshrouded.featureupvote.com/suggestions/650116/allow-the-server-to-hold-unsynced-character-save-files-if-a-user-gets-disconnect
- Unreal'da seviye değiştirmenin iki yolu: https://dev.epicgames.com/documentation/en-us/unreal-engine/travelling-in-multiplayer-in-unreal-engine
- `ServerTravel` ile düşen arkadaş: https://forums.unrealengine.com/t/server-travel-doesnt-work-when-i-packaged/511718
- Steam bağlantısı: https://dev.epicgames.com/documentation/en-us/unreal-engine/using-steam-sockets-in-unreal-engine
- Motor kaynağı, 5.8.4: `NetConnection.h` onaylanmamış mesaj sınırı 512; `DataChannel.cpp` tek mesaj en çok 64 KB; `World.cpp` hızı iki tarafın ayarının küçüğü belirler; `PlayerController.cpp` `RestartLevel` yalnızca tek kişilik oyunda çalışır; `GameInstance.cpp` komut satırındaki adresi yayın sürümünde yok sayar
