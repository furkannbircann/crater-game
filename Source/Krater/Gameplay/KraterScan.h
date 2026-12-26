#pragma once

#include "CoreMinimal.h"

struct FKraterCrystal;
class UKraterTuning;

/** What a level of the ore scanner can do. */
struct FKraterScanPower
{
	/** How far it finds ore, in metres. */
	double Range;
	/** Seconds from one look to the next. */
	double Wait;

	static FKraterScanPower At(int32 Level, const UKraterTuning& Tuning);
};

/**
 * One look through the ground: the ore that was found, and how it shines since.
 * Implements docs/superpowers/specs/2026-12-26-gear-design.md, "Kurallar".
 */
struct FKraterScan
{
	/** A crystal by its place in the field's list, and how many metres away it was. */
	struct FOre
	{
		int32 Crystal;
		double Far;
	};
	/** The nearest first. */
	TArray<FOre> Found;
	/** Seconds since the look. */
	double Age = UE_BIG_NUMBER;

	/** Finds the nearest crystals in range that nobody has dug. The place is in the field's metres. */
	void Look(const TArray<FKraterCrystal>& Crystals, const FVector& Place, double Range, const UKraterTuning& Tuning);
	/** How brightly something this far away shines now, from 0 to 1: the light runs out over all of it like a wave, and at the end all fades together. */
	double Shine(double Far, const UKraterTuning& Tuning) const;
	/** Whether anything may still shine. */
	bool IsOver(const UKraterTuning& Tuning) const;
	/** What it found, for the player. */
	FString Tell(const TArray<FKraterCrystal>& Crystals) const;
};
