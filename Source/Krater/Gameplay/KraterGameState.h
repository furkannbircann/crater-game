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
class AKraterMole;
class AKraterShaker;

/** A hopper on the ring, of a hoist or of a mole's station. A belt under it takes its load along. */
struct FKraterRimHopper
{
	/** Where it is along the ring, and on the ground, in metres. */
	double Along;
	FVector2D Place;
	FKraterLoad* Load;
};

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

	/** The hoppers of all hoists and moles that stand. */
	TArray<FKraterRimHopper> GetHoppers() const;
	/** How many of them are not over a belt. */
	int32 GetHoppersWithoutBelt() const;
	/** Whether one more belt would be of use: to a hopper that has none, or to one that still waits to be built. */
	bool HasUseForBelt() const { return Stock.Held[EKraterMachine::Belt] < GetHoppersWithoutBelt() + Stock.Held[EKraterMachine::Hoist] + Stock.Held[EKraterMachine::Mole]; }
	/** Where the machines in the pit stand, in the field's metres. */
	TArray<FVector> GetFeet() const;

	/** Seconds after dawn at which the game started. */
	double DayStart = 0;
	UPROPERTY(SaveGame)
	double Money = 0;
	UPROPERTY(SaveGame)
	FKraterUpgrades Upgrades;
	UPROPERTY(SaveGame)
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
	/** The moles whose stations stand. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<AKraterMole>> Moles;
	/** The belts that are laid, and all that is on them. */
	UPROPERTY(SaveGame)
	FKraterBelts Belt;
};
