# Yakıt ve şarj istasyonları

**Durum:** 26 Aralık 2026'da onaylandı ("robota hortum yada kablo olsun onun dışında onaylıyorum"). Dayanağı aynı günkü istek: "yukarı çıkınca otomatik yakıt doluyor bu mantıksız geldi", "kafa feneri için şarj istasyonu olsun", "geliştirme kısmında bu istasyonlarıda geliştirebilelim". `2026-12-26-fuel-design.md` içindeki kendiliğinden dolumun yerine geçer.

## Ne istiyoruz
- Dolum bir yer ve bir hareket olsun: pompaya gidilir, hortum takılır, tank dolar.
- Kafa feneri de bitebilsin, ama oyuncu karanlıkta çaresiz kalmasın. Asılan fenerler böylece bir işe yarasın.
- Kampta tek durak: satış, yakıt ve şarj aynı yerde.
- Para dolumu engellemesin. Parası biten oyuncu takılırdı; bedeli zaten yol ve bekleme.

## Karşılaştırılan yollar

### Kafa feneri nasıl biter

| Yol | Kim yapıyor | Sonucu |
|---|---|---|
| Üste konan şarj istasyonunda E ile, bedava; en iyi fener yaklaşık 5 dakika dayanır | [Lethal Company](https://game8.co/games/Lethal-Company/archives/438954) | Dönmek için ikinci bir neden verir |
| Şarj parayla, pil büyüdükçe daha pahalı | [A Game About Digging A Hole](https://progameguides.com/other-games/a-game-about-digging-a-hole-beginners-guide/) | Parası biten takılır |
| Işık sürekli azalır, bitince karanlık | SteamWorld Dig; [bir oyuncu bundan yakınıyor](https://www.mobygames.com/game/65795/steamworld-dig-a-fistful-of-dirt/user-review/2351877/) | Kazmak yerine ışık kovalanır |
| **İstasyonda bedava; açılıp kapanır, bitince çok zayıf bir ışık kalır** | — | **Seçildi:** yönetilebilir, ama hiç kimse zifiri karanlıkta kalmaz |

### Hortum ve kablo nasıl çizilir

| Yol | Sonucu |
|---|---|
| Kendi çizdiğimiz eğri (`USplineMeshComponent`) | Hesabı bizde, robot yürüyünce sallanmaz |
| Fizikli kemik zinciri | Hortum başına bir iskelet ve çarpışma; tek işi asılı durmak olan bir şeye pahalı |
| **Motorun kendi kablosu (`UCableComponent`)** | **Seçildi:** iki uç arasında kendi ağırlığıyla sarkar ve sallanır. Eklentisi zaten açık gelir. Çarpışması deneysel, kapalı durur; boyu uzaklığa göre verildiği için yere girmez |

## Kurallar
Sayılar `KraterTuning.h` içinde, "Fuel" ve "Stations" bölümlerinde. Oynandıktan sonra değişebilir.

- **Yer:** pompa fırının solunda, şarj istasyonu sağında, ikisi de çukura bakar. Üçüne birden ortadan yetişilir (`StationReach` 3,8 m).
- **E:** yetişilenlerden yalnızca bakılanı kullanır: fırına bakınca çanta boşalır, pompaya bakınca hortum, şarja bakınca kablo takılır. Hiçbirine bakılmıyorsa fırın sayılır. Tezgâh ve dükkânlar da aynı kurala uyar. Hortum ve kablo birlikte takılı kalabilir; yanında durdukça dolar, uzaklaşınca ya da dolunca uç kendisi yerine döner.
  Önce tek E üçünü birden başlatıyordu; 27 Aralık 2026'da değişti ("fırına malzeme atarken aynı tuş olduğu için şarj istasyonuda devreye giriyor"). İstasyonları uzaklaştırmak yerine bu seçildi: solda geçit, iki yanda vinç yerleri var.
- **Yakıt:** yukarıda kendiliğinden dolmaz. Pompa saniyede `PumpRate × PumpStep^(seviye-1)` birim verir. Tezgâhta 8 seviye, ilk fiyat 150 para, her seviye 3 katı.
- **Yakıt bitince:** pompanın önünde uyanılır, tank boştur. Çantanın yarısı yine gider.
- **Boş tankla inmek:** yukarıda tank dörtte birin (`FuelAsk`) altındaysa sol üstte pompaya gitmesi yazar, gösterge turuncu yanıp söner. Yine de inen 1 m altta uyuyup pompanın önüne döner. Kafa fenerinin pili için de aynı sınır ve aynı uyarı geçerlidir.
- **Kafa feneri:** pil yalnızca çukurda (`FuelBelow` altında) ve fener açıkken azalır. **T** açar ve kapatır. Son onda birinde (`ChargeFade`) ışık yavaşça kısılır; pil bitince parlaklığın `ChargeLast` kadarı kalır. Robotun lambasındaki cam da ışığı kadar parlar (`M_LampGlass`); tam parlakken tasarımın kendi malzemesidir.
- **Şarj istasyonu:** tezgâhta 6 seviye, ilk fiyat 200 para, her seviye 3,2 katı. Her seviye hem pili büyütür (`ChargeCap × ChargeCapStep^(seviye-1)` saniye ışık) hem şarjı hızlandırır.
- **Co-op:** seviyeler ortak, tank ve pil kişiseldir. Kuranın oyunu sayar, herkes hortumu ve feneri görür. Aynı anda birkaç kişi doldurabilir, her birine bir hortum çıkar.
- **Hile:** "Bitmeyen yakıt" pili de dolu tutar.

| Seviye | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| Pompa, ilk tank | 6,3 sn | 4,3 | 3 | 2,1 | 1,4 | 1 | 0,7 | 0,5 |
| Pompa, son tank | 51 sn | 35 | 24 | 17 | 12 | 8 | 5,5 | 3,8 |
| Pil | 4 dk | 5,4 | 7,3 | 9,8 | 13 | 18 | | |
| Boş pilin şarjı | 8 sn | 6,5 | 5,4 | 4,4 | 3,6 | 2,9 | | |

## Yapı

| Parça | İşi |
|---|---|
| `FKraterFuel::Fill` | Pompadan dolum; `Step` artık yalnızca yakar |
| `FKraterBattery` | Kafa fenerinin pili: azalma, dolum, ışığın kısılması. Oyundan bağımsız, birim testli |
| `AKraterStation` | Yakıt ve şarj istasyonu: modeli, tabelası, sesi, hortumları. `AKraterPump` ve `AKraterCharger` yalnızca neyi kullandığını söyler |
| `AKraterDigger::Filling` | Kimin nereye takılı olduğu. Kuranın oyunu karar verir, herkesin oyunu hortumu buna göre çizer |
| `EKraterUpgrade::Pump`, `Charger` | Listenin sonunda: kayıtlar seviyeleri sıraya göre tutar |

Pil de tank gibi **dolu payı** olarak tutulur: eski kazılar dolu pil ve 1. seviye istasyonlarla açılır. Kayıt biçimi 5. sürüm; eski oyun yeni kaydı açamaz.
