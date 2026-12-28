#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterQuake.generated.h"

class AKraterDigger;
class AKraterMoonGround;
class UDecalComponent;
class UInstancedStaticMeshComponent;
class UKraterDust;
class UKraterSpeaker;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

/**
 * How the moon breaks under the player's feet: shocks, rocks that tear loose and drift off into space, cracks that open in the ground, and light that shoots out of them.
 * The shocks follow the clock that all players share. What flies about is each game's own, and nobody can run into it.
 * Implements docs/superpowers/specs/2026-12-28-star-design.md, "Deprem".
 */
UCLASS()
class AKraterQuake : public AActor
{
	GENERATED_BODY()

public:
	AKraterQuake();
	virtual void Tick(float DeltaSeconds) override;

	/** How many rocks fly now. */
	int32 GetRocks() const { return Rocks.Num(); }

protected:
	virtual void BeginPlay() override;

private:
	struct FRock
	{
		FVector Place, Speed, Up, Axis;
		/** Turns in a second, half its length in centimetres, and seconds. */
		float Spin, Size, Age, Life;
		FLinearColor Colour;
	};

	/** A place on the ground round the player, so many centimetres away. */
	FVector FindGround(const AKraterMoonGround& Moon, const FVector& From, float Near, float Far) const;
	/** Tears a rock of this size out of the ground there. */
	void Tear(const AKraterMoonGround& Moon, const FVector& Place, float Size);
	/** Opens a crack there. Light shoots out of some. */
	void Open(const FVector& Place, bool bLight);
	void MoveRocks(float DeltaSeconds);
	void ShowCracks(float DeltaSeconds);

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UInstancedStaticMeshComponent> Stones;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterDust> Dust;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterSpeaker> Speaker;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TArray<TObjectPtr<UDecalComponent>> Cracks;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TArray<TObjectPtr<UStaticMeshComponent>> Jets;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> CrackPaints;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> JetPaints;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> CrackBase;

	TArray<FRock> Rocks;
	/** How long each crack and each light has been there, in seconds. */
	TArray<float> CrackAges, JetAges;
	int32 NextCrack = 0, NextJet = 0, LastShock = -1;
	float DustTime = 0, RockTime = 0;
	/** Half of how wide the model of a rock is, in centimetres. */
	double Half = 50;
};
