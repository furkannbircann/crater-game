#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "KraterHUD.generated.h"

/** The aiming mark, the depth, and a line when the ground turns the tool away. */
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

	void Write(const FString& Text, float X, float Y, int32 Size, const FLinearColor& Color, bool bCentre);
};
