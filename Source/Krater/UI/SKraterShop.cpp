#include "SKraterShop.h"
#include "KraterDigger.h"
#include "KraterField.h"
#include "KraterGameState.h"
#include "KraterHoistWork.h"
#include "KraterBoreWork.h"
#include "KraterGateWork.h"
#include "KraterMoleWork.h"
#include "KraterCatcherWork.h"
#include "KraterLaserWork.h"
#include "KraterLook.h"
#include "KraterNestWork.h"
#include "KraterScan.h"
#include "KraterShakerWork.h"
#include "KraterStationWork.h"
#include "KraterTablet.h"
#include "KraterText.h"
#include "SKraterFigure.h"
#include "SKraterGauges.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "KraterShop"

namespace
{
	FText Decimal(double Number) { return FText::FromString(KraterText::Decimal(Number)); }

	/** The tablet's screen shines: this much of the painted colours is enough there. */
	const FLinearColor OnGlass(0.62f, 0.62f, 0.62f);
	/** The screen has 1280 by 800 units. Its strips above and below, its list, and how high a line of that and an offer may be. */
	constexpr float Strip = 58, Foot = 62, ListWide = 402, LineTall = 74, OfferTall = 124;

	const FSlateBrush* Art(const TCHAR* Name) { return FKraterLook::Drawing(*(FString(TEXT("Shop")) + Name)); }
	FSlateColor Cream(float Alpha = 1) { return FKraterLook::Ink(FKraterLook::Cream).CopyWithNewOpacity(Alpha); }

	/** What stands on a plate. */
	FSlateColor Engraved() { return FKraterLook::Ink(FKraterLook::Dark) * FLinearColor(0.4f, 0.4f, 0.4f); }

	/** A button without the engine's blue line round it: a plate or a light shows where the keys are. */
	class SPlainButton : public SButton
	{
	public:
		virtual const FSlateBrush* GetFocusBrush() const override { return FCoreStyle::Get().GetBrush("NoBrush"); }
	};

	/** Gives all that is in it one tint, and draws nothing itself. */
	TSharedRef<SWidget> Tinted(TAttribute<FLinearColor> Tint, const TSharedRef<SWidget>& Of)
	{
		return SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("NoBrush")).Padding(FMargin(0)).ColorAndOpacity(Tint)[Of];
	}

	/** Lets something shrink that is too wide for its place. */
	TSharedRef<SWidget> Fitted(const TSharedRef<SWidget>& Of)
	{
		return SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly).HAlign(HAlign_Left)[Of];
	}
}

