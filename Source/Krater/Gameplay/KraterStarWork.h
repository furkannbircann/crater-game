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
	/** Whether the wave of air has gone over the camp, and how many machines it broke. */
	UPROPERTY(SaveGame)
	bool bBlown = false;
	UPROPERTY(SaveGame)
	int32 Struck = 0;

	/** The quake begins. False when it had begun before. */
	bool Begin(double Now);
	/** Ends the quake once nobody is up there or the time is over. True when it did: whoever is still there has to be fetched. */
	bool Finish(bool bSomebodyThere, double Now, const UKraterTuning& Tuning);

	/** Seconds that are left to go home. */
	float GetLeft(double Now, const UKraterTuning& Tuning) const;
	/** Seconds for which the light is drawn into the moon and all is still, before the flash. */
	static constexpr float Still = 1.5f;
	/** Seconds since the moon began to burst, with the stillness first. Below zero as long as it does not. */
	float GetBurst(double Now, const UKraterTuning& Tuning) const;
	/** Whether only the crescent is left of the moon. */
	bool IsBroken(double Now, const UKraterTuning& Tuning) const { return GetBurst(Now, Tuning) >= Still; }
	/** How many metres the wave of air is past the camp's middle. Below zero as long as it comes. */
	float GetFront(double Now, const UKraterTuning& Tuning) const;
	/** How far the heart and the veins have joined to a star, from 0 to 1. */
	float GetJoin(double Now, const UKraterTuning& Tuning) const;
	/** How hard it quakes, from 0 to 1. It gets worse until the time is over. */
	float GetStrength(double Now, const UKraterTuning& Tuning) const;
	/** How much of the last hard shock is left, from 0 to 1, and which one it was. They come faster and faster. */
	float GetShock(double Now, const UKraterTuning& Tuning, int32& Nth) const;
};
