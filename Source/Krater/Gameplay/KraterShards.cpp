#include "KraterShards.h"

TArray<FKraterShard> FKraterShard::Make()
{
	FRandomStream Random(1228);
	TArray<FKraterShard> All;
	for (int32 N = 0; N < Large + Small; N++)
	{
		FKraterShard& One = All.AddDefaulted_GetRef();
		const bool bLarge = N < Large;
		One.Way = Random.VRand();
		One.From = One.Way * Random.FRandRange(0.25f, 0.8f);
		One.Share = FMath::Clamp(0.5f + 0.5f * float(One.From.Z), 0.02f, 0.98f);
		if (One.Way.X < 0.15) // it comes over the crater, so it has to stay high above it
		{
			One.Way.Z = FMath::Abs(One.Way.Z) + 0.45;
			One.Way.Normalize();
		}
		One.Speed = bLarge ? Random.FRandRange(0.35f, 1.25f) : Random.FRandRange(0.5f, 2.6f);
		One.Size = bLarge ? FMath::Lerp(0.07f, 0.24f, FMath::Square(Random.FRand())) : Random.FRandRange(0.012f, 0.045f);
		One.Axis = Random.VRand();
		One.Spin = Random.FRandRange(0.03f, 0.16f) * (bLarge ? 1 : 3);
	}
	return All;
}

FTransform FKraterShard::At(float Seconds) const
{
	const float T = FMath::Max(Seconds, 0.f);
	const double Far = Speed * (1.3 * (1 - FMath::Exp(-T / 1.1f)) + 0.32 * T); // thrown out hard, and then it drifts on for ever
	const float Seen = 1 - FMath::SmoothStep(Lasts - 9, Lasts, T);
	return FTransform(FQuat(Axis, UE_TWO_PI * Spin * T), From + Way * Far, FVector(Size * Seen));
}
