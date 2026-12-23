#include "SKraterShop.h"
#include "KraterDigger.h"
#include "KraterField.h"
#include "KraterGameState.h"
#include "KraterHoistWork.h"
#include "KraterText.h"
#include "Engine/World.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "KraterShop"

namespace
{
	FLinearColor Colour(const TCHAR* Hex) { return FLinearColor::FromSRGBColor(FColor::FromHex(Hex)); }
	const FSlateBrush* White() { return FCoreStyle::Get().GetBrush("WhiteBrush"); }
	FSlateFontInfo Letters(int32 Size, bool bBold) { return FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size); }
}

void SKraterShop::Construct(const FArguments& Args, AKraterDigger* InDigger)
{
	Digger = InDigger;
	const bool bMachines = Digger->GetShop() == EKraterShop::Machines;
	TArray<FRow> OnSale;
	if (bMachines)
	{
		OnSale.Add(MachineRow(EKraterMachine::Hoist, LOCTEXT("Hoist", "Kovalı vinç"), LOCTEXT("HoistDoes", "Yanında kazarken çantanı boşaltır, yükü yukarı çeker")));
		FRow Level = UpgradeRow(EKraterUpgrade::Hoist, LOCTEXT("HoistLevel", "Vinç seviyesi"));
		Level.OnSale = [this] { return Crew() && Crew()->Stock.bOpen[EKraterMachine::Hoist]; };
		OnSale.Add(Level);
	}
	else
	{
		OnSale.Add(UpgradeRow(EKraterUpgrade::Tool, LOCTEXT("Tool", "Kazma aleti")));
		OnSale.Add(UpgradeRow(EKraterUpgrade::Bag, LOCTEXT("Bag", "Çanta")));
		OnSale.Add(UpgradeRow(EKraterUpgrade::Jet, LOCTEXT("Jet", "Jetpack")));
		OnSale.Add(UpgradeRow(EKraterUpgrade::Furnace, LOCTEXT("Furnace", "Fırın")));
	}
	TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
	for (const FRow& Row : OnSale)
	{
		Rows->AddSlot().AutoHeight()[MakeRow(Row)];
	}
	ChildSlot
	[
		SNew(SBorder) // dims the view behind
		.BorderImage(White())
		.BorderBackgroundColor(FLinearColor(0, 0, 0, 0.45f))
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBox)
			.WidthOverride(1240)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SBox).HeightOverride(7)[SNew(SImage).Image(White()).ColorAndOpacity(Colour(TEXT("ff8a2b")))]
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SBorder)
					.BorderImage(White())
					.BorderBackgroundColor(Colour(TEXT("251820")).CopyWithNewOpacity(0.97f))
					.Padding(FMargin(36, 26, 36, 24))
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 20)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
							[
								SNew(STextBlock).Text(bMachines ? LOCTEXT("Seller", "Makine satıcısı") : LOCTEXT("Bench", "Tezgâh")).Font(Letters(28, true)).ColorAndOpacity(Colour(TEXT("fff1dc")))
							]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
							[
								SNew(STextBlock)
								.Text_Lambda([this] { return FText::Format(LOCTEXT("Money", "{0} para"), FText::FromString(KraterText::Amount(Crew() ? Crew()->Money : 0))); })
								.Font(Letters(24, true))
								.ColorAndOpacity(Colour(TEXT("ffb43d")))
							]
						]
						+ SVerticalBox::Slot().AutoHeight()[Rows]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)
						[
							SNew(STextBlock).Text(LOCTEXT("Keys", "Yukarı, aşağı ve Enter ya da tık: satın al    ·    E: kapat")).Font(Letters(14, false)).ColorAndOpacity(Colour(TEXT("cdb7a4")))
						]
					]
				]
			]
		]
	];
}

