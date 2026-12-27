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
- **Seçilmeyen:** yeri dronun bulması. Kendi kendine yürür, ama istenmeyen yeri kazar.

## 2. İki adımlı geçit
- Önce kamptaki uç ("1/2"), sonra çukurdaki uç ("2/2", derinliği metre olarak yazar). Vazgeçilirse para ve geçit elde kalır.
- Kamptaki ucun yeri `FKraterSite::PlaceCamp`: dükkânların yanı ve arkası, fırının iki yanında bandın ardı ve çukurun kenarı. Kayıt sürümü 12.
- Dükkânların önünü kapatan yer kırmızıdır. Eski kayıtta kamptaki uç eski yerinde durur.

## 3. Neon tabelalar
- Yazı tipi Tilt Neon (OFL, `Content/Krater/Interface`). Parlaklık, harflerin arkasına üst üste çizilen soluk kenarlarla ve bloom ile yapılır; çevreye gölgesiz, küçük bir ışık vurur. Arada bir titrer.
- Makine Satıcısı turuncu, Gereç Dükkânı pembe, Tezgâh turkuaz, Şarj yeşil, Yakıt kırmızı, geçidin uçları turkuaz.
- **Seçilmeyen:** her tabelaya üç boyutlu cam tüp modeli. Geçidin derinliği değişen bir yazı olduğu için model yetmez.

## 4. Kuzey ışıkları
- Altı mor-pembe, ortası yeşil, tepesi kırmızı perdeler. Yaklaşık üç gecede bir; gecenin sayısından bulunur, bu yüzden co-op'ta herkes aynısını görür.
- **Seçilmeyen:** hacimli ışın yürütme. Bütün gök için pahalı; aynı görünüm gök boyamasında birkaç kat gürültüyle çıkar.