void SKraterShop::Construct(const FArguments& Args, AKraterDigger* InDigger, EKraterShop Shop)
{
	Digger = InDigger;
	const FText Title = Shop == EKraterShop::Machines ? LOCTEXT("Seller", "Makine Satıcısı") : Shop == EKraterShop::Gear ? LOCTEXT("GearShop", "Gereç Dükkânı") : LOCTEXT("Bench", "Tezgâh");
	if (Shop == EKraterShop::Gear)
	{
		Things.Add(Gear(EKraterGear::Lamp, LOCTEXT("Lamp", "Fener"), LOCTEXT("LampDoes", "Duvara, zemine ya da tavana takılır ve orada yanar. Sökünce ya da altındaki zemin kazılınca stoğa döner. 3 ile eline al."), EKraterFigure::Lamp));
		if (Crew() && Crew()->IsSold(EKraterGear::Mirror))
		{
			Things.Add(Gear(EKraterGear::Mirror, LOCTEXT("Mirror", "Ayna"), LOCTEXT("MirrorDoes", "Yıldızın ışığını baktığın yere gönderir. Duvara ya da zemine takılır, E ile çevrilir. Işık 30 metrede söner, her ayna onu tazeler. 3 ile eline al."), EKraterFigure::Mirror));
		}
	}
	else if (Shop == EKraterShop::Machines)
	{
		Things.Add(Machine(EKraterMachine::Hoist, EKraterUpgrade::Hoist, LOCTEXT("Hoist", "Kovalı vinç"), LOCTEXT("HoistDoes", "Yanında kazarken çantanı boşaltır, yükü yukarı çeker."), EKraterFigure::Hoist));
		Things.Add(Machine(EKraterMachine::Belt, EKraterUpgrade::Belt, LOCTEXT("Belt", "Bant"), LOCTEXT("BeltDoes", "Haznelerin yükünü fırına taşır. Bandın üstüne kurulan makineye yeni bant gerekmez."), EKraterFigure::Belt));
		FOffer& More = Things.Last().Offers[0];
		More.Price = [this, Price = More.Price] { return Crew() && Crew()->HasUseForBelt() ? Price() : TOptional<double>(); };
		More.NoPrice = [this, Full = More.NoPrice, Have = More.Have, Top = More.Top] { return Have() >= Top ? Full() : Crew() && Crew()->Stock.Owned[EKraterMachine::Hoist] + Crew()->Stock.Owned[EKraterMachine::Mole] + Crew()->Stock.Owned[EKraterMachine::Bridge] > 0 ? LOCTEXT("NoNeed", "gerekmez") : LOCTEXT("HoistFirst", "önce vinç al"); };
		Things.Add(Machine(EKraterMachine::Shaker, EKraterUpgrade::Shaker, LOCTEXT("Shaker", "Sarsıcı"), LOCTEXT("ShakerDoes", "Ağırlığını düşürüp çevresindeki kayayı çatlatır. Gevşek zemin çok daha hızlı, bir kat daha sert kazılır."), EKraterFigure::Shaker));
		Things.Add(Machine(EKraterMachine::Bore, EKraterUpgrade::Bore, LOCTEXT("Bore", "Otomatik matkap"), LOCTEXT("BoreDoes", "Kendi başına kuyu açar. Vincin kovası tepesine iner, sarsıcı tepesinde durur: ikisinin de altına kurulur."), EKraterFigure::Bore));
		if (GetDefault<UKraterTuning>()->bMole)
		{
			Things.Add(Machine(EKraterMachine::Mole, EKraterUpgrade::Mole, LOCTEXT("Mole", "Köstebek"), LOCTEXT("MoleDoes", "Gösterdiğin yere tünel kazar, oradaki kristalleri toplar, dolunca istasyonuna döner. Tünelinden sen de inebilirsin."), EKraterFigure::Mole));
		}
		Things.Add(Machine(EKraterMachine::Bridge, EKraterUpgrade::Bridge, LOCTEXT("Bridge", "Raylı köprü vinci"), LOCTEXT("BridgeDoes", "Kenardan karşı kenara uzanır, kovasını çukurun ortasına da indirir. Kumanda direğindeki buton kovayı ilerletir, anahtar yönünü çevirir. Üstünde yürünür."), EKraterFigure::Bridge));
		Things.Add(Machine(EKraterMachine::Gate, EKraterUpgrade::Gate, LOCTEXT("Gate", "Geçit"), LOCTEXT("GateDoes", "Bir ucunu çukurun dibine kurarsın, öbür ucu kampta belirir. E ile açılır, açıkken herkes çantasıyla içinden geçer."), EKraterFigure::Gate));
		Things.Add(Machine(EKraterMachine::Nest, EKraterUpgrade::Nest, LOCTEXT("Nest", "Dron yuvası"), LOCTEXT("NestDoes", "Dronları, vincin uzanmadığı matkapların ve bantsız haznelerin yükünü fırına uçurur. Üstü kapalı matkaba inemezler. Bandın arkasına kurulur."), EKraterFigure::Nest));
		Things.Add(Machine(EKraterMachine::Catcher, EKraterUpgrade::Catcher, LOCTEXT("Catcher", "Asteroit yakalayıcı"), LOCTEXT("CatcherDoes", "Gökten geçen taşı çeker, pençeleriyle yakalar, öğütür. Zemin bitirmez. Haznesini dronlar ya da sen boşaltırsın. Bandın arkasına kurulur."), EKraterFigure::Catcher));
		Things.Add(Machine(EKraterMachine::Laser, EKraterUpgrade::Laser, LOCTEXT("Laser", "Yörünge lazeri"), LOCTEXT("LaserDoes", "Direği çukura kurarsın, uydu gökten 6 m geniş bir kuyu açar. Çıkan toprak ışınla gider ve satılır: taşımak gerekmez. Söküp başka yere kurmak bedava."), EKraterFigure::Laser));
	}
	else
	{
		Things.Add(Upgrade(EKraterUpgrade::Tool, LOCTEXT("Tool", "Kazma aleti"), LOCTEXT("ToolDoes", "Daha sert katmanları kırar, daha geniş kazar."), [this] { return SKraterFigure::OfTool(Crew() ? Crew()->Upgrades.Level[EKraterUpgrade::Tool] : 1); }));
		Things.Add(Upgrade(EKraterUpgrade::Bag, LOCTEXT("Bag", "Çanta"), LOCTEXT("BagDoes", "Yukarı çıkmadan daha çok toprak ve kristal taşırsın."), [] { return int32(EKraterFigure::Bag); }));
		Things.Add(Upgrade(EKraterUpgrade::Jet, LOCTEXT("Jet", "Jetpack"), LOCTEXT("JetDoes", "Çukurdan daha hızlı çıkarsın."), [] { return int32(EKraterFigure::Jet); }));
		Things.Add(Upgrade(EKraterUpgrade::Tank, LOCTEXT("Tank", "Yakıt tankı"), LOCTEXT("TankDoes", "Çukurda daha uzun kalırsın. Yakıt derinde ve jetpackle daha hızlı biter, yukarıda pompadan doldurulur."), [] { return int32(EKraterFigure::Tank); }));
		Things.Add(Upgrade(EKraterUpgrade::Scanner, LOCTEXT("Scanner", "Cevher tarayıcı"), LOCTEXT("ScannerDoes", "Çevrendeki cevheri zeminin içinden gösterir. 2 ya da Q ile tara."), [] { return int32(EKraterFigure::Scanner); }));
		Things.Add(Upgrade(EKraterUpgrade::Furnace, LOCTEXT("Furnace", "Fırın"), LOCTEXT("FurnaceDoes", "İçine attığın her yük daha pahalıya satılır."), [] { return int32(EKraterFigure::Furnace); }));
		Things.Add(Upgrade(EKraterUpgrade::Pump, LOCTEXT("Pump", "Yakıt istasyonu"), LOCTEXT("PumpDoes", "Fırının solundaki pompa. Herkesin tankını daha hızlı doldurur."), [] { return int32(EKraterFigure::Pump); }));
		Things.Add(Upgrade(EKraterUpgrade::Charger, LOCTEXT("Charger", "Şarj istasyonu"), LOCTEXT("ChargerDoes", "Fırının sağında. Kafa fenerlerinin pili daha uzun gider ve daha hızlı dolar. T feneri kapatır, kapalıyken pil bitmez."), [] { return int32(EKraterFigure::Charger); }));
	}
	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	TSharedRef<SWidgetSwitcher> Pages = SNew(SWidgetSwitcher).WidgetIndex_Lambda([this] { return Chosen; });
	for (int32 N = 0; N < Things.Num(); N++)
	{
		List->AddSlot().AutoHeight()[MakeButton(N)];
		Pages->AddSlot()[MakePage(Things[N])];
	}
	const auto IsTold = [this] { return Digger.IsValid() && !Digger->GetNotice().IsEmpty(); };
	ChildSlot
	[
		SNew(SDPIScaler)
		.DPIScale(AKraterTablet::Wide / 1280.f)
		[
			SNew(SOverlay)
			+ SOverlay::Slot()
			[
				SNew(SImage).Image(Art(TEXT("Back"))).ColorAndOpacity(OnGlass)
			]
			+ SOverlay::Slot().VAlign(VAlign_Top).Padding(26, 0, 22, 0)
			[
				SNew(SBox).HeightOverride(Strip - 2).VAlign(VAlign_Center)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
					[
						SNew(STextBlock).Text(Title).Font(FKraterLook::Letters(EKraterLetters::Heavy, 40)).ColorAndOpacity(Cream())
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 14, 0)
					[
						SNew(SImage).Image(FKraterLook::Drawing(TEXT("Coins"))).ColorAndOpacity(OnGlass)
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text_Lambda([this] { return FText::Format(LOCTEXT("Price", "{0} para"), Amount(Crew() ? Crew()->Purse() : 0)); })
						.Font(FKraterLook::Letters(EKraterLetters::Heavy, 34))
						.ColorAndOpacity_Lambda([this] { return FSlateColor(Colour(Gold) * FadeIn(PaidAt)); })
					]
				]
			]
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(0, Strip + 3, 0, 0)
			[
				SNew(SBox).WidthOverride(ListWide)[List]
			]
			+ SOverlay::Slot().Padding(ListWide + 22, Strip, 14, Foot)
			[
				Tinted(TAttribute<FLinearColor>::CreateLambda([this] { return FadeIn(ChosenAt); }), Pages)
			]
			+ SOverlay::Slot().VAlign(VAlign_Bottom).Padding(26, 0, 22, 0)
			[
				SNew(SBox).HeightOverride(Foot - 4).VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text_Lambda([this, IsTold, Keys = LOCTEXT("Keys", "Tık ya da yön tuşları: seç    ·    Tık ya da Enter: satın al    ·    E: kapat")] { return IsTold() ? FText::FromString(Digger->GetNotice()) : Keys; })
					.Font(FKraterLook::Letters(EKraterLetters::Bold, 22))
					.ColorAndOpacity_Lambda([IsTold] { return IsTold() ? FSlateColor(Colour(Gold)) : Cream(); })
				]
			]
		]
	];
}

