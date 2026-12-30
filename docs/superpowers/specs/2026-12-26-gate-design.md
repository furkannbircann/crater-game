# Işınlanma geçidi

**Durum:** 26 Aralık 2026'da onaylandı ("Geçit ile başla", ardından "Bu planla başla"). `design/game-brief.md` içindeki uzay makinelerinin ilki; dron yuvası, asteroit yakalayıcı ve yörünge lazeri ayrı adımlardır.

## Ne istiyoruz
- Derinleştikçe uzayan gidiş dönüş kısalsın: çukurun dibinden kampa, kamptan dibe bir adımda geçilsin.
- Yakıtın anlamı kalsın. Geçit yolu kısaltır, aşağıda ne kadar kalınacağını yine tank belirler.
- Geç gelen, pahalı ve tek bir makine olsun: nereye kurulduğu bir karar, derine taşımak bir iş.
- Co-op'ta birinin açtığı kapıdan herkes geçebilsin.

## Karşılaştırılan yollar

### Geçmenin bedeli

| Yol | Kim yapıyor | Sonucu |
|---|---|---|
| Bedava ve sınırsız | [Mines of Volantis](https://siduron.itch.io/mines-of-volantis/devlog/56689/introducing-fast-travel-with-the-portal-network-build-062) | Jetpack ve tank geliştirmeleri boşa düşer |
| Yalnızca satın alma bedeli; tek kişilik oyunda yenisi eskisini kapatır | [SteamWorld Dig](https://steamcommunity.com/app/252410/discussions/0/135507855752050478) | Tek kapı fikri iyi; geçişin kendisi yine sınırsız |
| Çalışırken yakıt yer, açılması 30 saniye sürer | [Satisfactory](https://satisfactory.wiki.gg/wiki/Main_Portal) | Beslemesi ayrı bir iş; bizde fabrika hattı yok |
| Yük geçemez | [Valheim](https://www.gamesradar.com/valheim-devs-still-undecided-on-the-option-to-teleport-ore) | Yükü yine sırtta taşımak gerekir, oyuncular ikiye bölündü |
| **İki açılış saklar, harcanan yavaş yavaş dolar** | — | **Seçildi:** gidiş ve dönüş hep hazır, art arda kullanım bekletir, geliştirmesi de anlaşılır |

### Karşı taraf nasıl görünür

| Yol | Sonucu |
|---|---|
| Canlı görüntü (`SceneCapture2D`) | [Sahneyi ikinci kez çizdirir](https://dev.epicgames.com/community/learning/tutorials/37Wa6/build-security-camera-cctv-monitors-in-unreal-engine-with-scene-capture-2d-and-render-targets): kare süresi iki katına yaklaşır |
| **Halkanın içinde dönen ışık, üstünde gidilen yer, geçerken kısa bir parlama** | **Seçildi:** ucuz ve uzaktan okunur |

### Geçiş nasıl olur

| Yol | Sonucu |
|---|---|
| E'ye basan ışınlanır | Başkası geçemez, kapı kapı gibi durmaz |
| **E açar, içinden yürüyen geçer** | **Seçildi:** açıkken herkes aynı açılışla geçer |

## Kurallar
Sayılar `KraterTuning.h` içinde, "Gate" bölümünde. Oynandıktan sonra değişebilir.

- **Satın alma:** makine satıcısında, kilidi 15 bin, kendisi 25 bin para. Ekibin tek geçidi olur.
- **Yer:** çukurun içine, zeminin en az `GateDepth` (2 m) altına kurulur; önü kurana bakar. Halka duvara değiyorsa ya da arkasından geçilemiyorsa kurulmaz ve nedeni yazar. Sarsıcıdan, matkabın kolundan ve vinç kovasından uzak durur; onlar da ondan.
- **Öbür ucu (30 Aralık 2026'dan beri):** önce o kurulur. Yüzeyde çukurun her yanına kurulabilir: vinçlerin ve bantların halkasından dışarıya, düzlüğün sonuna kadar. Dükkânların, sunağın ve başka makinelerin üstüne kurulmaz. İlk tıkla halka hemen yerinde durur, çukurdaki ucu elde kalır. Tek başına açılmaz; elden bırakılırsa 4 ile kaldığı yerden sürer, kayıt da onu hatırlar. Yarım geçit sökülünce geçit yine elde bir tanedir.
- **Zemin:** altı kazılınca zeminle birlikte iner. **X** söker, 4 ile başka yere kurulur.
- **E:** iki ucun da yanında, geçide bakarken açar. Kampta pompa da yakındadır: hangisine bakılıyorsa tuş onundur. Geçit `GateOpen` (6) saniye açık kalır, sonra kapanır.
- **Geçiş:** açık halkanın içinden yürüyen, öbür ucun önünde, ona arkası dönük belirir. Çantası, yakıtı ve pili olduğu gibi gelir. Takılı hortum ve kablo çıkar. Çukurdaki ucun önü kapanmışsa arkasına, o da kapalıysa halkanın içine çıkılır.
- **Şarj:** `GateStore` (2) açılış saklar. Harcanan her açılış `GateSeconds × GateStep^(seviye-1)` saniyede, birer birer dolar. Şarj makinenin değil ekibindir: söküp yeniden kurmak onu doldurmaz, sökükken de dolmaz.
- **Geliştirme:** satıcıda 6 seviye, ilki 8 bin para, her seviye 3 katı.
- **Co-op:** kuranın oyunu açar ve geçirir, arkadaşların oyunu gösterir.
- **Hile:** "Hızlı makineler" şarjı hızlandırır, kapının açık kaldığı süreyi kısaltmaz.

| Seviye | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|
| Bir açılış dolar | 45 sn | 31 | 21 | 15 | 10 | 7 |
| Fiyatı | | 8 bin | 24 bin | 72 bin | 216 bin | 648 bin |

Neden değer: 45 m'den düz yukarı çıkmak jetpack 3 ve tank 3 ile 8 saniye ve tankın %27'sidir; 1. seviyede 12 saniye ve %74. 60 m'den 1. seviyeyle çıkılamaz (%104).

## Yapı

| Parça | İşi |
|---|---|
| `FKraterGateWork` | Saklanan açılışlar, dolma, açık kalma, halkadan geçiş, çıkılacak yer. Oyundan bağımsız, birim testli. Ekibin durumunda (`AKraterGameState::Gate`) durur |
| `FKraterSite::PlaceGate` | Nereye kurulabileceği |
| `AKraterGate` | Zeminde duran bir makine (`AKraterRig`), iki ucuyla. Kimin geçtiğine kuranın oyununda bakar |
| `AKraterDigger::PutAt` | Oyuncuyu öbür uca koyar; yakıtı bitenin eve dönüşüyle aynı yol. Orada biri duruyorsa yanına |
| `M_GateVortex` | Halkanın içindeki ışık: arkaya uzanan, gözle birlikte kayan bir tünel ve yırtık parlak kenarı (`M_GateLight` artık yalnız labirentin zemininde) |
| `UKraterPortal` | Halkadan taşan her şey: açılışta iki yana fışkıran ışık (`M_GateSurge`) ve dalga, kenardaki alevler (`M_GateHalo`), çevresinden savrulan kıvılcımlar (`M_Spark`). Ay geçidi de bunu kullanır, altın renginde |

Açık kalma süresi herkesin paylaştığı saate göre tutulur (`OpenUntil`): arkadaşların oyununa açılışta bir kez söylenir, hızlandırılan makineler onu kısaltmaz. Kayıt biçimi 6. sürüm; eski kazılar geçit kilitli ve şarjı dolu açılır, eski oyun yeni kaydı açamaz.
