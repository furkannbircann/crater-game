#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "KraterDust.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UStaticMesh;

/** Everything one place throws into the air: bits that fall, and puffs that drift and wear away. In world centimetres and seconds. */
struct FKraterSpray
{
	/** How fast bits fall in the crater: away from up, and so below zero. */
	static constexpr double Falls = -1100;
	static constexpr int32 MostBits = 170, MostPuffs = 128;

	struct FBit
	{
		FVector Place, Speed;
		FRotator Turn, Spin;
		FLinearColor Colour;
		/** How big it is, and how long until it has shrunk to nothing. */
		float Size, Left;
		/** How it is pulled down, in centimetres and seconds. */
		FVector Pull;
		FVector Scale = FVector::OneVector;
	};
	struct FPuff
	{
		FVector Place, Speed;
		FLinearColor Colour;
		/** Its size at first and at last, and how much it hides at most. */
		float Size, Grown, Cover;
		float Life, Age = 0;
		/** Makes it unlike the others. */
		float Seed = 0;
		/** How soon it wears away: the lower, the later. */
		float Wear = 1.3f;
	};
	TArray<FBit> Bits;
	TArray<FPuff> Puffs;
	/** Puts a puff where its age says, for those that do not drift freely. */
	TFunction<void(FPuff&)> Path;

	/** What a bite throws out of the ground. Away is a unit vector out of it, Amount from 0 for a few chips to 1. */
	static FVector ChipScale(int32 Layer);
	void Burst(const FVector& Place, const FVector& Away, const FLinearColor& Colour, float Amount, const FVector& Pull = FVector(0, 0, Falls), int32 Layer = INDEX_NONE);
	/** Adds a puff, if there is room for one more. */
	void Add(const FPuff& Puff);
	/** Moves everything on. Bits that come down on something solid stop there and shrink away: nothing is left lying about. */
	void Step(float DeltaSeconds, const TFunction<bool(const FVector&)>& IsSolid);
};

/** Draws a spray. Only for the eye: what is dug and carried is counted elsewhere. */
UCLASS()
class UKraterDust : public USceneComponent
{
	GENERATED_BODY()

public:
	UKraterDust();
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaSeconds, ELevelTick Type, FActorComponentTickFunction* Function) override;

	FKraterSpray Spray;
	/** What the bits land on, in world centimetres. Without it they fall through everything. */
	TFunction<bool(const FVector&)> IsSolid;
	/** Its puffs shine by themselves, and before all smoke. Has to be set before the game begins. */
	bool bShines = false;
	/** Its puffs are sparks: thin lines of light that point where they fly. Has to be set before the game begins. */
	bool bSparks = false;
	/** Its puffs are for the small world: they do not wear away near the eye, or near the ground. Has to be set before the game begins. */
	bool bSmall = false;

private:
	UInstancedStaticMeshComponent* AddPool(UStaticMesh* Mesh, UMaterialInterface* Material, int32 Count, int32 Numbers);

	UPROPERTY()
	TObjectPtr<UStaticMesh> Clod;
	UPROPERTY()
	TObjectPtr<UStaticMesh> Sheet;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> Grit;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> Smoke;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> Shine;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> Spark;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> SmallSmoke;
	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> BitPool;
	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> PuffPool;
};
