#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "KraterBuilder.generated.h"

class AKraterGround;
class AKraterHoist;

/** Puts bought machines up: shows where the one in hand would stand, and builds it there. */
UCLASS()
class UKraterBuilder : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Takes a machine that waits to be built into the hand. Does nothing when there is none. */
	void Take();
	void PutAway();
	bool IsBuilding() const { return bBuilding; }
	/** Swings the boom to the next side. */
	void Turn() { Side = Side >= 1 ? -1 : Side + 1; }
	/** Moves the preview to where the player looks. The eye is in the world, the feet are in metres. */
	void Look(const FVector& Eye, const FVector& Way, const FVector& Feet, const AKraterGround& Ground);
	/** Builds it. False when it cannot stand there. */
	bool Build();
	/** Why it cannot stand there, or empty when it can. */
	const FString& GetProblem() const { return Problem; }

protected:
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	UPROPERTY(Transient)
	TObjectPtr<AKraterHoist> Shown;
	bool bBuilding = false;
	int32 Side = 0;
	FString Problem;
};
