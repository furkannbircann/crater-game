#pragma once

#include "CoreMinimal.h"
#include "KraterStand.h"
#include "KraterShakerWork.generated.h"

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

/**
 * A shaker's round, without its looks: it winds its weight up, waits at the top until there is firm ground to break, and lets it fall.
 * Implements design/game-brief.md, Features: "Kademeli otomasyon".
 */
USTRUCT()
struct FKraterShakerWork
{
	GENERATED_BODY()

	/** Seconds the weight falls. */
	static constexpr double Drop = 0.26;

	/** The room it takes. Its rod rises over it when the weight is up. */
	static FKraterBulk Bulk() { return { 0.65, 2.6, 3.8, 0.21 }; }

	/** Where the weight is, from 0 on the anvil to 1 at the top. */
	UPROPERTY(SaveGame)
	double Weight = 0;
	bool bFalls = false;
	/** Whether it is wound up and finds nothing to break. */
	UPROPERTY()
	bool bWaits = false;
	/** Goes up every time it lets the weight fall, so that a friend's game sees each of them. */
	UPROPERTY()
	uint8 Falls = 0;

	/** Goes on for a moment. HasWork is asked now and then while it is wound up. True in the moment it strikes. */
	bool Run(double Seconds, const FKraterShakerPower& Power, TFunctionRef<bool()> HasWork);
	/** Lets the weight fall from the top. */
	void Fall();

private:
	double Falling = 0;
	double UntilLook = 0;
};
