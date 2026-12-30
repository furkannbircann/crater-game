# Yıldız labirenti ve çekirdek

**Durum:** 27 Aralık 2026'da onaylandı ("onaylıyorum"). Oyunun sonunun (`2026-12-27-ending-design.md`) ilk üç sahnesidir. Ay, yıldız ve aynalar ayrı adımlardır.

## Ne istiyoruz
- Çekirdeğe uzaysal bir labirentle ulaşılsın (kullanıcının isteği).
- Labirent, çekirdekten çıkacak minik dünyayı önceden sezdirsin.
- Oyuncu kaybolmasın, kilitlenmesin, ceza görmesin.

## Karşılaştırılan yollar

| Yol | Sonucu |
|---|---|
| Prototipteki düz, 10 x 10 odalı labirent | En ucuzu; ama hedef görünmez, her oda aynı |
| Aynayla ışık yöneltme bulmacası | Sondaki aynaları önceden harcar |
| **İç içe inen altı halka** | **Seçildi:** hedef hep görünür, zorluk halka halka artar |

Kaynaklar birer geliştirici yazısıdır, kesin kanıt değildir: [geri dönmek labirentte ağır gelir](https://www.moddb.com/news/the-making-of-maze), [harita ve uzak görüş yoksa yön kaybolur](https://gamedevdairy.substack.com/p/being-lost-on-purpose-mazes-in-video). Renk tek başına anlam taşımamalı: [Game Accessibility Guidelines](https://gameaccessibilityguidelines.com/?p=91).

## Yıldız labirenti: kurallar
- Uzayda asılı, çukurun ışıktan modeli gibi altı halka: Toz, Kil, Mavi kaya, Bazalt, Meteor demiri, Boşluk camı. Her halka bir öncekinden alçaktır, kalp ortada parlar.
- Her halka iki şeritlidir. Dış şeritten girilir, iç şeritteki kapıdan bir alt halkaya inilir.
- Şalter, halkanın turkuaz ve pembe ışık duvarlarını değiştirir: biri açılınca öbürü kapanır. Desenleri de farklıdır. **Her halkanın şalterleri yalnızca o halkayı değiştirir.**
- Halkalar en az 0, 1, 1, 2, 2 ve 3 basış ister. İlk halkada şalter ve ışık duvarı yoktur.
- Yürünen karolar ışıklı kalır. **Q**, sıradaki şaltere ya da kapıya giden yolu kısa süre gösterir.
- **X**, bulunulan halkanın başına götürür. Co-op'ta arkadaşın şaltere basması birini kapalı bir yerde bırakabilir; halkanın başından ise kapıya her durumda yol vardır.
- Yakıt azalmaz, jetpack çalışmaz. Çıkıp geri gelince bitirilen halkalar açık kalır. Makineler dışarıda çalışmayı sürdürür.
- Tahmin: yol yaklaşık 530 m, düşünmeyle 8-15 dakika.

## Çekirdek: kurallar
1. Yaklaşık 66 m derinde, ortaya yakın, mühürlü bir odadadır. Boşluk camını kıran alet gerekir. Mühür, biri çekirdeği gözüyle görünce anılır (30 Aralık 2026): odası 16 m öteden oluşur, ama arada kaya varken oyuncu ondan habersizdir.
2. **E** ile labirente girilir. Oyundaki herkes kalbe varınca mühür kırılır, çekirdek madalyon gibi açılır.
3. Taşırken iki el doludur, kazılmaz; biraz yavaşlanır, yakıt 1,4 kat hızlı biter. Işınlanma geçidinden geçmez. Yakıt biterse çekirdek düştüğü yerde kalır.
4. Kampta fırının yanındaki ayağa konur. İçindeki çukur, kazılan şeklin üstten görünüşüdür ve her sabah güncellenir.
5. Çekirdek ayağına konunca ışık tohumu aya uçar: `2026-12-27-moon-design.md`, "Tohum ve ayın kalbi".

## Minik dünya
- Çukurun üstten yüksekliği 113 x 113 noktada okunur (`FKraterTinyPit`), çekirdeğin kâsesine gerçek toprağın boyasıyla çizilir. Yan tüneller görünmez.
- Derinlik enine göre yaklaşık 2,2 kat basıktır: yoksa 70 m kâseye sığmaz.
- Çekirdek bulununca, mühür kırılınca ve her sabah yeniden okunur. İş karelere bölünür, oyun durmaz.
- Oyuncu sayısı kadar minik robot, oyuncuların seçtiği tasarımla, daha çok kazılmış yerlerde kazar. Yaklaşık 6 cm boyundadır; ölçeğe göre büyüktür, yoksa seçilmez.
- Kenarda minik ve sönük bir fırın durur.
- Kapak açılınca "Biri kazıyor.", ayağa konunca "Yavaş." yazar.
- Ayaktaki çekirdeğe bakana yanındaki şarj istasyonu önerilmez.

## Co-op
Labirente herkes girebilir. Açılan kapılar ve şalterler ortaktır, ama yolu herkes kendi yürür (kullanıcının isteği, 30 Aralık 2026):
- Mühür, oyundaki herkes kalbe varınca kırılır. Kalbe varan "Diğer oyuncular bekleniyor: 1 / 2 kalbe vardı" yazısını görür, yoldakiler de kalpte beklendiklerini okur.
- Labirente giren, kendi vardığı en iç halkadan başlar. Kalbe bir kez varan çıkabilir, yine sayılır. Vardığı halka oyuncuyla birlikte kaydedilir.
- Oyundan ayrılan beklenmez. Önceki kurala göre açılmış mühür eski kayıtlarda açık kalır.

Çekirdeği bir kişi taşır, bırakırsa başkası alabilir. Minik dünyada oyuncu sayısı kadar robot kazar.

## Yapım sırası
1. **Bitti.** Labirentin kuralları, üretimi ve çözülebilirlik denetimi, testleriyle.
2. **Bitti.** Labirentin görünüşü, sesleri, giriş ve çıkış. Kendi göğü var: güneş ve sis bütün dünyaya ortaktır. Q'nun gösterdiği yol, karoların üstünde altın bir çizgidir. Asıl giriş 3. adımda gelen çekirdektir; hile ekranındaki düğme de kalır.
3. **Bitti.** Çekirdek odası, açılma, taşıma. Oda, biri 16 m yaklaşınca oyulur; böylece eski kazılarda da vardır. Yeri çukurun ortasıdır; 4,5 m yakınında makine varsa 8 m yana kayar. Altı kazılırsa çekirdek düşer. Ayağa konan çekirdek bir daha alınmaz. Labirentin ilerlemesi ve çekirdeğin yeri kaydedilir: kayıt bunun için şimdiden 9. sürüm oldu. Elde taşınırken kaydedilen çekirdek, açılışta yerde yatar.
4. **Bitti.** Kamptaki minik dünya.
5. **Bitti.** Co-op denemesi, hile düğmesi ve hız ölçümü. Hile ekranındaki "Çekirdek" mührü kırar ve oyuncuyu çekirdeğin önüne götürür; çekirdek başka yerdeyse odasına geri asılır. X, halkanın başına 2 metreden yakın duran arkadaşı yerinden oynatmıyordu: düzeltildi.

## Hız (RX 6600 XT, 1920 x 1080, editörün motoruyla)

| Nerede | Ortanca | Karelerin %99'u |
|---|---|---|
| En dolu kamp, çekirdek ayağında | 12,3 ms | 19,8 ms |
| Aynı kamp, dört oyuncu ve dört minik robotla | 13,7 ms | 19,7 ms |
| Yıldız labirenti | 7,6 ms | 10,6 ms |

- Minik dünya, tek oyuncuyla ortancayı değiştirmedi.
- **Açık kusur:** labirentin ilk iki halkasında, turda her seferinde aynı yerlerde, 30-110 ms'lik yaklaşık on takılma var. O anda ekran kartının önceki kareyi bitirmesi bekleniyor (`WaitingForGPU`), kartın kendi ölçtüğü iş ise 5-7 ms. Donanım ışın izleme, doku akışı, ayrılmış bellek ve Lumen tek tek kapatıldı, geçmedi. Gölgelendirici derlemesi değil. Neden bulunamadı; optimizasyonun 3. adımına kaldı.
