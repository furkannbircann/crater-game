# Kazı Ekibi • Lobi geliştirme planı

[Onaylanan görsel](../../../production/qa/evidence/lobby-concept.png) · [Co-op altyapısı](2026-12-25-coop-design.md)

Görsel yön ve yalnızca davetle katılım kesinleşti. Aşağıdaki adımlar uygulama önerisidir. Her adımın sonunda çalışan sürüm, ekran görüntüsü veya test sonucu incelenir.

## 1. Başla ve dört platform

Ana menüde **Başla** seçilince aynı kamp sahnesinde iki seçenek açılır.

- **Tek oyunculu** mevcut Başla davranışını kullanır. Kayıt varsa kazıyı sürdürür, yoksa yeni kazı başlatır. Lobi, hazır onayı ve ağ bağlantısı gerekmez.
- **Oyun kur** dört platformlu Kazı Ekibi lobisini açar. Ev sahibi ilk platformda görünür. Üst tabelada ekip sayısı ve “Yalnızca davetle”, altta Geri, Robot seç, Hazırım ve Oyunu başlat bulunur. İsim, ev sahibi rozeti ve hazır durumu ayrı okunur. Boş platformlar davet alanıdır. İlk sürümde henüz bağlanmamış kontroller pasif görünür.

Geri veya Escape lobiden mod seçimine, mod seçiminden ana menüye döner. Davet kabul eden misafir doğrudan ev sahibinin lobisine gelir.

**Kontrol** — Steam kapalıyken Başla → Tek oyunculu doğrudan kazıyı açmalı. Başla → Oyun kur → Geri → Geri ana menüye dönmeli. Fare, klavye ve oyun kolu ile 16:9, 16:10 ve 21:9 görüntüleri. Lobide yakıt ve pil harcanmamalı.

## 2. Robot seçimi

31 Aralık 2026 — [Dört koltuklu Unreal önizlemesi](../../../production/qa/evidence/unreal-lobby-four-robots.png). Geliştirme sürümünde `-KraterLobbyPreview` boş koltukları örneklerle doldurur. Normal oyunda yalnızca bağlı oyuncular görünür.

Lobi, Blender madenci modelini gerçek ölçekte kullanır. `tools/asset-pipeline/make_lobby.py` aynı gövde ve baş geometrisi için turuncu, kırmızı, mor ve mavi kaplamalar üretir. Robot seç bir sonraki renge geçer. Her oyuncunun bakış açısı kendi platformuna göre hesaplanır. Ağda yalnızca yatay ve dikey açı paylaşılır. `Krater.Coop.Joining.LobbyLooksAreIndependent` iki oyuncunun bağımsız bakışını ve renk seçiminin hazır durumuna etkisini sınar.

Proje kökünden yeniden üretim komutu

```sh
blender -b --factory-startup -P tools/asset-pipeline/make_lobby.py -- Saved look
```

31 Aralık güncellemesi — [Robot seç](../../../production/qa/evidence/unreal-lobby-picker.png) artık yerel önizleme açar. Önceki ve Sonraki düğmeleri veya sağ ve sol tuşları dört renk arasında dolaşır. İptal veya Escape önceki seçimi ve hazır durumunu korur. Onayla ile değişen görünüm ekibe iletilir ve hazır işareti kalkar. Aynı rengi birden fazla oyuncu seçebilir.

[Kazıdaki mavi robot](../../../production/qa/evidence/unreal-lobby-blue-dig.png) diğer tasarımlarla aynı iskeleti kullanır. Unreal Python betiği `tools/asset-pipeline/lobby_skins.py` madenciden üç varyant üretir. Menü turuna `-KraterChooseRobot` eklenince iptal, onay, tekrar hazır olma ve kazıya geçiş sınanır.

**Kontrol** — İptal eski görünümü korur. Değişikliği onaylamak hazır işaretini kaldırır. Kazıya girince seçilen robot görünür.

