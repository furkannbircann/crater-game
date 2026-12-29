#include "SKraterScreen.h"
#include "KraterDigger.h"
#include "KraterGameState.h"
#include "KraterLook.h"
#include "KraterText.h"
#include "KraterTuning.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "KraterScreen"

FLinearColor SKraterScreen::Colour(const TCHAR* Hex)
{
	return FLinearColor::FromSRGBColor(FColor::FromHex(Hex));
}

const FSlateBrush* SKraterScreen::White()
{
	return FCoreStyle::Get().GetBrush("WhiteBrush");
}

FSlateFontInfo SKraterScreen::Letters(int32 Size, bool bBold)
{
	return FKraterLook::Letters(bBold ? EKraterLetters::Bold : EKraterLetters::Regular, Size * 1.22f); // the screens count in points, 1.33 of these units, and were laid out for narrower letters
}

FSlateColor SKraterScreen::Cream(float Alpha)
{
	return FKraterLook::Ink(FKraterLook::Cream).CopyWithNewOpacity(Alpha);
}

FSlateColor SKraterScreen::Engraved()
{
	return FKraterLook::Ink(FKraterLook::Dark) * FLinearColor(0.4f, 0.4f, 0.4f);
}

TSharedRef<SWidget> SKraterScreen::Fitted(const TSharedRef<SWidget>& Of)
{
	return SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly).HAlign(HAlign_Left)[Of];
}

FText SKraterScreen::Amount(double Number)
{
	return FText::FromString(KraterText::Amount(Number));
}

FLinearColor SKraterScreen::FadeIn(double Since)
{
	return FLinearColor(1, 1, 1, FMath::Clamp(float(FSlateApplication::Get().GetCurrentTime() - Since - 0.04) / 0.12f, 0.f, 1.f));
}

FSlateColor SKraterScreen::Lit(const TWeakPtr<SWidget>& Button, double UsedAt)
{
	const TSharedPtr<SWidget> On = Button.Pin();
	const FLinearColor Plain = Colour(On && (On->HasKeyboardFocus() || On->IsHovered()) ? Held : Raised);
	const float Glow = FMath::Clamp(1 - float(FSlateApplication::Get().GetCurrentTime() - UsedAt) / 0.8f, 0.f, 1.f); // as long as the wrench is heard
	return FMath::Lerp(Plain, Colour(Orange), Glow * 0.7f);
}

TSharedRef<SWidget> SKraterScreen::Frame(const FText& Name, const TSharedRef<SWidget>& Body, const FText& Keys) const
{
	const auto IsTold = [this] { return Digger.IsValid() && !Digger->GetNotice().IsEmpty(); };
	return SNew(SBorder)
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
					SNew(STextBlock).Text(Name).Font(Letters(30, true)).ColorAndOpacity(Colour(Bright))
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text_Lambda([this] { return FText::Format(LOCTEXT("Money", "{0} para"), Amount(Crew() ? Crew()->Purse() : 0)); })
					.Font(Letters(28, true))
					.ColorAndOpacity_Lambda([this] { return FSlateColor(Colour(Gold) * FadeIn(PaidAt)); })
				]
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SBox).HeightOverride(6)[SNew(SImage).Image(White()).ColorAndOpacity(Colour(Orange))]
			]
			+ SVerticalBox::Slot().FillHeight(1)[Body]
			+ SVerticalBox::Slot().AutoHeight().Padding(36, 12, 36, 16)
			[
				SNew(STextBlock)
				.Text_Lambda([this, IsTold, Keys] { return IsTold() ? FText::FromString(Digger->GetNotice()) : Keys; })
				.Font(Letters(16, false))
				.ColorAndOpacity_Lambda([IsTold] { return FSlateColor(Colour(IsTold() ? Gold : Dim)); })
			]
		];
}

const AKraterGameState* SKraterScreen::Crew() const
{
	return Digger.IsValid() ? Digger->GetWorld()->GetGameState<AKraterGameState>() : nullptr;
}

void SKraterScreen::Open()
{
	bClosing = false;
	CameAt = Digger.IsValid() ? Digger->GetWorld()->GetTimeSeconds() : 0;
}

FReply SKraterScreen::OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	const bool bCloses = Event.GetKey() == EKeys::E || Event.GetKey() == EKeys::Escape || Event.GetKey() == EKeys::Gamepad_FaceButton_Right;
	bClosing |= bCloses && !Event.IsRepeat();
	return bCloses ? FReply::Handled() : SCompoundWidget::OnKeyDown(Geometry, Event);
}

FReply SKraterScreen::OnKeyUp(const FGeometry& Geometry, const FKeyEvent& Event)
{
	// E that comes up here without having gone down here is the press that opened the screen
	const bool bPeeked = Event.GetKey() == EKeys::E && Digger.IsValid() && Digger->GetWorld()->GetTimeSeconds() - CameAt >= GetDefault<UKraterTuning>()->PeekTime;
	if ((bClosing || bPeeked) && Digger.IsValid())
	{
		Digger->LeaveShop();
		return FReply::Handled();
	}
	return SCompoundWidget::OnKeyUp(Geometry, Event);
}

#undef LOCTEXT_NAMESPACE
