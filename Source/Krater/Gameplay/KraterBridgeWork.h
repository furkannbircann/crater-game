#pragma once

#include "CoreMinimal.h"
#include "KraterHoistWork.h"

/**
 * Where a bridge crane stands and where it may stop, without its looks. It is a hoist whose boom goes on to the opposite rim.
 * Implements docs/superpowers/specs/2026-12-27-bridge-crane-design.md, "Kurallar".
 */
struct FKraterBridgeWork
{
	/** How far its two feet are from each other, in metres. */
	static constexpr double Long = 2 * (KraterRing::Half - 1.8);
	/** The control post, to the side and inward from the foot with the hopper. */
	static constexpr double PostSide = 2.3, PostIn = 0.6;

	/** Tells whether the bucket may not come down at a place. */
	using FBlocked = TFunctionRef<bool(const FVector2D&)>;

	/** The spot nearest to where the player aims, with the bucket at the free stop nearest to the middle of the pit. */
	static FKraterHoistSpot Plan(const FVector2D& Aim, const UKraterTuning& Tuning, FBlocked Blocked);
	/** Where its other foot stands. */
	static FVector2D GetFarFoot(const FKraterHoistSpot& Spot) { return Spot.Stand + GetInward(Spot) * Long; }
	/** Where that is along the ring. */
	static double GetFarAlong(const FKraterHoistSpot& Spot) { return KraterRing::Nearest(Spot.Hopper + GetInward(Spot) * KraterRing::Side); }
	/** Where the control post stands. */
	static FVector2D GetPost(const FKraterHoistSpot& Spot);
	/** Why no bridge can stand here, or null when one can. */
	static const TCHAR* Problem(const FKraterHoistSpot& Spot, const FVector& Player, TConstArrayView<double> Others);

	/** How far its stops are from the foot with the hopper, in metres. */
	static TArray<double> GetStops(const UKraterTuning& Tuning);
	/** Sends the bucket to the next free stop, away from the control post or back towards it. False when there is none in that direction. */
	static bool Advance(FKraterHoistSpot& Spot, FKraterHoistWork& Work, bool bBack, const UKraterTuning& Tuning, FBlocked Blocked);

private:
	static FVector2D GetInward(const FKraterHoistSpot& Spot) { return (Spot.Stand - Spot.Hopper).GetSafeNormal(); }
};
