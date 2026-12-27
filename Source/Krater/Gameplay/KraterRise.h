#pragma once

#include "CoreMinimal.h"
#include "KraterLoad.h"

/**
 * The dust of what was sold, on its way from the furnace's chimney up into the moon. Only for the eye.
 * Implements docs/superpowers/specs/2026-12-27-moon-design.md, "Satışın toz izi".
 */
struct FKraterRise
{
	/** Seconds that dust goes on coming out of the chimney. Below zero it is how long none has come. */
	float Left = -5;

	/** Throws on what was sold. Crystals alone give no dust. True when the chimney gave none for a while, so that a belt is not heard over and over. */
	bool Feed(const FKraterLoad& Load);
	/** The layer whose colour the next puff has, for a number from 0 to 1. What was sold last is the most likely one. */
	int32 Pick(float Luck);
	/** Where a puff is at this share of its way, from 0 to 1. It climbs first, by this many centimetres, and then turns towards the moon. */
	static FVector PlaceAt(const FVector& Chimney, const FVector& Moon, float Share, double Climb = 900);

private:
	float Mix[UE_ARRAY_COUNT(FKraterLoad::Ground)] = {};
};
