#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterLoad.h"
#include "KraterFurnace.generated.h"

class UKraterSpeaker;
class UPointLightComponent;
class UStaticMeshComponent;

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

	/** Where a load goes in. */
	FVector GetMouth() const { return GetActorLocation() + FVector(0, 120, 130); }

	/** What it pays for a load, at the level the crew has bought. */
	double GetPrice(const FKraterLoad& Load) const;

	/** Burns a load and puts its price in the crew's money. */
	void Burn(const FKraterLoad& Load);

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPointLightComponent> Glow;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterSpeaker> Speaker;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Flames;

	/** Jumps up as a load goes in, then dies down. */
	float Flare = 0;
};
