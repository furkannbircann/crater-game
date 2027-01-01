# Kazı katmanlarında görsel çeşitlilik

2 Ocak 2027 · Altı katman ana kazı alanında varsayılan olarak açık. Ay yüzeyi eski materyali kullanıyor.

## Oyun içi kontrol

[Fener altında altı yüzey](../../../production/qa/evidence/unreal-strata-six.jpg). Soldan sağa, yukarıdan aşağıya toz, kil, mavi kaya, bazalt, meteor demiri ve boşluk camı.

Son turda 1280 × 720 çözünürlükte ortak dokuz sahnenin ortanca kare süresi 7,94 ms, en uzun kare 81 ms oldu. Altı katmanın tamamında en uzun kare 123 ms, örneklenen en yüksek ayrılmış bellek 2.991 MiB oldu. Fener sahnelerine parça gösterimi için 0,6 saniye eklendi ve daha fazla kuyu açıldı. Bu yüzden ölçümler yaklaşık karşılaştırma sağlar.

Editör oyununda `-KraterDemo -KraterSoilCheck -KraterSave=<yeni test adı> -KraterShots=<tam klasör yolu>` kullan. Her katmanda gündüz, gece, fener ve fener altında parça örneği alınır. Son karede parçalar doğrudan üretilir. Vuruş seslerini kontrol etmek için elle kazı yap.

Katman sınırlarını oyun ayarlarından alan materyal dünya konumunu ve derinliği kullanır. Renk, normal ve pürüzlülük değişir. Kazı geometrisi korunur. Materyali oluşturmak için `make_materials.py` çalışırken `KRATER_MATERIAL_ONLY=M_StrataSoil` kullanılır. Betik mevcut varlıkları atlar.

## İlk karşılaştırma

[Fener altında mevcut yüzeyler solda, deneme sağda](../../../production/qa/evidence/unreal-strata-trial.jpg). Yukarıdan aşağıya toz, kil ve bazalt. Yerel karşılaştırma dosyası `Saved/LocalCrew/SoilComparison.html` içinde üç ışık düzeni ve gri ton seçimi var.

1280 × 720, VSync kapalı, 5,9 / 14,0 / 35,2 m derinlikler, saat 13, saat 1 ve saat 1 fener açık. Dokuz sahnenin ortalama FPS değerlerinden hesaplanan kare sürelerinin ortancası mevcut yüzeyde 8,33 ms, denemede 8,00 ms. Windows GPU Process Memory sayacında Unreal işleminin ilk ve son çekim arasında örneklenen en yüksek ayrılmış belleği 2.970 ve 2.979 MiB. Sürüm başına tek tur, hız kazanımı sonucu çıkarılamaz. Derinde fenersiz görüş çok düşük.

## Toprak katmanlarının görsel prototipi

Bu konsept altı katmanın hedef görünümünü gösteriyor. Oyun içi ilk deneme yukarıdaki karşılaştırmada.

![Üst sırada toz, kil ve mavi kaya, alt sırada bazalt, meteor demiri ve boşluk camı](2026-12-31-toprak-cesitliligi.png)

- **Toz** — Rüzgârın dalga dalga şekillendirdiği ince kum ve seyrek yuvarlak çakıllar.
- **Kil** — Yüzeyi çatlamış, katmanlı ve yapışkan toprak. Kazıldığında yassı parçalar hâlinde ayrılır.
- **Mavi kaya** — Eğik, keskin taş levhaları ve ince damarlar. Kırıldığında köşeli pullar dökülür.
- **Bazalt** — Gözenekli, dikey volkanik sütunlar ve iri blok kırıntıları.
- **Meteor demiri** — Paslı kaya içine gömülü, yüzeyi çukurlu metalik damarlar ve koyu talaş.
- **Boşluk camı** — Mor yansımalı, kavisli obsidyen yüzeyler ve ince cam kırıkları.

## Hedef

Oyuncu, bir katmanı fener altında ve gri tonlu görüntüde bile yüzey biçiminden tanıyabilsin. Yakından küreğin açtığı kesit, uzaktan geniş duvarın deseni okunabilsin. Katmanların içinde de yer yer farklı oluşumlar görülsün.

| Katman | Uzakta görülen yapı | Kürek mesafesindeki ayrıntı | Kazıldığında önerilen tepki |
| --- | --- | --- | --- |
| Toz | Rüzgârla birikmiş ince dalgalar ve sakin düzlükler | İnce taneler, seyrek yuvarlak çakıllar | Kısa süren, yere yakın toz bulutu |
| Kil | Üst üste binmiş eğri bantlar | Kurumuş çatlak adaları ve hafif nemli kesitler | Birbirine yapışık yassı parçalar |
| Mavi kaya | Eğik tabakalar ve kesintili ince damarlar | Kırık levha kenarları, mat çizikler | Köşeli pullar |
| Bazalt | Koyu, dikey sütun kümeleri | Küçük gözenekler ve keskin kırıklar | Ağır, iri blok kırıntıları |
| Meteor demiri | Kayaya gömülü düzensiz metal şeritleri | Dövülmüş çukurlar ve oksit cepleri | Az sayıda kısa kıvılcım ve koyu talaş |
| Boşluk camı | Kavisli, kabuksu kırılma yüzeyleri | Seyrek yansıyan ince kenarlar | Ufak, kısa ömürlü cam kırıkları |

Ana kaya kesintisiz ve masif kalır. Cevherlerin belirgin kristal silueti ve parlaklığı yalnızca toplanabilir nesnelerde kullanılır.

## Uygulama sırası

1. Aynı kazı kesitinin gündüz, gece ve fener açık görüntülerini al. Mevcut kare süresi ve ekran kartı belleği kullanımını kaydet.
2. İlk örnek olarak toz, kil ve bazalt için üç yüzey hazırla. Aynı kamera açısından renkli ve gri tonlu karşılaştırmaları onaya sun.
3. Onaydan sonra kalan üç katmanı hazırla. Büyük şekilleri dünya koordinatlarına bağla. Yakın ayrıntılarda birkaç farklı doku kullan. Geçişlere kırık ve ince bantlar ekle. Aynı duvarda tekrar eden kare desenleri ve kazı parçalarının birleşim çizgilerini kontrol et.
4. Kazı sırasında çıkan parçaları ve sesleri katmana göre ayır. Çanta, kova ve haznede aynı malzeme görünümünü yük oranlarına göre kullan. Uzakta küçük parçaları kaldır.
5. Eski bir kayıt ve dört oyunculu turla doğrula. Yeni ayrıntılar bütün oyuncularda aynı noktada görünmeli. Katman sınırları, cevher konumları, kazı sertliği, satış değeri ve kayıt biçimi korunmalı.

## Onay ölçütleri

İlk örnekte oyuncu renk olmadan üç katmanı ayırt edebilmeli. Fener altında açık bölgelerde yüzey ayrıntısı kaybolmamalı. Zemindeki dekoratif damarlar cevher gibi görünmemeli. Performans karşılaştırması aynı kamera ve grafik ayarlarıyla yapılmalı.
