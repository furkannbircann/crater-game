#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "KraterHUD.generated.h"

/** Money, depth, what to do next, the bag, what E does here, and the last thing the player was told. Opens the shop screens. */
UCLASS()
class AKraterHUD : public AHUD
{
	GENERATED_BODY()

public:
	AKraterHUD();
	virtual void DrawHUD() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	/** Has the Turkish letters. */
	UPROPERTY()
	TObjectPtr<UFont> Font;

	/** Counts up to the crew's money, so a sale can be watched. */
	double ShownMoney = 0;

	/** The screen of the shop the player stands at. */
	TSharedPtr<class SKraterShop> Shop;
	void ShowShop(class AKraterDigger* Digger);
	/** What to do next, and whether it can be done now. */
	FString Goal(const class AKraterGameState& Crew, bool& bOutReady) const;

	void Write(const FString& Text, float X, float Y, int32 Size, const FLinearColor& Color, bool bCentre, bool bPanel = false);
};