SKraterShop::FRow SKraterShop::UpgradeRow(int32 Kind, const FText& Name) const
{
	FRow Row;
	Row.Name = Name;
	Row.Top = FKraterUpgrades::Top(Kind, *GetDefault<UKraterTuning>());
	Row.Have = [this, Kind] { return Crew() ? Crew()->Upgrades.Level[Kind] : 1; };
	Row.Now = [Have = Row.Have, Kind] { return Describe(Kind, Have()); };
	Row.Next = [Have = Row.Have, Kind, Top = Row.Top] { return Have() < Top ? FText::Format(LOCTEXT("Next", "sonraki: {0}"), Describe(Kind, Have() + 1)) : FText::GetEmpty(); };
	Row.Price = [Have = Row.Have, Kind] { return FKraterUpgrades::Price(Kind, Have(), *GetDefault<UKraterTuning>()); };
	Row.Buy = [this, Kind] { Digger->Buy(Kind); };
	return Row;
}

SKraterShop::FRow SKraterShop::MachineRow(int32 Machine, const FText& Name, const FText& Does) const
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FRow Row;
	Row.Name = Name;
	Row.Top = Tune.MachinePrice.IsValidIndex(Machine) ? Tune.MachinePrice[Machine].Top : 1;
	Row.Have = [this, Machine] { return Crew() ? Crew()->Stock.Owned[Machine] : 0; };
	Row.Now = [Does] { return Does; };
	Row.Next = [this, Machine, Top = Row.Top]
	{
		if (!Crew())
		{
			return FText::GetEmpty();
		}
		const FKraterStock& Stock = Crew()->Stock;
		if (!Stock.bOpen[Machine])
		{
			return FText::Format(LOCTEXT("Locked", "kilitli: önce kilidini aç, sonra tanesi {0} para"), FText::FromString(KraterText::Amount(FKraterStock::BuildPrice(Machine, 0, *GetDefault<UKraterTuning>()).Get(0))));
		}
		return FText::Format(LOCTEXT("Stock", "bir tane daha al  ·  kurulu {0}, elinde {1}, en çok {2}"), Stock.Owned[Machine] - Stock.Held[Machine], Stock.Held[Machine], Top);
	};
	Row.Price = [this, Machine] { return Crew() ? Crew()->Stock.Price(Machine, *GetDefault<UKraterTuning>()) : TOptional<double>(); };
	Row.Buy = [this, Machine] { Digger->BuyMachine(Machine); };
	return Row;
}

TSharedRef<SWidget> SKraterShop::MakeRow(const FRow& Row)
{
	TSharedRef<SHorizontalBox> Pips = SNew(SHorizontalBox);
	for (int32 N = 1; N <= Row.Top; N++)
	{
		Pips->AddSlot().AutoWidth().Padding(0, 0, 4, 0)
		[
			SNew(SBox).WidthOverride(14).HeightOverride(7)
			[
				SNew(SImage).Image(White()).ColorAndOpacity_Lambda([Have = Row.Have, N] { return FSlateColor(Colour(N <= Have() ? TEXT("ff8a2b") : TEXT("5a4148"))); })
			]
		];
	}

	TSharedRef<SButton> Button = SNew(SButton)
		.ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"))
		.ContentPadding(FMargin(0, 0, 0, 12))
		.Visibility_Lambda([OnSale = Row.OnSale] { return OnSale() ? EVisibility::Visible : EVisibility::Collapsed; })
		.OnClicked_Lambda([this, Buy = Row.Buy]
		{
			if (Digger.IsValid())
			{
				Buy();
			}
			return FReply::Handled();
		});
	const TWeakPtr<SButton> Self = Button;
	Button->SetContent(
		SNew(SBorder)
		.BorderImage(White())
		.BorderBackgroundColor_Lambda([Self] { const TSharedPtr<SButton> On = Self.Pin(); return FSlateColor(Colour(On && (On->HasKeyboardFocus() || On->IsHovered()) ? TEXT("6a4443") : TEXT("3a2730"))); })
		.Padding(FMargin(0))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).WidthOverride(7)
				[
					SNew(SImage).Image(White()).ColorAndOpacity_Lambda([this, Price = Row.Price] { return FSlateColor(Colour(CanPay(Price()) ? TEXT("ff8a2b") : TEXT("5a4148"))); })
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(22, 18, 20, 18)
			[
				SNew(SBox).WidthOverride(250)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
					[
						SNew(STextBlock).Text(Row.Name).Font(Letters(19, true)).ColorAndOpacity(Colour(TEXT("fff1dc")))
					]
					+ SVerticalBox::Slot().AutoHeight()[Pips]
				]
			]
			+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 5)
				[
					SNew(STextBlock).Text_Lambda([Now = Row.Now] { return Now(); }).Font(Letters(16, false)).ColorAndOpacity(Colour(TEXT("cdb7a4")))
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock)
					.Text_Lambda([Next = Row.Next] { return Next(); })
					.Font(Letters(16, true))
					.ColorAndOpacity(Colour(TEXT("fff1dc")))
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(20, 0, 26, 0)
			[
				SNew(STextBlock)
				.Text_Lambda([Price = Row.Price]
				{
					const TOptional<double> Cost = Price();
					return Cost ? FText::Format(LOCTEXT("Price", "{0} para"), FText::FromString(KraterText::Amount(*Cost))) : LOCTEXT("Top", "en üst");
				})
				.Font(Letters(20, true))
				.ColorAndOpacity_Lambda([this, Price = Row.Price] { return FSlateColor(Colour(CanPay(Price()) ? TEXT("ffb43d") : TEXT("a08a80"))); })
			]
		]);
	if (!First)
	{
		First = Button;
	}
	return Button;
}

