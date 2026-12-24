#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterVendor.generated.h"

class AKraterTablet;

/**
 * The machine seller's stand: shows each machine small on a plinth, behind bars until its lock is paid for.
 * Implements design/game-brief.md, Features: "Makine satıcısı".
 */
UCLASS()
class AKraterVendor : public AActor
{
	GENERATED_BODY()

public:
	AKraterVendor();
	virtual void Tick(float DeltaSeconds) override;

	/** Whether someone standing here can trade. */
	bool IsInReach(const FVector& Place) const;
	/** What its shop is run from. */
	AKraterTablet* GetTablet() const { return Tablet; }

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(Transient)
	TObjectPtr<AKraterTablet> Tablet;
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> Cage;
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> Seller;
};
