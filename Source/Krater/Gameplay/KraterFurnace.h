#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameStateBase.h"
#include "KraterLoad.h"
#include "KraterFurnace.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;

/** What the whole crew shares. */
UCLASS()
class AKraterGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	double Money = 0;
};

/**
 * The furnace on the crater's rim: burns a load and pays for it.
 * Implements design/game-brief.md, Core loop: "Yukarı çık ve sat".
 */
UCLASS()
class AKraterFurnace : public AActor
{
	GENERATED_BODY()

public:
	AKraterFurnace();
	virtual void Tick(float DeltaSeconds) override;

	/** Whether someone standing here can empty a bag into it. */
	bool IsInReach(const FVector& Place) const;

	/** Burns a load and puts its price in the crew's money. */
	void Burn(const FKraterLoad& Load);

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPointLightComponent> Glow;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Flames;

	/** Jumps up as a load goes in, then dies down. */
	float Flare = 0;
};
