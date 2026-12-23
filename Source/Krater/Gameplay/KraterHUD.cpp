#include "KraterHUD.h"
#include "KraterDigger.h"
#include "KraterField.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Fonts/SlateFontInfo.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const TCHAR* LayerNames[EKraterLayer::Count] = { TEXT("Toz"), TEXT("Kil"), TEXT("Mavi kaya"), TEXT("Bazalt"), TEXT("Meteor demiri"), TEXT("Boşluk camı"), TEXT("Ana kaya") };
}

AKraterHUD::AKraterHUD()
{
	static ConstructorHelpers::FObjectFinder<UFont> Roboto(TEXT("/Engine/EngineFonts/Roboto.Roboto"));
	Font = Roboto.Object;
}

void AKraterHUD::Write(const FString& Text, float X, float Y, int32 Size, const FLinearColor& Color, bool bCentre)
{
	FCanvasTextItem Item(FVector2D(X, Y), FText::FromString(Text), FSlateFontInfo(Font, Size, TEXT("Bold")), Color);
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

	Write(FString::Printf(TEXT("%.0f m  ·  %s"), Digger->GetDepth(), LayerNames[Digger->GetLayer()]), 40 * Scale, 36 * Scale, FMath::RoundToInt(20 * Scale), Mark, false);
	const int32 Refusal = Digger->GetRefusal();
	if (Refusal != INDEX_NONE)
	{
		const FString Line = Refusal == AKraterDigger::OutsideClaim ? FString(TEXT("Kazı alanının dışı"))
			: Refusal == EKraterLayer::Bedrock ? FString(TEXT("Ana kaya: daha derine inilmez"))
			: FString::Printf(TEXT("%s bu alet için çok sert"), LayerNames[Refusal]);
		Write(Line, X, Y + 70 * Scale, FMath::RoundToInt(20 * Scale), FLinearColor(1, 0.62f, 0.2f), true);
	}
}
