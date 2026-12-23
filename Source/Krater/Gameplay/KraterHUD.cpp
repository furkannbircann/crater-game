#include "KraterHUD.h"
#include "KraterDigger.h"
#include "KraterField.h"
#include "KraterFurnace.h"
#include "KraterTuning.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Fonts/SlateFontInfo.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** Money the Turkish way: 940, 9.400, 12,3 bin, 4,5 mn. */
	FString MoneyText(double Money)
	{
		if (Money < 1e4)
		{
			const int32 Whole = FMath::FloorToInt32(Money);
			return Whole < 1000 ? FString::FromInt(Whole) : FString::Printf(TEXT("%d.%03d"), Whole / 1000, Whole % 1000);
		}
		const TCHAR* const Names[] = { TEXT("bin"), TEXT("mn"), TEXT("mr"), TEXT("tn") };
		int32 Step = 0;
		for (Money /= 1000; Money >= 1000 && Step < 3; Step++)
		{
			Money /= 1000;
		}
		return FString::Printf(TEXT("%.1f %s"), FMath::Floor(Money * 10) / 10, Names[Step]).Replace(TEXT("."), TEXT(","));
	}
}

AKraterHUD::AKraterHUD()
{
	static ConstructorHelpers::FObjectFinder<UFont> Roboto(TEXT("/Engine/EngineFonts/Roboto.Roboto"));
	Font = Roboto.Object;
}

void AKraterHUD::Write(const FString& Text, float X, float Y, int32 Size, const FLinearColor& Color, bool bCentre)
{
	const FSlateFontInfo Face(Font, Size, TEXT("Bold"));
	if (bCentre) // over the view, where the ground can be as bright as the letters
	{
		const FVector2D Room = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text, Face);
		DrawRect(FLinearColor(0.02f, 0.01f, 0.015f, 0.72f), X - Room.X / 2 - Size, Y - Size * 0.4f, Room.X + Size * 2, Room.Y + Size * 0.8f);
	}
	FCanvasTextItem Item(FVector2D(X, Y), FText::FromString(Text), Face, Color);
	Item.bCentreX = bCentre;
	Item.EnableShadow(FLinearColor(0, 0, 0, 0.7f));
	Canvas->DrawItem(Item);
}

void AKraterHUD::DrawHUD()
{
	Super::DrawHUD();
	const AKraterDigger* Digger = Cast<AKraterDigger>(GetOwningPawn());
	if (!Canvas || !Digger)
	{
		return;
	}
	const float Scale = Canvas->ClipY / 1080, X = Canvas->ClipX / 2, Y = Canvas->ClipY / 2;
	const FLinearColor Mark(1, 0.95f, 0.85f, 0.9f);
	const float Gap = 5 * Scale, Arm = 9 * Scale, Thick = FMath::Max(1.f, 2 * Scale);
	DrawRect(Mark, X - Gap - Arm, Y - Thick / 2, Arm, Thick);
	DrawRect(Mark, X + Gap, Y - Thick / 2, Arm, Thick);
	DrawRect(Mark, X - Thick / 2, Y - Gap - Arm, Thick, Arm);
	DrawRect(Mark, X - Thick / 2, Y + Gap, Thick, Arm);

	const auto Size = [Scale](float Points) { return FMath::RoundToInt(Points * Scale); };
	const FLinearColor Orange(1, 0.42f, 0.08f);
	const double Money = GetWorld()->GetGameStateChecked<AKraterGameState>()->Money;
	ShownMoney = Money - ShownMoney < 0.5 ? Money : FMath::FInterpTo(ShownMoney, Money, RenderDelta, 8.f);
	Write(MoneyText(ShownMoney) + TEXT(" para"), 40 * Scale, 32 * Scale, Size(30), Mark, false);
	Write(FString::Printf(TEXT("%.0f m  ·  %s"), Digger->GetDepth(), KraterLayerNames[Digger->GetLayer()]), 40 * Scale, 88 * Scale, Size(18), Mark, false);

	const FKraterLoad& Bag = Digger->GetBag();
	const float Cap = GetDefault<UKraterTuning>()->BagCap, Full = FMath::Clamp(Bag.Kg / Cap, 0.0, 1.0);
	const float Wide = 300 * Scale, Tall = 14 * Scale, Left = 40 * Scale, Top = Canvas->ClipY - 62 * Scale;
	Write(FString::Printf(TEXT("Çanta  %.0f / %.0f kg"), Bag.Kg, Cap), Left, Top - 36 * Scale, Size(18), Mark, false);
	DrawRect(FLinearColor(0, 0, 0, 0.55f), Left, Top, Wide, Tall);
	DrawRect(Full > 0.99f ? Orange : Mark, Left, Top, Wide * Full, Tall);

	if (Digger->GetFurnaceInReach())
	{
		Write(Bag.Kg > 0 ? FString::Printf(TEXT("E   Fırına boşalt: %s para"), *MoneyText(Bag.Value)) : FString(TEXT("Çanta boş")), X, Canvas->ClipY * 0.8f, Size(20), Mark, true);
	}
	if (!Digger->GetNotice().IsEmpty())
	{
		Write(Digger->GetNotice(), X, Y - 110 * Scale, Size(20), Digger->IsNoticeBad() ? FLinearColor(1, 0.62f, 0.2f) : FLinearColor(0.35f, 1, 0.9f), true);
	}
}