SKraterShop::FOffer SKraterShop::LevelOffer(int32 Kind) const
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FOffer Offer;
	Offer.Name = [] { return LOCTEXT("Improve", "Geliştir"); };
	Offer.Top = FKraterUpgrades::Top(Kind, Tune);
	Offer.Have = [this, Kind] { return Crew() ? Crew()->Upgrades.Level[Kind] : 1; };
	const TArray<TPair<FText, FText>> Names = Describe(Kind, 1);
	for (int32 N = 0; N < Names.Num(); N++)
	{
		Offer.Facts.Add({ Names[N].Key, [this, Have = Offer.Have, Kind, N] { return Describe(Kind, Have())[N].Value; }, [this, Have = Offer.Have, Kind, N, Top = Offer.Top]
		{
			const FText Now = Describe(Kind, Have())[N].Value, Then = Have() < Top ? Describe(Kind, Have() + 1)[N].Value : Now;
			return Then.EqualTo(Now) ? FText::GetEmpty() : Then;
		} });
	}
	Offer.Facts.Add({ LOCTEXT("LevelIs", "Seviye"), [Have = Offer.Have, Top = Offer.Top] { return FText::Format(LOCTEXT("Of", "{0} / {1}"), Have(), Top); } });
	Offer.Price = [Have = Offer.Have, Kind] { return FKraterUpgrades::Price(Kind, Have(), *GetDefault<UKraterTuning>()); };
	Offer.NoPrice = [] { return LOCTEXT("Top", "en üst"); };
	Offer.Buy = [this, Kind] { return Digger->Buy(Kind); };
	return Offer;
}

SKraterShop::FThing SKraterShop::Upgrade(int32 Kind, const FText& Name, const FText& Does, TFunction<int32()> Figure) const
{
	FThing Thing{ Name, Does, Figure };
	Thing.Offers.Add(LevelOffer(Kind));
	Thing.State = [Have = Thing.Offers[0].Have, Top = Thing.Offers[0].Top] { return FText::Format(LOCTEXT("Level", "seviye {0} / {1}"), Have(), Top); };
	return Thing;
}

