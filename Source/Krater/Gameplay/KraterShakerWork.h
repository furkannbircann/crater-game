#pragma once

#include "CoreMinimal.h"

class FKraterField;
class UKraterTuning;

/** What a shaker can do at a level. */
struct FKraterShakerPower
{
	/** How far around its foot it breaks the ground up, in metres, and the seconds it winds its weight up for that. */
	double Radius = 0, Wind = 0;
	/** The hardest layer it breaks up. */
	int32 MaxLayer = 0;

	static FKraterShakerPower At(int32 Level, const UKraterTuning& Tuning);
};

/** How a shaker rests on the ground. In metres and degrees. */
struct FKraterShakerStand
{
	/** Half its width, how tall it is, and the room its rod needs above it when the weight is up. */
	static constexpr double Half = 0.65, Tall = 2.6, Room = 3.8;

	/** The middle of its foot. */
	FVector Foot = FVector::ZeroVector;
	/** How far it leans forward along X and to the side along Y. */
	FVector2D Lean = FVector2D::ZeroVector;
	/** How much higher the ground is under one side of it than under the other. A wall in its way counts as steep. */
	double Slope = 0;

	/** Lets it down onto the ground below a place: it leans with the ground and nothing of the ground comes through its foot. */
	static FKraterShakerStand On(const FKraterField& Field, const FVector& From);

	/** Why no shaker can stand like this, or null when one can. Others are the feet of the shakers that stand, Buckets the places where buckets come down. */
	const TCHAR* Problem(const FKraterField& Field, const FVector& Player, TConstArrayView<FVector> Others, TConstArrayView<FVector2D> Buckets) const;
	/** Whether a hoist's bucket that comes down here would hit it. */
	bool IsUnder(const FVector2D& Bucket) const { return FVector2D::Distance(FVector2D(Foot), Bucket) < 1.7; }
};

/**
 * A shaker's round, without its looks: it winds its weight up, waits at the top until there is firm ground to break, and lets it fall.
 * Implements design/game-brief.md, Features: "Kademeli otomasyon".
 */
struct FKraterShakerWork
{
	/** Seconds the weight falls. */
	static constexpr double Drop = 0.26;

	/** Where the weight is, from 0 on the anvil to 1 at the top. */
	double Weight = 0;
	bool bFalls = false;
	/** Whether it is wound up and finds nothing to break. */
	bool bWaits = false;

	/** Goes on for a moment. HasWork is asked now and then while it is wound up. True in the moment it strikes. */
	bool Run(double Seconds, const FKraterShakerPower& Power, TFunctionRef<bool()> HasWork);

private:
	double Falling = 0;
	double UntilLook = 0;
};
