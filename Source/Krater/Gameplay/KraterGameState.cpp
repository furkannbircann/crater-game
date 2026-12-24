#include "KraterGameState.h"
#include "KraterBore.h"
#include "KraterHoist.h"
#include "KraterMole.h"
#include "KraterShaker.h"

void AKraterGameState::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	Money = Tune.StartMoney;
	DayStart = FKraterDay::Until(Tune.StartHour, Tune);
	Upgrades.Level[EKraterUpgrade::Tool] = FMath::Clamp(Tune.ToolLevel, 1, FKraterUpgrades::Top(EKraterUpgrade::Tool, Tune));
}

TArray<FKraterRimHopper> AKraterGameState::GetHoppers() const
{
	TArray<FKraterRimHopper> All;
	for (AKraterHoist* Hoist : Hoists)
	{
		All.Add({ Hoist->GetSpot().Along, Hoist->GetSpot().Hopper, &Hoist->GetHopper() });
	}
	for (AKraterMole* Mole : Moles)
	{
		All.Add({ Mole->GetSpot().Along, Mole->GetSpot().Hopper, &Mole->GetHopper() });
	}
	return All;
}

int32 AKraterGameState::GetHoppersWithoutBelt() const
{
	int32 Count = 0;
	for (const FKraterRimHopper& Hopper : GetHoppers())
	{
		Count += Belt.Serves(Hopper.Along) ? 0 : 1;
	}
	return Count;
}

TArray<FVector> AKraterGameState::GetFeet() const
{
	TArray<FVector> Feet;
	for (const AKraterShaker* Shaker : Shakers)
	{
		Feet.Add(Shaker->GetStand().Foot);
	}
	for (const AKraterBore* Bore : Bores)
	{
		Feet.Add(Bore->GetStand().Foot);
	}
	return Feet;
}
