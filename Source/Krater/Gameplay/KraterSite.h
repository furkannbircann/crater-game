#pragma once

#include "CoreMinimal.h"
#include "KraterStand.h"

class FKraterField;
class UKraterTuning;

/** Something long that is in the air over the pit, from one end to the other. In metres. */
struct FKraterBeam
{
	FVector2D From, To;

	/** Metres to a place, or to another one where they come nearest. */
	double Away(const FVector2D& Place) const;
	double Away(const FKraterBeam& Other) const;
};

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
	/** The feet of the gates, of the drones' nests, of the asteroid catchers, and the posts of the orbital lasers. */
	TArray<FVector> Gates, Nests, Catchers, Lasers;
	/** The feet of the gates' rings on the surface. */
	TArray<FVector> Yard;
	/** Where the giant's crystal comes down or lies, while there is one. */
	TOptional<FVector> Crystal;
	/** The booms of the hoists, and the bridges of the bridge cranes. */
	TArray<FKraterBeam> Booms, Bridges;

	/** Aim is where the player looks, Seen the drill that is in the way of that look, or INDEX_NONE. */
	FKraterPlan PlaceShaker(const FKraterField& Field, const FVector& Aim, const FVector& Player, int32 Seen = INDEX_NONE) const;
	/** Seen is the shaker that is in the way of the look, or INDEX_NONE. */
	FKraterPlan PlaceBore(const FKraterField& Field, const FVector& Aim, const FVector& Player, int32 Seen = INDEX_NONE) const;
	/** Where a drone can put a drill down that is taken from another place, with a shaker on top of it or without. */
	FKraterPlan PlaceHauled(const FKraterField& Field, const FVector& Aim, const FVector& Player, bool bRider) const;
	/** A gate looks at the player who builds it. */
	FKraterPlan PlaceGate(const FKraterField& Field, const FVector& Aim, const FVector& Player, const UKraterTuning& Tuning) const;
	/** The gate's ring on the surface stands anywhere round the pit and looks at the player who builds it, or along the edge of the pit when it is before the furnace. */
	FKraterPlan PlaceCamp(const FVector& Aim, const FVector& Player) const;
	/** Why that ring cannot be here, or null when nothing of the pit's is in its way. X and Y are its place, Z the degrees its front looks. */
	const TCHAR* CampProblem(const FVector& Camp) const;
	/** A nest stands on the crater floor, behind the belts, and looks at the pit. */
	FKraterPlan PlaceNest(const FVector& Aim, const FVector& Player) const;
	/** An asteroid catcher stands where a nest can too. */
	FKraterPlan PlaceCatcher(const FVector& Aim, const FVector& Player) const;
	/** The post of an orbital laser stands in the pit, with nothing of the others in its circle, however deep. */
	FKraterPlan PlaceLaser(const FKraterField& Field, const FVector& Aim, const FVector& Player) const;
	/** Why no bucket can come down here, or null when one can. */
	const TCHAR* BucketProblem(const FVector2D& Bucket) const;
	/** Why no hoist can have its boom here, or null when one can. */
	const TCHAR* BoomProblem(const FKraterBeam& Boom) const;
	/** Why no bridge can go through here, or null when one can. */
	const TCHAR* BridgeProblem(const FKraterBeam& Bridge) const;

	/**
	 * Where a machine goes on that is stuck: the nearest of the highest places that Plan finds nothing wrong with and that have ground under them which it
	 * gets through, up to the layer Hardest. It keeps away from the walls and the corners of the pit. Nothing when the pit has none.
	 */
	static TOptional<FKraterStand> FindHighest(const FKraterField& Field, const FVector& From, int32 Hardest, TFunctionRef<FKraterPlan(const FVector& Aim)> Plan);

	/** How many metres round their middle a nest, an asteroid catcher and a gate take, to their corners. */
	static const double NestRound, CatcherRound;
	static constexpr double GateRound = 1.4;
	/** Whether something that stands or hangs here is right over a drill's deck. */
	static bool IsOver(const FVector& Bore, const FVector2D& Place) { return FVector2D::Distance(FVector2D(Bore), Place) < 0.4; }

private:
	/** A place behind the belts for a machine of this half width. */
	FKraterPlan PlaceBehind(const FVector& Aim, const FVector& Player, double Half) const;
	/** Whether a machine that takes this many metres to every side of its middle comes into the circle of a laser. */
	bool IsBurnt(const FVector2D& Place, double Metres) const;
};