SKraterShop::FThing SKraterShop::Machine(int32 Machine, int32 Kind, const FText& Name, const FText& Does, int32 Figure) const
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const auto IsOpen = [this, Machine] { return Crew() && Crew()->Stock.bOpen[Machine]; };
	FOffer More;
	More.Name = [IsOpen] { return IsOpen() ? LOCTEXT("More", "Satın al") : LOCTEXT("Unlock", "Kilidini aç"); };
	More.Top = Tune.MachinePrice.IsValidIndex(Machine) ? Tune.MachinePrice[Machine].Top : 1;
	More.Have = [this, Machine] { return Crew() ? Crew()->Stock.Owned[Machine] : 0; };
	const auto Count = [this, IsOpen](TFunction<int32(const FKraterStock&)> Of) { return [this, IsOpen, Of] { return IsOpen() ? FText::AsNumber(Of(Crew()->Stock)) : FText::GetEmpty(); }; };
	More.Facts.Add({ LOCTEXT("Standing", "Kurulu"), Count([Machine](const FKraterStock& Stock) { return Stock.Owned[Machine] - Stock.Held[Machine]; }) });
	More.Facts.Add({ LOCTEXT("InHand", "Elinde"), Count([Machine](const FKraterStock& Stock) { return Stock.Held[Machine]; }) });
	More.Facts.Add({ LOCTEXT("Most", "En çok"), Count([Top = More.Top](const FKraterStock&) { return Top; }) });
	More.Facts.Add({ LOCTEXT("Each", "Tanesi"), [IsOpen, Machine] { return IsOpen() ? FText::GetEmpty() : FText::Format(LOCTEXT("From", "{0} paradan başlar"), Amount(FKraterStock::BuildPrice(Machine, 0, *GetDefault<UKraterTuning>()).Get(0))); } });
	More.Price = [this, Machine] { return Crew() ? Crew()->Stock.Price(Machine, *GetDefault<UKraterTuning>()) : TOptional<double>(); };
	More.NoPrice = [] { return LOCTEXT("AllBought", "hepsi alındı"); };
	More.Buy = [this, Machine] { return Digger->BuyMachine(Machine); };

	FThing Thing{ Name, Does, [Figure] { return Figure; } };
	Thing.Offers = { More, LevelOffer(Kind) };
	Thing.Offers[1].OnSale = IsOpen;
	Thing.IsLocked = [IsOpen] { return !IsOpen(); };
	Thing.State = [IsOpen, Have = More.Have, Level = Thing.Offers[1].Have] { return IsOpen() ? FText::Format(LOCTEXT("Owned", "{0} adet, seviye {1}"), Have(), Level()) : LOCTEXT("Locked", "kilitli"); };
	return Thing;
}

SKraterShop::FThing SKraterShop::Gear(int32 Gear, const FText& Name, const FText& Does, int32 Figure) const
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FOffer More;
	More.Name = [] { return LOCTEXT("More", "Satın al"); };
	More.Top = Tune.GearPrice.IsValidIndex(Gear) ? Tune.GearPrice[Gear].Top : 1;
	More.Have = [this, Gear] { return Crew() ? Crew()->Gear.GetOwned(Gear) : 0; };
	const auto Count = [this](TFunction<int32(const FKraterGear&)> Of) { return [this, Of] { return Crew() ? FText::AsNumber(Of(Crew()->Gear)) : FText::GetEmpty(); }; };
	More.Facts.Add({ LOCTEXT("Hanging", "Takılı"), Count([Gear](const FKraterGear& Of) { return Of.GetOwned(Gear) - Of.Held[Gear]; }) });
	More.Facts.Add({ LOCTEXT("InHand", "Elinde"), Count([Gear](const FKraterGear& Of) { return Of.Held[Gear]; }) });
	More.Facts.Add({ LOCTEXT("Most", "En çok"), Count([Top = More.Top](const FKraterGear&) { return Top; }) });
	More.Price = [this, Gear] { return Crew() ? Crew()->Gear.Price(Gear, *GetDefault<UKraterTuning>()) : TOptional<double>(); };
	More.NoPrice = [] { return LOCTEXT("AllBought", "hepsi alındı"); };
	More.Buy = [this, Gear] { return Digger->BuyGear(Gear); };

	FThing Thing{ Name, Does, [Figure] { return Figure; } };
	Thing.Offers.Add(More);
	Thing.State = [Have = More.Have] { return FText::Format(LOCTEXT("Pieces", "{0} adet"), Have()); };
	return Thing;
}

