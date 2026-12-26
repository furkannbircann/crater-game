#pragma once

#include "CoreMinimal.h"
#include "KraterFuel.generated.h"

class UKraterTuning;

/**
 * A player's tank: how full it is, and what becomes of a robot whose tank is empty.
 * It burns under the crater floor, faster the deeper one is and with the jetpack, and fills up by itself above.
 * Implements docs/superpowers/specs/2026-12-26-fuel-design.md.
 */
USTRUCT()
struct FKraterFuel
{
	GENERATED_BODY()

	/** From 0 to 1. A share and not an amount, so whoever is new, or comes from a save without a tank, has a full one. */
	UPROPERTY(SaveGame)
	float Full = 1;
	/** Seconds until a robot that ran dry works again, or zero. */
	UPROPERTY()
	float Sleep = 0;

	/** Whether the robot ran dry and does nothing. */
	bool IsOut() const { return Sleep > 0; }
	/** How dark it is before the eyes of a player whose robot ran dry, from 0 to 1. */
	float GetDark(const UKraterTuning& Tune) const;

	/** Lets time go by at a depth in metres, with this many units in a full tank. True at the moment when a robot that ran dry has to be taken home: it is as dark as it gets, and the tank is full again. */
	bool Step(float Depth, bool bJets, double Tank, const UKraterTuning& Tune, float DeltaSeconds);

	/** Units that burn in a second. */
	static double Rate(float Depth, bool bJets, const UKraterTuning& Tune);
	/** The share of a tank that takes a player straight up from a depth, with some to spare. Rise is the jetpack's metres a second. Zero where nothing burns. */
	static float WayHome(float Depth, double Tank, double Rise, const UKraterTuning& Tune);
	/** Seconds from one warning to the next: the less there is of what the way home takes, the sooner. */
	static float Pause(float Full, float Home, const UKraterTuning& Tune);
};
