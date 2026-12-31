# Krater — Otomasyon ve makine ekosistemi

31 Aralık 2026 · Araştırma ve tasarım raporu · **Onay bekleyen öneri**

Krater'de oyuncu kazdığı dünyayı zamanla kendi kendine çalışan bir madencilik kampına dönüştürebilir. Oyuncu nerede kazılacağını, hangi malzemenin nereye gideceğini ve gelecekte nasıl bir Ay oluşacağını belirler. Makineler tekrarlanan işleri üstlenir. Keşif ve hikâye oyuncunun kontrolünde kalır.

Bu rapor mevcut kod incelemesini, benzer oyunlardan çıkarımları ve yeni tasarım önerilerini bir araya getirir. Önerilen fiyatlar, puanlar ve süre hedefleri oyun testiyle doğrulanmayı bekliyor.

## 1. Başlangıçtan finale mevcut deneyim

### 1.1. Üretim zinciri

```text
Oyuncu → çanta ───────────────────────────────────→ fırın
            └→ kovalı vinç → kenar haznesi → bant → fırın
Matkap → hazne → erişebilen vinç veya dron ───────→ fırın
Kazıcı sürü → toprak topları ─────────────────────→ fırın

Satış → ortak para → ekipman ve makineler
      └→ Ay büyürken satılan toprak → Ay'ın katmanları
```

Vinç kapsama alanındaki matkabın yükünü alabiliyor. Dronlar açık erişimi olan matkapları ve bantsız hazneleri destekliyor. Yörünge lazeri de satış değerini doğrudan ekleyebiliyor. Darboğaz, hattın hangi malzemeyi hangi koşulda taşıyacağını oyuncunun yeterince yönetememesi.

### 1.2. Mevcut makineler ve maliyetler

| Makine | Kilit + ilk birim | Toplam | Görev | Geliştirme fırsatı |
|---|---:|---:|---|---|
| Kovalı vinç | 100 + 200 | 300 | Yük taşıma | Toplama önceliği |
| Bant | 400 + 500 | 900 | Fırına aktarım | Ayırma ve yönlendirme |
| Sarsıcı | 700 + 900 | 1.600 | Toprak gevşetme | Zincirleme titreşim |
| Otomatik matkap | 1.500 + 2.200 | 3.700 | Kazı | Öğretilen şekli kazma |
| Köstebek | 2.500 + 3.500 | 6.000 | Yer altı operasyonu | Yeniden tasarım |
| Raylı köprü vinci | 8.000 + 12.000 | 20.000 | Geniş alan taşımacılığı | Ağır makine indirme |
| Geçit | 15.000 + 25.000 | 40.000 | Ulaşım | Malzeme transferi |
| Dron yuvası | 30.000 + 35.000 | 65.000 | Lojistik | Görev dağılımı |
| Asteroit yakalayıcı | 200.000 + 250.000 | 450.000 | Uzaydan kaynak toplama | Özel materyaller |
| Yörünge lazeri | 1.000.000 + 1.300.000 | 2.300.000 | Büyük ölçekli kazı | Arazi şekillendirme |

Fiyatlar [KraterTuning.h](../../../Source/Krater/Gameplay/KraterTuning.h) ve [KraterStock.cpp](../../../Source/Krater/Gameplay/KraterStock.cpp) varsayımlarına dayanıyor. Eski devir tablosu farklı fiyatlar içeriyor. Köstebek varsayılan olarak satışa kapalı (`bMole = false`). Tablodaki bedeli yapılandırmada saklı. Altı eser tamamlanınca ayrıca 12 böcekten oluşan kazıcı sürü açılıyor.

### 1.3. İlerlemedeki boşluklar

