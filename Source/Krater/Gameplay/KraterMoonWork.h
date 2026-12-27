#pragma once

#include "CoreMinimal.h"
#include "KraterMoonWork.generated.h"

struct FKraterLoad;
class UKraterTuning;

/** Ground of one kind in the moon, as thick as it is heavy. */
USTRUCT()
struct FKraterMoonBand
{
	GENERATED_BODY()

	/** One of EKraterLayer. */
	UPROPERTY(SaveGame)
	uint8 Layer = 0;
	UPROPERTY(SaveGame)
	double Kg = 0;
};

/**
 * The moon that grows in the sky from all the ground the crew sells, like sand in a ball of glass.
 * Implements docs/superpowers/specs/2026-12-27-moon-design.md, "Kurallar".
 */
USTRUCT()
struct FKraterMoonWork
{
	GENERATED_BODY()

	/** So many bands at the most. */
	static constexpr int32 Most = 24;

	/** From the bottom, which was sold first, to the top. */
	UPROPERTY(SaveGame)
	TArray<FKraterMoonBand> Bands;
	/** Whether all that was sold is in it. A dig that was kept before there was a moon does not have this. */
	UPROPERTY(SaveGame, NotReplicated)
	bool bCounted = false;

	/** Puts what was sold on top. The deepest ground of one load comes last. */
	void Add(const FKraterLoad& Load, const UKraterTuning& Tuning);
	double GetKg() const;
	/** The ground at this share of it, counted from the bottom. */
	int32 LayerAt(double Share) const;
	/** How wide it is, from 0 to 1. */
	double GetSize(const UKraterTuning& Tuning) const;

private:
	void Add(uint8 Layer, double Kg, double Soft);
	/** Lets the thinnest band go into the nearest one of its kind. */
	void Fold();
};