TSharedRef<SWidget> SKraterShop::MakeButton(int32 Index)
{
	const FThing& Thing = Things[Index];
	const float Tall = FMath::Min(LineTall, (800 - Strip - Foot - 6) / Things.Num()); // so that a long list fits
	TSharedRef<SButton> Button = SNew(SPlainButton)
		.ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"))
		.ContentPadding(FMargin(0))
		.OnClicked_Lambda([this, Index]
		{
			Choose(Index);
			return FReply::Handled().SetUserFocus(FindCard(0).ToSharedRef(), EFocusCause::Navigation);
		});
	Things[Index].Button = Button;
	const TWeakPtr<SButton> Self = Button;
	const auto IsOpen = [this, Index] { return Chosen == Index; };
	Button->SetContent(
		SNew(SBox).HeightOverride(Tall)
		[
			SNew(SOverlay)
			+ SOverlay::Slot().Padding(-5, -6, -5, -8) // the shadow of the plate lies outside
			[
				SNew(SImage).Image(Art(TEXT("Row"))).ColorAndOpacity(OnGlass).Visibility_Lambda([IsOpen] { return IsOpen() ? EVisibility::HitTestInvisible : EVisibility::Hidden; })
			]
			+ SOverlay::Slot().Padding(12, 2, 8, 3)
			[
				SNew(SImage).Image(White()).ColorAndOpacity_Lambda([IsOpen, Self]
				{
					const TSharedPtr<SButton> On = Self.Pin();
					return Cream(!IsOpen() && On && (On->HasKeyboardFocus() || On->IsHovered()) ? 0.14f : 0);
				})
			]
			+ SOverlay::Slot().VAlign(VAlign_Bottom).Padding(12, 0, 8, 0)
			[
				SNew(SBox).HeightOverride(1)[SNew(SImage).Image(White()).ColorAndOpacity_Lambda([IsOpen] { return Cream(IsOpen() ? 0 : 0.35f); })]
			]
			+ SOverlay::Slot()
			[
				Tinted(TAttribute<FLinearColor>::CreateLambda([IsOpen] { return IsOpen() ? Engraved().GetSpecifiedColor() : FLinearColor::White; }),
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(26, 0, 14, 0)
					[
						SNew(SBox).WidthOverride(76).HeightOverride(Tall - 12)[SNew(SKraterFigure).Figure_Lambda(CopyTemp(Thing.Figure)).Thick(2.5f)]
					]
					+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(0, 0, 50, 0)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							Fitted(SNew(STextBlock).Text(Thing.Name).Font(FKraterLook::Letters(EKraterLetters::Heavy, 26)).ColorAndOpacity(Cream()))
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock).Text_Lambda(CopyTemp(Thing.State)).Font(FKraterLook::Letters(EKraterLetters::Bold, 19)).ColorAndOpacity_Lambda([this, IsOpen] { return Cream(IsOpen() ? FadeIn(PaidAt).A : 0.8f); })
						]
					])
			]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(0, 0, 24, 0)
			[
				SNew(SImage)
				.Image(Art(TEXT("Lock")))
				.DesiredSizeOverride(FVector2D(24, 27.4))
				.Visibility_Lambda([IsLocked = Thing.IsLocked] { return IsLocked() ? EVisibility::HitTestInvisible : EVisibility::Hidden; })
				.ColorAndOpacity_Lambda([IsOpen] { return IsOpen() ? Engraved() : Cream(); })
			]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0, 0, 14, 8)
			[
				SNew(SImage) // something in there can be paid for
				.Image(FKraterLook::Drawing(TEXT("Coins")))
				.ColorAndOpacity(OnGlass)
				.DesiredSizeOverride(FVector2D(27, 24))
				.Visibility_Lambda([this, IsOpen, Index]
				{
					return !IsOpen() && Things[Index].Offers.ContainsByPredicate([this](const FOffer& Offer) { return Offer.OnSale() && CanPay(Offer.Price()); }) ? EVisibility::HitTestInvisible : EVisibility::Hidden;
				})
			]
		]);
	return Button;
}

TSharedRef<SWidget> SKraterShop::MakePage(FThing& Thing)
{
	TSharedRef<SVerticalBox> Cards = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[SNew(SImage).Image(Art(TEXT("Line")))];
	for (const FOffer& Offer : Thing.Offers)
	{
		const TSharedRef<SWidget> Card = MakeCard(Offer);
		Thing.Cards.Add(Card);
		Cards->AddSlot().AutoHeight()[Card];
		Cards->AddSlot().AutoHeight()
		[
			SNew(SImage).Image(Art(TEXT("Line"))).Visibility_Lambda([OnSale = Offer.OnSale] { return OnSale() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
		];
	}
	constexpr float Wide = 480, Tall = 352;
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 4)
		[
			SNew(SBox).HeightOverride(Tall)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SBox).WidthOverride(Wide)
					[
						SNew(SImage).Image_Lambda([this, Figure = Thing.Figure] { return FKraterLook::Drawing(GetPicture(Figure(), Crew() ? Crew()->Upgrades.Level[EKraterUpgrade::Tool] : 1)); })
					]
				]
				+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(14, 0, 6, 0)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
					[
						SNew(STextBlock).Text(Thing.Name).Font(FKraterLook::Letters(EKraterLetters::Heavy, 42)).ColorAndOpacity(Cream()).AutoWrapText(true).LineHeightPercentage(0.9f)
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Text(Thing.Does).Font(FKraterLook::Letters(EKraterLetters::Bold, 22)).ColorAndOpacity(Cream()).AutoWrapText(true)
					]
				]
			]
		]
		+ SVerticalBox::Slot().AutoHeight()[Cards];
}

