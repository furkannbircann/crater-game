#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterGearShop.generated.h"

class AKraterTablet;
class UStaticMeshComponent;

/**
 * The gear shop, a cart with a striped awning beside the furnace: it sells what the crew takes along.
 * Implements docs/superpowers/specs/2026-12-26-gear-design.md, "Kurallar".
 */
UCLASS()
class AKraterGearShop : public AActor
{
	GENERATED_BODY()

public:
	AKraterGearShop();

	/** Whether someone standing here can trade. */
	bool IsInReach(const FVector& Place) const;
	/** What its shop is run from. */
	AKraterTablet* GetTablet() const { return Tablet; }

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Cart;
	/** What stands on its roof. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Gear;
	/** The lamps on show. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TArray<TObjectPtr<UStaticMeshComponent>> Lamps;
	UPROPERTY(Transient)
	TObjectPtr<AKraterTablet> Tablet;
};
