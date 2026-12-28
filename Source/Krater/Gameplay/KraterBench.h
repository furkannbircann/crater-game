#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterBench.generated.h"

class AKraterTablet;
class USpotLightComponent;
class UStaticMeshComponent;

/**
 * The workbench beside the furnace, where the crew's upgrades are bought.
 * Implements design/game-brief.md, Core loop: "Tezgâhta kendini yükselt".
 */
UCLASS()
class AKraterBench : public AActor
{
	GENERATED_BODY()

public:
	AKraterBench();

	/** Whether someone standing here can work at it. */
	bool IsInReach(const FVector& Place) const;
	/** What its shop is run from. */
	AKraterTablet* GetTablet() const { return Tablet; }

private:
	UPROPERTY(Transient)
	TObjectPtr<AKraterTablet> Tablet;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Body;
	/** What stands on its roof. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Tools;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USpotLightComponent> Lamp;

	virtual void BeginPlay() override;
};
