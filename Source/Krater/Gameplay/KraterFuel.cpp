#include "KraterFuel.h"
#include "KraterTuning.h"

double FKraterFuel::Rate(float Depth, bool bJets, const UKraterTuning& Tune)
{
	return Tune.FuelUse * (1 + Depth * Tune.FuelDepth) + (bJets ? Tune.FuelJet : 0);
}

bool FKraterFuel::Step(float Depth, bool bJets, double Tank, const UKraterTuning& Tune, float DeltaSeconds)
{
	if (IsOut())
	{
		const float Half = Tune.FuelSleep / 2, Was = Sleep;
		Sleep = FMath::Max(0.f, Sleep - DeltaSeconds);
		const bool bHome = Was > Half && Sleep <= Half;
		Full = bHome ? 1 : Full;
		return bHome;
	}
	if (Depth <= Tune.FuelBelow)
	{
		Full = FMath::Min(1.f, Full + DeltaSeconds / Tune.FuelFill);
		return false;
	}
	Full = FMath::Max(0.0, Full - Rate(Depth, bJets, Tune) * DeltaSeconds / Tank);
	Sleep = Full > 0 ? 0 : Tune.FuelSleep;
	return false;
}

float FKraterFuel::GetDark(const UKraterTuning& Tune) const
{
	const float Edge = FMath::Min(Sleep, Tune.FuelSleep - Sleep); // to the nearer end of the sleep
	return FMath::Clamp(Edge / (Tune.FuelSleep / 3), 0.f, 1.f);
}

float FKraterFuel::WayHome(float Depth, double Tank, double Rise, const UKraterTuning& Tune)
{
	if (Depth <= Tune.FuelBelow)
	{
		return 0;
	}
	const double Units = Rate((Depth + Tune.FuelBelow) / 2, true, Tune) * (Depth - Tune.FuelBelow) / Rise; // it burns evenly less with each metre up, so the middle of the way stands for all of it
	return FMath::Min(1.0, Units * Tune.FuelSpare / Tank + Tune.FuelReserve);
}

float FKraterFuel::Pause(float Full, float Home, const UKraterTuning& Tune)
{
	return FMath::Lerp(Tune.FuelPauseLast, Tune.FuelPause, FMath::Clamp(Full / Home, 0.f, 1.f));
}
