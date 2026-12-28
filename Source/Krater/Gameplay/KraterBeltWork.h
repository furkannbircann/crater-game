#pragma once

#include "CoreMinimal.h"
#include "KraterDamage.h"
#include "KraterLoad.h"
#include "KraterBeltWork.generated.h"

class UKraterTuning;

/** What the belts can do at a level. */
struct FKraterBeltPower
{
	/** Metres a second, and the most kilos in one pile. */
	double Speed = 0, Pile = 0;

	static FKraterBeltPower At(int32 Level, const UKraterTuning& Tuning);
	/** Kilos a second. */
	double Rate() const;
};

/** The ground on one place of a belt. */
USTRUCT()
struct FKraterPile
{
	GENERATED_BODY()

	/** Its place on the rubber, counted in gaps. */
	UPROPERTY(SaveGame)
	int64 Slot = 0;
	UPROPERTY(SaveGame)
	FKraterLoad Load;
};

/**
 * The belt along one half of the ring, without its looks. Every way is in metres along the ring to the furnace.
 *
 * It is laid in lengths, each from where the last one ends out to a hoist. A hoist that stands anywhere over it needs none of its own.
 */
USTRUCT()
struct FKraterBeltLine
{
	GENERATED_BODY()

	/** Metres between two piles, and the way left where a pile falls into the furnace. */
	static constexpr double Gap = 0.8, Mouth = 2.55;

	/** How far out each length reaches, the nearest first. */
	UPROPERTY(SaveGame)
	TArray<double> Ends;
	/** Metres the rubber has run. This and what lies on it is told once, when a friend comes: after that it goes by itself in every game. */
	UPROPERTY(SaveGame, NotReplicated)
	double Run = 0;
	UPROPERTY(SaveGame, NotReplicated)
	TArray<FKraterPile> Piles;

	double GetReach() const { return Ends.IsEmpty() ? 0 : Ends.Last(); }
	bool Serves(double Way) const { return Way < GetReach() + 0.5; }
	double GetWay(const FKraterPile& Pile) const { return Pile.Slot * Gap - Run; }

	/** Lays one more length, out to a hoist that has no belt yet. */
	void Lay(double Way) { Ends.Add(Way); }
	/** Takes up the lengths that none of the hoists left needs, and says how many. What lay on them is added to Left. */
	int32 TakeUp(TConstArrayView<double> Hoists, FKraterLoad& Left);

	struct FHopper
	{
		double Way;
		FKraterLoad* Load;
	};
	/** Runs on by some metres: takes from the hoppers over it, and gives what fell into the furnace. */
	FKraterLoad Move(double Metres, double MostKg, TConstArrayView<FHopper> Hoppers);
};

/** Both belts, one to each side of the furnace. Implements design/game-brief.md, Features: "Kademeli otomasyon: ... fırına giden bant". */
USTRUCT()
struct FKraterBelts
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	FKraterBeltLine Lines[2];
	/** Both break and are mended as one. */
	UPROPERTY(SaveGame)
	FKraterDamage Damage;

	/** Which of the two runs past a place on the ring, and how far it is from there to the furnace. */
	static int32 SideOf(double Along);
	static double WayOf(double Along);
	bool IsLaid() const { return !Lines[0].Ends.IsEmpty() || !Lines[1].Ends.IsEmpty(); }
	/** Whether somebody here, in world centimetres, stands beside a belt. */
	bool IsInReach(const FVector& Place) const;
	/** Where a broken one smokes, in the world. */
	TArray<FVector> GetHurts() const;
	bool Serves(double Along) const { return Lines[SideOf(Along)].Serves(WayOf(Along)); }

	/** The line the rubber follows, in metres: its place, and the way out from the furnace. */
	static FVector At(int32 Side, double Way, FVector& OutOutward);
};
