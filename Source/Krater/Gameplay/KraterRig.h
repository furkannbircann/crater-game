#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterShapes.h"
#include "KraterStand.h"
#include "KraterRig.generated.h"

class AKraterGround;
class UKraterSpeaker;
class UMaterialInstanceDynamic;
class UStaticMesh;
class UStaticMeshComponent;

/** A machine that stands on the ground of the pit, and comes down with it when it is dug away. */
UCLASS(Abstract)
class AKraterRig : public AActor
{
	GENERATED_BODY()

public:
	AKraterRig();

	/** Puts it on its place and starts it. */
	void Start(const FKraterStand& NewStand);

	const FKraterStand& GetStand() const { return Stand; }
	/** The ground it works on, in the field's metres. */
	virtual FVector GetWorkPlace() const { return Stand.Foot; }
	/** Whether somebody here can take it down. */
	bool IsInReach(const FVector& Place) const;
	/** Whether a line of sight, in world centimetres, runs into it. */
	bool IsInSight(const FVector& Eye, const FVector& Way) const;

protected:
	virtual void BeginPlay() override;

	/** Adds a part of the model that nothing bumps into; for the constructor. */
	UStaticMeshComponent* AddPart(const TCHAR* Name, UStaticMesh* Model, USceneComponent* Parent = nullptr);
	/** Makes the lamps in a part's material slots, counted from 1. */
	void Wire(UStaticMeshComponent* Part, int32 Count);
	/** Lights the lamps up to a share from 0 to 1, or all of them on and off. */
	void Shine(double Share, bool bBlink);
	virtual void Place(const FKraterStand& NewStand);
	/** Comes down with the ground under it, unless somebody is below. Slow is the most metres a second over a small step. */
	void Settle(float DeltaSeconds, double Slow);
	/** Whether a player is under its foot. */
	bool IsAboveSomebody() const;

	FKraterBulk Bulk;
	UPROPERTY(SaveGame)
	FKraterStand Stand;
	/** Whether it rests on the ground. */
	bool bSettled = false;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterSpeaker> Speaker;
	UPROPERTY(Transient)
	FKraterSketch Sketch;
	UPROPERTY(Transient)
	TObjectPtr<AKraterGround> Ground;

private:
	/** From the first to light up to the last. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Lamps;
	/** The metres a second it falls. */
	double Fall = 0;
	float UntilSettle = 0;
};
