#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterLoad.h"
#include "KraterFurnace.generated.h"

class UKraterSpeaker;
class UMaterialInstanceDynamic;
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

	/** Where a load ends up: in the fire. */
	FVector GetMouth() const { return GetActorLocation() + FVector(0, 60, 95); }

	/** What it pays for a load, at the level the crew has bought. */
	double GetPrice(const FKraterLoad& Load) const;

	/** Burns a load and puts its price in the crew's money. */
	void Burn(const FKraterLoad& Load);

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Body;
	/** Lights the ground in front of the mouth. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPointLightComponent> Glow;
	/** Lights the bricks round the fire. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPointLightComponent> Hearth;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterSpeaker> Speaker;
	/** Upright sheets of fire, one behind the other. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TArray<TObjectPtr<UStaticMeshComponent>> Flames;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Fires;
	/** The coals, and the lights beside the mouth. */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Embers;

	/** Jumps up as a load goes in, then dies down. */
	float Flare = 0;
};
