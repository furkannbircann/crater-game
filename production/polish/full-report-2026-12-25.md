## Performance Profile: Full
Generated: 2026-12-25

Optimizasyon planının 1. adımı (güvenilir ölçüm) ve 2. adımı (kalabalık sahne turu). Oyunun davranışı değişmedi, yalnızca ölçüm ve deneme turu kodu eklendi.

**Nasıl ölçüldü:** `python tools/perf/measure.py tour` ve `python tools/perf/measure.py crowd`, üçer koşu. Her koşu tek başına, normal öncelikle, 1920x1080, ekran görüntüsü almadan oynandı. Unreal 5.8.4, geliştirme sürümü (`UnrealEditor.exe -game`). Bilgisayar: RX 6600 XT, i5-11400F, 16 GB bellek.

**Kalabalık sahne:** oyunun izin verdiği bütün makineler son seviyede ve çalışır durumda: 6 vinç, 6 bant, 4 sarsıcı, 8 matkap, 4 köstebek. Görüntüler: `production/qa/evidence/unreal-crowd-*.png`.

### Performance Budgets
`project.yaml` içindeki dört bütçe boş. Kare süresi ve takılma, optimizasyon planındaki hedeflerle karşılaştırıldı.

| Metric | Budget | Measured | Status |
|--------|--------|----------|--------|
| Kare süresi, ortanca | 16,7 ms (plan) | kalabalık sahnede 11,7-12,1 ms | OK |
| Kare süresi, karelerin %99'u | 16,7 ms (plan) | gündüz çukur kenarında 21,1-21,9 ms | OVER |
| Kazarken 25 ms'yi aşan kare | 0 (plan) | kalabalıkta 0; genel turda koşu başına 14, 14 ve 14 | OVER |
| Çizim çağrısı | yok | çukur kenarında yaklaşık 1.260, başka yerlerde 410-440 | NOT ASSESSED |
| Bellek | yok | ölçülmedi | NOT ASSESSED |
| Yükleme süresi | yok | ölçülmedi | NOT ASSESSED |

### Kalabalık sahne
Eğik çizgiyle ayrılan sayılar üç koşunun sonuçlarıdır.

| Yer | Ortanca ms | Karelerin %99'u, ms | En uzun, ms | 16,7 ms üstü | 25 ms üstü |
|---|---|---|---|---|---|
| Çukur kenarı, gündüz | 12,8 / 13,9 / 14,2 | 21,9 / 21,1 / 21,8 | 45 | 46 / 51 / 59 | 4 / 0 / 1 |
| Kazarken, gündüz | 10,2 / 11,4 / 11,6 | 12,4 / 14,1 / 14,0 | 20 | 0 / 2 / 0 | 0 / 0 / 0 |
| Kamp, gündüz | 11,8 / 12,2 / 12,2 | 17,6 / 14,2 / 14,4 | 22 | 8 / 0 / 0 | 0 / 0 / 0 |
| Çukur kenarı, gece | 13,1 / 13,0 / 12,6 | 15,5 / 15,2 / 19,8 | 26 | 0 / 0 / 8 | 0 / 0 / 1 |
| Kazarken, gece | 10,5 / 10,5 / 10,8 | 13,3 / 16,0 / 14,7 | 20 | 0 / 5 / 0 | 0 / 0 / 0 |
| Kamp, gece | 11,9 / 12,0 / 12,0 | 14,0 / 14,5 / 14,6 | 18 | 0 / 3 / 0 | 0 / 0 / 0 |

### Genel tur
Oyunun ilk dakikaları: ilk kazı, satış, alışveriş, tünel, büyük çukur. Ortanca 10,5 / 10,5 / 10,6 ms. Hedefi bozan iki yer var:

| Yer | Karelerin %99'u, ms | En uzun, ms | 25 ms üstü |
|---|---|---|---|
| İlk kazı | 18,2 / 20,2 / 22,8 | 112 | 9 / 10 / 9 |
| İlk tünel | 53,0 / 38,5 / 30,5 | 126 | 5 / 4 / 5 |

### Hotspots Identified
| # | Location | Issue | Impact | Fix Effort |
|---|----------|-------|--------|------------|
| 1 | İlk kazı ve ilk tünel | Çizim iş parçacığı, görünürlük işlerini ya da RHI iş parçacığını bekliyor. Üç koşuda da neredeyse aynı anlarda oluyor, ilk kazıda 5 saniye sonra kesiliyor. Ekran kartının süresi normal; motorun sayacına göre bu karelerde yeni shader derlenmiyor. | Koşu başına yaklaşık 14 takılma, en uzunu 126 ms | Neden bulununca belli olur |
| 2 | Çukur kenarı, gündüz | Lumen sahne güncellemesi ekran kartında yaklaşık 7 ms sürüyor ve ilk 5 saniyede 0,13 saniyede bir geliyor. 156 yavaş karenin 118'i onunla aynı kareye denk geliyor; rastlantıyla 15 olurdu. | Karelerin %11'i 16,7 ms'yi aşıyor | Neden bulununca belli olur |
| 3 | Bütün sahne | Sıradan karede sınırı çizim iş parçacığı koyuyor: 11,9 ms. Ekran kartı 10,1 ms, oyun iş parçacığı 5,9 ms. | Şimdilik hedefin altında | - |

Ekran kartındaki en büyük tek kalem gölgeler: gündüz çukur kenarında 4,5-4,8 ms.

### Optimization Recommendations (Priority Order)
1. **Takılmaların nedenini bul** (planın 3. adımı): iki turu Unreal Insights ile kaydet, beklenen işin adını bul ve aynı turu paketlenmiş oyunda tekrarla. Takılma yalnızca editör sürümünde varsa düzeltmeye değmez. Risk: düşük, yalnızca ölçüm.
2. **Zeminin çizim yolu** (4. adım): yalnızca 3. adım zemini gösterirse.
3. **Gölgeler** (5. adım): asıl kazanç zayıf ekran kartlarında.

### Requires Investigation
- Çizim iş parçacığının neyi beklediği.
- Lumen güncellemesini neyin tetiklediği. Büyük olasılıkla kameranın hemen önünde kazan köstebek; kanıtlanmadı.
- Paketlenmiş oyun, başka bilgisayarlar ve çok oyunculu denenmedi.

### Deferred
Kullanıcının kararı, 25 Aralık 2026: 3. adım ve sonrası geliştirmenin orta seviyelerine bırakıldı, önce özellikler yapılacak.

### Ölçümü tekrarlarken
- Başka bir oyun, editör ya da derleme açık olmamalı. Tablodaki `idle` sütunu bir koşuda diğerlerinden belirgin düşükse araya başka bir program girmiştir, o koşu sayılmaz.
- Yeni bir makine önce `KraterDemo.cpp` içindeki kalabalık tura eklenmeli. Tur, bir makine çalışmıyorsa ya da oyuncu yeterince kazmıyorsa `NOT ALL OF THEM WORK` yazar.
- Genel tur, kalabalık turun kazı adımı düzeltilmeden önceki derlemeyle ölçüldü; genel turun kodu o derlemeden beri değişmedi.

Verdict: **COMPLETE**
