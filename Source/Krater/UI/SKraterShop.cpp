#include "SKraterShop.h"
#include "KraterDigger.h"
#include "KraterField.h"
#include "KraterGameState.h"
#include "KraterHoistWork.h"
#include "KraterBoreWork.h"
#include "KraterMoleWork.h"
#include "KraterShakerWork.h"
#include "KraterTablet.h"
#include "KraterText.h"
#include "KraterTool.h"
#include "SKraterFigure.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "KraterShop"

namespace
{
	FLinearColor Colour(const TCHAR* Hex) { return FLinearColor::FromSRGBColor(FColor::FromHex(Hex)); }
	const FSlateBrush* White() { return FCoreStyle::Get().GetBrush("WhiteBrush"); }
	FSlateFontInfo Letters(int32 Size, bool bBold) { return FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size); }
	FText Amount(double Number) { return FText::FromString(KraterText::Amount(Number)); }
	FText Decimal(double Number) { return FText::FromString(KraterText::Decimal(Number)); }

	/** How far something that changed at this time has faded in. It starts empty for a few frames, in which the anti-aliasing forgets the old letters: or they shine through the new ones. */
	FLinearColor FadeIn(double Since) { return FLinearColor(1, 1, 1, FMath::Clamp(float(FSlateApplication::Get().GetCurrentTime() - Since - 0.04) / 0.12f, 0.f, 1.f)); }

	// The open page and its line in the list are one sheet: they share this colour
	const TCHAR* const Dark = TEXT("1b1218"), * const Sheet = TEXT("33232c"), * const Raised = TEXT("463039"), * const Held = TEXT("6a4443");
	const TCHAR* const Bright = TEXT("fff1dc"), * const Dim = TEXT("cdb7a4"), * const Orange = TEXT("ff8a2b"), * const Off = TEXT("5a4148");
}

