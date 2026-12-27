# Oyuncu neden geri gelsin, hikâye ne olsun?

27 Aralık 2026. Araştırma, Claude'un fikirleri, Astra'nın (GPT-6.3-Astra) fikirleri, karşılaştırma ve öneri.

> **Sonradan:** 27 Aralık 2026'da kullanıcı oyunun sonu için "Ödünç Güneş" yerine "Dünya İçinde Dünya"yı seçti: `docs/superpowers/specs/2026-12-27-ending-design.md`.

## 1. Kısa cevap

**Akış için önerilen paket (üç fikir):**

1. **Yeni krater, eski kazı durur.** Oyuncu isterse başka bir kraterde yeni kazı açar. Kristaller orada başka biçimde dizilidir (çapraz damar, ayrı cepler, dipte birleşen damarlar). Eski kazı kendi kaydında yaşamaya devam eder.
2. **Birden çok cevabı olan baskın.** Zaten istediğin uzaylı saldırısı yalnızca ateş ederek çözülmez. Oyuncu savaşabilir, makineyi durdurabilir, deposunu boşaltabilir, yem bırakabilir ya da hırsızı izleyebilir.
3. **Işık ağı.** Yıldız doğduktan sonra oyuncu aynalarla ışığı dipteki yuvalara taşır. Işık gören yuvanın yaratıkları makineleri onarmaya başlar.

**Önerilen hikâye: "Ödünç Güneş".** Çekirdek, aşağıda yaşayan yaratıkların sönmekte olan güneşidir. Sen onu göğe geri veren bakım robotusun. Tek son vardır ve senin istediğin ay ile yıldız buluşmasıdır. Ayrıntısı 6. bölümde.

**Sıra:** önce baskın (zaten planlı), sonra ay ve aynalarla birlikte ışık ağı, en son yeni krater.

## 2. Piyasa ne gösteriyor?

### En önemli örnek: bu ay çıkan devam oyunu