const AKraterGameState* SKraterShop::Crew() const
{
	return Digger.IsValid() ? Digger->GetWorld()->GetGameState<AKraterGameState>() : nullptr;
}

bool SKraterShop::CanPay(const TOptional<double>& Price) const
{
	return Crew() && Price && Crew()->Money >= *Price;
}

FText SKraterShop::Describe(int32 Kind, int32 Level)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const double Gives = FKraterUpgrades::Give(Kind, Level, Tune);
	const auto Number = [](const FString& Text) { return FText::FromString(Text); };
	switch (Kind)
	{
	case EKraterUpgrade::Tool: return FText::Format(LOCTEXT("ToolGives", "{0}: {1} kırar, {2} m çukur açar"), Number(KraterToolNames[Level - 1]), Number(FString(KraterLayerNames[FKraterUpgrades::Breaks(Level, Tune)]).ToLower()), Number(KraterText::Decimal(Gives * 2)));
	case EKraterUpgrade::Bag: return FText::Format(LOCTEXT("BagGives", "{0} kg taşır"), Number(KraterText::Amount(Gives)));
	case EKraterUpgrade::Jet: return FText::Format(LOCTEXT("JetGives", "saniyede {0} m yükselir"), Number(KraterText::Decimal(Gives)));
	case EKraterUpgrade::Hoist:
	{
		const FKraterHoistPower Power = FKraterHoistPower::At(Level, Tune);
		return FText::Format(LOCTEXT("HoistGives", "{0} kg kova, {1} m menzil, saniyede {2} m"), Number(KraterText::Amount(Power.Cap)), Number(KraterText::Decimal(Power.Catch)), Number(KraterText::Decimal(Power.Speed)));
	}
	default: return FText::Format(LOCTEXT("FurnaceGives", "satış fiyatı ×{0}"), Number(KraterText::Decimal(Gives)));
	}
}

FReply SKraterShop::OnFocusReceived(const FGeometry& Geometry, const FFocusEvent& Event)
{
	return FReply::Handled().SetUserFocus(First.ToSharedRef(), Event.GetCause());
}

FReply SKraterShop::OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	const bool bCloses = Event.GetKey() == EKeys::E || Event.GetKey() == EKeys::Escape || Event.GetKey() == EKeys::Gamepad_FaceButton_Right;
	bClosing |= bCloses && !Event.IsRepeat();
	return bCloses ? FReply::Handled() : SCompoundWidget::OnKeyDown(Geometry, Event);
}

FReply SKraterShop::OnKeyUp(const FGeometry& Geometry, const FKeyEvent& Event)
{
	if (bClosing && Digger.IsValid())
	{
		Digger->LeaveShop();
		return FReply::Handled();
	}
	return SCompoundWidget::OnKeyUp(Geometry, Event);
}

#undef LOCTEXT_NAMESPACE