void SKraterShop::Construct(const FArguments& Args, AKraterDigger* InDigger, EKraterShop Shop)
{
	Digger = InDigger;
	const bool bMachines = Shop == EKraterShop::Machines;
	if (bMachines)
	{
		Things.Add(Machine(EKraterMachine::Hoist, EKraterUpgrade::Hoist, LOCTEXT("Hoist", "Kovalı vinç"), LOCTEXT("HoistDoes", "Yanında kazarken çantanı boşaltır, yükü yukarı çeker."), EKraterFigure::Hoist));
		Things.Add(Machine(EKraterMachine::Belt, EKraterUpgrade::Belt, LOCTEXT("Belt", "Bant"), LOCTEXT("BeltDoes", "Vinçlerin ve köstebeklerin yükünü fırına taşır. Bandın üstüne kurulan makineye yeni bant gerekmez."), EKraterFigure::Belt));
		FOffer& More = Things.Last().Offers[0];
		More.Price = [this, Price = More.Price] { return Crew() && Crew()->HasUseForBelt() ? Price() : TOptional<double>(); };
		More.NoPrice = [this, Full = More.NoPrice, Have = More.Have, Top = More.Top] { return Have() >= Top ? Full() : Crew() && Crew()->Stock.Owned[EKraterMachine::Hoist] + Crew()->Stock.Owned[EKraterMachine::Mole] > 0 ? LOCTEXT("NoNeed", "gerekmez") : LOCTEXT("HoistFirst", "önce vinç al"); };
		Things.Add(Machine(EKraterMachine::Shaker, EKraterUpgrade::Shaker, LOCTEXT("Shaker", "Sarsıcı"), LOCTEXT("ShakerDoes", "Ağırlığını düşürüp çevresindeki kayayı çatlatır. Gevşek zemin çok daha hızlı, bir kat daha sert kazılır."), EKraterFigure::Shaker));
		Things.Add(Machine(EKraterMachine::Bore, EKraterUpgrade::Bore, LOCTEXT("Bore", "Otomatik matkap"), LOCTEXT("BoreDoes", "Kendi başına kuyu açar. Vincin kovası tepesine iner, sarsıcı tepesinde durur: ikisinin de altına kurulur."), EKraterFigure::Bore));
		Things.Add(Machine(EKraterMachine::Mole, EKraterUpgrade::Mole, LOCTEXT("Mole", "Köstebek"), LOCTEXT("MoleDoes", "Gösterdiğin yere tünel kazar, oradaki kristalleri toplar, dolunca istasyonuna döner. Tünelinden sen de inebilirsin."), EKraterFigure::Mole));
	}
	else
	{
		Things.Add(Upgrade(EKraterUpgrade::Tool, LOCTEXT("Tool", "Kazma aleti"), LOCTEXT("ToolDoes", "Daha sert katmanları kırar, daha geniş kazar."), [this]
		{
			const int32 Level = Crew() ? Crew()->Upgrades.Level[EKraterUpgrade::Tool] : 1;
			return int32(UKraterTool::IsShovel(Level) ? EKraterFigure::Shovel : Level < UKraterTool::FirstBeam ? EKraterFigure::Drill : EKraterFigure::Cutter);
		}));
		Things.Add(Upgrade(EKraterUpgrade::Bag, LOCTEXT("Bag", "Çanta"), LOCTEXT("BagDoes", "Yukarı çıkmadan daha çok toprak ve kristal taşırsın."), [] { return int32(EKraterFigure::Bag); }));
		Things.Add(Upgrade(EKraterUpgrade::Jet, LOCTEXT("Jet", "Jetpack"), LOCTEXT("JetDoes", "Çukurdan daha hızlı çıkarsın."), [] { return int32(EKraterFigure::Jet); }));
		Things.Add(Upgrade(EKraterUpgrade::Furnace, LOCTEXT("Furnace", "Fırın"), LOCTEXT("FurnaceDoes", "İçine attığın her yük daha pahalıya satılır."), [] { return int32(EKraterFigure::Furnace); }));
	}
	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	TSharedRef<SWidgetSwitcher> Pages = SNew(SWidgetSwitcher).WidgetIndex_Lambda([this] { return Chosen; });
	for (int32 N = 0; N < Things.Num(); N++)
	{
		List->AddSlot().AutoHeight().Padding(0, 0, 0, 6)[MakeButton(N)];
		Pages->AddSlot()[MakePage(Things[N])];
	}
	ChildSlot
	[
		SNew(SDPIScaler)
		.DPIScale(AKraterTablet::Wide / 1280.f)
		[
			SNew(SBorder)
			.BorderImage(White())
			.BorderBackgroundColor(Colour(Dark))
			.Padding(FMargin(0))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(36, 18, 36, 18)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
					[
						SNew(STextBlock).Text(bMachines ? LOCTEXT("Seller", "Makine satıcısı") : LOCTEXT("Bench", "Tezgâh")).Font(Letters(30, true)).ColorAndOpacity(Colour(Bright))
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text_Lambda([this] { return FText::Format(LOCTEXT("Money", "{0} para"), Amount(Crew() ? Crew()->Money : 0)); })
						.Font(Letters(28, true))
						.ColorAndOpacity_Lambda([this] { return FSlateColor(Colour(TEXT("ffb43d")) * FadeIn(BoughtAt)); })
					]
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SBox).HeightOverride(6)[SNew(SImage).Image(White()).ColorAndOpacity(Colour(Orange))]
				]
				+ SVerticalBox::Slot().FillHeight(1)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(SBox).WidthOverride(344)[List]
					]
					+ SHorizontalBox::Slot().FillWidth(1)
					[
						SNew(SBorder).BorderImage(White()).BorderBackgroundColor(Colour(Sheet)).ColorAndOpacity_Lambda([this] { return FadeIn(ChosenAt); }).Padding(FMargin(36, 32, 36, 0))[Pages]
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(36, 12, 36, 16)
				[
					SNew(STextBlock).Text(LOCTEXT("Keys", "Tık ya da yön tuşları: seç    ·    Tık ya da Enter: satın al    ·    E: kapat")).Font(Letters(16, false)).ColorAndOpacity(Colour(Dim))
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
		Offer.Facts.Add({ Names[N].Key, [Have = Offer.Have, Kind, N] { return Describe(Kind, Have())[N].Value; }, [Have = Offer.Have, Kind, N, Top = Offer.Top]
		{
			const FText Now = Describe(Kind, Have())[N].Value, Then = Have() < Top ? Describe(Kind, Have() + 1)[N].Value : Now;
			return Then.EqualTo(Now) ? FText::GetEmpty() : Then;
		} });
	}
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
	Thing.State = [IsOpen, Have = More.Have, Level = Thing.Offers[1].Have] { return IsOpen() ? FText::Format(LOCTEXT("Owned", "{0} adet, seviye {1}"), Have(), Level()) : LOCTEXT("Locked", "kilitli"); };
	return Thing;
}

