#include "KraterUpgrades.h"
#include "KraterBeltWork.h"
#include "KraterBoreWork.h"
#include "KraterCatcherWork.h"
#include "KraterGateWork.h"
#include "KraterHoistWork.h"
#include "KraterLaserWork.h"
#include "KraterMoleWork.h"
#include "KraterNestWork.h"
#include "KraterScan.h"
#include "KraterShakerWork.h"
#include "KraterTuning.h"

int32 FKraterUpgrades::Top(int32 Kind, const UKraterTuning& Tuning)
{
	const int32 Last = Tuning.UpgradePrice.IsValidIndex(Kind) && (Kind != EKraterUpgrade::Mole || Tuning.bMole) ? FMath::Max(1, Tuning.UpgradePrice[Kind].Top) : 1;
	return Kind == EKraterUpgrade::Tool ? FMath::Min(Last, KraterToolCount) : Last;
}

TOptional<double> FKraterUpgrades::Price(int32 Kind, int32 From, const UKraterTuning& Tuning)
{
	if (From >= Top(Kind, Tuning))
	{
		return {};
	}
	const FKraterPrice& Price = Tuning.UpgradePrice[Kind];
	const bool bLeap = Kind == EKraterUpgrade::Shaker && FKraterShakerPower::At(From + 1, Tuning).MaxLayer > FKraterShakerPower::At(From, Tuning).MaxLayer;
	return FMath::RoundToDouble(Price.First * FMath::Pow(double(Price.Growth), From - 1) * (bLeap ? Tuning.ShakerLeap : 1.f));
}

double FKraterUpgrades::Give(int32 Kind, int32 At, const UKraterTuning& Tuning)
{
	switch (Kind)
	{
	case EKraterUpgrade::Tool: return Tuning.ToolRadius + (At - 1) * Tuning.ToolRadiusStep;
	case EKraterUpgrade::Bag: return Tuning.BagCap * FMath::Pow(double(Tuning.BagStep), At - 1);
	case EKraterUpgrade::Jet: return Tuning.JetSpeed + (At - 1) * Tuning.JetSpeedStep;
	case EKraterUpgrade::Furnace: return 1 + (At - 1) * Tuning.SaleStep;
	case EKraterUpgrade::Tank: return Tuning.FuelCap * FMath::Pow(double(Tuning.FuelStep), At - 1);
	case EKraterUpgrade::Pump: return Tuning.PumpRate * FMath::Pow(double(Tuning.PumpStep), At - 1);
	case EKraterUpgrade::Charger: return Tuning.ChargeCap * FMath::Pow(double(Tuning.ChargeCapStep), At - 1);
	case EKraterUpgrade::Scanner: return FKraterScanPower::At(At, Tuning).Range;
	case EKraterUpgrade::Belt: return FKraterBeltPower::At(At, Tuning).Rate();
	case EKraterUpgrade::Shaker: return FKraterShakerPower::At(At, Tuning).Radius;
	case EKraterUpgrade::Bore: return FKraterBorePower::At(At, Tuning).Cap;
	case EKraterUpgrade::Mole: return FKraterMolePower::At(At, Tuning).Cap;
	case EKraterUpgrade::Gate: return 60 / FKraterGateWork::GetSeconds(At, Tuning);
	case EKraterUpgrade::Nest: return FKraterDronePower::At(At, Tuning).Count * FKraterDronePower::At(At, Tuning).Cap;
	case EKraterUpgrade::Catcher: return FKraterCatcherPower::At(At, Tuning).Value * 60 / FKraterCatcherPower::At(At, Tuning).Time;
	case EKraterUpgrade::Bridge: return FKraterHoistPower::Bridge(At, Tuning).Cap;
	case EKraterUpgrade::Laser: return FKraterLaserPower::At(At, Tuning).Rate;
	default: return FKraterHoistPower::At(At, Tuning).Cap;
	}
}

double FKraterUpgrades::CrewShare(int32 Players, const UKraterTuning& Tuning)
{
	return 1 / (1 + FMath::Max(0, Players - 1) * double(Tuning.CrewCost));
}

int32 FKraterUpgrades::Breaks(int32 Tool, const UKraterTuning& Tuning)
{
	return Tuning.ToolMaxLayer.IsEmpty() ? 0 : Tuning.ToolMaxLayer[FMath::Clamp(Tool, 1, Tuning.ToolMaxLayer.Num()) - 1];
}

int32 FKraterUpgrades::ToolFor(int32 Layer, const UKraterTuning& Tuning)
{
	for (int32 Tool = 1; Tool <= Top(EKraterUpgrade::Tool, Tuning); Tool++)
	{
		if (Breaks(Tool, Tuning) >= Layer)
		{
			return Tool;
		}
	}
	return 0;
}

bool FKraterUpgrades::CanBuy(int32 Kind, double Money, const UKraterTuning& Tuning) const
{
	const TOptional<double> Cost = Price(Kind, Level[Kind], Tuning);
	return Cost && Money >= *Cost;
}

bool FKraterUpgrades::Buy(int32 Kind, double& Money, const UKraterTuning& Tuning)
{
	if (!CanBuy(Kind, Money, Tuning))
	{
		return false;
	}
	Money -= *Price(Kind, Level[Kind], Tuning);
	Level[Kind]++;
	return true;
}
