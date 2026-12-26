#pragma once

#include "CoreMinimal.h"
#include "KraterStand.h"

class FKraterField;
class UKraterTuning;

/** Where a machine would stand, and whether it can. */
struct FKraterPlan
{
	FKraterStand Stand;
	/** Why it cannot stand there, or null when it can. */
	const TCHAR* Problem = nullptr;
	/** What is worth knowing about the place. */
	const TCHAR* Note = TEXT("");
};

/**
 * What stands in the pit already, and how the next machine fits in with it. A drill goes right under a bucket or a shaker, which it then carries on its deck.
 * All places are in the field's metres.
 */
struct FKraterSite
{
	/** The feet of the shakers and the automatic drills, and the places where buckets come down. */
	TArray<FVector> Shakers, Bores;
	TArray<FVector2D> Buckets;
	/** The feet of the gates, and of the drones' nests. */
	TArray<FVector> Gates, Nests;

	/** Aim is where the player looks, Seen the drill that is in the way of that look, or INDEX_NONE. */
	FKraterPlan PlaceShaker(const FKraterField& Field, const FVector& Aim, const FVector& Player, int32 Seen = INDEX_NONE) const;
	/** Seen is the shaker that is in the way of the look, or INDEX_NONE. */
	FKraterPlan PlaceBore(const FKraterField& Field, const FVector& Aim, const FVector& Player, int32 Seen = INDEX_NONE) const;
	/** A gate looks at the player who builds it. */
	FKraterPlan PlaceGate(const FKraterField& Field, const FVector& Aim, const FVector& Player, const UKraterTuning& Tuning) const;
	/** A nest stands on the crater floor, behind the belts, and looks at the pit. */
	FKraterPlan PlaceNest(const FVector& Aim, const FVector& Player) const;
	/** Why no bucket can come down here, or null when one can. */
	const TCHAR* BucketProblem(const FVector2D& Bucket) const;

	/** Whether something that stands or hangs here is right over a drill's deck. */
	static bool IsOver(const FVector& Bore, const FVector2D& Place) { return FVector2D::Distance(FVector2D(Bore), Place) < 0.4; }
};
