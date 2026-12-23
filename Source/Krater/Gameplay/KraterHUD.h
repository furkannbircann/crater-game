#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "KraterHUD.generated.h"

/** Money, depth, the bag, what E does here, and the last thing the player was told. */
UCLASS()
class AKraterHUD : public AHUD
{
	GENERATED_BODY()

public:
	AKraterHUD();
	virtual void DrawHUD() override;

private:
	/** Has the Turkish letters. */
	UPROPERTY()
	TObjectPtr<UFont> Font;

	/** Counts up to the crew's money, so a sale can be watched. */
	double ShownMoney = 0;

	void Write(const FString& Text, float X, float Y, int32 Size, const FLinearColor& Color, bool bCentre);
};
