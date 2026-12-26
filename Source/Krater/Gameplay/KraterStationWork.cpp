#include "KraterStationWork.h"
#include "KraterTuning.h"
#include "KraterUpgrades.h"

FKraterStationPower FKraterStationPower::At(int32 Kind, const FKraterUpgrades& Upgrades, const UKraterTuning& Tuning)
{
	const int32 Level = Upgrades.Level[EKraterUpgrade::Charger];
	return Kind == EKraterStation::Fuel
		? FKraterStationPower{ FKraterUpgrades::Give(EKraterUpgrade::Pump, Upgrades.Level[EKraterUpgrade::Pump], Tuning), FKraterUpgrades::Give(EKraterUpgrade::Tank, Upgrades.Level[EKraterUpgrade::Tank], Tuning) }
		: FKraterStationPower{ Tuning.ChargeRate * FMath::Pow(double(Tuning.ChargeRateStep), Level - 1), FKraterUpgrades::Give(EKraterUpgrade::Charger, Level, Tuning) };
}

void FKraterBattery::Step(float Depth, double Cap, const UKraterTuning& Tuning, float DeltaSeconds)
{
	if (bOn && Depth > Tuning.FuelBelow)
	{
		Full = FMath::Max(0.0, Full - DeltaSeconds / Cap);
	}
}

float FKraterBattery::GetLight(const UKraterTuning& Tuning) const
{
	return bOn ? FMath::Lerp(Tuning.ChargeLast, 1.f, FMath::Min(1.f, Full / Tuning.ChargeFade)) : 0;
}
