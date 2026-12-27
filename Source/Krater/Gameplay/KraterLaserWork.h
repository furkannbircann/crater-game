#pragma once

#include "CoreMinimal.h"
#include "KraterField.h"
#include "KraterStand.h"
#include "KraterLaserWork.generated.h"

class UKraterTuning;

/** What the orbital laser can do at a level. */
struct FKraterLaserPower
{
	/** Kilos it cuts in a second, and the radius of its bites in metres. */
	double Rate = 0, Radius = 0;
	/** The hardest layer it breaks. */
	int32 MaxLayer = 0;

	static FKraterLaserPower At(int32 Level, const UKraterTuning& Tuning);
};

/**
 * The orbital laser's round, without its looks. The post in the pit is its mark: the beam burns a shaft round it from the sky down, always at the highest
 * ground in its circle, so that no pillar stays, and the post comes down with the floor.
 *
 *   Comes -> Aims -> Cuts            the satellite comes, turns its mirrors, and burns
 *   Aims, Cuts -> Waits              when somebody is in the circle           -> Aims when nobody is
 *   Cuts  -> Hard                    when a whole round gave nothing          -> Aims when it breaks that layer
 *   Cuts  -> Bottom                  when that is the bedrock
 *
 * Implements docs/superpowers/specs/2026-12-27-sky-machines-design.md, "Yörünge lazeri: kurallar".
 */
USTRUCT()
struct FKraterLaserWork
{
	GENERATED_BODY()

	enum EState { Comes, Aims, Cuts, Waits, Hard, Bottom };

	/** Radius of the shaft, and how much farther out nobody may be, in metres. */
	static constexpr double Shaft = 3, Clear = 0.8;

	UPROPERTY()
	uint8 State = Comes;
	/** When it began with this. */
	UPROPERTY()
	double Began = 0;
	/** The hardest layer that its last bites failed at, or INDEX_NONE. */
	UPROPERTY()
	int32 HardLayer = INDEX_NONE;
	/** What is on its way up the beam and is not sold yet. Only the host's game knows it. */
	UPROPERTY(SaveGame, NotReplicated)
	FKraterLoad Load;

	/** The room the post takes. */
	static FKraterBulk Bulk() { return { 0.35, 1.7, 2.5 }; }

	/** Lets the satellite come. */
	void Start(double Now);
	/** Goes on up to a moment of its clock. Clear tells that nobody is in the circle. True when Out has to be cut now. */
	bool Run(double Now, const FKraterField& Field, const FVector& Foot, const FKraterLaserPower& Power, bool bClear, const UKraterTuning& Tuning, FKraterBite& Out);
	/** Takes up what that bite gave. */
	void Take(const FKraterBiteResult& Result, const FKraterLaserPower& Power);
	/** What has come up and is sold at this moment: nothing most of the time. */
	FKraterLoad Sell(double Now, const UKraterTuning& Tuning);
	/** Where the bright heart of the beam is at a moment, counted from the post, in metres. That is only looks, and the same in all games by their shared clock. */
	static FVector2D GetSweep(double Now);

private:
	/** The places it bites at: a ring along the wall, and one round the post. */
	static constexpr int32 Outer = 12, Inner = 5;
	/** The fewest seconds from one bite to the next. */
	static constexpr double Least = 0.2;

	void Go(uint8 Next, double Now);

	/** The ground at the highest of its places. After bites that gave nothing it is the next one below. */
	FVector FindTop(const FKraterField& Field, const FVector& Foot, double Radius) const;

	double NextBite = 0, NextSale = 0;
	/** Bites without anything, one after the other. */
	int32 Failed = 0;
	/** The layer under the last bite, which can stop it without being touched. */
	int32 Under = 0;
};