TSharedRef<SWidget> SKraterShop::MakeButton(int32 Index)
{
	const FThing& Thing = Things[Index];
	TSharedRef<SButton> Button = SNew(SButton)
		.ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"))
		.ContentPadding(FMargin(0))
		.OnClicked_Lambda([this, Index]
		{
			Choose(Index);
			return FReply::Handled().SetUserFocus(FindCard(0).ToSharedRef(), EFocusCause::Navigation);
		});
	Things[Index].Button = Button;
	const TWeakPtr<SButton> Self = Button;
	Button->SetContent(
		SNew(SBorder)
		.BorderImage(White())
		.BorderBackgroundColor_Lambda([this, Self, Index]
		{
			const TSharedPtr<SButton> On = Self.Pin();
			return FSlateColor(Colour(On && (On->HasKeyboardFocus() || On->IsHovered()) ? Held : Chosen == Index ? Sheet : Dark));
		})
		.Padding(FMargin(0))
		[
			SNew(SBox).HeightOverride(102)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SBox).WidthOverride(8)
					[
						SNew(SImage).Image(White()).ColorAndOpacity_Lambda([this, Index] // lit while something in there can be paid for
						{
							return FSlateColor(Colour(Things[Index].Offers.ContainsByPredicate([this](const FOffer& Offer) { return Offer.OnSale() && CanPay(Offer.Price()); }) ? Orange : Off));
						})
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(16, 0, 16, 0)
				[
					SNew(SBox).WidthOverride(72).HeightOverride(72)[SNew(SKraterFigure).Figure_Lambda(CopyTemp(Thing.Figure)).Thick(1.5f)]
				]
				+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)
					[
						SNew(STextBlock).Text(Thing.Name).Font(Letters(21, true)).ColorAndOpacity(Colour(Bright))
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Text_Lambda(CopyTemp(Thing.State)).Font(Letters(15, false)).ColorAndOpacity_Lambda([this, Index] { return FSlateColor(Colour(Dim) * (Chosen == Index ? FadeIn(BoughtAt) : FLinearColor::White)); })
					]
				]
			]
		]);
	return Button;
}

TSharedRef<SWidget> SKraterShop::MakePage(FThing& Thing)
{
	TSharedRef<SVerticalBox> Cards = SNew(SVerticalBox);
	for (const FOffer& Offer : Thing.Offers)
	{
		const TSharedRef<SWidget> Card = MakeCard(Offer);
		Thing.Cards.Add(Card);
		Cards->AddSlot().AutoHeight().Padding(0, 0, 0, 16)[Card];
	}
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 26)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBorder).BorderImage(White()).BorderBackgroundColor(Colour(TEXT("18303a"))).Padding(FMargin(14))
				[
					SNew(SBox).WidthOverride(286).HeightOverride(232)[SNew(SKraterFigure).Figure_Lambda(CopyTemp(Thing.Figure)).Thick(2.5f)]
				]
			]
			+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(32, 0, 0, 0)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)
				[
					SNew(STextBlock).Text(Thing.Name).Font(Letters(34, true)).ColorAndOpacity(Colour(Bright))
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock).Text(Thing.Does).Font(Letters(18, false)).ColorAndOpacity(Colour(Dim)).AutoWrapText(true)
				]
			]
		]
		+ SVerticalBox::Slot().AutoHeight()[Cards];
}

