#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "KraterDay.h"
#include "KraterStock.h"
#include "KraterTuning.h"
#include "KraterUpgrades.h"
#include "KraterGameState.generated.h"

class AKraterHoist;

/** What the whole crew shares: the money, and the upgrades and machines bought with it. */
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
		DayStart = FKraterDay::Until(Tune.StartHour, Tune);
		Upgrades.Level[EKraterUpgrade::Tool] = FMath::Clamp(Tune.ToolLevel, 1, FKraterUpgrades::Top(EKraterUpgrade::Tool, Tune));
	}

	/** What the crew's level of this kind gives. */
	double Give(int32 Kind) const { return FKraterUpgrades::Give(Kind, Upgrades.Level[Kind], *GetDefault<UKraterTuning>()); }

	/** The time of day, by the clock that all players share. */
	FKraterDay GetDay() const { return FKraterDay::At(DayStart + GetServerWorldTimeSeconds(), *GetDefault<UKraterTuning>()); }

	/** Seconds after dawn at which the game started. */
	double DayStart = 0;
	double Money = 0;
	FKraterUpgrades Upgrades;
	FKraterStock Stock;
	/** The hoists that stand. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<AKraterHoist>> Hoists;
};
