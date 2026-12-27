# Gökte büyüyen ay

**Durum:** 27 Aralık 2026'da onaylandı ("başla"). Oyunun sonunun (`2026-12-27-ending-design.md`) 3. sahnesidir ve sonraki sahnelerin temelidir. Ayın inmesi ve kazılması, ay yıldız ve aynalar ayrı adımlardır.

## Amaç
Sattığın toprak kaybolmasın: gökte büyüyen, katmanlarının renklerini taşıyan bir ay olsun. İlk satışta görünsün, geç oyunda da değişsin.

## Oyuncu ne yaşar
- İlk satışta fırının bacasından toprağın renginde bir toz izi yükselir, gökte küçük bir ay belirir.
- Ay hep kampın üstünde, fırının sağındadır; batmaz, gündüz de görünür. Tam fırının üstünde olsaydı, satan oyuncudan fırının arkasında kalırdı. Yıldız labirentinden görünmez.
- Güneşin yerine göre dolunaydan hilale döner. Karanlık yüzünde de renkler hafifçe seçilir.
- Çekirdek ayağına konunca ışık tohumu aya uçar. Ayın içinde bir ışık yanar ve sönmez.

## Karşılaştırılan yollar

| Konu | Yollar | Seçilen |
|---|---|---|
| Çizim | Motorun ay diski ([model bağlanamıyor](https://forums.unrealengine.com/t/ue5-add-a-moon-mesh-texture-material-to-skyatmosphere-directional-light-index-1/520317)); gök resmine boyamak; ayrı küre | **Ayrı küre:** büyür, renk alır, kazılacak ayla aynı bilgiyi kullanır |
| Renkler | Yalnızca son satılan; karışık lekeler; kuşaklar | **Kuşaklar:** kum dolu cam küre gibi, ilk satılan altta, son satılan üstte |
| Büyüme | Paraya göre; kiloya göre | **Kilo:** para derinde çok hızlı artar, ay birden dolardı |

## Kurallar
Sayılar `KraterTuning.h` içinde, "Moon" bölümünde. Kurallar `FKraterMoonWork` içindedir.

- Fırın, bant, dron ve lazerle satılan bütün toprak sayılır; kristaller sayılmaz.
- Genişlik satılan kilonun küp köküyle büyür ve `MoonFull` (400 ton) ile tam boya ulaşır.

| Satılan | Gökteki genişliği |
|---|---|
| 100 kg | 0,8° |
| 10 ton | 3,5° |
| 100 ton | 7,6° |
| 400 ton | 12° |

- Bir kuşağın kalınlığı satılan kilosu kadardır. Tam boydan sonra eski kuşaklar incelir. Çok asteroit satan birinin ayında meteor demiri ağır basar.
- Ayın en üstteki `MoonSoft` (%4) kadarında aynı cins toprak birbirini bulur; böylece karışık çanta kıl gibi kuşaklar yapmaz.
- En çok 24 kuşak vardır. Fazlasında en incesi, en yakın aynı renkli kuşağa katılır; hiçbir kilo kaybolmaz.
- **Co-op:** ay ekibin ortağıdır. Kuran oyun tutar, arkadaşlar aynısını görür.
- **Eski kayıt:** ay, çukurdan eksilen toprağa göre bir kez kurulur, en derin katman üsttedir. Taşınmakta olan yük de sayılır; eski asteroit taşları sayılamaz.
- Kayıt biçimi 10. sürüm.

## Satışın toz izi
Kural `FKraterRise` içindedir, `AKraterFurnace` çizer.

- Fırında yanan her toprak (çanta, bant, dron) büyük bacadan toz olarak çıkar, önce yükselir, sonra aya doğru kıvrılıp 3,4 saniyede ona varır. Rengi satılan katmanlarındır; en son satılan ağır basar. Kristaller toz vermez.
- Toz kendi ışığıyla görünür (`M_ShiningDust`), yoksa gece ve kara dumanın önünde kaybolurdu.
- Co-op'ta her oyun kendi izini çizer.
- Lazer uydudan satar, fırından geçmez: onun izi yoktur.
- **Ses:** `S_MadeDustRise`. Astra, bacadaki rüzgârın gerçek kaydını ([BigSoundBank 0155](https://bigsoundbank.com/whistling-of-the-wind-2-s0155.html), CC0) örnek alarak yaptı. Alevin sesi onu örtmesin diye 0,7 saniye sonra başlar. Bacadan en az 5 saniye toz çıkmadıysa çalar; böylece bant onu durmadan çaldırmaz.

## Tohum ve ayın kalbi
- Çekirdek ayağına konup kapağı açılınca "Yavaş." yazar. Tohum 2,5 saniye daha minik dünyanın üstünde bekler, sonra altın bir kuyrukla 6 saniyede aya uçar (`AKraterCore::Send`). Yayı alçaktır, oyuncunun gözünün önünden çıkmaz.
- Vardığında ayın içinde sıcak bir ışık yanar, yavaşça soluk alır ve sönmez (`M_MoonHeart`). Gündüz kısıktır, yoksa katmanların renklerini yıkardı.
- Minik dünya, robotları ve lambası ayakta kalır.
- Kayda yeni bir alan eklenmedi: çekirdek ayağındaysa ay yanar. Böyle bir kayıt açılınca ya da böyle bir oyuna sonradan girilince uçuş tekrarlanmaz.
- **Sesler:** `S_MadeSeedFly` ve `S_MadeMoonKindle`, Astra yaptı. İkisi de ayaktan duyulur.

## Adımlar
1. **Bitti.** Kurallar, kayıt ve co-op.
2. **Bitti.** Gökteki görünüşü: gündüz, gece, evreler. `AKraterMoon`, kratere dönük düz bir yüzeye çizilen küredir (şimdi `M_MoonHeart`); kenarı her boyda yuvarlaktır. Yeri `MoonHigh`, `MoonHeading` ve `MoonWide` ile ayarlanır. Akşam dolun, gece yarım, sabaha doğru hilal olur.
3. **Bitti.** Satışın toz izi ve sesi.
4. **Bitti.** Tohumun aya uçuşu ve ayın içindeki ışık.
5. **Bitti.** Hile düğmesi, iki oyunlu tur ve hız ölçümü.

## Denemek
- `hile` yaz, "Ay" düğmesine bas: aya 100 ton toprak eklenir (`CheatMoon`), çekirdek elinde, ayağının önünde durursun. E ile koyunca uçuş baştan oynar. İstendiği kadar basılır.
- İki oyunlu tur (`-KraterCoop -KraterCore`): tohumun uçuşu, yanan ay ve arkadaşın sattığı toprağın izi iki ekranda da görülür.

## Hız (RX 6600 XT, 1920 x 1080, editörün motoruyla)

| Nerede | Ortanca | Karelerin %99'u |
|---|---|---|
| En dolu kamp, çekirdek ayağında (3 koşu) | 12,8 / 12,4 / 12,4 ms | 22,3 / 18,4 / 19,5 ms |
| Ay turu (2 koşu) | 9,8 / 10,2 ms | 17,1 / 13,6 ms |

- En dolu kamp aydan önce 12,3 ve 19,8 ms idi: ortancada ölçülebilir bir yavaşlama yok. İlk koşu ötekilerden yavaştı.
- En dolu kampta ay küçüktür. Dolunay ay turunda ölçüldü.
- Ay turunun ilk koşusunda uçuş ve sonrasında 54 ms'ye varan tek tük takılmalar oldu. İkinci koşuda 25 ms'yi geçen kare uçuşta hiç olmadı. Nedeni aranmadı.
