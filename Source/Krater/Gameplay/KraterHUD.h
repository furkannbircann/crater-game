#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "KraterHUD.generated.h"

/** Money, depth, the next tool, the bag, what E does here, and the last thing the player was told. Opens the workbench screen. */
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

	/** The workbench screen, while it is open. */
	TSharedPtr<class SKraterBench> Bench;
	void ShowBench(class AKraterDigger* Digger);

	void Write(const FString& Text, float X, float Y, int32 Size, const FLinearColor& Color, bool bCentre);
};
