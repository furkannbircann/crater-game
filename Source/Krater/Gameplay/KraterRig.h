#pragma once

#include "CoreMinimal.h"
#include "KraterMachine.h"
#include "KraterShapes.h"
#include "KraterSite.h"
#include "KraterStand.h"
#include "KraterRig.generated.h"

class UKraterSpeaker;
class UMaterialInstanceDynamic;
class UStaticMesh;
class UStaticMeshComponent;

/** A machine that stands on the ground of the pit, and comes down with it when it is dug away. */
UCLASS(Abstract)
class AKraterRig : public AKraterMachine
{
	GENERATED_BODY()

public:
	AKraterRig();
	/** The engine tells of everything that is marked Replicated by itself, and still wants this. */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override { Super::GetLifetimeReplicatedProps(OutLifetimeProps); }

	/** Puts it on its place and starts it. */
	void Start(const FKraterStand& NewStand);

	const FKraterStand& GetStand() const { return Stand; }
	/** The ground it works on, in the field's metres. */
	virtual FVector GetWorkPlace() const { return Stand.Foot; }
	virtual bool IsInReach(const FVector& Place) const override;
	virtual FVector GetHurt() const override { return GetActorTransform().TransformPosition(FVector(0, 0, Bulk.Tall * 100)); }
	/** Whether a drone has it: it neither works nor stands on the ground then, and nobody reaches it. */
	virtual bool IsHeld() const;
	/** Whether it does nothing more here, because the ground is too hard for it. */
	virtual bool IsStuck() const { return false; }
	/** The hardest layer that it works its way through. */
	virtual int32 GetHardest() const { return 0; }
	/** Whether a drone can put it down where Aim is. */
	virtual FKraterPlan PlanMove(const FKraterSite& Site, const FVector& Aim, const FVector& Player) const { return {}; }
	/** Asks the drones to bring it to another place. Only for the host's game. */
	void Call(const FKraterStand& NewGoal);
	/** Whether it waits for a drone that brings it to its goal. */
	bool IsCalled() const { return bCalled; }
	const FKraterStand& GetGoal() const { return Goal; }
	/** Belongs to its goal from now on, while a drone still has it in the air. Only for the host's game. */
	virtual void Leave();
	/** Shows it in the air. */
	virtual void Hang(const FVector& Foot, const FQuat& Lean) { SetActorLocationAndRotation(Foot, Lean); }
	/** When the drones look for a place for it again, by the clock of the crew's machines, or 0 when they have not looked in vain. Only the host's game knows it. */
	double NextSearch = 0;
	/** Whether a line of sight, in world centimetres, runs into it. */
	bool IsInSight(const FVector& Eye, const FVector& Way) const;

protected:
	virtual void BeginPlay() override;
	virtual void Idle(float DeltaSeconds) override;

	/** Adds a part of the model that nothing bumps into; for the constructor. */
	UStaticMeshComponent* AddPart(const TCHAR* Name, UStaticMesh* Model, USceneComponent* Parent = nullptr);
	/** Makes the lamps in a part's material slots, counted from 1. */
	void Wire(UStaticMeshComponent* Part, int32 Count);
	/** Lights the lamps up to a share from 0 to 1, or all of them on and off. */
	void Shine(double Share, bool bBlink);
	/** Puts it there. In a friend's game that is only where it is shown. */
	virtual void Place(const FKraterStand& NewStand);
	/** Comes down with the ground under it, unless somebody is below. Slow is the most metres a second over a small step. A friend's game follows the host's. */
	void Settle(float DeltaSeconds, double Slow);
	/** Whether a player is under its foot. */
	bool IsAboveSomebody() const;

	FKraterBulk Bulk;
	UPROPERTY(SaveGame, Replicated)
	FKraterStand Stand;
	/** Whether it rests on the ground. */
	bool bSettled = false;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterSpeaker> Speaker;
	UPROPERTY(Transient)
	FKraterSketch Sketch;

private:
	/** Where its foot is and how it leans, in a friend's game. */
	TKraterEase<FVector> ShownFoot;
	TKraterEase<FVector2D> ShownLean;
	/** Where a drone is to bring it. A save forgets that. */
	UPROPERTY(Replicated)
	FKraterStand Goal;
	UPROPERTY(Replicated)
	bool bCalled = false;
	/** What it was a moment ago. */
	bool bWasHeld = false;
	/** From the first to light up to the last. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Lamps;
	/** The metres a second it falls. */
	double Fall = 0;
	float UntilSettle = 0;
};
