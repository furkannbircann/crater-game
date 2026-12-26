#include "KraterGateWork.h"
#include "KraterField.h"
#include "KraterTuning.h"

double FKraterGateWork::GetSeconds(int32 Level, const UKraterTuning& Tuning)
{
	return Tuning.GateSeconds * FMath::Pow(double(Tuning.GateStep), Level - 1);
}

bool FKraterGateWork::Open(double Now, const UKraterTuning& Tuning)
{
	if (IsOpen(Now) || Stored < 1)
	{
		return false;
	}
	Stored -= 1;
	OpenUntil = Now + Tuning.GateOpen;
	return true;
}

void FKraterGateWork::Fill(double Seconds, int32 Level, const UKraterTuning& Tuning)
{
	Stored = FMath::Min(Tuning.GateStore, Stored + Seconds / GetSeconds(Level, Tuning));
}

double FKraterGateWork::GetWait(int32 Level, const UKraterTuning& Tuning) const
{
	return FMath::Max(0.0, 1 - Stored) * GetSeconds(Level, Tuning);
}

bool FKraterGateWork::Crosses(const FVector& Was, const FVector& Is)
{
	if ((Was.Y > 0) == (Is.Y > 0))
	{
		return false;
	}
	const FVector At = FMath::Lerp(Was, Is, Was.Y / (Was.Y - Is.Y));
	return FVector2D(At.X, At.Z - Middle).Size() < Radius;
}

bool FKraterGateWork::Fits(const FKraterField& Field, const FVector& Foot, double Face)
{
	const FRotator Turn(0, Face, 0);
	const auto IsFree = [&](double Out, double Side, double Up) { return Field.Sample(Foot + Turn.RotateVector(FVector(Out, Side, Up))) < 0; };
	constexpr double Outer = Radius + 0.25;
	for (double Angle = -15; Angle <= 195; Angle += 15) // over the ring, from its one foot to the other
	{
		double Up, Side;
		FMath::SinCos(&Up, &Side, FMath::DegreesToRadians(Angle));
		if (!IsFree(0.2, Side * Outer, Middle + Up * Outer) || !IsFree(-0.2, Side * Outer, Middle + Up * Outer))
		{
			return false;
		}
	}
	for (const double Up : { 0.6, 1.2, 1.8 }) // and on the way through it
	{
		if (!IsFree(0.8, 0, Up) || !IsFree(-0.8, 0, Up))
		{
			return false;
		}
	}
	return true;
}

FKraterWayOut FKraterGateWork::FindWayOut(const FKraterField& Field, const FVector& Foot, double Face)
{
	/** How far a floor may lie over and under the gate's foot. */
	constexpr double Over = 0.7, Under = 1.5;
	for (const double Turned : { 0.0, 180.0 })
	{
		const FRotator Way(0, Face + Turned, 0);
		for (const double Out : { 1.5, 1.1 })
		{
			const FVector At = Foot + Way.Vector() * Out;
			const FVector Feet(At.X, At.Y, Field.TopAt(At.X, At.Y, Foot.Z + Over));
			bool bFree = FMath::IsWithinInclusive(Feet.Z, Foot.Z - Under, Foot.Z + Over);
			for (const double Up : { 0.5, 1.1, 1.8 })
			{
				for (const FVector& Side : { FVector::ZeroVector, FVector(0.35, 0, 0), FVector(-0.35, 0, 0), FVector(0, 0.35, 0), FVector(0, -0.35, 0) })
				{
					bFree &= Field.Sample(Feet + FVector(0, 0, Up) + Side) < 0;
				}
			}
			if (bFree)
			{
				return { Feet, Way.Yaw };
			}
		}
	}
	return { Foot + FRotator(0, Face, 0).Vector() * 0.3 + FVector(0, 0, 0.15), Face };
}
