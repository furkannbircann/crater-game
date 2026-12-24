#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "KraterBeltWork.h"
#include "KraterDay.h"
#include "KraterStock.h"
#include "KraterTuning.h"
#include "KraterUpgrades.h"
#include "KraterGameState.generated.h"

class AKraterBore;
class AKraterHoist;
class AKraterShaker;

/** What the whole crew shares: the money, and the upgrades and machines bought with it. */
UCLASS()
class AKraterGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	virtual void PostInitializeComponents() override;

	/** What the crew's level of this kind gives. */
	double Give(int32 Kind) const { return FKraterUpgrades::Give(Kind, Upgrades.Level[Kind], *GetDefault<UKraterTuning>()); }

	/** The time of day, by the clock that all players share. */
	FKraterDay GetDay() const { return FKraterDay::At(DayStart + GetServerWorldTimeSeconds(), *GetDefault<UKraterTuning>()); }

	/** How many of the hoists that stand are not over a belt. */
	int32 GetHoistsWithoutBelt() const;
	/** Whether one more belt would be of use: to a hoist that has none, or to one that still waits to be built. */
	bool HasUseForBelt() const { return Stock.Held[EKraterMachine::Belt] < GetHoistsWithoutBelt() + Stock.Held[EKraterMachine::Hoist]; }

	/** Seconds after dawn at which the game started. */
	double DayStart = 0;
	double Money = 0;
	FKraterUpgrades Upgrades;
	FKraterStock Stock;
	/** The hoists that stand. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<AKraterHoist>> Hoists;
	/** The shakers that stand. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<AKraterShaker>> Shakers;
	/** The automatic drills that stand. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<AKraterBore>> Bores;
	/** The belts that are laid, and all that is on them. */
	FKraterBelt Belt;
};
