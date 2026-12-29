#pragma once

#include "CoreMinimal.h"
#include "KraterNestWork.h"
#include "KraterRig.h"
#include "KraterNest.generated.h"

class AKraterBore;
class AKraterFurnace;
class AKraterGameState;
class FKraterField;
class UPointLightComponent;

/** What is seen and heard of a drone. */
USTRUCT()
struct FKraterDroneModel
{
	GENERATED_BODY()

	/** The drone itself, which leans the way it flies. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Hull;
	/** The ground between its claws. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Clod;
	/** The light that draws a load up. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Beam;
	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> Lamp;
	UPROPERTY(Transient)
	TObjectPtr<UKraterSpeaker> Speaker;
	/** The paints of its thrusters, of that light, and of the ring around its pad. */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Thrust;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Light;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Pad;

	/** Where it is shown, in the world, and how far that is from where it is: what a friend's game hears late is made up for softly. */
	FVector Place = FVector::ZeroVector, Behind = FVector::ZeroVector;
	/** Centimetres a second, evened out. */
	FVector Speed = FVector::ZeroVector;
	/** The way it is turned, in degrees. */
	double Face = 0;
	/** How full its claws are and how far its thrusters have come up, from 0 to 1. */
	float Full = 0, Going = 0;
	float UntilLump = 0;
	/** Where the foot of the drill under it is, seen from the drone, and how that is turned. */
	FVector Below = FVector::ZeroVector;
	FQuat Tilt = FQuat::Identity;
	/** It stands on its pad, or is not owned, and is shown that way: nothing about it has to be moved or lit again. */
	enum EStill : uint8 { Moves, Stands, IsNone } Still = Moves;
	bool bAny = false;
};

/**
 * The drones' nest: stands behind the belts, and its drones bring the loads of the drills and hoppers that nothing else sees to into the furnace.
 * Implements docs/superpowers/specs/2026-12-26-nest-design.md.
 */
UCLASS()
class AKraterNest : public AKraterRig
{
	GENERATED_BODY()

public:
	AKraterNest();
	virtual void Tick(float DeltaSeconds) override;
	/** The engine tells of everything that is marked Replicated by itself, and still wants this. */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override { Super::GetLifetimeReplicatedProps(OutLifetimeProps); }

	/** Puts it on its place and starts it, with what its drones carried. */
	void Start(const FKraterStand& NewStand);
	/** Shows where it would stand, in green or red. */
	void Preview(const FKraterStand& NewStand, bool bCanStand);

	virtual int32 GetKind() const override { return EKraterMachine::Nest; }
	virtual bool IsInReach(const FVector& Place) const override;
	/** What its drones have in the air. */
	virtual FKraterLoad TakeAll() override { return Work.TakeAll(); }

	const FKraterNestWork& GetWork() const { return Work; }
	FKraterDronePower GetPower() const;
	/** How many of its drones are not on their pads. */
	int32 GetAway() const;
	/** Where a drone is shown, in the world. */
	FVector GetDronePlace(int32 Drone) const { return Models[Drone].Place; }

	/** Whether the drones see to a drill: not when a hoist's bucket does. */
	static bool SeesTo(const AKraterGameState& Crew, const AKraterBore& Bore);
	/** Whether a drill that they see to has ground over it, so that they cannot come down. */
	static bool IsRoofed(const AKraterGameState& Crew, const AKraterBore& Bore, const FKraterField& Field);

protected:
	virtual void BeginPlay() override;
	virtual void Place(const FKraterStand& NewStand) override;
	virtual void Halt(bool bOn) override;
	/** Lets the drones that are in the air come down, with what hangs under them. */
	virtual void Idle(float DeltaSeconds) override;

private:
	AKraterGameState& Crew() const;
	FKraterNestWork::FPlaces GetPlaces() const;
	/** The machines whose loads wait for a drone. */
	TArray<FKraterDroneSource> FindSources() const;
	/** Finds a new place for a machine that is stuck, and calls the drones to it. Only for the host's game. */
	void Rescue();
	/** Gives the drones the machines that they lift, and moves those out that they carry off. Only for the host's game. */
	void Haul();
	/** Shows the drill under a drone. */
	void ShowCargo(int32 Drone, const FVector& Lean, float DeltaSeconds);
	/** Shows and sounds a drone. */
	void Show(int32 Drone, double Clock, float DeltaSeconds);

	UPROPERTY(SaveGame, Replicated)
	FKraterNestWork Work;
	/** What its drones did a moment ago. */
	FKraterNestWork Known;
	/** When it looks for stuck machines again, by its clock. */
	double NextRescue = 0;

	UPROPERTY(Transient)
	FKraterDroneModel Models[FKraterNestWork::Most];
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Deck;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Beacon;
	bool bBeacon = false;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> BeamPaint;
	/** The light over a drill. */
	UPROPERTY()
	TObjectPtr<UStaticMesh> Cone;
	UPROPERTY(Transient)
	TObjectPtr<AKraterFurnace> Furnace;
};
