#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterShakerWork.h"
#include "KraterShapes.h"
#include "KraterShaker.generated.h"

class AKraterGround;
class UKraterSpeaker;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

/**
 * The shaker: stands on the ground of the pit, winds up a heavy weight and drops it, which breaks up the ground around its foot. Loose ground is dug
 * much faster, by hand and by every machine. When the ground under it is dug away it comes down with it.
 */
UCLASS()
class AKraterShaker : public AActor
{
	GENERATED_BODY()

public:
	AKraterShaker();
	virtual void Tick(float DeltaSeconds) override;

	/** Puts it on its place and starts it. */
	void Start(const FKraterShakerStand& NewStand);
	/** Shows where it would stand, in green or red, with posts around the ground it would break up. */
	void Preview(const FKraterShakerStand& NewStand, bool bCanStand);

	const FKraterShakerStand& GetStand() const { return Stand; }
	const FKraterShakerWork& GetWork() const { return Work; }
	/** Whether somebody here can take it down. */
	bool IsInReach(const FVector& Place) const;

protected:
	virtual void BeginPlay() override;

private:
	FKraterShakerPower GetPower() const;
	void Place(const FKraterShakerStand& NewStand);
	/** Comes down with the ground under it, unless somebody is below. */
	void Settle(float DeltaSeconds);
	void Strike(const FKraterShakerPower& Power);
	/** Whether a player is under its foot. */
	bool IsAboveSomebody() const;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterSpeaker> Speaker;
	/** All that stands still, with its lamps, and the weight on its rails. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Frame;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Weight;
	/** One for each lamp, from the lowest up. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Lamps;
	UPROPERTY(Transient)
	FKraterSketch Sketch;
	UPROPERTY(Transient)
	TObjectPtr<AKraterGround> Ground;

	FKraterShakerStand Stand;
	FKraterShakerWork Work;
	/** Whether it rests on the ground, and the metres a second it falls when it does not. */
	bool bSettled = false;
	double Fall = 0;
	float UntilSettle = 0;
};
