#pragma once

#include "CoreMinimal.h"
#include "KraterVeinWork.generated.h"

class UKraterTuning;

/**
 * The five veins of light in the moon and its heart, without their looks. They lie round its waist like the points of a star. A vein wakes when its tip is dug free, and its light runs down into the heart.
 * Once all five have done so the heart's shell cracks, and somebody who has dug down to it can light it.
 * Implements the veins of docs/superpowers/specs/2026-12-27-ending-design.md, scene 4.
 */
USTRUCT()
struct FKraterVeinWork
{
	GENERATED_BODY()

	static constexpr int32 Count = 5;

	FKraterVeinWork();

	/** Which of them are awake, a bit for each. */
	UPROPERTY(SaveGame)
	uint8 Awake = 0;
	/** Whether somebody has lit the heart. */
	UPROPERTY(SaveGame)
	bool bHeart = false;
	/** When each woke, and when the heart was lit, by the clock that all players share. A save does not have them: there all of it was long ago. */
	UPROPERTY()
	double Since[Count];
	UPROPERTY()
	double HeartSince = -1e6;

	/** Wakes a vein. False when it was awake. */
	bool Wake(int32 Vein, double Now);
	/** Lights the heart. False, and nothing has changed, when it is shut or was lit. */
	bool LightHeart(double Now, const UKraterTuning& Tuning);

	/** Brings up a save from when there were six: as many are awake as were then. */
	void PostSerialize(const FArchive& Ar);

	bool IsAwake(int32 Vein) const { return (Awake >> Vein & 1) != 0; }
	int32 GetAwake() const { return FMath::CountBits(uint64(Awake)); }
	/** How far down to the heart the light of a vein has come, from 0 to 1. */
	float GetFlow(int32 Vein, double Now, const UKraterTuning& Tuning) const;
	/** How far the heart's shell has cracked, from 0 to 1. It begins when the last light has come to it. */
	float GetCrack(double Now, const UKraterTuning& Tuning) const;
	/** How brightly the heart burns, from 0 to 1. */
	float GetGlow(double Now, const UKraterTuning& Tuning) const;

	/** The way from the moon's middle to where a vein ends. All are as far from the ring, which stands on top, and from each other: who has found two can tell where the others are. */
	static FVector GetWay(int32 Vein);
	/** Where a vein runs, in metres from the moon's middle: from its tip at 0 to the heart at 1. */
	static FVector GetPlace(int32 Vein, double Share, const UKraterTuning& Tuning);
	/** The vein that still sleeps whose tip is nearest to a place, in metres from the moon's middle. INDEX_NONE when all are awake. */
	int32 FindAsleep(const FVector& Place, const UKraterTuning& Tuning) const;
};

template <>
struct TStructOpsTypeTraits<FKraterVeinWork> : TStructOpsTypeTraitsBase2<FKraterVeinWork>
{
	enum { WithPostSerialize = true };
};
