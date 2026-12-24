#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "KraterBuilder.generated.h"

class AKraterBelt;
class AKraterBore;
class AKraterGround;
class AKraterHoist;
class AKraterShaker;

/** Puts bought machines up: shows where the one in hand would stand, and builds it there. */
UCLASS()
class UKraterBuilder : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Takes a machine that waits to be built into the hand: the kind after the one in it, or this kind if there is one. Does nothing when there is none. */
	void Take(int32 Wanted = INDEX_NONE);
	void PutAway();
	bool IsBuilding() const { return InHand != INDEX_NONE; }
	/** The kind in the hand, or INDEX_NONE. */
	int32 GetInHand() const { return InHand; }
	/** Swings the boom to the next side. */
	void Turn() { Side = Side >= 1 ? -1 : Side + 1; }
	/** Moves the preview to where the player looks. The eye is in the world, the feet are in metres. */
	void Look(const FVector& Eye, const FVector& Way, const FVector& Feet, const AKraterGround& Ground);
	/** Builds it. False when it cannot stand there. */
	bool Build();
	/** Why it cannot stand there, or empty when it can. */
	const FString& GetProblem() const { return Problem; }
	/** What is worth knowing about this place, or empty. */
	const FString& GetNote() const { return Note; }

protected:
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	/** Takes away the preview, if there is one. */
	void Hide();
	/** The preview, as a machine of this class. */
	template <typename T>
	T* Show()
	{
		if (!Cast<T>(Shown))
		{
			Hide();
			Shown = GetWorld()->SpawnActor<T>();
		}
		return CastChecked<T>(Shown);
	}

	UPROPERTY(Transient)
	TObjectPtr<AActor> Shown;
	int32 InHand = INDEX_NONE;
	int32 Side = 0;
	/** Where on the ring the hoist stands that the belt in the hand would go to. */
	double BeltTo = 0;
	FString Problem;
	FString Note;
};
