#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "KraterTool.generated.h"

class UStaticMesh;
class UStaticMeshComponent;

/** The tool in the player's hand: a shovel, then a drill, then a cutter with a beam. It looks different at every level. */
UCLASS()
class UKraterTool : public USceneComponent
{
	GENERATED_BODY()

public:
	UKraterTool();

	/** Puts another tool in the hand. Does nothing when it is there already. */
	void Hold(int32 NewLevel);

	/** Moves it with the work. Stroke falls from 1 to 0 with each bite; a beam reaches to Target while the tool cuts. */
	void Work(float Stroke, bool bCutting, const FVector& Target, float DeltaSeconds);

private:
	static constexpr int32 FirstDrill = 3, FirstBeam = 7;

	/** The models of the first levels, made by tools/asset-pipeline/make_shovel.py. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMesh>> Shovels;

	UPROPERTY(Transient)
	TArray<TObjectPtr<USceneComponent>> Parts;
	/** Turns while a drill or a cutter works. */
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> Bit;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Beam;

	int32 Level = 0;
	/** How fast it runs, from 0 to 1. */
	float Run = 0;
	float Time = 0;
};
