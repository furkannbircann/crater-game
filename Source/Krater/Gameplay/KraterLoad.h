#pragma once

#include "CoreMinimal.h"

/** What a bag, and later a bucket or a belt, holds. */
struct FKraterLoad
{
	double Kg = 0;
	/** Money the furnace pays for it. */
	double Value = 0;

	void Add(const FKraterLoad& Other)
	{
		Kg += Other.Kg;
		Value += Other.Value;
	}

	/** Takes out up to this many kilos, with their share of the value. */
	FKraterLoad Take(double Kilos)
	{
		const double Share = Kg > 0 ? FMath::Clamp(Kilos / Kg, 0.0, 1.0) : 0.0;
		const FKraterLoad Part = { Kg * Share, Value * Share };
		*this = Share < 0.9999 ? FKraterLoad{ Kg - Part.Kg, Value - Part.Value } : FKraterLoad();
		return Part;
	}

	/** Puts a bite's load in while there is room. Ground that does not fit is left behind; a crystal always fits. */
	void Pack(FKraterLoad Bite, bool bHasCrystal, double Room)
	{
		Add(bHasCrystal ? Bite : Bite.Take(Room));
	}
};
