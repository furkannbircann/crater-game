#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterHoistWork.h"
#include "KraterHoist.generated.h"

class AKraterGround;
class UKraterSpeaker;
class UStaticMeshComponent;

/** The parts of a hoist that move. */
USTRUCT()
struct FKraterHoistModel
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> Boom;
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> Drum;
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> Bucket;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Heap;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Cable;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Pile;
	/** Every painted part, the moving ones included. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Parts;

	/** Builds a hoist under a component. It looks along Y, with a boom of this many metres. */
	static FKraterHoistModel Build(USceneComponent* Root, double BoomLength);
	/** Hangs the bucket: how far out along the boom, how high, how full it is and how full the hopper is, from 0 to 1. */
	void Pose(double Out, double Height, double BucketFull, double HopperFull) const;
};

/**
 * The bucket hoist on the rim: takes the load out of the bags near its bucket and lifts it into a hopper.
 * Implements design/game-brief.md, Features: "Kademeli otomasyon: kovalı vinç".
 */
UCLASS()
class AKraterHoist : public AActor
{
	GENERATED_BODY()

public:
	AKraterHoist();
	virtual void Tick(float DeltaSeconds) override;

	/** Puts it on a spot and starts it. */
	void Start(const FKraterHoistSpot& NewSpot);
	/** Shows where it would stand, in green or red, with posts around the place it would collect from. */
	void Preview(const FKraterHoistSpot& NewSpot, bool bCanStand);

	const FKraterHoistSpot& GetSpot() const { return Spot; }
	FVector GetBucketPlace() const;
	/** Whether the bucket collects from somebody here. */
	bool Reaches(const FVector& Place) const;
	/** Whether somebody here can take from the hopper. */
	bool IsHopperInReach(const FVector& Place) const;
	FKraterLoad& GetHopper() { return Work.Hopper; }
	/** All that is in it, for when it is taken down. */
	FKraterLoad TakeAll();

protected:
	virtual void BeginPlay() override;

private:
	FKraterHoistPower GetPower() const;
	void Place(const FKraterHoistSpot& NewSpot);

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterSpeaker> Speaker;
	UPROPERTY(Transient)
	FKraterHoistModel Model;
	UPROPERTY(Transient)
	TObjectPtr<AKraterGround> Ground;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Posts;
	/** What a preview is painted with: can stand, cannot. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInterface>> PreviewPaints;

	FKraterHoistSpot Spot;
	FKraterHoistWork Work;
	float LumpTime = 0;
	/** How fast the winch turns, as a share of its full speed. */
	float Winding = 0;
};
