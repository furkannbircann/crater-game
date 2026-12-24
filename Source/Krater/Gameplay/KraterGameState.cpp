#include "KraterGameState.h"
#include "KraterHoist.h"

void AKraterGameState::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	Money = Tune.StartMoney;
	DayStart = FKraterDay::Until(Tune.StartHour, Tune);
	Upgrades.Level[EKraterUpgrade::Tool] = FMath::Clamp(Tune.ToolLevel, 1, FKraterUpgrades::Top(EKraterUpgrade::Tool, Tune));
}

int32 AKraterGameState::GetHoistsWithoutBelt() const
{
	int32 Count = 0;
	for (const AKraterHoist* Hoist : Hoists)
	{
		Count += Belt.Serves(Hoist->GetSpot().Along) ? 0 : 1;
	}
	return Count;
}
