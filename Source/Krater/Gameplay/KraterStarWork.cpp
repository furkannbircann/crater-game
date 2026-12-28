#include "KraterStarWork.h"
#include "KraterTuning.h"

bool FKraterStarWork::Begin(double Now)
{
	if (State != Calm)
	{
		return false;
	}
	State = Quakes;
	Since = Now;
	return true;
}

bool FKraterStarWork::Finish(bool bSomebodyThere, double Now, const UKraterTuning& Tuning)
{
	if (State != Quakes || (bSomebodyThere && GetLeft(Now, Tuning) > 0))
	{
		return false;
	}
	State = Empty;
	Since = Now;
	return true;
}

float FKraterStarWork::GetLeft(double Now, const UKraterTuning& Tuning) const
{
	return State == Quakes ? FMath::Clamp(float(Since + Tuning.QuakeLasts - Now), 0.f, Tuning.QuakeLasts) : 0;
}

float FKraterStarWork::GetBurst(double Now, const UKraterTuning& Tuning) const
{
	return State == Empty ? float(Now - Since) - Tuning.BurstWaits : -1e6f;
}

float FKraterStarWork::GetFront(double Now, const UKraterTuning& Tuning) const
{
	return (GetBurst(Now, Tuning) - Still - Tuning.BlastWaits) * Tuning.BlastSpeed - Tuning.BlastFar;
}

float FKraterStarWork::GetJoin(double Now, const UKraterTuning& Tuning) const
{
	return FMath::Clamp((GetBurst(Now, Tuning) - Still - Tuning.StarWaits) / Tuning.StarJoins, 0.f, 1.f);
}

float FKraterStarWork::GetStrength(double Now, const UKraterTuning& Tuning) const
{
	return State == Quakes ? FMath::Lerp(0.5f, 1.f, 1 - GetLeft(Now, Tuning) / Tuning.QuakeLasts) * FMath::Clamp(float(Now - Since) / 0.6f, 0.f, 1.f) : 0;
}

float FKraterStarWork::GetShock(double Now, const UKraterTuning& Tuning, int32& Nth) const
{
	constexpr float First = 6, Last = 2.2f; // seconds between two of them
	const float Gone = float(Now - Since);
	if (State != Quakes || Gone < 0)
	{
		Nth = -1;
		return 0;
	}
	const float Often = 1 / First, Faster = (1 / Last - Often) / Tuning.QuakeLasts, Count = Often * Gone + 0.5f * Faster * Gone * Gone;
	Nth = FMath::FloorToInt32(Count);
	return FMath::Exp(-1.5f * (Count - Nth) / (Often + Faster * Gone));
}
