#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "KraterMoleWork.h"
#include "KraterBuilder.generated.h"

class AKraterBelt;
class AKraterBore;
class AKraterGround;
class AKraterHoist;
class AKraterMole;
class AKraterShaker;

/** Puts bought machines up: shows where the one in hand would stand, and builds it there. Shows the moles where to dig in the same way. */
UCLASS()
class UKraterBuilder : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Takes a machine that waits to be built into the hand: the kind after the one in it, or this kind if there is one. Does nothing when there is none. */
	void Take(int32 Wanted = INDEX_NONE);
	/** Takes the next of the crew's moles, to show it where to dig. False when none stands. */
	bool Guide();
	void PutAway();
	bool IsBuilding() const { return InHand != INDEX_NONE || Guided; }
	/** The kind in the hand, or INDEX_NONE. */
	int32 GetInHand() const { return InHand; }
	/** The mole that is being shown a place, if there is one. */
	AKraterMole* GetGuided() const { return Guided; }
	/** Puts a mole's mark further under the place that is looked at, or less far, in metres. */
	void Deepen(double Metres);
	/** Swings the boom to the next side. */
	void Turn() { Side = Side >= 1 ? -1 : Side + 1; }
	/** Moves the preview to where the player looks. The eye is in the world, the feet are in metres. */
	void Look(const FVector& Eye, const FVector& Way, const FVector& Feet, const AKraterGround& Ground);
	/** Builds it, or sends the mole. False when it cannot be there. */
	bool Build();
	/** Why it cannot be there, or empty when it can. */
	const FString& GetProblem() const { return Problem; }
	/** What is worth knowing about this place, or empty. */
	const FString& GetNote() const { return Note; }

protected:
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	/** Takes away the preview, if there is one. */
	void Hide();
	/** Plans the mole's tunnel to under the place that is looked at. */
	void Show(const FVector& Eye, const FVector& Way, const AKraterGround& Ground);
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
	UPROPERTY(Transient)
	TObjectPtr<AKraterMole> Guided;
	FKraterMoleWay Tunnel;
	/** How far its end is under the place that is looked at, in metres. Below zero until the first mole is sent. */
	double Depth = -1;
	int32 InHand = INDEX_NONE;
	int32 Side = 0;
	/** Where on the ring the hopper is that the belt in the hand would go to. */
	double BeltTo = 0;
	FString Problem;
	FString Note;
};