| Aşama | Oyuncunun yaptığı iş | Otomasyon ihtiyacı |
|---|---|---|
| Başlangıç | Kaz, doldur, taşı, sat | Çok yüksek |
| Toz | Kürek ve çanta geliştir | Çok yüksek |
| Kil | Sert zemini ve yakıtı yönet | Çok yüksek |
| Mavi kaya | Matkap ve vinç kur | Yüksek |
| Bazalt | Derinliğe ulaş, yük çıkar | Yüksek |
| Meteor demiri | Geliri gelişmiş makinelere yatır | Yüksek |
| Boşluk camı | Büyük ölçekli kazı yap | Orta |
| Çekirdek | Labirenti keşfet, çekirdeği taşı | Orta |
| Ay | Damarları uyandır ve kalbe ulaş | Çok yüksek |
| Yıldız ve dev | Işık bulmacalarını çöz | Orta |
| Final sonrası | Uzun vadeli hedef belirle | Çok yüksek |

**Başlangıç.** Başlangıç çantası 100 kg, yüzeydeki tozun taban değeri 0,25 para/kg. Tek oyuncuda cevher, derinlik ve geliştirme bonusları hariç tam çanta 25 para getirir. İlk vinç için 12 tam çanta, çelik kürek için 12 çanta daha gerekir. Bant tek başına 36 çanta eşdeğerindedir. Küçük kürek yalnızca toz kazdığı için kil sınırında taşıma ve alet geliştirme birbiriyle yarışır. Bunlar örnek hesaplar. Gerçek süreyi rota, cevher, derinlik ve ekip büyüklüğü değiştirir.

**Orta oyun.** Daha fazla gelir elde eden oyuncu kazı önceliği, yük yönlendirme, tükenen bölgeden taşınma, gece vardiyası ve ekip içi görev dağılımı üzerinde daha fazla söz sahibi olmalı. Bir hattın neden durduğunu görmek, onu düzeltmenin ilk adımıdır.

**Final.** Labirentten çıkarılan çekirdek, sunak, Ay, yıldız, aynalar, dev ve minik dünya güçlü bir hikâye kuruyor. Daha önce kurulan kampın bu aşamalardaki etkisi görünür hale getirilebilir. [Ay modeli](../../../Source/Krater/Gameplay/KraterMoonWork.cpp) satılan farklı toprakları zaten katmanlar halinde topluyor. Oyuncunun bu bileşimi bilinçli biçimde yönlendirmesi en güçlü fırsatlardan biri.

## 2. Benzer oyunlardan araştırma

