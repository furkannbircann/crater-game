#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "KraterPortal.generated.h"

class UKraterDust;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

/**
 * What an open gate throws out of its ring: a surge of light and a wave as it opens, flames of light round the rim, and sparks that spin off it.
 * It sits in the middle of the ring, whose front looks along Y. Only for the eye.
 */
UCLASS()
class UKraterPortal : public USceneComponent
{
	GENERATED_BODY()

public:
	UKraterPortal();
	/** Builds it for a ring so wide, whose middle is so high over the ground, in centimetres. Has to be called before the game begins. */
	void Fit(double InRadius, double InHigh, const FLinearColor& InColour, const FLinearColor& InSpark);
	/** Shows it. Open is how far the light has opened, Flash how strongly it flares up because somebody goes through, both from 0 to 1. A surge comes only with bSurges. */
	void Show(float DeltaSeconds, float Open, float Flash, bool bSurges);

protected:
	virtual void BeginPlay() override;

private:
	/** Throws some sparks off the rim. Wild is how many times faster than while it only stands open. */
	void Throw(int32 Count, float Wild);

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Halo;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Surge;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterDust> Sparks;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> HaloPaint;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> SurgePaint;
	double Radius = 100, High = 115;
	FLinearColor Colour = FLinearColor::White, Spark = FLinearColor::White;
	/** Seconds since it opened, how far it was open a moment ago, and the share of a spark that is still to come. */
	float Age = 100, WasOpen = 0, Due = 0;
};
