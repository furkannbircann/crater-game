# Kraterin çevresi ve sınırları

**Durum:** 27 Aralık 2026'da istendi: çevre görselleri, dolu bir gündüz göğü, fenerde kötü duran toprağın düzeltilmesi, kazı sınırı işaretleri, heybetli bir çekirdek yeri, fırının arkasına süs, uçuş tavanı ve yürüme sınırı. Koşul: performans kaybı olmayacak.

## Çevre
- **Kayalar ve kuleler:** kraterin duvarında, sınırın dışında durur. Katmanlı tortul kayadır: gezegenin toprağıyla aynı hikâyeyi anlatır.
- **Eski kazıcı:** duvarda yarı gömülü, paslı bir kazıcı durur. Burada daha önce de kazıldığını söyler.
- **Fırının arkası:** tank, borular, variller, hurda, sundurma ve anten. Kullanılamaz; duvarları vardır, içinden geçilmez.
- **Çekirdeğin yeri:** üç basamaklı, 4,6 m genişliğinde bir sunak. İki kolu ışıklı bir halkayı taşır, basamaklarında fenerler yanar. Satıcının yanındaki dar yerden açık bir yere alındı; ay oradan da görünür. Basamaklar yürünerek çıkılır.
- **Gündüz göğü:** gökte ince bulut kümeleri ve halkalı soluk bir gezegen vardır. Gece bulutlar kaybolur, yıldızlar kalır.

| Konu | Yollar | Seçilen |
|---|---|---|
| Bulut | Motorun hacimli bulutu; boyanmış gök kubbesi | **Kubbe.** Hacimli bulut için forumlarda kare başına 1-7 ms yazılıyor |
| Çok kez duran şeyler | Ayrı ayrı modeller; örneklenmiş modeller | **Örneklenmiş:** her tür tek çizimde çizilir |

## Sınırlar
Sayılar `KraterTuning.h` içindedir.

- Kazılabilen karenin çevresinde 40 bayrak durur; köşedekiler daha büyüktür. İçlerinden geçilir.
- Merkezden 56 m uzakta görünmez bir duvar vardır (`BorderRadius`). Yalnızca oyuncuyu durdurur, dronları durdurmaz. Dağlara çıkılamaz, haritanın dışı görülemez.
- Roket sırt çantası yeryüzünden en çok 11 m yükseğe çıkar (`JetCeiling`). Kraterin en alçak sırtı 14,5 m'dir. Tavana yaklaşınca yavaşlar, çarpmaz. Çukurun içinde hız eskisi gibidir.
- Sınırın dışında kaydedilmiş eski bir oyuncu, oyuna kampta başlar.

## Toprak ve fener
Fener 6 ve 3 parlaklıkta aynı görünüyordu, çünkü göz parlaklığa alışır. Asıl neden toprağın yakından ayrıntısız olmasıydı.

- Toprağa yakından görünen çakıl ve kırıntı eklendi. 26 m'den sonra kaybolmaya başlar, 32 m'de biter.
- Fenerin ışığı 6'dan 3,5'e indi, daha az sarı ve daha geniş oldu. Gözün biraz yanından ve üstünden gelir; böylece çakılların gölgeli bir yanı olur.