| Kaynak | İncelenen mekanik | Krater için çıkarım |
|---|---|---|
| [Hydroneer](https://store.steampowered.com/app/1106840/Hydroneer/) | Suyla çalışan modüler madencilik makineleri | Hortum, erişim ve mesafeyi kurulum kararına dönüştür |
| [Factorio geliştirici günlüğü 405](https://www.factorio.com/blog/post/fff-405) | Bant içeriğini okuma ve lojistik kontrolü | Hazne ve bant bilgisini makine kararlarına bağla |
| [Oddsparks](https://store.steampowered.com/app/1817800/Oddsparks_An_Automation_Adventure/) | Küçük yardımcıların oluşturduğu taşıma trafiği | Robotların hareketi hem sevimli hem okunabilir olsun |
| [Autonauts](https://store.steampowered.com/app/979120/Autonauts/) | Robotlara görev öğretme | Oyuncu bir işi göstererek tekrarını öğretsin |
| [Timberborn](https://store.steampowered.com/app/1062090/Timberborn/) | Arazi değişimi, su ve dönemsel kaynak yönetimi | Çukurun şekli lojistik düzenini değiştirsin |
| [Dome Keeper](https://store.steampowered.com/app/1637320/) | Kazı, ekipman ve geri dönüş baskısı | Yardımcılar geri dönüş riskini azaltırken yakıt kararını korusun |
| [The King is Watching](https://store.steampowered.com/app/2753900/) | Bakışla üretim önceliği belirleme | Fener ve göz temasıyla kısa emirler ver |
| [shapez 2](https://store.steampowered.com/app/2162800/shapez_2/) | Belirli üretim sonuçlarıyla teknoloji açma | Yeni işlevleri katman bileşimi ve başarılara bağla |

Bu kaynaklar mekanik karşılaştırması için kullanıldı. Özgünlük değerlendirmesi tasarım görüşüdür. Krater'i ayrıştırabilecek birleşim, oyuncunun kazdığı boşluğun komuta, sattığı toprağın başka bir dünyaya, yardımcıların ise karakter sahibi bir ekibe dönüşmesidir.

## 3. Başlangıç makineleri

### 3.1. Pıtır — Yardımcı taşıyıcı robot

**75 para.** Tekerlekli, üstünde metal leğen bulunan küçük robot gözleriyle oyuncuyu takip eder. Çanta dolmaya yaklaşınca yanına gelir. Oyuncu yükü aktarır, Pıtır fırında boşaltıp geri döner. Ağır yükte tekerlekleri zorlanır, boşken hızlanır. Beklerken ayağını yere vurur ve teslimatta sevinir.

Başlangıç kapasitesi 35 kg, hızı 3 m/sn, çalışma derinliği 5 m, ekip sınırı dört adet. Geçerli yol bulamadığında güvenli kenardan aşağı bakar. Daha derin kazıda vinç ve dronlar değerini korur.

### 3.2. Hortumlu toprak emici

**180 para.** Kenara kurulan eski tip süpürgenin körüklü hortumunu oyuncu çalışma alanına taşır. Toz ve sarsıcıyla gevşetilmiş kili emer. Haznesi dolunca bekler, bantla sürekli boşalır. Uzun hortum emişi azaltır, ağır taşlar ağzını tıkayabilir. Hortumun ucunu aynı anda tek oyuncu taşır. Sarsıcı → emici → bant ilk otomatik hatlardan biri olur.

### 3.3. Taklitçi robot

**450 para.** Kayıt düğmesine basan oyuncu örneğin bir bölgeye gidip beş kez kazar, kovaya boşaltır ve başlangıca döner. Robot bu görevleri sırayla tekrarlar. İlk sürüm git, kaz, boşalt ve tekrarla komutlarıyla sınırlı kalır. Zemin değiştiğinde yeni yol arar. Ulaşamazsa durup oyuncudan yeni hedef ister. Aynı tuşları körlemesine tekrarlamak yerine görevin hedefini hatırlar.

## 4. Orta oyun makineleri

### 4.1. İki kişilik kepçe

**5.500 para.** Aşınmış turuncu ve sarı gövde, geniş paletler, hidrolik pistonlar, iki robotluk kabin ve hareketli arka hazne. Sürücü hareketi, freni ve denge ayaklarını yönetir. Operatör kolu, kazmayı ve boşaltmayı kontrol eder. Tek oyuncu iki görev arasında geçiş yapar.

Yük arka hazneye, vinç kovasına veya mobil banda boşaltılabilir. Yüzeyde ve rampalı arazide bağımsız çalışır. Dik çukurlara raylı köprü vincinin ağır yük aparatıyla indirilip çıkarılır. Denge ayaklarının altındaki destek alanında kazı engellenir. Güvenli zemin olmadan vinç yükü bırakmaz.

### 4.2. Gezici bant robotu

**2.800 para.** Paletli kısa bant çukur içinde kepçeden veya önceki banttan yük alır. Çıkışını bir sonraki banda ya da vinç haznesine bağlar. Çukur derinleştikçe oyuncu hattı kademeli taşır. Arazi, aktarım yönü ve bağlantı mesafesi kurulum kararlarını etkiler.

### 4.3. Toprak ayrıştırıcı

**4.500 para.** Karışık yükün mevcut katman ve cevher bilgilerini okuyarak fiziksel renkli kollarla çıkış seçtirir. Örneğin toz fırına, kil prese, cevher ayrı hazneye gider. Oyuncu malzeme biriktirip satış sırasını ve Ay'ın bileşimini yönetebilir. Dolu çıkışta ilgili malzeme bekler. Ayrıştırma toplam ağırlığı ve satış değerini korur.

### 4.4. Toprak presi

**6.500 para.** Kazılan toprağı sınırlı sayıda modüler yapı parçasına dönüştürür.

| Girdi | Ürün | Kullanım |
|---|---|---|
| Toz | Sıkıştırılmış zemin | Geçici yol |
| Kil | Seramik plaka | Yapı ve yalıtım |
| Mavi kaya | Sert platform | Makine zemini |
| Bazalt | Dayanıklı blok | Köprü ayağı |
| Meteor demiri | Metal levha | Makine parçaları |
| Boşluk camı | Optik plaka | Işık sistemleri |

Oyuncu duvara platform, kepçeye düz çalışma alanı, çukura köprü veya makineye iskele kurabilir. Standart parçalarla sınırlı inşaat, kazıyı merkezde tutar.

### 4.5. Yer altı bakım istasyonu

**8.000 para.** Yüzeydeki yakıt ve şarj sistemine bağlanan taşınabilir istasyon robotlara yakıt, batarya ve bakım hizmeti sunar. Hat uzadıkça aktarım yavaşlar. Oyuncu derinlerde hangi bölgeye servis götüreceğine karar verir.

## 5. Krater'e özgü imza mekanikleri

### 5.1. Kazı hafızası

Oyuncunun kazdığı şekil başka bir noktada tekrarlanabilen üretim komutuna dönüşür. Örneğin oyuncu bir spiral merdiven kazar, şekli kaydeder ve daha derindeki başlangıç noktasını işaretler. Mevcut matkaplar kayıtlı adımları süre ve sertlik sınırlarına uyarak uygular. Kepçe rampası, tünel, düz platform, yuvarlak kuyu ve cevher galerileri de kaydedilebilir. Korunan bölgeye veya oyuncuya yaklaşınca çalışma durur.

### 5.2. Minik dünya üzerinden gerçek krateri yönetmek

Sunaktaki minik dünyada makinelerin küçük karşılıkları gerçek zamanlı hareket eder. Oyuncu parmağıyla kazı alanı çizer, korunacak bölgeyi işaretler, makine figürlerini taşıyarak görev verir ve dron çalışma alanını belirler. Tıkanmış hatları ve bir bölgenin tahmini değerini görebilir. İşaretler gerçek kraterdeki konumlara çevrilir. Makineler emirleri kendi hareket sınırları içinde uygular.

İleride minik robot da verilen işaretlere göre çalışabilir. Büyük dünyada geceyken minik dünyada gündüz olması, ertesi günün hazırlıklarına görsel bir karşılık verir.

### 5.3. Gezegen üretimi

Oyuncu ayrıştırıcıyla hangi toprağın ne zaman fırına gideceğini seçer. Satıştan önce Ay'ın beklenen bileşimini görür. Bugün elde edeceği gelirle ileride kazacağı dünyanın özellikleri arasında karar verir.

| Baskın malzeme | Önerilen Ay özelliği |
|---|---|
| Toz | Düşük yoğunluk ve kolay kazı |
| Kil | Dayanıklı tüneller |
| Mavi kaya | Daha fazla taranabilir damar |
| Bazalt | Sert kabuk ve derin mağaralar |
| Meteor demiri | Manyetik bölgeler |
| Boşluk camı | Işığı büken kristal bölgeler |

Örneğin ekip yüksek gelir için meteor demirini hemen satabilir veya manyetik bölgenin oluşumunu kontrol etmek için depolayabilir. Her bileşimde beş hikâye damarı ve Ay'ın kalbi erişilebilir kalır.

### 5.4. Yer çekimi halkaları

**180.000 para.** İki halka arasındaki alanda yükler seçilen yöne hareket eder. İlk sürüm toprak ve özel yük kapsülleriyle sınırlıdır. Dikey taşıma, duvar boyunca yatay aktarım ve kontrollü düşüş denenir. Ağır makineler ve oyuncu taşımacılığı sonraki aşamalarda değerlendirilir.

### 5.5. Yankıyla madencilik

**12.000 para.** Gelişmiş sarsıcıların konumu ve frekansı ayarlanır. Dalgaların kesişiminde gizli boşluklar tespit edilir, sert kaya gevşer veya cevherin çevresi hassas biçimde kazılır. İki oyuncu farklı sarsıcıları eş zamanlı tetikleyebilir. Tek oyuncu gecikmeli tetikleme kullanabilir.

### 5.6. Kazıcı böcek kolonisi

Elle kazı, top yapma, fırına basket ve başarılı atıştaki ince “lülülülü” sesi korunur. Koloni şu sırayla gelişir.

1. Dağınık yerleşimle kazı.
2. Oyuncunun işaretlediği bölgeye yönelme.
3. Derin çukurda birbirine pas verme.
4. Birlikte büyük toprak topu hazırlama.
5. Küçük çalışma alanları kurma.

Derindeki böcek topu üst kademedeki böceğe atar. Son böcek basket attığında bağırır, diğerleri sevinir. Başarılı seri kısa bir takım hızlanması sağlayabilir. Pas sırasında top tek yük olarak izlenir ve yalnızca son teslimatta satılır.

### 5.7. Bakış ve ışıkla emir verme

Robotla göz teması kurup hedef gösterme, takip veya durma emri verme ve fenerle kazılacak alanı aydınlatma. İleri aşamada aynalarla uzaktan emir iletilebilir. Makine emri aldıktan sonra oyuncu bakışını çevirebilir. Böylece kafa takibi, fener, ayna ve ışık mührü aynı kontrol dilini paylaşır.

## 6. Makinelerin birbirini yönetmesi

Fiziksel paneller, renkli kablolar, düğmeler ve sembollerle basit koşul ve eylem çiftleri kurulabilir.

| Sensör | Ölçüm |
|---|---|
| Ağırlık | Hazne doluluğu |
| Katman | Toprak türü |
| Cevher | Değerli materyal yakınlığı |
| Işık | Gece ve gündüz |
| Mesafe | Arazi ve makine uzaklığı |
| Titreşim | Yakındaki kazı faaliyeti |
| Oyuncu | Çalışma alanındaki robot |
| Isı | Fırın durumu |

Örnek kurallar

- Matkap haznesi %80 dolunca vinci çağır.
- Meteor demiri bulununca kazıyı durdur ve ekibe bildir.
- Gece başlayınca dronları çalıştır.
- Oyuncu çalışma alanına girince otomatik matkabı durdur. Güvenlik duruşu her zaman diğer emirlerden önce gelir.

Makine lambalarında yeşil çalışma, sarı malzeme bekleme, turuncu dolu hazne, mavi emir bekleme, kırmızı arıza anlamına gelir. Her durumun ayırt edilebilir simgesi bulunur. Oyuncu uzaktan hangi hattın neden durduğunu anlayabilmeli.

## 7. Gece ve gündüz otomasyonu

Mevcut gündüz 12, gece 5 dakika sürer. Önerilen görev dağılımı aşağıdadır.

| Gündüz | Gece |
|---|---|
| Güneş enerjisi toplama | Depolanmış enerjiyi kullanma |
| Ağır kepçe operasyonları | Sessiz ve hassas kazı |
| Yüzey taraması | Titreşim taraması |
| Kamp genişletme | Otomatik üretim |
| Güneş ışığını yönlendirme | Ay ışığıyla özel makineler |

**Ay ışığı toplayıcısı.** Ay'a dönen büyük bir çanak gece boyunca gündüz kullanılacak enerji depolar.

**Güneş fırını.** Doğru açıdaki yansıtıcılar işlem süresini azaltır. Erken aşamada basit bir yansıtıcı kullanılır. İleri aşamadaki hikâye aynalarının yetenekleri korunur.

**Gece vardiyası.** Oyuncu vardiya görevlerini belirler. Sabah raporunda kazılan kg, bulunan cevher, taşınan yük sayısı, kazanılan para ve bekleyen makine sayısı görünür. Örnek bir rapor 2.450 kg toprak, 14 cevher, 32 yük, 8.750 para ve 2 bekleyen makine gösterebilir. Bunlar örnek değerlerdir. İlk sürümde çevrimdışı gelir yoktur.

## 8. Co-op ve görev paylaşımı

| İsteğe bağlı rol | Araçlar |
|---|---|
| Kazı operatörü | Kepçe ve matkap |
| Lojistik sorumlusu | Vinç, bant ve dron |
| Keşifçi | Tarayıcı, mağara ve cevher araştırması |
| Kamp yöneticisi | Ayrıştırıcı, enerji ve minik dünya |

Roller serbestçe değiştirilebilir. Bir oyuncu aracı sürerken diğeri kepçeyi kullanabilir. Bir oyuncu vinçle arkadaşını indirebilir, yüzeyden ışığı yönlendirebilir veya minik dünyada hedef gösterirken arkadaşı yer altında çalışabilir. İki oyuncu ağır bir parçayı birlikte taşıyabilir. Tek oyuncu koltuk değiştirme, zamanlı tetikleme veya vinçle aynı işleri tamamlayabilmeli.

## 9. Önerilen ilerleme

| Aşama | Yaklaşık konum | Açılması önerilen sistemler |
|---|---|---|
| İlk yardımcı | 0–3 m | Pıtır |
| İlk otomasyon | 3–7 m | Emici ve vinç |
| Mekanik kamp | 7–16 m | Bant, taklitçi robot, sarsıcı |
| Endüstriyel kazı | 16–27 m | Kepçe, gezici bant, ayrıştırıcı |
| Yer altı üssü | 27–41 m | Pres, platform, bakım istasyonu |
| Akıllı makineler | 41–54 m | Sensörler, titreşim, kazı hafızası |
| İleri teknoloji | 54–66 m | Yer çekimi halkaları ve gelişmiş dronlar |
| Çekirdek | Yaklaşık 66 m | Minik dünyadan kontrol |
| Ay | Gece ve hikâye ilerlemesi | Ay madenciliği ve ışık toplama |
| Yıldız | Hikâye ilerlemesi | Işıkla otomasyon |
| Final sonrası | Serbest oyun | Minik dünya ve yeni gezegen üretimi |

Derinlikler rehberdir. Teknolojiler keşif ve başarılarla açılabilir. Örneğin ilk 500 kg teslimat bir taşıma teknolojisini, iki makinenin bağlanması sensörleri açabilir. Hikâye manuel oynanışla da tamamlanabilir kalmalı.

## 10. Tasarım öncelikleri

Puanlar 10 üzerinden öznel tahminlerdir. Uygulama sırasında teknik bağımlılıklar sıralamayı etkileyebilir.

| Sıra | Mekanik | Eğlence | Özgünlük | Zorluk |
|---:|---|---:|---:|---|
| 1 | Pıtır | 9 | 7 | Orta |
| 2 | Toprak emici | 8 | 6 | Orta |
| 3 | Ayrıştırıcı | 9 | 6 | Orta |
| 4 | Taklitçi robot | 10 | 9 | Yüksek |
| 5 | İki kişilik kepçe | 10 | 8 | Çok yüksek |
| 6 | Böcek kolonisi | 10 | 10 | Orta |
| 7 | Toprak presi | 8 | 7 | Yüksek |
| 8 | Fiziksel sensörler | 9 | 8 | Yüksek |
| 9 | Titreşim ağı | 8 | 9 | Orta |
| 10 | Kazı hafızası | 10 | 10 | Çok yüksek |
| 11 | Yer çekimi halkaları | 9 | 9 | Çok yüksek |
| 12 | Minik dünya kontrolü | 10 | 10 | Çok yüksek |
| 13 | Gezegen üretimi | 10 | 10 | Çok yüksek |

## 11. Teknik yapı ve doğrulama

- Mevcut `FKraterLoad` yük verisiyle ortak makine giriş ve çıkışları kur. Kütle, tür, cevher adedi ve değeri transfer boyunca koru. Kaynak boşalması ve hedefe ekleme tek sunucu işlemi olsun.
- Kazı ve sertlik için `FKraterField`, satın alma için `FKraterStock`, geliştirmeler için `FKraterUpgrades`, Ay katmanları için `FKraterMoonWork` kullan.
- Üretim, tüketim, görev atama ve envanteri sunucu yönetsin. Oyuncu ayrılırken görev kilitlerini bırak. Aynı hortum, yük veya koltuğun iki kullanıcıya atanmasını önle.
- Yeni makine kimliklerini mevcut listenin sonuna ekle. Eski kayıtları yeni makineler alınmamış şekilde yükle. Çalışma ortasında kayıt, yeniden yükleme ve bağlantı kopmasında kayıp veya çift satış olmadığını doğrula.
- Toprağın miktarını sayısal tut, görsel parçaları sınırlı üret. Uzak makinelerin görsel güncellemelerini seyrekleştir. Sürekli tam fizik simülasyonundan kaçın.
- Dolu kampta aynı kamera ve grafik ayarlarıyla kare süresi ortancasını, 99. yüzdeliği, ekran kartı belleğini ve gölge taşmalarını karşılaştır. Ekrandaki gölge uyarısının gizlenmesi performans sorununun çözüldüğünü kanıtlamaz.
- Tek oyuncu ve dört kişilik ekipte ilk satış, ilk yardımcı, çelik kürek, ilk sürekli hat ve katman geçiş sürelerini ölç. Taşımaya ayrılan süreyi, makine beklemelerini ve dakika başına geliri karşılaştır.
- Her grupta dört oyunculu katılma, ayrılma, yeniden bağlanma, çakışan görevler, tıkanan hatlar ve tükenen araziyi dene. Otomasyon olmadan finali ve farklı Ay bileşimlerinde beş damar ile kalbe erişimi doğrula.

## 12. A–E geliştirme planı

### A — Başlangıç otomasyonu

1. Hilesiz tek oyunculu ve dört kişilik ilerleme sürelerini ölç.
2. Pıtır'ın Blender konseptini hazırla. İlk yardımcıya 3–5 dakikada erişimi hedefle.
3. Emici ve hareketli hortumu prototiple. Çanta, vinç ve bant aktarımını bağla.
4. İlk denemede küçük bir kazı alanında Pıtır, emici ve mevcut kovalı vinci birlikte göster. Aşınmış metal, turuncu gövde, görünür mekanik parçalar ve robot gözlerini kullan.

### B — Lojistik ve üretim

1. Ortak giriş, çıkış, hazne, kapasite, aktarım ve durum bildirimlerini standartlaştır.
2. Ayrıştırıcı ve gezici bandı bağla. Ardından pres ve modüler platformları ekle.
3. Matkap, sarsıcı, vinç ve dronla ortak zincir kur. Dolu çıkış, hat sökümü ve kapasite sınırını dene.

### C — Karakter sahibi makineler

1. Taklitçi robotun görev kaydını, tekrarı ve değişen zeminde yol bulmasını prototiple.
2. Böcek paslaşmasını ve koloni davranışlarını ekle.
3. İki kişilik kepçe, tek oyunculu kontrol geçişi ve köprü vinciyle indirmeyi birlikte doğrula.

### D — Akıllı otomasyon

1. Doluluk, materyal, mesafe ve ışık sensörlerini fiziksel koşul panellerine bağla.
2. Titreşimle hassas kazı ve kazı hafızasını geliştir.
3. Yer altı bakımını, gündüz enerji toplamayı ve gece vardiyasını birlikte dene.

### E — İleri teknoloji ve final

1. Minik dünyayı kraterin kontrol modeline dönüştür. Kazı ve lojistik emirlerini gerçek alana yansıt.
2. Satılan toprağın Ay üzerindeki etkilerini okunabilir hale getir.
3. Yer çekimi ve ışık kontrollü makineleri geliştir.
4. Final sonrası minik dünya üretimini ayrı ilerleme döngüsü olarak değerlendir.

Her grup kendi prototipi, oyun içi değerlendirmesi ve performans karşılaştırması tamamlandıktan sonra ilerler. Bu belge uygulama onayı vermez. [Toprak çeşitliliği planı](2026-12-31-toprak-cesitliligi.md) ve ertelenen uzaylı baskını kendi kapsamlarında kalır.
