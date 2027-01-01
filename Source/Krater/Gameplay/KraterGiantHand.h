#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "KraterGiantHand.generated.h"

class UStaticMesh;
class UStaticMeshComponent;

/**
 * The left hand of the giant while it gives its crystal: a palm and five fingers of three joints, which can open. The hand of a robot is one piece, made to hold a tool.
 * It has the size of a robot's hand and its wrist at its origin, the knuckles along X, the thumb along Y and its back up. Made by make_giant_hand.py in tools/asset-pipeline.
 */
UCLASS()
class UKraterGiantHand : public USceneComponent
{
	GENERATED_BODY()

public:
	UKraterGiantHand();
	virtual void OnRegister() override;

	static constexpr int32 Fingers = 5, Joints = 3;
	/** Where every joint is, from the thumb to the little finger, with its next one along X: from 0 with the tips of the thumb and the index finger together to 1 wide open. */
	static void Bend(double Open, TArray<FTransform>& OutJoints, TConstArrayView<FVector> Directions = {});
	/** Between those two tips when they are together. */
	static const FVector Pinch;

	void SetOpen(double Open, TConstArrayView<FVector> Directions = {});

private:
	UPROPERTY()
	TObjectPtr<UStaticMesh> PalmModel;
	UPROPERTY()
	TObjectPtr<UStaticMesh> JointModel;
	UPROPERTY()
	TObjectPtr<UStaticMesh> TipModel;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Parts;
};
