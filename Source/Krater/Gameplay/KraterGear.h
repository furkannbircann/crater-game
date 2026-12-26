#pragma once

#include "CoreMinimal.h"
#include "KraterGear.generated.h"

class FKraterField;
class UKraterTuning;

/** What the gear shop sells: things that are bought in numbers and taken along. A save keeps them by their place here, so a new one goes to the end. */
namespace EKraterGear
{
	enum Type : int32 { Lamp, Count };
}

/** A lamp that hangs on the ground, in the field's metres. */
USTRUCT()
struct FKraterLamp
{
	GENERATED_BODY()

	/** Where it touches the ground. */
	UPROPERTY(SaveGame)
	FVector Place = FVector::ZeroVector;
	/** The way straight out of the ground there. */
	UPROPERTY(SaveGame)
	FVector Out = FVector::UpVector;

	bool operator==(const FKraterLamp& Other) const = default;
	/** Whether there is ground for its spikes. */
	bool Holds(const FKraterField& Field, const UKraterTuning& Tuning) const;
};

/**
 * The gear of the crew: what waits to be used, and the lamps that hang. A lamp is never lost, it is one or the other.
 * Implements docs/superpowers/specs/2026-12-26-gear-design.md, "Kurallar".
 */
USTRUCT()
struct FKraterGear
{
	GENERATED_BODY()

	/** Bought and not in use. */
	UPROPERTY(SaveGame)
	int32 Held[EKraterGear::Count] = {};
	UPROPERTY(SaveGame)
	TArray<FKraterLamp> Lamps;
	/** How many lamps have lost their ground since the game began, so that every game can tell its player. */
	UPROPERTY()
	int32 Fallen = 0;

	/** How many there are of it, those in use included. */
	int32 GetOwned(int32 Gear) const { return Held[Gear] + (Gear == EKraterGear::Lamp ? Lamps.Num() : 0); }
	/** Money for one more, or nothing when the crew has all it may have. */
	TOptional<double> Price(int32 Gear, const UKraterTuning& Tuning) const;
	bool CanBuy(int32 Gear, double Money, const UKraterTuning& Tuning) const;
	/** Pays for one more and takes it. Changes nothing when the money is short. */
	bool Buy(int32 Gear, double& Money, const UKraterTuning& Tuning);

	/** Finds the place for a lamp where an eye looks. Gives the reason why it cannot be there, or an empty line. With no ground in reach the lamp floats ahead of the eye. */
	const TCHAR* PlanLamp(const FKraterField& Field, const FVector& Eye, const FVector& Way, const UKraterTuning& Tuning, FKraterLamp& OutLamp) const;
	/** Hangs one of those that are held. */
	void Hang(const FKraterLamp& Lamp);
	/** The hanging lamp that an eye looks at, or INDEX_NONE. It does not see through the ground. */
	int32 FindLamp(const FKraterField& Field, const FVector& Eye, const FVector& Way, const UKraterTuning& Tuning) const;
	/** Takes a hanging lamp off, to those that are held. */
	void TakeOff(int32 Lamp);
	/** Takes off the lamps that nothing holds any more, and says how many. */
	int32 Shed(const FKraterField& Field, const UKraterTuning& Tuning);
};
