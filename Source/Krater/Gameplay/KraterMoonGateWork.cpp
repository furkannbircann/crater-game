#include "KraterMoonGateWork.h"
#include "KraterTuning.h"

void FKraterMoonGateWork::Rise(double Now)
{
	if (State == Away)
	{
		State = Risen;
		Since = Now;
	}
}

bool FKraterMoonGateWork::Light(double Now, const UKraterTuning& Tuning)
{
	if (!IsDull(Now, Tuning))
	{
		return false;
	}
	State = Lit;
	Since = Now;
	return true;
}

float FKraterMoonGateWork::GetRise(double Now, const UKraterTuning& Tuning) const
{
	return State == Away ? 0 : State == Lit ? 1 : FMath::Clamp(float((Now - Since) / Tuning.RingRises), 0.f, 1.f);
}

float FKraterMoonGateWork::GetSink(double Now, const UKraterTuning& Tuning) const
{
	return FMath::SmoothStep(0.f, 0.6f, GetRise(Now, Tuning));
}

float FKraterMoonGateWork::GetStone(int32 Stone, double Now, const UKraterTuning& Tuning) const
{
	const float Starts = 0.36f + 0.07f * Stone;
	return FMath::SmoothStep(Starts, Starts + 0.28f, GetRise(Now, Tuning));
}

float FKraterMoonGateWork::GetFill(double Now, const UKraterTuning& Tuning) const
{
	return State == Lit ? FMath::Clamp(float((Now - Since) / Tuning.RingFills), 0.f, 1.f) : 0;
}

FVector FKraterMoonGateWork::GetPlace(int32 Stone)
{
	const double Turn = UE_DOUBLE_TWO_PI * Stone / Stones;
	return FVector(Radius * FMath::Cos(Turn), 0, Middle + Radius * FMath::Sin(Turn));
}

bool FKraterMoonGateWork::Crosses(const FVector& Was, const FVector& Is)
{
	if ((Was.Y > 0) == (Is.Y > 0))
	{
		return false;
	}
	const FVector At = FMath::Lerp(Was, Is, Was.Y / (Was.Y - Is.Y));
	return FMath::Abs(At.X) < Way && At.Z > 0 && At.Z < Middle + Way;
}
