#pragma once

#include "CoreMinimal.h"
#include "Components/PoseableMeshComponent.h"
#include "KraterGait.h"
#include "KraterRobot.generated.h"

class UMaterialInstanceDynamic;
class UStaticMeshComponent;

/**
 * The robot that the others see in a player's place. Its model is one of the designs in the tuning, all of which move by the same FKraterGait.
 * Implements docs/superpowers/specs/2026-12-25-coop-design.md, "Robot".
 */
UCLASS()
class UKraterRobot : public UPoseableMeshComponent
{
	GENERATED_BODY()

public:
	UKraterRobot();
	virtual void TickComponent(float DeltaSeconds, ELevelTick Kind, FActorComponentTickFunction* Function) override;

	/** Puts on one of the designs, by its number in the tuning. */
	void Wear(int32 Design);
	/** The model of a design. A number that this game does not know, from a friend with a newer one, gives the first. */
	static USkeletalMesh* FindDesign(int32 Design);

	/** Where the light of its lamp comes from, from the bone of the head. */
	static const FVector Lens;

	/** What it does now. Where it stands and which way it looks it sees by its own place. */
	FKraterMotion Motion;
	double DanceTime = -1;
	int32 DanceStyle = 0;
	/** The height of the ground at a place in the world, near the height of that place. */
	TFunction<double(const FVector&)> Height;
	/** What the hands hold hangs here, where a player's eye would be for it, and these are its handles there. */
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> Holder;
	FTransform Handles[2];
	/** Whether it moves within what it hangs on, at whatever size it has there, and not in the world. Its velocity and the heights are then for a robot of full size. */
	bool bInside = false;
	/** The middle of the round world that it walks on, if it does. The rules of its gait stay those of flat ground: what it walks over is rolled out before it. */
	TOptional<FVector> Middle;
	/** How hard the jetpack burns, from 0 to 1. */
	float Jet = 0;
	/** How bright its lamp is, from 0 to 1. */
	float Lamp = 1;
	/** Where it is seen from, in the world: its flames turn to that. */
	FVector Eye = FVector::ZeroVector;

	/** A bone that is not drawn, with all that hangs on it: its owner puts something else there. */
	int32 Without = INDEX_NONE;
	/** Where its bones are, from the ground between its feet, whether they are drawn or not. */
	const FKraterBones& GetShape() const { return Shape; }

	const FKraterGait& GetGait() const { return Gait; }
	/** Whether it has a model that it can move. */
	bool IsReady() const { return bReady; }

private:
	UPROPERTY(Transient)
	TObjectPtr<class UKraterGiantHand> DanceHands[2];
	void PoseDance();
	void AddFlames();
	/** Where it is on the rolled out ground, once it has moved round the middle. */
	void RollOut();

	FKraterGait Gait;
	/** How the rolled out ground lies in the world where it stands, its place on that, and the one in the world it was at a moment ago. */
	FQuat Rolled = FQuat::Identity;
	FVector OnFlat = FVector::ZeroVector, WasAt = FVector::ZeroVector;
	bool bRolled = false;
	FKraterBones Rest, Shape;
	/** The model's own numbers for its bones, and the bones that they hang on. */
	int32 Index[EKraterBone::Count] = {}, Above[EKraterBone::Count] = {};
	bool bReady = false;
	/** A sheet of fire under each nozzle. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Flames;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Fires;
	UPROPERTY()
	TObjectPtr<UStaticMesh> Sheet;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> FirePaint;
	/** What the glass of its lamp is made of while that is not at its brightest. */
	UPROPERTY()
	TObjectPtr<UMaterialInterface> GlassPaint;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Glass;
	/** The material of its model whose name ends in Lamp, or none. */
	int32 GlassSlot = INDEX_NONE;
};
