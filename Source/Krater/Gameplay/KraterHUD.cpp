#include "KraterHUD.h"
#include "KraterDigger.h"
#include "KraterField.h"
#include "KraterFurnace.h"
#include "KraterGameState.h"
#include "KraterText.h"
#include "SKraterBench.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "Fonts/SlateFontInfo.h"
#include "UObject/ConstructorHelpers.h"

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

/** Opens the workbench screen for a player who stepped up to it, and closes it for nobody. */
void AKraterHUD::ShowBench(AKraterDigger* Digger)
{
	APlayerController* Player = GetOwningPlayerController();
	UGameViewportClient* View = GetWorld()->GetGameViewport();
	if (!Player || !View || (Digger != nullptr) == Bench.IsValid())
	{
		return;
	}
	if (Digger)
	{
		Bench = SNew(SKraterBench, Digger);
		View->AddViewportWidgetContent(Bench.ToSharedRef(), 10);
		Player->FlushPressedKeys(); // or a key held now would stay down for the game
		Player->SetInputMode(FInputModeUIOnly().SetWidgetToFocus(Bench));
	}
	else
	{
		View->RemoveViewportWidgetContent(Bench.ToSharedRef());
		Bench.Reset();
		Player->SetInputMode(FInputModeGameOnly());
	}
	Player->SetShowMouseCursor(Bench.IsValid());
}

void AKraterHUD::EndPlay(const EEndPlayReason::Type Reason)
{
	ShowBench(nullptr);
	Super::EndPlay(Reason);
}

void AKraterHUD::DrawHUD()
{
	Super::DrawHUD();
	AKraterDigger* Digger = Cast<AKraterDigger>(GetOwningPawn());
	ShowBench(Digger && Digger->IsAtBench() ? Digger : nullptr);
	if (!Canvas || !Digger || Bench)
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
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const double Money = Crew.Money;
	ShownMoney = Money - ShownMoney < 0.5 ? Money : FMath::FInterpTo(ShownMoney, Money, RenderDelta, 8.f);
	Write(KraterText::Amount(ShownMoney) + TEXT(" para"), 40 * Scale, 32 * Scale, Size(30), Mark, false);
	Write(FString::Printf(TEXT("%.0f m  ·  %s"), Digger->GetDepth(), KraterLayerNames[Digger->GetLayer()]), 40 * Scale, 88 * Scale, Size(18), Mark, false);

	const int32 Tool = Crew.Upgrades.Level[EKraterUpgrade::Tool];
	if (const TOptional<double> Price = FKraterUpgrades::Price(EKraterUpgrade::Tool, Tool, Tune))
	{
		const bool bEnough = Money >= *Price;
		Write(bEnough ? FString::Printf(TEXT("Tezgâhtan %s al"), KraterToolNames[Tool]) : FString::Printf(TEXT("Sonraki alet: %s, %s para"), KraterToolNames[Tool], *KraterText::Amount(*Price)), 40 * Scale, 124 * Scale, Size(16), bEnough ? Orange : Mark, false);
	}

	const FKraterLoad& Bag = Digger->GetBag();
	const float Cap = Digger->GetBagCap(), Full = FMath::Clamp(Bag.Kg / Cap, 0.0, 1.0);
	const float Wide = 300 * Scale, Tall = 14 * Scale, Left = 40 * Scale, Top = Canvas->ClipY - 62 * Scale;
	Write(FString::Printf(TEXT("Çanta  %s / %s kg"), *KraterText::Amount(Bag.Kg + 0.5), *KraterText::Amount(Cap)), Left, Top - 36 * Scale, Size(18), Mark, false);
	DrawRect(FLinearColor(0, 0, 0, 0.55f), Left, Top, Wide, Tall);
	DrawRect(Full > 0.99f ? Orange : Mark, Left, Top, Wide * Full, Tall);

	if (const AKraterFurnace* Furnace = Digger->GetFurnaceInReach())
	{
		Write(Bag.Kg > 0 ? FString::Printf(TEXT("E   Fırına boşalt: %s para"), *KraterText::Amount(Furnace->GetPrice(Bag))) : FString(TEXT("Çanta boş")), X, Canvas->ClipY * 0.8f, Size(20), Mark, true);
	}
	else if (Digger->GetBenchInReach())
	{
		Write(TEXT("E   Tezgâh: alet, çanta, jetpack, fırın"), X, Canvas->ClipY * 0.8f, Size(20), Mark, true);
	}
	if (!Digger->GetNotice().IsEmpty())
	{
		Write(Digger->GetNotice(), X, Y - 110 * Scale, Size(20), Digger->IsNoticeBad() ? FLinearColor(1, 0.62f, 0.2f) : FLinearColor(0.35f, 1, 0.9f), true);
	}
}
