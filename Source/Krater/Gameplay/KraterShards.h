#pragma once

#include "CoreMinimal.h"

/**
 * A piece of the burst moon. Where it is follows from the time alone, so all players see the same one without a word between their games.
 * Lengths are in half widths of the moon, seen from the crater: X on beyond the moon, Y to the right, Z up.
 * Implements docs/superpowers/specs/2026-12-28-star-design.md, "Patlama".
 */
struct FKraterShard
{
	/** The large ones, which are seen as rocks, and the crumbs that fly with them. */
	static constexpr int32 Large = 52, Small = 230;
	/** Seconds until the last of them is out of sight. */
	static constexpr float Lasts = 28;

	FVector From = FVector::ZeroVector, Way = FVector::ForwardVector, Axis = FVector::UpVector;
	/** Half widths of the moon in a second at first, half its own length, and turns in a second. */
	float Speed = 1, Size = 0.1f, Spin = 0.1f;
	/** Where in the moon it was: its share from the bottom, which tells its ground. */
	float Share = 0.5f;

	/** All of them, the large ones first. */
	static TArray<FKraterShard> Make();
	/** Where it is so many seconds after the flash. */
	FTransform At(float Seconds) const;
};
