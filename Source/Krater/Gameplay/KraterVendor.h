#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterStock.h"
#include "KraterVendor.generated.h"

class AKraterTablet;
class UInstancedStaticMeshComponent;
class UKraterSpeaker;
class UMaterialInterface;
class UPointLightComponent;
class UStaticMesh;
class UStaticMeshComponent;

/** One machine's place on the seller's shelves. */
USTRUCT()
struct FKraterBay
{
	GENERATED_BODY()

	/** The small machine, and what it is painted with once it can be bought: all materials of the first part, then of the next. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Parts;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInterface>> Paints;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Padlock;
	/** The strip of light over the machine, and the light it gives. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Strip;
	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> Lamp;
	/** How far its grille is wound up, from 0 for shut to 1 for open. */
	float Opened = 0;
};

/**
 * The machine seller's stand: a cut open container with a clerk behind the counter, and shelves with a small one of every machine. Each is
 * a dark shape behind a grille until its lock is paid for.
 * Implements docs/superpowers/specs/2026-12-28-shelves-and-mountains-design.md, "Makine satıcısının rafları".
 */
UCLASS()
class AKraterVendor : public AActor
{
	GENERATED_BODY()

public:
	AKraterVendor();
	virtual void Tick(float DeltaSeconds) override;

	/** Whether someone standing here can trade. */
	bool IsInReach(const FVector& Place) const;
	/** What its shop is run from. */
	AKraterTablet* GetTablet() const { return Tablet; }
	/** How far the grille before a machine is wound up, from 0 to 1. */
	float GetOpened(int32 Machine) const { return Bays[Machine].Opened; }
	/** The space that a machine on the shelves takes, and the room its bay has, in centimetres on the stand's own axes. */
	FBox GetShown(int32 Machine, FBox& OutRoom) const;

protected:
	virtual void BeginPlay() override;

private:
	/** Puts a small one of a machine into its bay. */
	void Fill(int32 Machine);
	/** Lets a machine be seen in its colours, or only as a dark shape. */
	void Dress(int32 Machine, bool bOn);
	/** Winds a machine's grille to where it is. */
	void Wind(int32 Machine);

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Front;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Clerk;
	/** What stands on the roof, and the digger that hangs from it. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Crane;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Digger;
	/** The pieces of all grilles: those of the first machine from the lowest up, then of the next. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UInstancedStaticMeshComponent> Grilles;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterSpeaker> Speaker;
	UPROPERTY(Transient)
	TObjectPtr<AKraterTablet> Tablet;
	UPROPERTY(Transient)
	FKraterBay Bays[EKraterMachine::Count];
	/** What every machine is painted with while it is locked, and the strips over them. */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> Dark;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> StripOn;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> StripOff;
	/** The parts of a belt, and of a bridge crane: these two are too long to be shown whole. */
	UPROPERTY()
	TArray<TObjectPtr<UStaticMesh>> BeltParts;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMesh>> BridgeParts;
	UPROPERTY()
	TObjectPtr<UStaticMesh> PadlockMesh;
	UPROPERTY()
	TObjectPtr<UStaticMesh> SatelliteMesh;
};