## 3. Davetli oda

Ev sahibi boş platformdan Steam arkadaş listesini açar. İlk davette UKraterParty oturumu açar. Genel listeleme ve arkadaş profilinden serbest katılım kapatılır. Sunucu bağlantının doğrulanmış hesap kimliğini bu odanın davet listesiyle karşılaştırır. Oturum kapanınca izinler temizlenir. Daveti kabul eden arkadaş aynı lobiye gelir.

31 Aralık güncellemesi — Ev sahibi boş bir stanttan arkadaş listesini açabilir. Liste kapandığında aynı kampa döner. Steam oturumu ilk davette özel olarak açılır. Sunucu, Steam bağlantısındaki hesap numarasını gönderilen davetlerle karşılaştırır. Ev sahibi lobiden geri çıkınca oda ve izinler kapanır. Kazıyı başlatırken bağlantılar korunur. Yerel ağ testleri NULL servisini kullanır. İki ayrı Steam hesabıyla kabul ve yeniden katılma kontrolü bekliyor.

**Kontrol** — Davetli hesap girer, davetsiz hesap ve beşinci kişi reddedilir. Eski odanın daveti yeni odada geçmez. Steam kapalıysa açıklama görünür ve tek kişilik başlangıç çalışır.

## 4. Ortak ekip ve hazır durumu

Sunucu her koltuk için oyuncu kimliğini, adı, görünümü ve hazır bilgisini paylaşır. Herkes yalnızca kendi seçimini değiştirir. Yeni gelen hazır değildir. Ayrılanın yeri boşalır. Ev sahibi çıkınca oda kapanır. Misafirlerde başlatma düğmesinin yerinde bekleme bilgisi görünür.

31 Aralık güncellemesi — Sunucu ilk standı ev sahibine ayırır. Yeni misafir ilk boş standa yerleşir. Biri ayrıldığında diğerleri yerlerinde kalır. Robot yüklenirken “Bağlanıyor” görünür ve kazı başlatılamaz. Misafir kendi standında “Sen” etiketini görür. Yerel üç oyunculu LobbySeatsStayPutWhenAGuestLeaves testi sonradan katılmayı, isimlerin eşleşmesini, hazır olmayan misafirin ayrılmasını ve kalan misafirin standını, rengini ve hazır durumunu korumasını doğrular.

**Kontrol** — İki oyun penceresinde isimler, platformlar ve seçimler eşleşir. Bir kişi robot değiştirince başlatma kapanır. Hazır olmayan kişi ayrılırsa kalan ekip devam edebilir.

## 5. Kazıya geçiş ve kayıt

Ev sahibi kayıt varsa devam etmeyi veya yeni kazıyı seçer. Yeni kazı için mevcut kayıt üzerindeki etki açıkça gösterilir ve ayrıca onay alınır. Lobiye girip geri dönmek kaydı sıfırlamaz. Sunucu başlatma anında ev sahibi yetkisini ve bağlı herkesin hazır olduğunu tekrar kontrol eder. Boş koltuklar beklenmez. Mevcut bağlantılar ve robot seçimleri korunur.

31 Aralık güncellemesi — Kayıt açıldıysa ev sahibinin ilk seçimi “Devam et” olur. “Yeni kazı” ayrı onay ister ve önce “İptal” seçilir. Onay mevcut kazıyı arşivler. Kayıt yoksa ekip doğrudan kazıya girer. Sunucu son anda hazır durumunu tekrar denetler. Yeni haritada robotlar bağlandığında sunucu her bağlantının seçtiği rengi geri yükler. Yerel testler ayrı kayıtla iptal ve devam akışını, iki kişilik yeni kazıda bağlantı ve renkleri, dört kişilik ekipte son katılanların hazır olmasını denetler.

