#pragma once

#include "CoreMinimal.h"
#include "KraterHoistWork.h"
#include "KraterMachine.h"
#include "KraterShapes.h"
#include "KraterHoist.generated.h"

class UKraterSpeaker;
class UStaticMesh;
class UStaticMeshComponent;

/** The parts of a hoist that move. Each hangs from the one that carries it. */
USTRUCT()
struct FKraterHoistModel
{
	GENERATED_BODY()

	/** All that turns on top of the tower: cab, winch and boom. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Head;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Drum;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Trolley;
	/** Holds the bucket, with its origin where the bucket stands. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Hook;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Bucket;
	/** The ground in the bucket and in the hopper. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Heap;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Pile;
	static FLinearColor LoadColour(const FKraterLoad& Load);
	/** Two that the hook hangs on, and one from the winch to the trolley. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Ropes;

	/** Builds a hoist under a component, without anything to walk against. It looks along Y, with a boom of this many metres. With the pieces of a bridge (what stands on the tower, the girder, the other foot) that goes on to there. */
	static FKraterHoistModel Build(USceneComponent* Root, double BoomLength, TConstArrayView<TObjectPtr<UStaticMesh>> Bridge = {});
	/** Hangs the bucket: how far out along the boom, how high, how far tipped, how full it is and how full the hopper is, the last three from 0 to 1. */
	void Pose(double Out, double Height, double Tipped, double BucketFull, double HopperFull) const;
};

/**
 * The bucket hoist on the rim: takes the load out of the bags near its bucket and lifts it into a hopper.
 * Implements design/game-brief.md, Features: "Kademeli otomasyon: kovalı vinç".
 */
UCLASS()
class AKraterHoist : public AKraterMachine
{
	GENERATED_BODY()

public:
	AKraterHoist();
	virtual void Tick(float DeltaSeconds) override;
	/** The engine tells of everything that is marked Replicated by itself, and still wants this. */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override { Super::GetLifetimeReplicatedProps(OutLifetimeProps); }

	/** Puts it on a spot and starts it. */
	void Start(const FKraterHoistSpot& NewSpot);
	/** Shows where it would stand, in green or red, with posts around the place it would collect from. */
	void Preview(const FKraterHoistSpot& NewSpot, bool bCanStand);

	const FKraterHoistSpot& GetSpot() const { return Spot; }
	/** Whether its boom can be swung to another side while it stands. */
	virtual bool CanSwing() const { return true; }
	/** In the host's game: swings the boom to the next side where nothing is in the way of it and its bucket. Gives the reason why there is none, or null. */
	const TCHAR* Swing();
	FVector GetBucketPlace() const;
	/** Whether the bucket collects from somebody here. */
	bool Reaches(const FVector& Place) const;
	/** Whether the bucket collects from a machine here once it is down. One right under it is reached at any depth. */
	bool Covers(const FVector& Place) const;
	FKraterLoad& GetHopper() { return Work.Hopper; }
	/** Kilos the hopper holds. */
	double GetHopperCap() const;
	/** Where what it carries its bucket on ends, in metres. */
	virtual FVector2D GetBoomEnd() const { return Spot.Bucket; }

	virtual int32 GetKind() const override { return EKraterMachine::Hoist; }
	virtual FVector GetHurt() const override { return GetActorTransform().TransformPosition(FVector(98, -232, 194)); } // on a leg of the hopper, where whoever comes sees it
	virtual bool IsInReach(const FVector& Place) const override;
	virtual FKraterLoad* GetStore() override { return &Work.Hopper; }
	virtual FKraterLoad TakeAll() override;

protected:
	virtual void BeginPlay() override;
	virtual FKraterHoistPower GetPower() const;
	virtual FKraterHoistModel MakeModel();
	/** Its trolley runs at this share of its full speed. Gives back how much of that is heard from the winch. */
	virtual float Roll(float Share, float DeltaSeconds) { return Share; }

	UPROPERTY(Transient)
	FKraterHoistModel Model;
	UPROPERTY(SaveGame, Replicated)
	FKraterHoistSpot Spot;
	UPROPERTY(SaveGame, Replicated)
	FKraterHoistWork Work;

private:
	friend FKraterHoistModel;

	/** How far out its bucket goes. */
	double GetBoom() const { return FVector2D::Distance(Spot.Stand, Spot.Bucket); }
	void Place(const FKraterHoistSpot& NewSpot);
	/** How high the bucket comes to rest, in metres: on the ground, or on the deck of a drill under it. */
	double GetFloor() const;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterSpeaker> Speaker;
	/** What a model is built from. */
	UPROPERTY()
	TArray<TObjectPtr<UStaticMesh>> Pieces;
	/** What a preview shows on top of the hoist: the ring it would collect from, and the line its bucket comes down along. */
	UPROPERTY(Transient)
	FKraterSketch Sketch;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Plumb;

	/** In a friend's game: what was told until the last frame, and the height of the bucket, how far it has run in and how far out it is, as they are shown. */
	FKraterHoistWork Known;
	TKraterEase<FVector> Shown;
	/** Degrees the boom is turned as it is shown. It follows the spot's while the bucket is up. */
	double Swung = 0;
	float LumpTime = 0;
	/** How fast the winch turns, as a share of its full speed. */
	float Winding = 0;
	/** How far the bucket is tipped over the chute, from 0 to 1. */
	float Tipped = 0;
};
