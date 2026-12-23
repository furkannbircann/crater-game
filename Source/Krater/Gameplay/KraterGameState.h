#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "KraterTuning.h"
#include "KraterUpgrades.h"
#include "KraterGameState.generated.h"

/** What the whole crew shares: the money, and the upgrades bought with it. */
UCLASS()
class AKraterGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	virtual void PostInitializeComponents() override
	{
		Super::PostInitializeComponents();
		const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
		Money = Tune.StartMoney;
		Upgrades.Level[EKraterUpgrade::Tool] = FMath::Clamp(Tune.ToolLevel, 1, FKraterUpgrades::Top(EKraterUpgrade::Tool, Tune));
	}

	/** What the crew's level of this kind gives. */
	double Give(int32 Kind) const { return FKraterUpgrades::Give(Kind, Upgrades.Level[Kind], *GetDefault<UKraterTuning>()); }

	double Money = 0;
	FKraterUpgrades Upgrades;
};
