#include "SKraterBench.h"
#include "KraterDigger.h"
#include "KraterField.h"
#include "KraterGameState.h"
#include "KraterText.h"
#include "Engine/World.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "KraterBench"

namespace
{
	FLinearColor Colour(const TCHAR* Hex) { return FLinearColor::FromSRGBColor(FColor::FromHex(Hex)); }
	const FSlateBrush* White() { return FCoreStyle::Get().GetBrush("WhiteBrush"); }
	FSlateFontInfo Letters(int32 Size, bool bBold) { return FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size); }
}

void SKraterBench::Construct(const FArguments& Args, AKraterDigger* InDigger)
{
	Digger = InDigger;
	TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
	for (int32 Kind = 0; Kind < EKraterUpgrade::Count; Kind++)
	{
		Rows->AddSlot().AutoHeight().Padding(0, 0, 0, 12)[MakeRow(Kind)];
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
								SNew(STextBlock).Text(LOCTEXT("Title", "Tezgâh")).Font(Letters(28, true)).ColorAndOpacity(Colour(TEXT("fff1dc")))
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

TSharedRef<SWidget> SKraterBench::MakeRow(int32 Kind)
{
	const FText Names[EKraterUpgrade::Count] = { LOCTEXT("Tool", "Kazma aleti"), LOCTEXT("Bag", "Çanta"), LOCTEXT("Jet", "Jetpack"), LOCTEXT("Furnace", "Fırın") };
	const int32 Top = FKraterUpgrades::Top(Kind, *GetDefault<UKraterTuning>());

	TSharedRef<SHorizontalBox> Pips = SNew(SHorizontalBox);
	for (int32 N = 1; N <= Top; N++)
	{
		Pips->AddSlot().AutoWidth().Padding(0, 0, 4, 0)
		[
			SNew(SBox).WidthOverride(14).HeightOverride(7)
			[
				SNew(SImage).Image(White()).ColorAndOpacity_Lambda([this, Kind, N] { return FSlateColor(Colour(N <= LevelOf(Kind) ? TEXT("ff8a2b") : TEXT("5a4148"))); })
			]
		];
	}

	TSharedRef<SButton> Button = SNew(SButton)
		.ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"))
		.ContentPadding(FMargin(0))
		.OnClicked_Lambda([this, Kind]
		{
			if (Digger.IsValid())
			{
				Digger->Buy(Kind);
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
					SNew(SImage).Image(White()).ColorAndOpacity_Lambda([this, Kind] { return FSlateColor(Colour(CanBuy(Kind) ? TEXT("ff8a2b") : TEXT("5a4148"))); })
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(22, 18, 20, 18)
			[
				SNew(SBox).WidthOverride(250)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
					[
						SNew(STextBlock).Text(Names[Kind]).Font(Letters(19, true)).ColorAndOpacity(Colour(TEXT("fff1dc")))
					]
					+ SVerticalBox::Slot().AutoHeight()[Pips]
				]
			]
			+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 5)
				[
					SNew(STextBlock).Text_Lambda([this, Kind] { return Describe(Kind, LevelOf(Kind)); }).Font(Letters(16, false)).ColorAndOpacity(Colour(TEXT("cdb7a4")))
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock)
					.Text_Lambda([this, Kind, Top] { return LevelOf(Kind) < Top ? FText::Format(LOCTEXT("Next", "sonraki: {0}"), Describe(Kind, LevelOf(Kind) + 1)) : FText::GetEmpty(); })
					.Font(Letters(16, true))
					.ColorAndOpacity(Colour(TEXT("fff1dc")))
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(20, 0, 26, 0)
			[
				SNew(STextBlock)
				.Text_Lambda([this, Kind]
				{
					const TOptional<double> Price = FKraterUpgrades::Price(Kind, LevelOf(Kind), *GetDefault<UKraterTuning>());
					return Price ? FText::Format(LOCTEXT("Price", "{0} para"), FText::FromString(KraterText::Amount(*Price))) : LOCTEXT("Top", "en üst");
				})
				.Font(Letters(20, true))
				.ColorAndOpacity_Lambda([this, Kind] { return FSlateColor(Colour(CanBuy(Kind) ? TEXT("ffb43d") : TEXT("a08a80"))); })
			]
		]);
	if (!First)
	{
		First = Button;
	}
	return Button;
}

const AKraterGameState* SKraterBench::Crew() const
{
	return Digger.IsValid() ? Digger->GetWorld()->GetGameState<AKraterGameState>() : nullptr;
}

int32 SKraterBench::LevelOf(int32 Kind) const
{
	return Crew() ? Crew()->Upgrades.Level[Kind] : 1;
}

bool SKraterBench::CanBuy(int32 Kind) const
{
	return Crew() && Crew()->Upgrades.CanBuy(Kind, Crew()->Money, *GetDefault<UKraterTuning>());
}

FText SKraterBench::Describe(int32 Kind, int32 Level) const
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const double Gives = FKraterUpgrades::Give(Kind, Level, Tune);
	const auto Number = [](const FString& Text) { return FText::FromString(Text); };
	switch (Kind)
	{
	case EKraterUpgrade::Tool: return FText::Format(LOCTEXT("ToolGives", "{0}: {1} kırar, {2} m çukur açar"), Number(KraterToolNames[Level - 1]), Number(FString(KraterLayerNames[FKraterUpgrades::Breaks(Level, Tune)]).ToLower()), Number(KraterText::Decimal(Gives * 2)));
	case EKraterUpgrade::Bag: return FText::Format(LOCTEXT("BagGives", "{0} kg taşır"), Number(KraterText::Amount(Gives)));
	case EKraterUpgrade::Jet: return FText::Format(LOCTEXT("JetGives", "saniyede {0} m yükselir"), Number(KraterText::Decimal(Gives)));
	default: return FText::Format(LOCTEXT("FurnaceGives", "satış fiyatı ×{0}"), Number(KraterText::Decimal(Gives)));
	}
}

FReply SKraterBench::OnFocusReceived(const FGeometry& Geometry, const FFocusEvent& Event)
{
	return FReply::Handled().SetUserFocus(First.ToSharedRef(), Event.GetCause());
}

FReply SKraterBench::OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	const bool bCloses = Event.GetKey() == EKeys::E || Event.GetKey() == EKeys::Escape || Event.GetKey() == EKeys::Gamepad_FaceButton_Right;
	bClosing |= bCloses && !Event.IsRepeat();
	return bCloses ? FReply::Handled() : SCompoundWidget::OnKeyDown(Geometry, Event);
}

FReply SKraterBench::OnKeyUp(const FGeometry& Geometry, const FKeyEvent& Event)
{
	if (bClosing && Digger.IsValid())
	{
		Digger->LeaveBench();
		return FReply::Handled();
	}
	return SCompoundWidget::OnKeyUp(Geometry, Event);
}

#undef LOCTEXT_NAMESPACE
