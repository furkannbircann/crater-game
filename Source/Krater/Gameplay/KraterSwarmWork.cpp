#include "KraterSwarmWork.h"
#include "KraterField.h"

bool FKraterSwarmWork::Place(const FKraterField& Field, const FVector& Aim, int32 Seed, double Now)
{
	if (Wait(Now) > 0 || !Field.IsMade() || Field.IsBall())
	{
		return false;
	}
	FRandomStream Stream(Seed);
	TArray<FVector> Spots;
	for (int32 N = 0; N < 180 && Spots.Num() < Count; ++N)
	{
		const double Angle = Stream.FRand() * UE_DOUBLE_TWO_PI;
		const double R = 3.25 * FMath::Sqrt(Stream.FRand());
		FVector P = Aim + FVector(R * FMath::Cos(Angle), R * FMath::Sin(Angle), 0);
		if (FVector2D(P).GetAbsMax() > FKraterField::Half - .85 || Spots.ContainsByPredicate([P](const FVector& Q) { return FVector::Dist2D(P,Q) < .84; }))
		{
			continue;
		}
		P.Z = Field.TopAt(P.X,P.Y);
		if (P.Z > -68 && FMath::Abs(P.Z - Aim.Z) < 2 && Field.Slope(P).Z > .72)
		{
			Spots.Add(P);
		}
	}
	if (Spots.Num() < 10)
	{
		return false;
	}
	Feet = MoveTemp(Spots);
	Started = Now;
	Dug = Filled = Scored = 0;
	return true;
}

FVector FKraterSwarmWork::Fly(const FVector& Start, double T)
{
	// Rise above the rim before crossing a deep shaft. Finish vertically inside the chimney.
	const double Lift = FMath::Max(0., -Start.Z);
	const double Along = FMath::Lerp(T, T*T, FMath::Clamp(Lift / 900., 0., 1.));
	const double Horizontal = Along + Along * Along * (1 - Along);
	FVector P = FMath::Lerp(Start, Goal, Horizontal);
	P.Z = FMath::Lerp(Start.Z, Goal.Z, T) + (2250 + Lift) * T * (1 - T);
	return P;
}
