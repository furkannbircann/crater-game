# Dronla taşıma, iki adımlı geçit, neon tabelalar, kuzey ışıkları

**Durum:** 28 Aralık 2026'da onaylandı ("başla").

## 1. Dronla taşıma
- Matkaba bakan oyuncu "Dronla Taşı" der ve yeni yeri kurar gibi seçer. Yeri dron değil oyuncu seçer: çukurun şeklini matkabın yeri belirler.
- Boştaki bir dron matkabı ışınla kaldırır, götürür, bırakır. Üstündeki sarsıcı ve haznedeki yük birlikte gider.
- Dron yuvası ister, ücretsizdir. Üstü kapalı matkaba dron inemez, nedeni yazar.
- Matkap durunca haber çıkar.
- Köstebek ve vinçler taşınmaz: yerleri çukurun kenarına bağlıdır.
- Yalnızca bulunduğu yerde artık kazamayan matkap taşınır: ana kayaya varmış ya da katman hem ona hem üstündeki sarsıcıya sert gelmiş. O zaman `E` yük almaz, taşıtır; yük matkapla gider.
- Dronun işleri `Lifts`, `Hauls`, `Sets` (`FKraterNestWork`). Yerden kalktığı an matkap yeni yerine aittir: o sırada kaydedilen oyun yeni yerinde açılır. Çağrılmış ama daha alınmamış matkabın emrini kayıt tutmaz.
- Vincin kolu altından geçerken dron kolun içinden geçer görünür: vincin altındaki matkap da taşınabilsin diye.
- **Kendiliğinden taşıma (30 Aralık 2026, kullanıcı istedi; önce "istenmeyen yeri kazar" diye seçilmemişti):** otomasyon durmasın diye dron yuvası, takılan makineye yeri kendisi bulur ve taşır.
  - Hangi makineler: otomatik matkap (üstündeki sarsıcıyla), tek başına duran sarsıcı ve yörünge lazeri. Vinçler çukurun kenarına bağlı olduğu için taşınmaz.
  - Ne zaman: altındaki zemin ona çok sertse ya da ana kayaya vardıysa. Yalnızca kazılmayı bekleyen sarsıcı yerinde kalır.
  - Nereye: önce en yüksek zemin (2 metrelik basamaklarla), aynı yükseklikte en yakını. Altında kırabildiği en az 2 m toprak olmalı; yer, elle kurmanın kurallarına uyar, üstü açıktır ve oyunculara 3 m'den yakın değildir (`FKraterSite::FindHighest`, `AKraterNest::Rescue`).
  - Uygun yer yoksa bir kez haber verir, 20 saniyede bir yeniden bakar.
  - Matkabın yerini oyuncu yine seçebilir: dron onu kaldırana kadar `E`, "Yerini Kendin Seç".

## 2. İki adımlı geçit
- **30 Aralık 2026'da değişti:** ilk tık yüzeydeki ucu hemen kurar, yeri de kampla sınırlı değildir; kuralı `2026-12-26-gate-design.md` içinde.
- Önce kamptaki uç ("1/2"), sonra çukurdaki uç ("2/2", derinliği metre olarak yazar). Vazgeçilirse para ve geçit elde kalır.
- Kamptaki ucun yeri `FKraterSite::PlaceCamp`: dükkânların yanı ve arkası, fırının iki yanında bandın ardı ve çukurun kenarı. Kayıt sürümü 12.
- Dükkânların önünü kapatan yer kırmızıdır. Eski kayıtta kamptaki uç eski yerinde durur.

## 3. Neon tabelalar
- Yazı tipi Tilt Neon (OFL, `Content/Krater/Interface`). Parlaklık, harflerin arkasına üst üste çizilen soluk kenarlarla ve bloom ile yapılır; çevreye gölgesiz, küçük bir ışık vurur. Arada bir titrer.
- Neon yalnızca geçidin iki ucunda kaldı (turkuaz). Dükkân ve istasyon yazıları aynı gün kaldırıldı, beğenilmedi. Yerine denenen düz simge plakaları da beğenilmedi.
- **Çatılarda dev nesneler (28 Aralık'ta taslakla onaylandı):** ne satıldığını yazı ve simge değil, çatıdaki nesne söyler.
  - Tezgâh: çapraz çekiç ve anahtar, üstlerinde küçük lamba.
  - Makine satıcısı: vinçten zincirle sarkan kazıcı, hafifçe sallanır.
  - Gereç dükkânı: yanan madenci lambası, dinamit demeti, halat kangalı. Tek lamba değil, çünkü orada ileride dinamit gibi başka gereçler de satılacak.
  - Yakıt ve şarj: tabelasız, gövdeleri kendini anlatıyor.
- Modeller `make_showpieces.py` ile yapılır. Panosuz gövdelerle birlikte `Content/Krater/Camp` içindedir.
- **Seçilmeyen:** her tabelaya üç boyutlu cam tüp modeli. Geçidin derinliği değişen bir yazı olduğu için model yetmez.

## 4. Kuzey ışıkları
- Altı mor-pembe, ortası yeşil, tepesi kırmızı perdeler. Yaklaşık üç gecede bir; gecenin sayısından bulunur, bu yüzden co-op'ta herkes aynısını görür.
- **Seçilmeyen:** hacimli ışın yürütme. Bütün gök için pahalı; aynı görünüm gök boyamasında birkaç kat gürültüyle çıkar.
