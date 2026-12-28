#pragma once

#include "CoreMinimal.h"
#include "KraterStarWork.generated.h"

class UKraterTuning;

/**
 * What the lit heart does to the moon, without its looks. It quakes, everybody has some time to go home, and then nobody is up there any more.
 * Implements docs/superpowers/specs/2026-12-28-star-design.md, "Deprem" and "Süre".
 */
USTRUCT()
struct FKraterStarWork
{
	GENERATED_BODY()

	enum EState : uint8
	{
		/** The heart sleeps. */
		Calm,
		/** The heart burns and the moon breaks. The ring only leads home. */
		Quakes,
		/** Everybody is home, and the ring is out. */
		Empty
	};

	UPROPERTY(SaveGame)
	uint8 State = Calm;
	/** When it came into this state, by the clock that all players share. A save does not have it: there all of it was long ago. */
	UPROPERTY()
	double Since = -1e6;

	/** The quake begins. False when it had begun before. */
	bool Begin(double Now);
	/** Ends the quake once nobody is up there or the time is over. True when it did: whoever is still there has to be fetched. */
	bool Finish(bool bSomebodyThere, double Now, const UKraterTuning& Tuning);

	/** Seconds that are left to go home. */
	float GetLeft(double Now, const UKraterTuning& Tuning) const;
	/** How hard it quakes, from 0 to 1. It begins gently. */
	float GetStrength(double Now, const UKraterTuning& Tuning) const;
};
