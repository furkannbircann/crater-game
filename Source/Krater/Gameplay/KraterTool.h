#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "KraterSpeaker.h"
#include "KraterTool.generated.h"

class UKraterBeam;
class UStaticMesh;
class UStaticMeshComponent;

/** The sound a tool makes while it runs, and how loudly rock breaks up under it. */
struct FKraterHum
{
	EKraterSound Sound = EKraterSound::Drill;
	float Volume = 0, Pitch = 1, Grind = 0;
};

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

	/** How fast its motor or beam runs, from 0 to 1. */
	float GetRun() const { return Run; }
	/** Whether a tool of this level is swung by hand and has nothing in it that runs. */
	static bool IsShovel(int32 Level) { return Level < FirstDrill; }
	/** How a tool sounds. Strain is how hard the ground is for it, from 0 to 1. */
	static FKraterHum Hum(int32 Level, float Run, float Strain);

private:
	static constexpr int32 FirstDrill = 3, FirstBeam = 7;

	/** The models, two of each kind of tool, made by make_shovel.py, make_drill.py and make_cutter.py in tools/asset-pipeline. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMesh>> Shovels;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMesh>> Drills;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMesh>> Cutters;
	/** What turns in front of a drill, and round the barrel of a cutter. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> DrillBit;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> CutterRing;

	UPROPERTY(Transient)
	TArray<TObjectPtr<USceneComponent>> Parts;
	/** Turns while a drill or a cutter works. */
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> Bit;
	UPROPERTY(Transient)
	TObjectPtr<UKraterBeam> Beam;

	int32 Level = 0;
	/** How fast it runs, from 0 to 1. */
	float Run = 0;
	float Time = 0;
};
