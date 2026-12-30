#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "KraterScan.h"
#include "KraterScanner.generated.h"

class AKraterGround;
class UInstancedStaticMeshComponent;
class UMaterialInterface;

/**
 * The player's ore scanner: what it finds shines through the ground for some seconds, in the player's own game alone.
 * Implements docs/superpowers/specs/2026-12-26-gear-design.md, "Kurallar".
 */
UCLASS()
class UKraterScanner : public UActorComponent
{
	GENERATED_BODY()

public:
	UKraterScanner();
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Looks through the ground from a place in the field's metres. False while the last look is too fresh. */
	bool Scan(const AKraterGround& InGround, const FVector& Place);
	/** For a look at something else than ore: it finds none, and has to wait after it as well. False while the last look is too fresh. */
	bool Spend();
	/** What the last look found. */
	int32 RelicsSeen = 0;
	const FKraterScan& GetLook() const { return Look; }
	/** Seconds until it can look again, and that as a share of the whole wait. */
	float GetWait() const;
	float GetWaitShare() const;

private:
	/** The crew's level. */
	FKraterScanPower GetPower() const;
	void Draw();

	UPROPERTY()
	TObjectPtr<UMaterialInterface> Through;
	/** The ore that shines, one of these for each EKraterCrystal. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Shapes;
	UPROPERTY(Transient)
	TObjectPtr<const AKraterGround> Ground;
	FKraterScan Look;
};
