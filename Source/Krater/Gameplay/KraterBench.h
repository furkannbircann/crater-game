#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterBench.generated.h"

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

protected:
	virtual void BeginPlay() override;
};
