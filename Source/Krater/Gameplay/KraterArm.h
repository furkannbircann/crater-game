#pragma once

#include "CoreMinimal.h"
#include "Components/PoseableMeshComponent.h"
#include "KraterArm.generated.h"

class UKraterGiantHand;

/**
 * The player's own left arm, before their eyes, while they do what the giant did: the arm of the robot that they are, with fingers that can open.
 * Implements docs/superpowers/specs/2026-12-29-small-world-design.md, "Oyuncu ne yaşar", 2.
 */
UCLASS()
class UKraterArm : public UPoseableMeshComponent
{
	GENERATED_BODY()

public:
	UKraterArm();

	/** Holds something between the tips of its thumb and index finger there, in the world, and comes from that shoulder. Open is from 0 with the tips together to 1. */
	void Reach(int32 Design, const FVector& Tips, const FVector& Shoulder, double Open);
	void PutAway();

	/** Where the wrist is for that, and how the hand is turned: X along the fingers, Z out of its back. */
	static FTransform GetWrist(const FVector& Tips, const FVector& Shoulder);

private:
	UPROPERTY(Transient)
	TObjectPtr<UKraterGiantHand> Hand;
	int32 Worn = INDEX_NONE;
};
