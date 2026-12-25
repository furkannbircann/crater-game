#pragma once

#include "CoreMinimal.h"
#include "KraterLoad.generated.h"

/** What a bag, and later a bucket or a belt, holds. */
USTRUCT()
struct FKraterLoad
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	double Kg = 0;
	/** Money the furnace pays for it. */
	UPROPERTY(SaveGame)
	double Value = 0;
	/** What can be seen in it: the kilos of each layer's ground, and how many crystals of each kind. */
	UPROPERTY(SaveGame)
	float Ground[6] = {};
	UPROPERTY(SaveGame)
	float Crystals[5] = {};

	void Add(const FKraterLoad& Other)
	{
		Kg += Other.Kg;
		Value += Other.Value;
		for (int32 N = 0; N < UE_ARRAY_COUNT(Ground); N++)
		{
			Ground[N] += Other.Ground[N];
		}
		for (int32 N = 0; N < UE_ARRAY_COUNT(Crystals); N++)
		{
			Crystals[N] += Other.Crystals[N];
		}
	}

	/** This share of it. */
	FKraterLoad Part(double Share) const
	{
		FKraterLoad Some = *this;
		Some.Kg *= Share;
		Some.Value *= Share;
		for (float& Kilos : Some.Ground)
		{
			Kilos *= Share;
		}
		for (float& Count : Some.Crystals)
		{
			Count *= Share;
		}
		return Some;
	}

	/** Takes out up to this many kilos, with their share of the value. */
	FKraterLoad Take(double Kilos)
	{
		const double Share = Kg > 0 ? FMath::Clamp(Kilos / Kg, 0.0, 1.0) : 0.0;
		const FKraterLoad Taken = Part(Share);
		*this = Share < 0.9999 ? Part(1 - Share) : FKraterLoad();
		return Taken;
	}

	/** Puts a bite's load in while there is room. Ground that does not fit is left behind; a crystal always fits. */
	void Pack(FKraterLoad Bite, bool bHasCrystal, double Room)
	{
		Add(bHasCrystal ? Bite : Bite.Take(Room));
	}
};
