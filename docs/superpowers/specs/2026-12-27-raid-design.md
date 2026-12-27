# Uzaylı saldırısı

**Durum:** 27 Aralık 2026'da ertelendi ("şimdilik bu baskın kalsın, planı sakla, daha sonra yapalım"). Plan onaylanmadı, kod yazılmadı. Kullanıcı istemeden başlanmaz.

## Kullanıcının istediği
- Oyunun orta seviyelerinde, birden fazla makine kurulunca ve alet Lazer kesici (7. seviye) olunca başlar.
- Bir kısım yaratık makinelere zarar verir, bir tür yalnızca makinelerde toplanan parçaları çalar.
- Yaratıklar lazerle kesilir.

## Verilen kararlar (27 Aralık 2026)
- Hırsızlar yalnızca kristal çalar.
- Yeni kazı açarken baskın "Normal / Sakin / Kapalı" seçilir.

## Açık karar
- Yakalayıcının taşına kristal eklensin mi? Bugün haznesine yalnızca meteor demiri düşer (`FKraterCatcherWork::Run`), yani çalınacak kristali yoktur. Öneri: taşın toplam değeri aynı kalsın, dörtte biri kristal olsun.

Aşağıdaki kuralların ve sayıların tamamı da öneridir.

## Kodda bulunanlar
- Zemin yalnızca eksilir, hiç geri dolmaz. Zeminde bir kez açık bulunan yol hep açık kalır; makineler ise yola sonradan kurulabilir.
- `FKraterField::Sample`, kazı alanında yüzeye uzaklığı verir: yaratığın sığıp sığmadığı buradan okunur.
- `FKraterLoad` kristallerin sayısını tutar, ama değerlerini toprağınkinden ayırmaz. Yalnızca kristal çalınacaksa kristalin kilosu ve değeri ayrı tutulmalı. Kayıt biçimi bir artar.
- `AKraterDigger::Bite` çanta doluyken ve yakın zemin yokken erken döner. Yaratığa vuruş bunlardan önce bakılmalı.
- Hesaplanan: kristaller her katmanda değerin %22-30'udur (katmanın orta derinliğinde). Yaklaşık 133 kg toprağa bir kristal düşer.

## Karşılaştırılan yollar

### Yaratıklar nasıl ilerlesin

| Yol | Sonucu |
|---|---|
| Unreal'in yürüme ağı | Her kazıda yeniden hesaplanır, [kare hızını düşürebiliyor](https://forums.unrealengine.com/t/navigation-mesh-rebuild-at-runtime-causing-20-40-fps-loss/325249); dik duvara uymaz |
| Hazır 3B uçuş eklentisi ([örnek](https://www.github.com/TheEmidee/UESVONavigation)) | Dışa bağımlılık; 5.8'de denenmedi |
| Dronların yolu (yukarı, yatay, aşağı) | Hazır; ama üstü kapalı makineye inemez |
| **Kendi zemin verimizde 3B yol arama** | **Öneri:** süzülürler, tünele de girerler. Co-op'ta yalnızca yol ve kalkış saati gönderilir |

### Başka oyunlardan
- Deep Rock Galactic: [hırsız vurulunca kaçar](https://deeprockgalactic.gamepedia.com/Huuli_Hoarder), vurdukça yavaşlar, kaçarken yük düşürür.
- Riftbreaker: bir oyuncu [saldırının yönünü bilememekten ve sürekli onarımdan](https://forum.playday.one/t/the-riftbreaker-ot-rts-tower-defense-twin-stick-shooting-brilliance-and-its-on-game-pass/9430?page=2) şikâyetçi. Bu yüzden yön belli, onarım kısa.
- Dyson Sphere Program: [saldırının sertliği seçilebiliyor](https://devtrackers.gg/dyson-sphere-program/p/dd4a24d0-rise-of-the-dark-fog-faq).

## Kurallar
- **Başlangıç:** alet Lazer kesici ve en az 3 makine kurulu.
- **Zaman:** her akşam bir baskın, yani 17 dakikada bir. En çok 90 saniye sürer.
- **Haber:** krater duvarında üç oyuk olur. Geleceklerin oyuğu 30 saniye önce parlar, ses ve yazı çıkar.
- **Sayı:** 2 yaratık, her 3 makine için 1 fazlası, en çok 8. Üçte biri hırsızdır.
- **Kemirgen:** çalışan makineye yapışır, 12 saniyede durdurur. Makine yıkılmaz, yükü kalır. Yanında 4 saniye **E** basılı tutunca bedava onarılır.
- **Hırsız:** kristali en çok olan hazneye gider, taşıyabildiğini alıp oyuğuna kaçar. Vuruldukça yavaşlar.
- **Çalınan kristal kaybolmaz:** kesilen hırsız düşürür. Kaçarsa oyuğun önünde birikir, oyuncu gidip alır.
- **Lazer:** yaratığa 14 m'den yetişir (kazıda 4,4 m), çanta doluyken de keser. Kemirgen 1,5, hırsız 2,5 saniyede ikiye ayrılır; kan yok.
- **Oyuncuya zarar vermezler.**
- **Savaşmadan çözüm:** hazneyi akşamdan boşaltmak ya da kristali sonra oyuktan almak.

| Yeni kazıda seçim | Ne olur |
|---|---|
| Normal | Yukarıdaki gibi. Eski kazılar da böyle açılır |
| Sakin | Yalnızca hırsızlar, yarı sayıda; makine durmaz |
| Kapalı | Baskın yok |

## Yapım sırası
1. Kurallar, yol arama ve kayıt, testleriyle. Yol aramanın hızı burada ölçülür.
2. İki yaratık ile oyuğun modeli ve sesleri.
3. Baskının oyuna girmesi: lazer, onarım, kristali geri alma.
4. Co-op, yeni kazı seçimi, hile düğmesi, tur ve hız ölçümü.

## Kapsam dışı
Yem koyma, makineyi elle kapatma, yeraltı yuvası ve hikâye. Yuva ile hikâye `docs/research/2026-12-27-replayability.md` içindeki kararları bekler.
