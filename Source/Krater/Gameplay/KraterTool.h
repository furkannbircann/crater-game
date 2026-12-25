#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "KraterSpeaker.h"
#include "KraterTool.generated.h"

class UKraterBeam;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;

/** The sound a tool makes while it runs, and how loudly rock breaks up under it. */
struct FKraterHum
{
	EKraterSound Sound = EKraterSound::Drill;
	float Volume = 0, Pitch = 1, Grind = 0;
};

/** Where the hand holds a tool, in the camera's own directions and centimetres. */
struct FKraterPose
{
	FVector Place = FVector::ZeroVector;
	/** Pitch, yaw and roll in degrees. */
	FVector Turn = FVector::ZeroVector;
	/** Degrees the head goes along with it, up above zero. */
	double Nod = 0;

	/** The shovel between two bites. At 0 the blade goes in; then it pries, lifts, throws the ground aside and draws back, and at 1 it goes in again. On ground that is too hard it bounces off. */
	static FKraterPose Swing(float Phase, bool bBounce);
};

/** What the tool is doing. */
struct FKraterWork
{
	/** How much of the time from the last bite to the next has gone by, from 0 to 1. */
	float Phase = 1;
	/** Whether the last bite reached the ground, and whether another one follows. */
	bool bCutting = false, bGoingOn = false;
	/** Whether it took nothing away. */
	bool bBounce = false;
	/** How hard the ground is for the tool, from 0 to 1. */
	float Strain = 0;
	/** Where it cuts, and the colour of what it cuts. */
	FVector Target = FVector::ZeroVector;
	FLinearColor Soil = FLinearColor::Black;
};

/** The tool in the player's hand: a shovel, then a drill, then a cutter with a beam. It looks different at every level. */
UCLASS()
class UKraterTool : public USceneComponent
{
	GENERATED_BODY()

public:
	UKraterTool();

	/** Puts another tool in the hand: the player's own, or one that is seen in the hands of somebody else. Does nothing when it is there already. */
	void Hold(int32 NewLevel, bool bNewSeen = false);
	/** Where the left or the right hand holds it, from what it hangs on: X out of the palm, and Y along the handle from the index finger to the little one. */
	FTransform GetHandle(int32 Hand) const;

	/** Moves it with the work, and lets a beam reach to the ground. */
	void Work(const FKraterWork& Now, float DeltaSeconds);
	/** How the head moves with the work. */
	const FRotator& GetNod() const { return Nod; }

	/** How fast its motor or beam runs, from 0 to 1. */
	float GetRun() const { return Run; }
	/** The levels from which the tools have a motor, and from which they cut with a beam. */
	static constexpr int32 FirstDrill = 3, FirstBeam = 7;
	/** Whether a tool of this level is swung by hand and has nothing in it that runs. */
	static bool IsShovel(int32 Level) { return Level < FirstDrill; }
	/** How a tool sounds. Strain is how hard the ground is for it, from 0 to 1. */
	static FKraterHum Hum(int32 Level, float Run, float Strain);

private:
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

	/** The ground on the shovel. */
	UPROPERTY()
	TObjectPtr<UStaticMesh> ClodModel;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> Grit;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Clod;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> ClodPaint;

	UPROPERTY(Transient)
	TArray<TObjectPtr<USceneComponent>> Parts;
	/** Turns while a drill or a cutter works. */
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> Bit;
	UPROPERTY(Transient)
	TObjectPtr<UKraterBeam> Beam;

	int32 Level = 0;
	/** Whether it is in the hands of somebody else. */
	bool bSeen = false;
	/** How fast it runs, from 0 to 1. */
	float Run = 0;
	float Time = 0;
	/** How far the shovel has left its place of rest for the work, from 0 to 1. */
	float Busy = 0;
	/** Where the clod left the blade, in the camera's space. */
	FVector Thrown = FVector::ZeroVector;
	FRotator Nod = FRotator::ZeroRotator;
};