TSharedRef<SWidget> SKraterShop::MakeCard(const FOffer& Offer)
{
	TSharedRef<SHorizontalBox> Pips = SNew(SHorizontalBox);
	for (int32 N = 1; N <= Offer.Top; N++)
	{
		Pips->AddSlot().AutoWidth().Padding(0, 0, 4, 0)
		[
			SNew(SBox).WidthOverride(10).HeightOverride(9)
			[
				SNew(SImage).Image(White()).ColorAndOpacity_Lambda([Have = Offer.Have, N] { return FSlateColor(Colour(N <= Have() ? Orange : Off)); })
			]
		];
	}
	TSharedRef<SVerticalBox> Facts = SNew(SVerticalBox);
	for (const FFact& Fact : Offer.Facts)
	{
		Facts->AddSlot().AutoHeight()
		[
			SNew(SHorizontalBox)
			.Visibility_Lambda([Now = Fact.Now] { return Now().IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 3, 0, 3)
			[
				SNew(SBox).WidthOverride(92)[SNew(STextBlock).Text(Fact.Name).Font(Letters(16, false)).ColorAndOpacity(Colour(Dim))]
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 3, 0, 3)
			[
				SNew(STextBlock).Text_Lambda(CopyTemp(Fact.Now)).Font(Letters(16, true)).ColorAndOpacity(Colour(Bright))
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 3, 0, 3)
			[
				SNew(STextBlock).Text_Lambda([Next = Fact.Next] { return Next().IsEmpty() ? FText::GetEmpty() : FText::Format(LOCTEXT("Then", " › {0}"), Next()); }).Font(Letters(16, true)).ColorAndOpacity(Colour(TEXT("ffb43d")))
			]
		];
	}

	const TSharedRef<double> Bought = MakeShared<double>(-1); // when it was last bought, in Slate's seconds
	TSharedRef<SButton> Button = SNew(SButton)
		.ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"))
		.ContentPadding(FMargin(0))
		.Visibility_Lambda([OnSale = Offer.OnSale] { return OnSale() ? EVisibility::Visible : EVisibility::Collapsed; })
		.OnClicked_Lambda([this, Buy = Offer.Buy, Bought]
		{
			if (Digger.IsValid() && Buy())
			{
				*Bought = BoughtAt = FSlateApplication::Get().GetCurrentTime();
			}
			return FReply::Handled();
		});
	const TWeakPtr<SButton> Self = Button;
	Button->SetContent(
		SNew(SBorder)
		.BorderImage(White())
		.BorderBackgroundColor_Lambda([Self, Bought]
		{
			const TSharedPtr<SButton> On = Self.Pin();
			const FLinearColor Plain = Colour(On && (On->HasKeyboardFocus() || On->IsHovered()) ? Held : Raised);
			const float Glow = FMath::Clamp(1 - float(FSlateApplication::Get().GetCurrentTime() - *Bought) / 0.8f, 0.f, 1.f); // as long as the wrench is heard
			return FSlateColor(FMath::Lerp(Plain, Colour(Orange), Glow * 0.7f));
		})
		.ColorAndOpacity_Lambda([Bought] { return FadeIn(*Bought); })
		.Padding(FMargin(26, 0, 26, 0))
		[
			SNew(SBox).HeightOverride(142)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(SBox).WidthOverride(176)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12)
						[
							SNew(STextBlock).Text_Lambda(CopyTemp(Offer.Name)).Font(Letters(24, true)).ColorAndOpacity(Colour(Bright))
						]
						+ SVerticalBox::Slot().AutoHeight()[Pips]
					]
				]
				+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Facts]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(16, 0, 0, 0)
				[
					SNew(SBorder)
					.BorderImage(White())
					.BorderBackgroundColor_Lambda([this, Price = Offer.Price] { return FSlateColor(Colour(CanPay(Price()) ? Orange : Off)); })
					.Padding(FMargin(0))
					[
						SNew(SBox).WidthOverride(186).HeightOverride(66).HAlign(HAlign_Center).VAlign(VAlign_Center)
						[
							SNew(STextBlock)
							.Text_Lambda([Price = Offer.Price, NoPrice = Offer.NoPrice]
							{
								const TOptional<double> Cost = Price();
								return Cost ? FText::Format(LOCTEXT("Price", "{0} para"), Amount(*Cost)) : NoPrice();
							})
							.Font(Letters(20, true))
							.ColorAndOpacity_Lambda([this, Price = Offer.Price] { return FSlateColor(Colour(CanPay(Price()) ? Dark : Dim)); })
						]
					]
				]
			]
		]);
	return Button;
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

const AKraterGameState* SKraterShop::Crew() const
{
	return Digger.IsValid() ? Digger->GetWorld()->GetGameState<AKraterGameState>() : nullptr;
}

bool SKraterShop::CanPay(const TOptional<double>& Price) const
{
	return Crew() && Price && Crew()->Money >= *Price;
}

TArray<TPair<FText, FText>> SKraterShop::Describe(int32 Kind, int32 Level)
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
	{
		const FKraterHoistPower Power = FKraterHoistPower::At(Level, Tune);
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
	case EKraterUpgrade::Belt: return { { LOCTEXT("BeltTakes", "Taşır"), FText::Format(LOCTEXT("Flow", "{0} kg/sn"), Amount(Gives)) } };
	default: return { { LOCTEXT("FurnacePays", "Satış"), FText::Format(LOCTEXT("Times", "×{0}"), Decimal(Gives)) } };
	}
}

void SKraterShop::Open()
{
	bClosing = false;
	CameAt = Digger.IsValid() ? Digger->GetWorld()->GetTimeSeconds() : 0;
}

FReply SKraterShop::OnFocusReceived(const FGeometry& Geometry, const FFocusEvent& Event)
{
	return FReply::Handled().SetUserFocus(Things[Chosen].Button.ToSharedRef(), Event.GetCause());
}

FReply SKraterShop::OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	const bool bCloses = Event.GetKey() == EKeys::E || Event.GetKey() == EKeys::Escape || Event.GetKey() == EKeys::Gamepad_FaceButton_Right;
	bClosing |= bCloses && !Event.IsRepeat();
	return bCloses ? FReply::Handled() : SCompoundWidget::OnKeyDown(Geometry, Event);
}

FReply SKraterShop::OnKeyUp(const FGeometry& Geometry, const FKeyEvent& Event)
{
	// E that comes up here without having gone down here is the press that opened the shop
	const bool bPeeked = Event.GetKey() == EKeys::E && Digger.IsValid() && Digger->GetWorld()->GetTimeSeconds() - CameAt >= GetDefault<UKraterTuning>()->PeekTime;
	if ((bClosing || bPeeked) && Digger.IsValid())
	{
		Digger->LeaveShop();
		return FReply::Handled();
	}
	return SCompoundWidget::OnKeyUp(Geometry, Event);
}

#undef LOCTEXT_NAMESPACE
