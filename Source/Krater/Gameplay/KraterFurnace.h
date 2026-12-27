#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterRise.h"
#include "KraterFurnace.generated.h"

class UKraterDust;
class UKraterSpeaker;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UStaticMeshComponent;

/** How the fire in the furnace burns. */
struct FKraterFire
{
	/** Seconds that what was thrown in goes on burning. */
	float Fuel = 0;
	/** From 0, when only the coals glow, to 1. */
	float Heat = 0;

	/** Throws ground on. The more, the longer it burns, up to 20 seconds. */
	void Feed(double Kg) { Fuel = FMath::Min(20.0, Fuel + FMath::Max(Kg * 0.1, 0.2)); }
	/** It catches fast and dies down slowly. */
	void Step(float DeltaSeconds)
	{
		Heat = FMath::FInterpTo(Heat, Fuel > 0 ? 1.f : 0.f, DeltaSeconds, Fuel > 0 ? 3.f : 0.8f);
		Fuel = FMath::Max(0.f, Fuel - DeltaSeconds);
	}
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

	/** Where a load ends up: in the fire. */
	FVector GetMouth() const { return GetActorLocation() + FVector(0, 60, 95); }

	/** What it pays for a load, at the level the crew has bought. */
	double GetPrice(const FKraterLoad& Load) const;

	/** Burns a load and puts its price in the crew's money. In a friend's game it only burns: the host's pays. */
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
	/** What comes out of the chimneys while something burns. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterDust> Smoke;
	/** The dust of what was sold, which flies up into the moon. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterDust> Trail;
	/** Sheets of fire: some upright, one behind the other, and the last ones leaning out of the mouth. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TArray<TObjectPtr<UStaticMeshComponent>> Flames;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Fires;
	/** The coals, and the lights beside the mouth. */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Embers;

	FKraterFire Fire;
	float SmokeTime = 0;
	FKraterRise Rise;
	float TrailTime = 0;
	/** Seconds until the dust is heard, or zero. */
	float RiseTime = 0;
};
