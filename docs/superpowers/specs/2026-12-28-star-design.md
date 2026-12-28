# 5. sahne: ay patlar, yıldız doğar

**Durum:** 28 Aralık 2026'da onaylandı ("Başla"), aynı gün beş adımı da bitti. Oyunun sonunun (`2026-12-27-ending-design.md`) 5. sahnesidir. [S] kullanıcının isteği, [Ö] öneri olarak onaylanan.

## Oyuncu ne yaşar

1. **Beş damar, beş köşe.** [S] Damar 6'dan 5'e iner, her biri yıldızın bir köşesidir ve bulununca yanık kalır. [Ö] Beşi ayın belinde, halkadan eşit uzakta, 72 derece arayla durur: ikisini bulan ötekilerin yerini çözer.
2. **Deprem.** [S] Kalp yanınca ay sarsılır, ekrana "Ay dağılıyor! Hemen kampa dön!" gelir. [Ö] Sarsıntı giderek artar, zeminden toz ve ışık çıkar, halkanın yönü gösterilir.
3. **Süre.** [Ö] Ölüm yok. 90 saniyede dönmeyeni halka kendisi kampa çeker. Patlama herkesin dönmesini bekler, en çok bu süre kadar.
4. **Patlama.** [S] Herkes kampa dönünce ay patlar, parçaları uzaya dağılır. [Ö] Önce 1,5 saniye sessizlik ve içe çekilen ışık, sonra tek beyaz parlama, katmanlarının renginde büyük taşlar, genişleyen ışık halkası. Kamera oyuncudan alınmaz.
5. **Hilal.** (Seçildi.) Ayın bir yanı kurtulur, kalan kabuk hilal biçimindedir. Halka söner, aya bir daha gidilmez.
6. **Hava dalgası.** [S] Ses ve dalga makineleri durdurup bozar. [Ö] Parlamadan 3 saniye sonra ufuktan toz duvarı gelir, oyuncuyu hafifçe iter, makineler sırayla susar ve duman çıkarır.
7. **Yıldız.** [S] Beş damar ve çekirdek yavaş yavaş birleşip yıldıza dönüşür. [Ö] Altın iskelet olarak asılı kalır, 40 saniyede birbirine çekilir, hilalin açık yanına oturur. Yazı: "Işığı aşağı indir."

## Bozulan makineler ve tamir

- Kurulu on makine türünün hepsi durur. Yükü, yeri ve seviyesi kalır. Fırın, tezgâh, yakıt ve şarj bozulmaz.
- Tamir: makinenin yanında `E` basılı, 4 saniye, bedava. İki kişi yan yana iki kat hızlı.
- **Şimdilik herkes tamir eder.** (Seçildi.) "Kim tamir edebilir" tek bir kuralda durur; roller gelince o kural Operatör'e bağlanır. Tek kişilik oyunda oyuncu her zaman tamir eder.
- Bozuk makine duman ve kıvılcım çıkarır, kırmızı yanar. Hedef yazısı "Bozuk makineler: 3/8 onarıldı" der.
- Yalnızca bu patlamada, bir kez bozulur.

## Yapılış

- **Parçalar:** 40-60 hazır taş, yolu formülle. Her oyun aynı saatten hesaplar, co-op'ta aynı görünür, fizik yükü yoktur. Chaos ve Niagara seçilmedi: oyunda ikisi de kullanılmıyor.
- **Bozulma:** `AKraterMachine` içinde tek kayıtlı alan. Makinelerin `Tick`leri ayrı olduğu için onunun da durduğu tek tek sınanır.
- **Durum:** tek sıra (sakin, deprem, patladı, yıldız). Kaydedilir ve paylaşılır.
- **Eski kayıt:** uyanmış damar sayısı en çok 5 olarak taşınır. Kalbi yanmış kayıtta oyuncu kampta açılır, patlama biraz sonra oynar.
- Sesler Astra ile: deprem, patlama, hava dalgası, bozulma, tamir, yıldızın doğuşu.

## Adımlar

1. **Bitti.** Beş damar, yıldız düzeni, eski kayıtlar (`FKraterVeinWork`). Halkanın altıncı taşı kalbindir.
2. **Bitti.** Deprem, uyarı, dönüş, süre (`FKraterStarWork`, `QuakeLasts`). Halkanın üstünde yolu gösteren ışık direği vardır; deprem başlayınca yukarı çıkılmaz.
   - Deprem kullanıcının isteğiyle sertleşti (`AKraterQuake`): 6 saniyeden 2 saniyeye sıklaşan şoklar, kopan kayalar, parlayan yarıklar, ışık fışkırmaları.
3. Patlama, parçalar, hilal. **Bitti:** son oyuncu döndükten 4 saniye sonra başlar (`BurstWaits`), 52 büyük ve 230 küçük parça 28 saniyede uzaklaşır. Hilal patlamadan sonra tepenin arkasından yükselir, yoksa kamptan yarısı görünmüyordu.
4. **Bitti.** Hava dalgası (`AKraterBlast`), bozulma ve tamir (`FKraterDamage`), on makinenin her biri için test.
   - Dalga parlamadan 3 saniye sonra 120 metre ötede belirir, saniyede 28 metre yaklaşır (`BlastWaits`, `BlastFar`, `BlastSpeed`). Önünden geçtiği makine o anda bozulur, bantlar tek makine sayılır.
   - Donma tek yerdedir (`AKraterMachine::TickActor`): bozuk makinenin `Tick`i çağrılmaz, saati durur, tamirden sonra kaldığı yerden sürer. Havadaki dronlar yere iner, geçidin ışığı ve lazerin ışını söner.
   - Bozuk makine sökülmez, yoksa söküp kurmak bedava tamir olurdu. `E` önce tamir eder; yükü tamirden sonra alınır.
   - Bırakılan tamir kaldığı yerde durur. "Kim tamir edebilir" kuralı `AKraterDigger::CanMend`.
   - Dalgadan önce alınan kayıt açılınca makineler yine bozulur. Kayıt sürümü 16.
   - En dolu kampta (34 makine, iki köprü vinciyle) patlama, dalga ve yıldızla kare ortancası 13,4 ms, karelerin %99'u 18,6-19,8 ms içinde (`measure.py blast`, 2 koşu).
5. **Bitti**, 4. adımdan önce yapıldı. Yıldızın birleşmesi (`AKraterStar`, `M_MoonStar`), hile düğmesi "Ayı patlat", iki oyunlu tur, bütün testler, derlemeler, kare süresi.
   - İskelet parlamadan sonra belirir, 12. saniyeye kadar asılı durur (`StarWaits`), 40 saniyede birleşir (`StarJoins`). Doğuş sesinin en gür anı birleşmeye denk gelir.
   - Boş kampta patlamadan yıldıza kadar kare ortancası 10,3 ms, karelerin %99'u 12,6 ms içinde (`measure.py star`, 2 koşu).
   - "Işığı aşağı indir" yalnızca bir kez yazılır. Kalıcı hedef yazısı 6. sahneyle gelir.

6\. sahne (aynalar) ayrı planla gelir.

## Riskler

- Tek başına oynayanda tamir uzayabilir: 20 makine 80 saniye tutma ve yürüme demektir. Süre ayarlanabilir tutulur.
- Parlama ışığa duyarlı oyuncuyu rahatsız edebilir: tek parlama, hızlı yanıp sönme yok.
- Gökte ay büyüklüğünde patlamanın başarımı için kaynak bulunamadı; 3. adımda ölçülür.
