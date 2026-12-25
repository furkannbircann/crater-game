#pragma once

#include "CoreMinimal.h"
#include "KraterStock.generated.h"

class UKraterTuning;

/** The machines the seller keeps. */
namespace EKraterMachine
{
	enum Type : int32 { Hoist, Belt, Shaker, Bore, Mole, Count };
}

/**
 * Which machines the crew has unlocked, how many it owns and how many wait to be built.
 * Implements design/game-brief.md, Features: "Makine satıcısı".
 */
USTRUCT()
struct FKraterStock
{
	GENERATED_BODY()

	/** Whether its lock is open. */
	UPROPERTY(SaveGame)
	uint8 bOpen[EKraterMachine::Count] = {};
	/** Standing ones included. */
	UPROPERTY(SaveGame)
	int32 Owned[EKraterMachine::Count] = {};
	/** Bought and not standing. */
	UPROPERTY(SaveGame)
	int32 Held[EKraterMachine::Count] = {};

	/** Money for one more machine when this many are owned, or nothing when that is all of them. */
	static TOptional<double> BuildPrice(int32 Machine, int32 Already, const UKraterTuning& Tuning);

	/** Money for the next step: the lock while it is shut, then one more machine. */
	TOptional<double> Price(int32 Machine, const UKraterTuning& Tuning) const;

	/** Pays for the next step and takes it. Changes nothing when the money is short. */
	bool Buy(int32 Machine, double& Money, const UKraterTuning& Tuning);
};
