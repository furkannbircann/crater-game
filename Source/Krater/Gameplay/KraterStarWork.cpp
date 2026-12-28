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

float FKraterStarWork::GetStrength(double Now, const UKraterTuning& Tuning) const
{
	return State == Quakes ? FMath::Lerp(0.3f, 1.f, 1 - GetLeft(Now, Tuning) / Tuning.QuakeLasts) * FMath::Clamp(float(Now - Since) / 2, 0.f, 1.f) : 0;
}