TSharedRef<SWidget> SKraterShop::MakeCard(const FOffer& Offer)
{
	const float Size = FMath::Min(24.f, 88.f / Offer.Facts.Num()); // so that all of them fit
	const FSlateFontInfo Face = FKraterLook::Letters(EKraterLetters::Bold, Size);
	TSharedRef<SVerticalBox> Facts = SNew(SVerticalBox);
	for (const FFact& Fact : Offer.Facts)
	{
		Facts->AddSlot().AutoHeight()
		[
			SNew(SHorizontalBox)
			.Visibility_Lambda([Now = Fact.Now] { return Now().IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(SBox).WidthOverride(Size * 5.4f)[SNew(STextBlock).Text(Fact.Name).Font(Face).ColorAndOpacity(Cream())]
			]
			+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
			[
				Fitted(SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(STextBlock).Text_Lambda(CopyTemp(Fact.Now)).Font(Face).ColorAndOpacity(Cream())
					]
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(STextBlock).Text_Lambda([Next = Fact.Next] { return Next().IsEmpty() ? FText::GetEmpty() : FText::Format(LOCTEXT("Then", " › {0}"), Next()); }).Font(Face).ColorAndOpacity(Colour(Gold))
					])
			]
		];
	}

	const TSharedRef<double> Bought = MakeShared<double>(-1); // when it was last bought here, in Slate's seconds
	struct FShown { int32 Have = 0; double Price = 0, Since = -1; };
	const TSharedRef<FShown> Shown = MakeShared<FShown>(); // what the card says, and since when: a friend's game hears of it later than the click, and others buy too
	const auto Fresh = TAttribute<FLinearColor>::CreateLambda([this, Shown, Have = Offer.Have, Price = Offer.Price]
	{
		if (const FShown Now{ Have(), Price().Get(0), FSlateApplication::Get().GetCurrentTime() }; Now.Have != Shown->Have || Now.Price != Shown->Price)
		{
			*Shown = Now;
			PaidAt = Now.Since;
		}
		return FadeIn(Shown->Since);
	});
	TSharedRef<SButton> Button = SNew(SPlainButton)
		.ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"))
		.ContentPadding(FMargin(0))
		.Visibility_Lambda([OnSale = Offer.OnSale] { return OnSale() ? EVisibility::Visible : EVisibility::Collapsed; })
		.OnClicked_Lambda([this, Buy = Offer.Buy, Bought]
		{
			if (Digger.IsValid() && Buy())
			{
				*Bought = FSlateApplication::Get().GetCurrentTime();
			}
			return FReply::Handled();
		});
	const TWeakPtr<SButton> Self = Button;
	const auto Pays = [this, Price = Offer.Price] { return CanPay(Price()); };
	Button->SetContent(
		SNew(SBox).HeightOverride(OfferTall)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8, 0, 6, 0)
			[
				SNew(SBox)
				.WidthOverride(349)
				.HeightOverride(120)
				.Padding_Lambda([Self] { const TSharedPtr<SButton> On = Self.Pin(); return On && On->IsPressed() ? FMargin(0, 4, 0, -4) : FMargin(0); })
				[
					SNew(SOverlay)
					+ SOverlay::Slot()
					[
						SNew(SImage).Image_Lambda([this, Self] { return Art(IsPicked(Self) ? TEXT("Plate") : TEXT("Chalk")); }).ColorAndOpacity_Lambda([this, Self, Pays] { return (IsPicked(Self) ? OnGlass : FKraterLook::Ink(FKraterLook::Cream)).CopyWithNewOpacity(Pays() ? 1 : 0.5f); })
					]
					+ SOverlay::Slot()
					[
						SNew(SImage).Image(Art(TEXT("Chalk"))).ColorAndOpacity_Lambda([Bought] // as long as the wrench is heard
						{
							return Cream(FMath::Clamp(1 - float(FSlateApplication::Get().GetCurrentTime() - *Bought) / 0.8f, 0.f, 1.f));
						})
					]
					+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
					[
						Tinted(Fresh,
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
							[
								SNew(STextBlock).Text_Lambda(CopyTemp(Offer.Name)).Font(FKraterLook::Letters(EKraterLetters::Heavy, 37)).ColorAndOpacity_Lambda([this, Self, Pays] { return IsPicked(Self) && Pays() ? Engraved() : Cream(IsPicked(Self) || Pays() ? 1 : 0.75f); })
							]
							+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, -4, 0, 0)
							[
								SNew(STextBlock)
								.Text_Lambda([Price = Offer.Price, NoPrice = Offer.NoPrice]
								{
									const TOptional<double> Cost = Price();
									return Cost ? FText::Format(LOCTEXT("Price", "{0} para"), Amount(*Cost)) : NoPrice();
								})
								.Font(FKraterLook::Letters(EKraterLetters::Heavy, 26))
								.ColorAndOpacity_Lambda([this, Self, Pays] { return !Pays() ? Cream(IsPicked(Self) ? 1 : 0.75f) : IsPicked(Self) ? Engraved() : FSlateColor(Colour(Gold)); })
							])
					]
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 12, 0)
			[
				SNew(SImage).Image(Art(TEXT("Post"))).ColorAndOpacity(Cream())
			]
			+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(0, 0, 6, 0)
			[
				Tinted(Fresh, Facts)
			]
		]);
	return Button;
}

bool SKraterShop::IsPicked(const TWeakPtr<SButton>& Card) const
{
	const TSharedPtr<SButton> On = Card.Pin();
	return On && (On->IsHovered() || (On->HasKeyboardFocus() && !Things[Chosen].Cards.ContainsByPredicate([](const TSharedPtr<SWidget>& Other) { return Other->IsHovered(); })));
}

void SKraterShop::Choose(int32 Index)
{
	if (Index == Chosen)
	{
		return;
	}
	Chosen = Index;
	ChosenAt = FSlateApplication::Get().GetCurrentTime();
	if (Digger.IsValid())
	{
		Digger->Tap();
	}
}

TSharedPtr<SWidget> SKraterShop::FindCard(int32 Away) const
{
	const TArray<TSharedPtr<SWidget>> Shown = Things[Chosen].Cards.FilterByPredicate([](const TSharedPtr<SWidget>& Card) { return Card->GetVisibility().IsVisible(); });
	const int32 On = Shown.IndexOfByPredicate([](const TSharedPtr<SWidget>& Card) { return Card->HasKeyboardFocus(); });
	return Shown[On == INDEX_NONE ? 0 : FMath::Clamp(On + Away, 0, Shown.Num() - 1)];
}

