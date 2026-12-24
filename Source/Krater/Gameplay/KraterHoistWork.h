#pragma once

#include "CoreMinimal.h"
#include "KraterLoad.h"

class UKraterTuning;

/** The square ring round the claim that the hoists stand on, measured along its edge in metres. */
namespace KraterRing
{
	inline constexpr double Half = 27, Side = Half * 2, Length = Side * 4;
	/** Where the furnace stands on it. */
	inline constexpr double Furnace = Half;

	/** A place on the ring, and the way from there into the pit. */
	FVector2D At(double Along, FVector2D& OutInward);
	/** The place on the ring nearest to a point. */
	double Nearest(const FVector2D& Point);
	/** The shorter way from one place to another, below zero when it runs backwards. */
	double Between(double From, double To);
	/** Why no machine can stand at a place, or null when one can. Others are the places of those that stand already. */
	const TCHAR* Problem(double Along, const FVector& Player, TConstArrayView<double> Others);
}

/** Where a hoist stands and where its bucket comes down. In metres. */
struct FKraterHoistSpot
{
	double Along = 0;
	FVector2D Stand = FVector2D::ZeroVector;
	FVector2D Hopper = FVector2D::ZeroVector;
	FVector2D Bucket = FVector2D::ZeroVector;
	/** Degrees the hoist is turned, and its boom on top of that. */
	double Face = 0;
	double BoomTurn = 0;

	/** The spot nearest to where the player aims. Turn is -1, 0 or 1: the boom to one side, straight in, or to the other. */
	static FKraterHoistSpot Plan(const FVector2D& Aim, int32 Turn, const UKraterTuning& Tuning);

	/** Why no hoist can stand here, or null when one can. */
	const TCHAR* Problem(const FVector& Player, TConstArrayView<double> Others) const;
};

/** What a hoist can do at a level. */
struct FKraterHoistPower
{
	/** Kilos a trip, metres a second, and how far around the bucket it collects, in metres. */
	double Cap = 0, Speed = 0, Catch = 0;

	static FKraterHoistPower At(int32 Level, const UKraterTuning& Tuning);
};

/**
 * A hoist's round, without its looks:
 *
 *   Down  the bucket sinks          -> Fill  when it is on the ground
 *   Fill  it takes from bags        -> Up    when it is full, or has waited long enough with something in it
 *   Up    it rises                  -> In    at the top
 *   In    it runs in along the boom -> Out   once it is over the hopper and the hopper has room
 *   Out   it runs out again         -> Down  at the end of the boom
 */
struct FKraterHoistWork
{
	enum EState { Down, Fill, Up, In, Out };
	static constexpr double Top = 3.4;

	EState State = Down;
	/** The bucket's height in metres, and how far it has run in, from 0 over the pit to 1 over the hopper. */
	double Height = Top;
	double RunIn = 0;
	double Waited = 0;
	FKraterLoad Load;
	FKraterLoad Hopper;

	struct FStep
	{
		/** Bags it took from, as places in the list it was given. */
		TArray<int32, TInlineAllocator<4>> Took;
		bool bEmptied = false;
	};

	/** Goes on for a moment. Floor is the height of the ground under the bucket, Bags are the ones in reach of it. */
	FStep Run(double Seconds, double Floor, const FKraterHoistPower& Power, TConstArrayView<FKraterLoad*> Bags, const UKraterTuning& Tuning);
};
