# Kazı vitrini

Makine satıcısının sağında, çatısında büyüteç olan turuncu vitrin altı eser taşır. Boş bir yuvanın önünde durunca ekranda yaklaşık derinlik görünür. Kazı sırasında Q veya 2 ile tarama yapıldığında menzildeki eserler cevherlerle birlikte görünür. Eserlerin silueti altın rengindedir.

Kürek veya makine eserin merkezindeki toprağı kaldırınca eser yükselip küçülür ve ortak vitrindeki yerine geçer. Ekipte herkes aynı kalıcı avantajı alır. Bonuslar kendi grubunda toplanır. Dolu vitrinde çanta kapasitesi %15, fırın geliri %6 artar. Fırın bonusu makine satışlarına da uygulanır. Bu oranlar ilk oynanış denemesi için seçildi.

| Yuva | Eser | Etki |
|---|---|---|
| 1 | İlk Nöbetçi | Çanta +%5 |
| 2 | Yörünge Küresi | Fırın +%2 |
| 3 | Köz Testisi | Çanta +%5 |
| 4 | Güneş Saati | Fırın +%2 |
| 5 | Kanatlı Böcek | Çanta +%5 |
| 6 | Kayıp Kum Saati | Fırın +%2 |

## Yerleşim ve kayıt

Yeni kazıda ilk konum başlangıca yakın, 1,4–2,8 m derindedir. Diğer beş derinlik aralığı 6–13 m, 18–25 m, 30–37 m, 42–49 m ve 54–61 m. Her yeni konum için rastgele adaylar arasından önceki konumlara en uzak olan seçilir. Yatay uzaklık en az 12 m olmalıdır. Eserlerin hangi derinlikte çıkacağı karıştırılır.

Ev sahibinin belirlediği konumlar ve bulunan eserler `AKraterGameState::Relics` içinde tutulur. Kayıt sürümü 22. Önceki sürümlerdeki kazıda yeni konumlardan biri zaten boşsa eser doğrudan vitrine gelir. Ayda kazı ve zemin gevşetme eser vermez.

## Üretim ve denetim

- `tools/asset-pipeline/make_gallery.py` aynı kamp malzemelerini kullanan Blender üreticisidir. Kaynak modeller `assets/art/`, oyun varlıkları `Content/Krater/Gallery/` içindedir.
- `FKraterRelics` yerleri, buluntuları ve bonusları tutar. `AKraterGallery` sergiyi, tarama görünümünü ve keşif hareketini yönetir.
- `KraterRelicsTest.cpp` dağılımı, tek seferlik keşfi, tarayıcıyı ve kaydı denetler. `TheGalleryIsSharedWithLateArrivals` oyuna sonradan katılımı sınar.
- Oyun içi tur için Git Bash ile `bash Saved/ClaudeScripts/dig.sh gallery -KraterGallery -nosound -unattended` çalıştırılır. Bu tur otomatik kazı yapar ve ayrı bir deneme kaydı kullanır.
