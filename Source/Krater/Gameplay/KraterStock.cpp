#include "KraterStock.h"
#include "KraterTuning.h"

TOptional<double> FKraterStock::BuildPrice(int32 Machine, int32 Already, const UKraterTuning& Tuning)
{
	if (!Tuning.MachinePrice.IsValidIndex(Machine) || !Tuning.MachinePrice[Machine].Allows(Already) || (Machine == EKraterMachine::Mole && !Tuning.bMole))
	{
		return {};
	}
	return FMath::RoundToDouble(Tuning.MachinePrice[Machine].First * FMath::Pow(double(Tuning.MachinePrice[Machine].Growth), Already));
}

TOptional<double> FKraterStock::Price(int32 Machine, const UKraterTuning& Tuning) const
{
	if (!bOpen[Machine] && BuildPrice(Machine, 0, Tuning))
	{
		return double(Tuning.MachinePrice[Machine].Open);
	}
	return BuildPrice(Machine, Owned[Machine], Tuning);
}

bool FKraterStock::CanBuy(int32 Machine, double Money, const UKraterTuning& Tuning) const
{
	const TOptional<double> Cost = Price(Machine, Tuning);
	return Cost && Money >= *Cost;
}

bool FKraterStock::Buy(int32 Machine, double& Money, const UKraterTuning& Tuning)
{
	if (!CanBuy(Machine, Money, Tuning))
	{
		return false;
	}
	Money -= *Price(Machine, Tuning);
	if (bOpen[Machine])
	{
		Owned[Machine]++;
		Held[Machine]++;
	}
	bOpen[Machine] = true;
	return true;
}
