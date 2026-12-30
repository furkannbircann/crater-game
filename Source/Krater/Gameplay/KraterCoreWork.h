#pragma once

#include "CoreMinimal.h"
#include "KraterField.h"
#include "KraterCoreWork.generated.h"

class AKraterDigger;
class UKraterTuning;

/**
 * Where the core of the world is, and who has it. All places are in the field's metres.
 * Implements docs/superpowers/specs/2026-12-27-labyrinth-design.md, "Çekirdek: kurallar".
 */
USTRUCT()
struct FKraterCoreWork
{
	GENERATED_BODY()

	enum EState : uint8
	{
		/** Nobody has come near it, and there is no room round it yet. */
		Hidden,
		/** It hangs in its room, behind the seal of the star labyrinth or freed of it. */
		Waits,
		Lies, Carried,
		/** On the stand in the camp, for good. */
		Stands
	};

	UPROPERTY(SaveGame)
	uint8 State = Hidden;
	/** The ground under it. While it is carried, about where its carrier's feet are. */
	UPROPERTY(SaveGame)
	FVector Place = FVector::ZeroVector;
	/** Whether somebody has seen it hanging in its room. Until then nobody is told of the seal. */
	UPROPERTY(SaveGame)
	bool bFound = false;
	/** Who carries it. A save has nobody: there it lies where they were. */
	UPROPERTY()
	TObjectPtr<AKraterDigger> Carrier;

	bool IsCarriedBy(const AKraterDigger* Who) const { return State == Carried && Who && Carrier == Who; }
	/** Whether it can be picked up: the seal has to be broken before the first time. */
	bool CanTake(bool bSealBroken) const { return State == Lies || (State == Waits && bSealBroken); }

	/** The middle of the room: near the middle of the pit, and away from the feet of the machines there. */
	static FVector ChooseRoom(TConstArrayView<FVector> Feet, const UKraterTuning& Tuning);
	/** The bite that makes it. */
	static FKraterBite CutRoom(const FVector& Middle, const UKraterTuning& Tuning);
	/** The core hangs in its room from now on. */
	void Find(const FKraterField& Field, const FVector& Middle);

	void Take(AKraterDigger* Who);
	/** It lies before somebody's feet, or right under them when there is no room before them. Way is the way they look. */
	void PutDown(const FKraterField& Field, const FVector& Feet, const FVector& Way);
	/** Falls when the ground under it has gone. True when it did. */
	bool Settle(const FKraterField& Field);
};
