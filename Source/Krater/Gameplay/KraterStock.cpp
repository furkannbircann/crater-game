#include "KraterStock.h"
#include "KraterTuning.h"

TOptional<double> FKraterStock::BuildPrice(int32 Machine, int32 Already, const UKraterTuning& Tuning)
{
	if (!Tuning.MachinePrice.IsValidIndex(Machine) || Already >= Tuning.MachinePrice[Machine].Top)
	{
		return {};
	}
	return FMath::RoundToDouble(Tuning.MachinePrice[Machine].First * FMath::Pow(double(Tuning.MachinePrice[Machine].Growth), Already));
}

TOptional<double> FKraterStock::Price(int32 Machine, const UKraterTuning& Tuning) const
{
	if (!bOpen[Machine] && Tuning.MachinePrice.IsValidIndex(Machine))
	{
		return double(Tuning.MachinePrice[Machine].Open);
	}
	return BuildPrice(Machine, Owned[Machine], Tuning);
}

bool FKraterStock::Buy(int32 Machine, double& Money, const UKraterTuning& Tuning)
{
	const TOptional<double> Cost = Price(Machine, Tuning);
	if (!Cost || Money < *Cost)
	{
		return false;
	}
	Money -= *Cost;
	if (bOpen[Machine])
	{
		Owned[Machine]++;
		Held[Machine]++;
	}
	bOpen[Machine] = true;
	return true;
}
