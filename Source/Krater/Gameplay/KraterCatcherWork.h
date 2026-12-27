#pragma once

#include "CoreMinimal.h"
#include "KraterLoad.h"
#include "KraterCatcherWork.generated.h"

class UKraterTuning;

/** What an asteroid catcher can do at a level. */
struct FKraterCatcherPower
{
	/** Seconds from one stone to the next, the kilos of a stone and what the furnace pays for it at first, and the kilos its hopper takes. */
	double Time = 60, Kg = 0, Value = 0, Cap = 0;

	static FKraterCatcherPower At(int32 Level, const UKraterTuning& Tuning);
};

/**
 * An asteroid catcher's round, without its looks. All of it follows from what it began and when, by a clock that all games share: that is all a friend's game
 * has to be told.
 *
 *   Waits  -> Falls   a stone comes into sight         -> Grinds when it is in the claws
 *   Grinds -> Waits   when its load is in the hopper
 *   Grinds -> Full    when there is no room for another -> Waits when there is again
 *
 * Implements docs/superpowers/specs/2026-12-27-sky-machines-design.md, "Asteroit yakalayıcı: kurallar".
 */
USTRUCT()
struct FKraterCatcherWork
{
	GENERATED_BODY()

	enum EState { Waits, Falls, Grinds, Full };

	/** How far off a stone comes into sight, in metres. */
	static constexpr double Sight = 170;

	UPROPERTY()
	uint8 State = Waits;
	/** When it began with this. */
	UPROPERTY()
	double Began = 0;
	/** How many stones have come. Each comes from a side of its own. */
	UPROPERTY()
	int32 Stones = 0;
	UPROPERTY(SaveGame)
	FKraterLoad Hopper;

	/** Begins to wait for the first stone. */
	void Start(double Now);
	/** Goes on up to a moment of its clock. */
	void Run(double Now, const FKraterCatcherPower& Power, const UKraterTuning& Tuning);
	/** How far it is with what it does, from 0 to 1. */
	double GetShare(double Now, const FKraterCatcherPower& Power, const UKraterTuning& Tuning) const;
	/** Where a stone is when it has come this share of its way, counted from the claws, in metres. It comes down on a straight line and is braked all the way. */
	FVector GetStone(double Share) const;

private:
	/** The seconds that what it does takes. */
	double Takes(const FKraterCatcherPower& Power, const UKraterTuning& Tuning) const;
};