A Game About Digging A Hole bir milyondan çok sattı ([duyuru](https://steamstore-a.akamaihd.net/news/externalpost/steam_community_announcements/1806698490715961)). İngilizce yorumlarının %90'ı olumlu ve 1-2 saat sürüyor ([Steam](https://store.steampowered.com/app/3244220/A_Game_About_Digging_A_Hole/)).

Devamı olan "Together" 4 Aralık 2026'da çıktı ve tekrar oynanmayı zorunlu kıldı. Mağaza sayfası, gerçek son için birkaç tur gerektiğini ve sona ulaşınca o kayıtta artık kazılamadığını yazıyor. Yorumların yalnızca %61'i olumlu ([Steam](https://store.steampowered.com/app/4018610/)).

- Bir eleştirmen: "Birden çok tur, ilk oyundan hiç istemediğim bir şeydi." ([Loot Level Chill](https://lootlevelchill.com/reviews/a-game-about-digging-a-hole-together-review/))
- Oyunu öneren bir oyuncu bile gerçek son için her şeyi baştan yapmak zorunda kaldığını yazıyor ([Steam yorumları](https://steamcommunity.com/app/4018610/reviews/?browsefilter=toprated)).
- Aynı yorumlarda en sık şikâyetlerden biri, yükseltmelerin ortak olmaması. Yayıncı da birlikte oynamanın "her zaman bir ekip işi gibi hissettirmediğini" kabul etti ([duyuru](https://steamstore-a.akamaihd.net/news/externalpost/steam_community_announcements/1851095567583983)).

Düşük puanın tek sebebi turlar değil: hatalar ve çökmeler de çok. Yine de sonuç açık. **Tekrar oynama zorunlu olmamalı, son hiçbir zaman ikinci tura saklanmamalı, biten kazı kapanmamalı.**

Senin "sıfırlama yok" kararın ve oyundaki ortak para ile ortak yükseltmeler bu iki hatadan da uzak duruyor. İkisini de koru.

### Senin referans oyunların da bu ay çıktı

- **50 Trillion Grains Of Sand** (16 Aralık) dört ayrı yol, isteğe bağlı kurallar ve üç kat derin çukur sunuyor ([duyuru](https://steamstore-a.akamaihd.net/news/externalpost/steam_community_announcements/1851095567591548)). 157 yorumun %47'si olumlu ([Steam](https://store.steampowered.com/app/5589520/50_Trillion_Grains_Of_Sand/)). Öne çıkan yorumlar kazma hissinden, hatalardan ve makineler gelince elle kazmanın gereksizleşmesinden şikâyetçi ([yorumlar](https://steamcommunity.com/app/5589520/reviews/?browsefilter=toprated)). Geliştirici, yolların birbirine benzemesini dengelemenin zor olduğunu yazıyor ([duyuru](https://steamstore-a.akamaihd.net/news/externalpost/steam_community_announcements/1852363463766286)). **Çeşitlilik, zayıf bir ana döngüyü kurtarmıyor.**
- **Lost Bitcoin** (4 Aralık): İngilizce yorumların %88'i olumlu ([Steam](https://store.steampowered.com/app/5427110/Lost_Bitcoin/)). Olumsuz yorumlar fabrikanın sonlarda işe yaramadığını ve oyun sonunun yavaşladığını söylüyor ([yorumlar](https://steamcommunity.com/app/5427110/reviews/?browsefilter=toprated)).

### Oyuncuların ne kadarı sonu görüyor?

Steam'in açık başarım verisinden, 27 Aralık 2026'da okundu. Başarımın ne olduğunu kod adından çıkardım.

| Oyun | Sona ulaşan |
|---|---|
| [Digseum](https://api.steampowered.com/ISteamUserStats/GetGlobalAchievementPercentagesForApp/v2/?gameid=3361470) (yaklaşık 2,5 saat) | %82 |
| [Nodebuster](https://api.steampowered.com/ISteamUserStats/GetGlobalAchievementPercentagesForApp/v2/?gameid=3107330) (birkaç saat) | %75 |
| [Gnorp Apologue](https://api.steampowered.com/ISteamUserStats/GetGlobalAchievementPercentagesForApp/v2/?gameid=1473350) | %39 |
| [SteamWorld Dig 2](https://api.steampowered.com/ISteamUserStats/GetGlobalAchievementPercentagesForApp/v2/?gameid=571310) | %33 |
| [Subnautica](https://api.steampowered.com/ISteamUserStats/GetGlobalAchievementPercentagesForApp/v2/?gameid=264710) | %14 |
| [Astroneer](https://api.steampowered.com/ISteamUserStats/GetGlobalAchievementPercentagesForApp/v2/?gameid=361420) | %8 |
| [Satisfactory](https://api.steampowered.com/ISteamUserStats/GetGlobalAchievementPercentagesForApp/v2/?gameid=526870) | %6 |

Yaklaşık 6 saatlik bir oyunda oyuncuların kabaca yarısı ya da daha azı sonu görür (bu benim tahminim). İkinci kez oynayan daha da azdır. İki sonuç çıkıyor: hikâyenin dönüşü oyunun ortasında olmalı, ve paranın çoğu ikinci tura değil ilk oyuna harcanmalı.

### İyi karşılanan yol: isteğe bağlı yeni oyun

- **MineMogul** (İngilizce yorumların %96'sı olumlu, [Steam](https://store.steampowered.com/app/3846120/MineMogul/)) yeni oyun açarken seçilen ikinci bir harita ([duyuru](https://steamstore-a.akamaihd.net/news/externalpost/steam_community_announcements/1823825466500724)) ve ayrı bir serbest mod ekledi ([duyuru](https://steamstore-a.akamaihd.net/news/externalpost/steam_community_announcements/1827626365766682)).
- **Satisfactory** 1.2'de yeni oyuna rastgele kaynak dağılımı, paylaşılan dünya numarası ve maliyet çarpanı ekledi. Bunlar başarımları kapatmıyor ([yama notları](https://satisfactory.wiki.gg/wiki/Patch_1.2.0.0), [seçenekler](https://satisfactory.wiki.gg/wiki/Game_Modes)).
- **Astroneer** sabit modlar yerine ayarlanabilir oyun ve paylaşım kodu verdi ([geliştirici yazısı](https://blog.astroneer.space/p/custom-games/)).
- **Karşı örnek:** SteamWorld Dig'in ilk oyunu rastgele üretiliyordu. Ekip bunu bölüm tasarımına gücü yetmediği için seçtiğini, ikincide elle yapılan dünyanın bulmaca ve sırlara izin verdiğini söylüyor ([Nintendo söyleşisi](https://www.nintendo.com/en-gb/News/2017/April/Digger-and-Better-The-making-of-SteamWorld-Dig-2-on-Nintendo-Switch-1218531.html)). Rastgelelik tek başına ilginç yer üretmiyor.

### Saldırı ve hikâye

- **Dyson Sphere Program** fabrikalara saldırı ekleyince oyuncuya normal, sakin ve kapalı seçeneklerini verdi ([geliştirici SSS](https://devtrackers.gg/dyson-sphere-program/p/dd4a24d0-rise-of-the-dark-fog-faq)).
- **Deep Rock Galactic**'te oyuncuya saldırmayan, mineral taşıyan ve vurulunca kaçıp toprağa giren bir yaratık var ([wiki](https://deeprockgalactic.gamepedia.com/Huuli_Hoarder)). Hırsızın "kovalanan" bir yaratık olabileceğine iyi örnek.
- **Hardspace: Shipbreaker** oyuncuları işi durduran, geçilemeyen konuşmalardan şikâyet etti ([tartışma](https://steamcommunity.com/app/1161580/discussions/0/3395163747097328361)).
- **A Dark Room** dönüşünü iki kısa cümleyle yapıyor. Aynı inceleme, sürprize dayanan hikâyenin ikinci oynayışta etkisini kaybettiğini söylüyor ([GDC anlatı incelemesi](https://media.gdcvault.com/GDC+2021/ArthurDavis_ADarkRoomNarrativeReview.pdf)). Yani **tekrar oynatan şey hikâye değil, kazının kendisi olacak.**
- **Outer Wilds** yazarı, oyuncuyu asıl çekenin metin değil yerler ve olaylar olduğunu anlatıyor ([Game Developer](https://gamedeveloper.com/business/explaining-the-value-of-show-don-t-tell-storytelling-in-i-outer-wilds-i-)).
- **A Game About Digging A Hole**'un sonu tartışmalı. Bazı oyuncular sakin bir kazı oyununun kazısız bir kaçış sahnesiyle bitmesini sevmedi, bazıları sürprizi sevdi ([tartışma](https://steamcommunity.com/app/3244220/discussions/0/783166115771606402/?ctp=4)). Ders: son sahnede de oyunun kendi işi yapılmalı. Senin sonunda ay kazıldığı için bu zaten doğru.

## 3. İki bağımsız liste

Claude kendi listesini Astra'ya sormadan önce yazdı. Astra'nın ilk cevabı bu listeyi görmeden geldi. İkinci soruda iki liste adsız gösterildi.

**Claude'un akış fikirleri**
- C1. Yıldız bir kıvılcım atar, düştüğü yer sonraki kraterdir. O krater bu kazıda sattıklarına göre oluşur.
- C2. Her makinede birbirini kapatan iki yapı seçimi.
- C3. Kazı başında gönüllü kurallar (jetpack yok, bant yok, uzun gece).
- C4. Biten kazıların ayları sonraki kazının göğünde durur.
- C5. Yıldız her gelişinde bir şey ister.
- C6. Yaratıklar eski tünelleri kapatır, içinde kristal büyütür.
- C7. Bu hafta herkese aynı krater ve süre tablosu.

**Astra'nın akış fikirleri**
- A1. Her kraterin kendi jeolojisi: katmanlar aynı, kristal dizilişi farklı.
- A2. İleri aletlerde dar ve derin ya da geniş ve sığ kesim.
- A3. Oyuncu ayını tasarlar: satılan yükün ayın hangi bölgesine gideceğini seçer.
- A4. Uzaylı saldırısının birden çok çözümü olur.
- A5. Altı katmanı gösteren bir toprak sütununu ayakta bırakma görevi.
- A6. Son ışık kendi başına bir oyun olur: altı alıcı, kalıcı aydınlanan bölgeler.

**Hikâyeler**
- Claude: Tohum · Sıcaklık · Senden öncekiler
- Astra: Ödünç Güneş · Rakip maden şirketi · Senden önceki robot

İki taraf birbirinden habersiz iki aynı hikâyeyi buldu: çekirdeğin yaratıkları yaşattığı hikâye ve senden önceki kazıcı hikâyesi.

## 4. Akış fikirlerinin karşılaştırması

Maliyet, Unreal kodundaki bugünkü duruma göre. Ay, yıldız ve aynalar henüz Unreal'de yok.

| Fikir | Kimden | İkinci seferde ne değişir | Kullandığı sistem | Maliyet | Ortak oyunda | Risk | Kanıt |
|---|---|---|---|---|---|---|---|
| **Yeni krater, eski kazı durur** | İkisi (C1 + A1) | Ana kuyu ve bant hattı damarın yönüne göre kurulur | Kristal dizilişi, kayıt, tarayıcı, köstebek | **Orta.** Diziliş tek işlevde ve numarası zaten var (küçük). Birkaç kazıyı yan yana saklayan menü ve kayıt asıl iş | Herkes aynı kraterde; tarayıcı kullanan yol gösterir | Güçlü ışınlar gelince fark silinebilir | MineMogul, Satisfactory (olumlu); Together (zorunlu olursa kötü) |
| **Birden çok cevaplı baskın** | Astra (A4), senin saldırın üstüne | Kamp başka kurulur: yem deposu, kapalı makineler, hırsızı izleme | Makine depoları, dron uçuşu, lazer | **Büyük**, ama saldırı zaten planlı. Çok cevaplı olması üstüne az ekler | Biri makineleri korur, biri hırsızı kovalar, biri kazar | Sakin oyunu böler; değişen zeminde yol bulmak zor | Dyson Sphere, Deep Rock Galactic |
| **Işık ağı** | Astra (A6), C5'in yerine | İlk günden ışık kuyusu ve ayna için çıkıntı bırakılır | Ayna, yıldız, makine onarımı | **Orta**, aynalar yapıldıktan sonra | Herkes başka derinlikte ayna tutar | Aynı bulmacanın tekrarı, dört dakikalık bekleme | Doğrudan kanıt bulamadım; Lost Bitcoin'de sonun zayıflaması ihtiyacı gösteriyor |
| Dar ya da geniş kesim | Astra (A2) | Tünel yerine teras açılır | Aletler | **Orta** | Biri yol açar, biri genişletir | Biri hep daha iyi çıkar | 50 Trillion'da elle kazma gereksizleşti |
| Makinede iki yapı | Claude (C2) | Başka bir fabrika kurulur | Makine yükseltmeleri | **Orta-büyük**, her seçim denge işi | Ekip yapıları paylaşır | Oyuncu makineyi tanımadan seçer | 50 Trillion geliştiricisi dengeyi zor buldu |
| Gönüllü kurallar | Claude (C3) | Bir araç olmadan çözüm aranır | Yeni kazı ekranı | **Küçük** | Kuralı ev sahibi seçer | Çok az kişi kullanır | Lost Bitcoin'de "no_elevator" başarımı [%1,4](https://api.steampowered.com/ISteamUserStats/GetGlobalAchievementPercentagesForApp/v2/?gameid=5427110) |
| Gökte eski ay | Claude (C4) | Yalnızca hatıra | Ay, kayıt | **Küçük**, ay yapıldıktan sonra | Ev sahibinin ayı görünür | Çok ay, hilal ile yıldızı gölgeler | Kanıt yok |
| Yıldızın istekleri | Claude (C5) | Sona kadar bir hedef daha | Yıldız, fırın | **Orta** | Ortak teslimat | Buluşmayı son tarihe çevirir | Kanıt yok |
| Ayakta kalan sütun | Astra (A5) | Bütün çukur sütunun çevresine planlanır | Zemin, tarayıcı | **Orta** | Ortak inşaat | Tek ışın saatleri siler | Kanıt yok |
| Ayı tasarlama | Astra (A3) | Ay başka görünür | Fırın, ay | **Orta-büyük** | Oyuncular birbirini bozar | En sık yapılan işi, satışı böler | Kanıt yok |

**Elenenler:** eski tünellerin kapanması (C6) ve haftalık krater (C7). İkisi de Claude'undu. Astra haklı: çukur oyuncunun en değerli eseri, onu dolduran fikir oyunun ana vaadini bozar. Haftalık yarış da küçük bir ekibe ayrı bir oyun yükler.

## 5. Paketin ayrıntısı

### 1. Yeni krater, eski kazı durur

- İlk krater herkes için aynıdır, bugünkü dengesi korunur.
- Yeni kazıda her katmanın toplam kristal değeri aynı kalır, yalnızca dizilişi değişir. Başta kolay bulunan kristaller hep olur.
- Yıldız doğunca ufka bir kıvılcım düşer ve "yeni krater" yazısı çıkar. Oyuncu beklemeden menüden de yeni krater açabilir.
- Sonraki kraterin sattıklarına göre oluşması güzel bir ektir, ama ilk sürümde gerekmez. Astra'nın yakaladığı kusur: herkes aşağı yukarı aynı oranlarda satar, o yüzden herkese aynı krater çıkar. Yapılırsa beklenen orandan sapma kullanılmalı.

### 2. Birden çok cevaplı baskın

- Baskın önceden belli olur ve kısa sürer. Makine yıkılmaz, onarılana kadar durur.
- Yıkıcılar çalışan makinelere, hırsızlar en dolu açık depoya gider.
- Çalınan kristaller kaybolmaz. Hırsızı kesersen düşürür, izlersen yuvada bulursun.
- Yaratıklar uçar ya da süzülür. Böylece kazılan zeminde yol bulma sorunu küçülür.
- Yeni kazıda üç seçenek olur: normal, sakin, kapalı.

### 3. Işık ağı

- Altı yerine iki ya da üç yuva yeter. Yerleri hırsızların gittiği oyuklardır.
- Ayna çevrilirken ışığın yolu soluk bir çizgiyle her zaman görünür. Dört dakika yalnızca sonucu görmek için beklenir.
- Işık alan yuvanın yaratıkları yakındaki makineleri onarır. Bu, "ışık çatlağı kapatır" kuralına hikâyeden bir sebep verir.

### Neden bu üçü birlikte?

Baskın oyunun ortasını, ışık ağı sonunu, yeni krater sonrasını doldurur. Hırsızı izleyen oyuncu yuvayı bulur, yuva ışık ağının hedefi olur, yıldızın kıvılcımı yeni kraterin kapısıdır.

## 6. Hikâye yönlerinin karşılaştırması

| Yön | Kimden | Robot kim | Yaratıklar ne ister | Dönüş | Son | Güçlü yanı | Riski |
|---|---|---|---|---|---|---|---|
| **Ödünç Güneş + Tohum (önerilen)** | İkisi | Yuvanın dışarıdaki bakıcısı | Işıklarını korumak | Hırsızın yuvası ve senin biçimindeki beşik | Yıldızın ışığı dibe döner, gözler açılır | Fırını, ayı, aynayı ve baskını tek sebebe bağlar | Oyuncu suçlu hissedebilir |
| Tohum | Claude | Ayın "arısı" | Kendi küçük aylarını yapmak | Çalınmış parçalardan bir ay | Kıvılcım düşer, yeni krater olur | Toprak satınca ayın büyümesini açıklar | Kelimesiz anlatmak zor |
| Sıcaklık / Ödünç Güneş | İkisi, ayrı ayrı | Astra: eski bakım makinesi | Çekirdeğin ışığı | Kazdıkça aşağısı kararır | Aynalar ışığı geri getirir | Aynalara duygusal bir sebep verir | Suçluluk |
| Senden önceki robot | İkisi, ayrı ayrı | Yerine gönderilen yeni robot | Eski robotu yaşatmak ya da kendini onarmak | Mühürden uzanan turuncu el | Eski robot yanında oturup göğü izler | En duygusal yön | Çok iyi canlandırma ister, pahalı |
| Rakip maden şirketi | Astra | Ucuz bir yarış makinesi | Seni geçmek | Karşı kenarda ikinci kamp | Aya önce varan bayrak diker | Komik, açık | Yarış baskısı; ikinci kamp pahalı |

### Önerilen hikâye

1. Küçük turuncu robot bir göktaşı kraterinin kenarında uyanır, küreğini alır ve fırını besler.
2. Sattığı toprak yükselip ay olur. Çukurun dibinde minik ışıklar ona cevap verir gibi yanıp söner.
3. Derine indikçe o ışıkların zaten zayıfladığı görülür. Çekirdek sönmekte olan bir güneştir.
4. Lazer çağında yaratıklar gelir. Yıkıcılar sarsıntıyı durdurmak için çalışan makinelere saldırır. Hırsızlar yalnızca kristalleri alır, çünkü onlardan ışığı yuvaya yansıtan kaba aynalar yaparlar.
5. Mühürlü çekirdeğin yanında tam robotun biçiminde boş bir beşik ve ayın evrelerini gösteren bir oyma vardır. Robot bu yuvanın dışarıdaki bakıcısıdır. İşi, sönen güneşi göğe geri vermektir.
6. Çekirdek yukarı çıkar, dip kararır. Yaratıklar aynalarını göğe çevirip bekler.
7. Robot ayın kalbini kazar, yıldız doğar, hilalle buluşur. Oyuncu ışığı aynalarla dibe indirir.
8. Yüzlerce göz açılır. Bir hırsız çatlak makinenin üstüne çıkar ve onu onarır. Ufka bir kıvılcım düşer: orada yeni bir krater vardır.

**Tek son var.** Claude'un ilk listesinde iki son vardı. Astra bir sıra hatası buldu: iyi son için yıldız ışığı gerekiyordu, ama yıldız çekirdek alındıktan sonra doğuyor. Ayrıca oyuncuya yapmak zorunda olduğu şeyi yaptırıp sonra onu suçlamak yanlış olur. Bu yüzden çekirdeğin zaten söndüğü en baştan görünmeli.

**Lazer konusu.** Yaratıkları lazerle kesmek senin kararın ve duruyor. Hikâyeye uyması için öneri: kesilen, yaratığın taş kabuğudur. İçindeki ışık yükü bırakıp yuvaya kaçar.

### Kelimesiz anlatım

- **Tarayıcı** derindeki kıpırdayan ışıkları gösterir.
- **Hırsızın yuvası** hikâyenin yarısını tek bakışta anlatır.
- **Aynı işaret** kürekte, mühürde, beşikte ve aynalarda bulunur.
- **Ayın yüzü** ne sattığını gösterir.
- **On kadar kısa satır**, oyundaki bildirim yazısıyla. Örnekler: "Aşağıda bir şey parladı." · "Kristaller eksik. İzler aşağı iniyor." · "Bu yuva senin ölçünde." · "Işıklar açıldı."

Bunlar işi durdurmaz ve çevrilmesi kolaydır.

## 7. Astra ile anlaşılan ve anlaşılmayan yerler

**Anlaştıklarımız:** zorunlu tekrar ve sıfırlama yok, tek son, Tohum ile Ödünç Güneş'in birleşmesi, baskının kapatılabilmesi, tünelleri dolduran fikrin ve haftalık yarışın bırakılması.

**Anlaşmadıklarımız:**

1. **Yeni krater.** Astra farklı kristal dizilişini hemen, ayrı yeni krateri sonra yapmak istiyor. Bana göre biri öbürü olmadan işe yaramaz: diziliş farkını ancak ikinci krateri açan görür. İkisi tek iş sayılmalı ve en son yapılmalı.
2. **Dar ve geniş kesim.** Astra bunu ilk sıraya koyuyor. İyi bir kazma fikri ve denenmeye değer, ama insanı oyuna geri getirdiğine dair kanıt yok. Bana göre bu pakete değil, kazma hissi işlerine ait.
3. **Işık ağı.** Astra onu ilk listesinde seçti, ikinci cevabında geriye aldı. Bence kalmalı, çünkü yıldızdan sonra yapılacak yeni bir şey yok ve hikâyenin son sahnesi zaten bu.

**Astra'nın fikrini değiştirecek şey:** oyunu bitirenlerin kendiliğinden yeni kayıt açması. Bu iyi bir ölçü. Yeni krateri yapmadan önce birkaç oyuncuda buna bakmak doğru olur.

## 8. Kararlarına dokunan yerler

| Kararın | Dokunan fikir | Neden sorun değil, ya da ne sormam gerekir |
|---|---|---|
| Prestij ya da sıfırlama yok | Yeni krater | Kural bozulmaz, şu şartlarla: eski kazı sonsuza kadar oynanır, hiçbir bonus taşınmaz, hiçbir son ya da hikâye parçası ikinci kazıya saklanmaz, seçim oyuncunundur. **Yine de onayın gerekir.** |
| Gizli odalar ve yeraltı hikâyesi ertelendi | Hırsız yuvası ve beşik | Bu kararı açar. En küçük hâli: iki ya da üç oyuk ve çekirdek odasında bir beşik. |
| Yaratıklar lazerle kesilir | Kabuk önerisi | Kesme kalır, yalnızca ölüm yerine kaçış olur. |
| Bir tür yalnızca makinedeki parçaları çalar | Hırsız yalnızca kristal alır | Senin fikrinin daraltılmış hâli. Toprağı bırakır, kristali alır, çünkü ayna yapacak. |
| Oyunu bitiren kayıp yok | Baskın | Makine durur ama yok olmaz. |

## 9. Bıraktıklarım

- **Makinede iki yapı.** İkinci kazıyı en çok değiştirecek fikir bu olabilir, ama denge işi büyük. Önce yalnızca köstebekte, geri alınabilir bir seçim olarak denenebilir.
- **Gönüllü kurallar ve gökte tek eski ay.** Ucuzlar. Yeni krater yapılırsa yanına eklenebilir.
- **Ayı tasarlama.** Güzel ekran görüntüsü verir, ama her satışı böler.
- **Senden önceki robot.** En duygusal hikâye. İyi canlandırma için bütçe olursa yeniden bakılır.

## 10. Belirsiz kalanlar

- Steam'in yorum listesine toplu erişim kapalıydı. Yorumları öne çıkan ilk 10 yorumdan okudum, bunlar bütün oyuncuları temsil etmez. Alıntılar sayfa özetleyicisinden geldi ve Türkçeye ben çevirdim.
- 50 Trillion ve Lost Bitcoin yalnızca birkaç haftalık. Başarım oranları değişecek.
- Hydroneer ve Nodebuster için geliştirici değerlendirmesi bulamadım. Deep Rock Galactic'te oyuncuları neyin geri getirdiğini açıkça anlatan bir geliştirici sözü de bulamadım. Core Keeper ve Dome Keeper öneriye temel olmadı.
- "Sattıklarından doğan krater" fikrini yapan başka bir oyun bulamadım. Bu onu özgün yapar, ama kanıtsız da bırakır.
- Maliyetler koda bakılarak tahmin edildi, denenmedi.
- Astra piyasa örneği vermedi. Fikirleri tasarım yargısıdır.

**Konu dışı bir uyarı:** iki referans oyunun olumsuz yorumlarında yapay zekâ kullanımı sık geçiyor. Oyununda yapay zekâ ile üretilen sesler olduğu için, Steam beyanı ve ses kalitesi yayından önce ayrıca konuşulmalı.
