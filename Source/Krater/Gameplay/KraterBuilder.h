#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "KraterGear.h"
#include "KraterMoleWork.h"
#include "KraterBuilder.generated.h"

class AKraterBelt;
class AKraterBore;
class AKraterGate;
class AKraterGround;
class AKraterHoist;
class AKraterMole;
class AKraterNest;
class AKraterShaker;

/** Puts bought machines up: shows where the one in hand would stand, and builds it there. Shows the moles where to dig, and where a lamp or a mirror would hang, in the same way. */
UCLASS()
class UKraterBuilder : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Takes a machine that waits to be built into the hand: the kind after the one in it, or this kind if there is one. Does nothing when there is none. */
	void Take(int32 Wanted = INDEX_NONE);
	/** Takes an EKraterGear into the hand. Does nothing when there is none. */
	void TakeGear(int32 Wanted);
	/** Takes the next of the crew's moles, to show it where to dig. False when none stands. */
	bool Guide();
	/** Shows where a drone would bring a drill that has stopped. */
	void Move(AKraterBore& Bore);
	/** The drill that is being shown its next place, if there is one. */
	AKraterBore* GetMoved() const { return Moved; }
	void PutAway();
	bool IsBuilding() const { return InHand != INDEX_NONE || Gear != INDEX_NONE || Guided || Moved; }
	/** The kind of machine in the hand, or INDEX_NONE. */
	int32 GetInHand() const { return InHand; }
	/** The EKraterGear in the hand, or INDEX_NONE. */
	int32 GetGear() const { return Gear; }
	/** The mole that is being shown a place, if there is one. */
	AKraterMole* GetGuided() const { return Guided; }
	/** Where it would dig to, in the field's metres. */
	const FVector& GetTarget() const { return Target; }
	/** Puts a mole's mark further under the place that is looked at, or less far, in metres. */
	void Deepen(double Metres);
	/** Swings the boom to the next side. */
	void Turn() { Side = Side >= 1 ? -1 : Side + 1; }
	/** The side the boom is swung to: -1, 0 or 1. */
	int32 GetSide() const { return Side; }
	/** Moves the preview to where the player looks. The eye is in the world, the feet are in metres. */
	void Look(const FVector& Eye, const FVector& Way, const FVector& Feet, const AKraterGround& Ground);
	/** Whether the gate is in the hand and the place of its end in the camp is still to be chosen. */
	bool WantsCamp() const;
	/** Keeps the place that is shown for that end. The other one comes next. */
	void KeepCamp();
	/** The place of that end: X and Y in metres, Z the degrees that its front looks. */
	const FVector& GetCamp() const { return Camp; }
	/** In the host's game: builds one of the machines that wait where somebody looks, with the boom swung to a side, and a gate's other end at Camp. Gives the reason why it cannot be there, or an empty line. */
	FString BuildAt(int32 Machine, int32 NewSide, const FVector& NewCamp, const FVector& Eye, const FVector& Way, const FVector& Feet, const AKraterGround& Ground);
	/** In the host's game: sends a drone to bring a drill where somebody looks. Gives the reason why it cannot stand there, or an empty line. */
	FString MoveTo(AKraterBore& Bore, const FVector& Eye, const FVector& Way, const FVector& Feet, const AKraterGround& Ground);
	/** Finds the place for one of an EKraterGear where an eye in the world looks. Gives the reason why it cannot be there, or an empty line. */
	const TCHAR* PlanGear(int32 Kind, const FVector& Eye, const FVector& Way, const AKraterGround& Ground, FKraterLamp& OutLamp) const;
	/** Why it cannot be there, or empty when it can. */
	const FString& GetProblem() const { return Problem; }
	/** What is worth knowing about this place, or empty. */
	const FString& GetNote() const { return Note; }

protected:
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	/** Why the gate's end cannot be at this place in the camp, or null. */
	const TCHAR* GetCampProblem(const FVector& Place) const;
	/** Builds the one in the hand where it is shown. */
	void Build();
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
	UPROPERTY(Transient)
	TObjectPtr<AKraterBore> Moved;
	FVector Target = FVector::ZeroVector;
	/** How far its end is under the place that is looked at, in metres. Below zero until the first mole is sent. */
	double Depth = -1;
	int32 InHand = INDEX_NONE;
	int32 Gear = INDEX_NONE;
	int32 Side = 0;
	/** Where on the ring the hopper is that the belt in the hand would go to. */
	double BeltTo = 0;
	FVector Camp = FVector::ZeroVector;
	bool bHasCamp = false;
	FString Problem;
	FString Note;
};
