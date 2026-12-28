#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterBeltWork.h"
#include "KraterBelt.generated.h"

class AKraterFurnace;
class AKraterGround;
class UBoxComponent;
class UInstancedStaticMeshComponent;
class UKraterSpeaker;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UProceduralMeshComponent;
class UStaticMesh;
class UStaticMeshComponent;

/** What is drawn of the belt on one side of the furnace. */
USTRUCT()
struct FKraterBeltModel
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Pieces;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UBoxComponent>> Walls;
	UPROPERTY(Transient)
	TObjectPtr<UProceduralMeshComponent> Rubber;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> RubberPaint;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Lamp;
	/** The ground on it, and the crystals in that. */
	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Clods;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Crystals;
	UPROPERTY(Transient)
	TObjectPtr<UKraterSpeaker> Speaker;

	/** What it was built for: its reach, and then the hoists over it. */
	TArray<double> Built;
	/** From 0, when it stands, to 1. */
	float Pace = 0;
};

/**
 * The belts along the rim, which take the hoists' loads to the furnace.
 * What they carry and where they reach is in the game state: this moves it, and draws it.
 */
UCLASS()
class AKraterBelt : public AActor
{
	GENERATED_BODY()

public:
	AKraterBelt();
	virtual void Tick(float DeltaSeconds) override;

	/** Shows the length that would be laid on one side between two ways, instead of the belts there are. */
	void Preview(int32 Side, double From, double To);

protected:
	virtual void BeginPlay() override;

private:
	void Build(int32 Side, double From, double To, TConstArrayView<double> Hoists);
	void DrawRubber(int32 Side, double From, double To);
	/** Moved is how far they went since the last frame. */
	void DrawPiles(int32 Side, double Moved);
	UStaticMeshComponent* AddPiece(FKraterBeltModel& Model, int32 Piece, const FVector& Place, const FVector& Ahead, bool bMirrored = false);

	/** The parts of make_belt.py. */
	UPROPERTY()
	TArray<TObjectPtr<UStaticMesh>> Parts;
	UPROPERTY()
	TObjectPtr<UStaticMesh> Clod;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> RubberMaterial;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> ClodMaterial;

	UPROPERTY(Transient)
	FKraterBeltModel Models[2];
	UPROPERTY(Transient)
	TObjectPtr<AKraterGround> Ground;
	UPROPERTY(Transient)
	TObjectPtr<AKraterFurnace> Furnace;
	bool bPreview = false;
	/** Whether it was broken at the last look. */
	bool bWasBroken = false;
};