**Kontrol** — Tek kişi, iki kişi ve dört kişi başlatma. Misafirin başlatma isteği reddedilir. Son anda katılım ve çift tıklama denenir. Kayıt denemeleri ayrı test kaydında yapılır.

## 6. Devam eden oyuna davet ve son deneme

Sonradan davet edilen oyuncu robotunu seçip mevcut kazıya girer. Ekip yeniden hazır beklemez. Bağlantı kopması, yeniden katılım, dolu oda ve kapanmış davet denenir. Açılış filmi daha sonra yalnızca yeni kazının ilk geçişine bağlanır.

31 Aralık güncellemesi — Devam eden kazıya davetle gelen misafir dört robottan birini fareyle veya yön tuşlarıyla seçer. “Kazıya katıl” seçimi sunucuya iletir. “Ayrıl” kendi oyununa döndürür. Seçim sırasında ekip kazmaya devam eder. Aynı kazı açıkken tekrar bağlanan misafirin son rengi önceden seçilir. Renk bilgisi diske yazılmaz.

Yerel Unreal otomasyonunda 28 test geçti. Davet kabulü, geçersiz ve tekrarlanan robot seçimi, yeniden bağlanıp renk değiştirme ve dört kişilik başlangıç doğrulandı. Dolu oda ve geçersiz davet için hata metinleri sınandı. Paketli sürümde iki Steam hesabıyla davet, süresi geçmiş davet ve dolu odaya beşinci oyuncu denemeleri bekliyor.

**Kontrol** — Otomasyon, yerel çok oyunculu tur ve paketli sürüm ayrı raporlanır. Gerçek Steam daveti iki farklı hesapla doğrulanır.

## 7. Tek bilgisayarda dört oyuncu

Windows üzerinde KraterEditor Development derlemesi ve Python 3 gerekir. Unreal Engine 5.8 başka bir dizindeyse `UE_ROOT` değerini motorun kurulum dizinine ayarla.

- `python tools/local_crew.py` komutu dört pencere açar. İlk pencere turuncu ev sahibi, diğerleri sırayla mavi, mor ve kırmızı misafirdir. Pencere değiştirerek her robotun bakışını ve hazır düğmesini dene. Ekip hazır olduğunda ilk pencereden başlat.
- `python tools/local_crew.py --auto` aynı akışı otomatik yürütür. Her pencere için lobi ve kazı görüntüleri ile günlükler `Saved/LocalCrew` altındaki tarihli klasöre yazılır. Pencereler tur sonunda kapanır.

Oyunlar 127.0.0.1 üzerinden bağlanır. Her biri ayrı oyuncu ayarlarıyla, Steam kapalı ve oyun kaydı devre dışı çalışır. Tek ekran kartını paylaşan dört pencere için grafik ayarları düşürülür. Bu tur paketli oyun performansını veya Steam davetini ölçmez.

## 8. Windows Development paketi

31 Aralık 2026 tarihinde `Saved/Packages/Krater-Crew/Windows/Krater.exe` üzerinden açılan oyunda 11 menü kontrolü geçti. Bunlar arasında bakış yönü, robot seçimini iptal etme, hazır durumunu sıfırlama ve mavi robotla kazıya başlama bulunuyor.

`python tools/local_crew.py --package Saved/Packages/Krater-Crew/Windows --auto` komutu paketli oyunu dört ayrı süreçte çalıştırır. Test aracı sunucudan renk bilgisini aldıktan sonra hazır durumunu bildirir. Dört robot da [lobiden](../../../production/qa/evidence/windows-crew-lobby.png) seçilen renklerle [aynı kazıya](../../../production/qa/evidence/windows-crew-dig.png) geçti. Ayrı Steam hesaplarıyla davet testi bekliyor.

Taşımak için `Saved/Packages/Krater-Crew/Krater-Win64-Development.zip` arşivinin tamamını çıkarıp üst dizindeki `Krater.exe` dosyasını çalıştır. Engine ve Krater klasörlerini yanında tut.