FNavigationReply SKraterShop::OnNavigation(const FGeometry& Geometry, const FNavigationEvent& Event)
{
	const EUINavigation Way = Event.GetNavigationType();
	const int32 Away = Way == EUINavigation::Up || Way == EUINavigation::Previous ? -1 : Way == EUINavigation::Down || Way == EUINavigation::Next ? 1 : 0;
	const bool bOnCard = Things[Chosen].Cards.ContainsByPredicate([](const TSharedPtr<SWidget>& Card) { return Card->HasKeyboardFocus(); });
	if (Way == EUINavigation::Right || (bOnCard && Away != 0))
	{
		return FNavigationReply::Explicit(FindCard(Away));
	}
	Choose(FMath::Clamp(Chosen + Away, 0, Things.Num() - 1));
	return FNavigationReply::Explicit(Things[Chosen].Button);
}

bool SKraterShop::CanPay(const TOptional<double>& Price) const
{
	return Crew() && Price && Crew()->Purse() >= *Price;
}

TArray<TPair<FText, FText>> SKraterShop::Describe(int32 Kind, int32 Level) const
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const double Gives = FKraterUpgrades::Give(Kind, Level, Tune);
	switch (Kind)
	{
	case EKraterUpgrade::Tool: return {
		{ LOCTEXT("ToolIs", "Alet"), FText::FromString(KraterToolNames[Level - 1]) },
		{ LOCTEXT("ToolBreaks", "Kırar"), FText::FromString(KraterLayerNames[FKraterUpgrades::Breaks(Level, Tune)]) },
		{ LOCTEXT("ToolDigs", "Çukur"), FText::Format(LOCTEXT("Metres", "{0} m"), Decimal(Gives * 2)) } };
	case EKraterUpgrade::Bag: return { { LOCTEXT("BagHolds", "Taşır"), FText::Format(LOCTEXT("Kilos", "{0} kg"), Amount(Gives)) } };
	case EKraterUpgrade::Jet: return { { LOCTEXT("JetRises", "Yükselir"), FText::Format(LOCTEXT("Speed", "{0} m/sn"), Decimal(Gives)) } };
	case EKraterUpgrade::Hoist:
	case EKraterUpgrade::Bridge:
	{
		const FKraterHoistPower Power = Kind == EKraterUpgrade::Hoist ? FKraterHoistPower::At(Level, Tune) : FKraterHoistPower::Bridge(Level, Tune);
		return {
			{ LOCTEXT("HoistHolds", "Kova"), FText::Format(LOCTEXT("Kilos", "{0} kg"), Amount(Power.Cap)) },
			{ LOCTEXT("HoistReaches", "Menzil"), FText::Format(LOCTEXT("Metres", "{0} m"), Decimal(Power.Catch)) },
			{ LOCTEXT("HoistLifts", "Hız"), FText::Format(LOCTEXT("Speed", "{0} m/sn"), Decimal(Power.Speed)) } };
	}
	case EKraterUpgrade::Shaker:
	{
		const FKraterShakerPower Power = FKraterShakerPower::At(Level, Tune);
		return {
			{ LOCTEXT("ShakerBreaks", "Kırar"), FText::FromString(KraterLayerNames[Power.MaxLayer]) },
			{ LOCTEXT("ShakerReaches", "Menzil"), FText::Format(LOCTEXT("Metres", "{0} m"), Decimal(Power.Radius)) },
			{ LOCTEXT("ShakerWinds", "Kurulma"), FText::Format(LOCTEXT("Seconds", "{0} sn"), Decimal(Power.Wind)) } };
	}
	case EKraterUpgrade::Bore:
	{
		const FKraterBorePower Power = FKraterBorePower::At(Level, Tune);
		return {
			{ LOCTEXT("BoreBreaks", "Kırar"), FText::FromString(KraterLayerNames[Power.MaxLayer]) },
			{ LOCTEXT("BoreHolds", "Tutar"), FText::Format(LOCTEXT("Kilos", "{0} kg"), Amount(Power.Cap)) },
			{ LOCTEXT("BoreBites", "Vuruş"), FText::Format(LOCTEXT("Seconds", "{0} sn"), Decimal(Power.Time)) } };
	}
	case EKraterUpgrade::Mole:
	{
		const FKraterMolePower Power = FKraterMolePower::At(Level, Tune);
		return {
			{ LOCTEXT("MoleBreaks", "Kırar"), FText::FromString(KraterLayerNames[Power.MaxLayer]) },
			{ LOCTEXT("MoleReaches", "Menzil"), FText::Format(LOCTEXT("Metres", "{0} m"), Decimal(Power.Reach)) },
			{ LOCTEXT("MoleHolds", "Taşır"), FText::Format(LOCTEXT("Kilos", "{0} kg"), Amount(Power.Cap)) },
			{ LOCTEXT("MoleDigs", "Kazma"), FText::Format(LOCTEXT("SlowSpeed", "{0} m/dk"), Decimal(Power.Dig * 60)) } };
	}
	case EKraterUpgrade::Tank:
	{
		const auto Lasts = [&](float Depth) { return FText::Format(LOCTEXT("Minutes", "{0} dk"), Decimal(Gives / FKraterFuel::Rate(Depth, false, Tune) / 60)); };
		return { { LOCTEXT("TankNear", "10 m'de"), Lasts(10) }, { LOCTEXT("TankDeep", "40 m'de"), Lasts(40) } };
	}
	case EKraterUpgrade::Scanner:
	{
		const FKraterScanPower Power = FKraterScanPower::At(Level, Tune);
		return {
			{ LOCTEXT("ScannerSees", "Menzil"), FText::Format(LOCTEXT("Metres", "{0} m"), Decimal(Power.Range)) },
			{ LOCTEXT("ScannerWaits", "Bekleme"), FText::Format(LOCTEXT("Seconds", "{0} sn"), Decimal(Power.Wait)) } };
	}
	case EKraterUpgrade::Pump:
	case EKraterUpgrade::Charger:
	{
		FKraterUpgrades Then = Crew() ? Crew()->Upgrades : FKraterUpgrades();
		Then.Level[Kind] = Level;
		const bool bFuel = Kind == EKraterUpgrade::Pump;
		const FKraterStationPower Power = FKraterStationPower::At(bFuel ? EKraterStation::Fuel : EKraterStation::Charge, Then, Tune);
		const FText Takes = FText::Format(LOCTEXT("Seconds", "{0} sn"), Decimal(Power.Cap / Power.Rate));
		if (bFuel)
		{
			return { { LOCTEXT("PumpTakes", "Dolum"), Takes } };
		}
		return { { LOCTEXT("ChargerLasts", "Pil"), FText::Format(LOCTEXT("Minutes", "{0} dk"), Decimal(Power.Cap / 60)) }, { LOCTEXT("ChargerTakes", "Şarj"), Takes } };
	}
	case EKraterUpgrade::Gate: return {
		{ LOCTEXT("GateTakes", "Dolum"), FText::Format(LOCTEXT("Seconds", "{0} sn"), Decimal(FKraterGateWork::GetSeconds(Level, Tune))) },
		{ LOCTEXT("GateStores", "Saklar"), FText::Format(LOCTEXT("Openings", "{0} açılış"), Tune.GateStore) },
		{ LOCTEXT("GateStays", "Açık kalır"), FText::Format(LOCTEXT("Seconds", "{0} sn"), Decimal(Tune.GateOpen)) } };
	case EKraterUpgrade::Nest:
	{
		const FKraterDronePower Power = FKraterDronePower::At(Level, Tune);
		return {
			{ LOCTEXT("NestHas", "Dron"), FText::AsNumber(Power.Count) },
			{ LOCTEXT("DroneHolds", "Taşır"), FText::Format(LOCTEXT("Kilos", "{0} kg"), Amount(Power.Cap)) },
			{ LOCTEXT("DroneFlies", "Hız"), FText::Format(LOCTEXT("Speed", "{0} m/sn"), Decimal(Power.Speed)) } };
	}
	case EKraterUpgrade::Catcher:
	{
		const FKraterCatcherPower Power = FKraterCatcherPower::At(Level, Tune);
		return {
			{ LOCTEXT("CatcherTakes", "Taş"), FText::Format(LOCTEXT("EverySeconds", "{0} sn'de bir"), FText::AsNumber(FMath::RoundToInt32(Power.Time))) },
			{ LOCTEXT("CatcherGives", "Değeri"), Amount(Power.Value) },
			{ LOCTEXT("CatcherHolds", "Hazne"), FText::Format(LOCTEXT("Kilos", "{0} kg"), Amount(Power.Cap)) } };
	}
	case EKraterUpgrade::Laser:
	{
		const FKraterLaserPower Power = FKraterLaserPower::At(Level, Tune);
		return {
			{ LOCTEXT("LaserCuts", "Kazma"), FText::Format(LOCTEXT("Flow", "{0} kg/sn"), Decimal(Power.Rate)) },
			{ LOCTEXT("LaserBreaks", "Kırar"), FText::FromString(KraterLayerNames[Power.MaxLayer]) } };
	}
	case EKraterUpgrade::Belt: return { { LOCTEXT("BeltTakes", "Taşır"), FText::Format(LOCTEXT("Flow", "{0} kg/sn"), Amount(Gives)) } };
	default: return { { LOCTEXT("FurnacePays", "Satış"), FText::Format(LOCTEXT("Times", "×{0}"), Decimal(Gives)) } };
	}
}

FReply SKraterShop::OnFocusReceived(const FGeometry& Geometry, const FFocusEvent& Event)
{
	return FReply::Handled().SetUserFocus(Things[Chosen].Button.ToSharedRef(), Event.GetCause());
}

FName SKraterShop::GetPicture(int32 Figure, int32 Tool)
{
	switch (Figure)
	{
	case EKraterFigure::Bag: return TEXT("ShopBag");
	case EKraterFigure::Jet: return TEXT("ShopJet");
	case EKraterFigure::Tank: return TEXT("ShopTank");
	case EKraterFigure::Scanner: return TEXT("ShopScanner");
	case EKraterFigure::Furnace: return TEXT("ShopFurnace");
	case EKraterFigure::Pump: return TEXT("ShopPump");
	case EKraterFigure::Charger: return TEXT("ShopCharger");
	default: return *SKraterGauges::GetHeld(Figure, Tool).ToString().Replace(TEXT("Held"), TEXT("Shop"));
	}
}

#undef LOCTEXT_NAMESPACE
