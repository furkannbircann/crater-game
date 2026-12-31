#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "KraterBeltWork.h"
#include "KraterCoreWork.h"
#include "KraterDay.h"
#include "KraterGateWork.h"
#include "KraterMazeWork.h"
#include "KraterMoonGateWork.h"
#include "KraterSealWork.h"
#include "KraterGiantWork.h"
#include "KraterStarWork.h"
#include "KraterVeinWork.h"
#include "KraterMoonWork.h"
#include "KraterGear.h"
#include "KraterStock.h"
#include "KraterTuning.h"
#include "KraterUpgrades.h"
#include "KraterRelics.h"
#include "KraterSwarmWork.h"
#include "KraterGameState.generated.h"

class AKraterBore;
class AKraterCatcher;
class AKraterGate;
class AKraterHoist;
class AKraterLaser;
class AKraterMachine;
class AKraterMole;
class AKraterNest;
class AKraterRig;
class AKraterShaker;
struct FKraterSite;

/** A hopper on the ring, of a hoist or of a mole's station. A belt under it takes its load along. */
struct FKraterRimHopper
{
	/** Where it is along the ring, and on the ground, in metres. */
	double Along;
	FVector2D Place;
	FKraterLoad* Load;
};

/** The cheats, in the order of their screen. The first ones stay on until they are turned off, or the game ends. */
namespace EKraterCheat
{
	enum Type : int32
	{
		/** Buying costs nothing, the bag never fills, the tank stays full, the tool breaks everything, the machines hurry. */
		Money, Bag, Fuel, Tool, Speed, Toggles,
		GiveMoney = Toggles, OpenLocks, GiveMachines, RaiseLevels, SkipHours, StartOver, GoBack,
		/** More ground for the moon, and the core in the hands before its stand. */
		Moon,
		/** All of the moon's end at once: its veins and its heart burn, everybody is home, and it bursts. */
		Burst,
		/** The star's light down to the seal: a shaft, three mirrors, and the seal wakes. */
		Seal,
		/** All of that, and the lines have been over the land: they run up the sky, and it opens. */
		Sky,
		/** The light has been on the giant's face: it bends down and lets its crystal fall. */
		Giant,
		/** That crystal is in the belt, and the player before the small world. */
		SmallWorld,
		/** Jumps: to the camp, and then into each EKraterLayer under the dust. */
		Camp, Clay, BlueRock, Basalt, MeteorIron, VoidGlass,
		/** Into the star labyrinth, and on where the crew left it. */
		Maze,
		/** To the core in its room, with its seal broken. */
		Core,
		/** Through the ring, which opens for that, onto the moon. */
		Ring, Count
	};
}

/** What the whole crew shares: the money, and the upgrades and machines bought with it. The host's game changes it, and the engine tells the friends' games. */
UCLASS()
class AKraterGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	UPROPERTY(Replicated)
	bool bInLobby = false;

	// PlayerArray order can differ between peers. Keep gaps when a guest leaves.
	UPROPERTY(Replicated)
	TArray<TObjectPtr<APlayerState>> LobbySeats;
	APlayerState* LobbyMember(int32 Index) const { return LobbySeats.IsValidIndex(Index) ? LobbySeats[Index].Get() : nullptr; }
	void SetLobbyHost(APlayerState* Host);
	virtual void AddPlayerState(APlayerState* Member) override;
	virtual void RemovePlayerState(APlayerState* Member) override;
private:
	void SeatGuest(APlayerState* Member);
public:
	virtual void PostInitializeComponents() override;
	/** The engine tells of everything that is marked Replicated by itself, and still wants this. */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override { Super::GetLifetimeReplicatedProps(OutLifetimeProps); }
	/** The first thing a friend's game hears of the host's: it builds the camp and begins. */
	virtual void OnRep_ReplicatedHasBegunPlay() override;
	virtual void OnRep_ReplicatedWorldTimeSecondsDouble() override;
	/** Lets the machines and bodies of this dig end with it when a friend's game goes on to the next one. */
	virtual void SeamlessTravelTransitionCheckpoint(bool bToTransitionMap) override;

	/** What the crew's level of this kind gives. */
	double Give(int32 Kind) const { return FKraterUpgrades::Give(Kind, Upgrades.Level[Kind], *GetDefault<UKraterTuning>()); }

	/** How many times its worth a load is sold for now: by the furnace's level and by how many are in. */
	double GetSale() const { return Relics.SaleFactor() * Give(EKraterUpgrade::Furnace) * FKraterUpgrades::CrewShare(PlayerArray.Num(), *GetDefault<UKraterTuning>()); }

	/** The money there is to spend. While that cheat is on it has no end, and paying from it leaves the crew's own alone. */
	double& Purse() { return bCheat[EKraterCheat::Money] ? Endless : Money; }
	double Purse() const { return bCheat[EKraterCheat::Money] ? Endless : Money; }

	/** The time of day, by the clock that all players share. */
	FKraterDay GetDay() const { return FKraterDay::At(DayStart + GetServerWorldTimeSeconds(), *GetDefault<UKraterTuning>()); }

	/** Pays for a load, and lets it go up into the moon. Only the host's game does this. */
	void Sell(const FKraterLoad& Load);

	/** The hoppers of all hoists and moles that stand. */
	TArray<FKraterRimHopper> GetHoppers() const;
	/** Where something stands on the ring: those hoppers, and the other feet of the bridges. */
	TArray<double> GetRimPlaces() const;
	/** What stands on the crater floor behind the belts, with the metres that each takes as Z. */
	TArray<FVector> GetFloorFeet() const;
	/** All that the next machine has to fit in with. */
	FKraterSite GetSite(const AKraterHoist* Without = nullptr) const;
	/** The machines that a drone can bring to another place. */
	TArray<AKraterRig*> GetMovable() const;
	/** How many of them are not over a belt. */
	int32 GetHoppersWithoutBelt() const;
	/** Whether one more belt would be of use: to a hopper that has none, or to one that still waits to be built. */
	bool HasUseForBelt() const { return Stock.Held[EKraterMachine::Belt] < GetHoppersWithoutBelt() + Stock.Held[EKraterMachine::Hoist] + Stock.Held[EKraterMachine::Mole] + Stock.Held[EKraterMachine::Bridge]; }
	/** Where the machines in the pit stand, in the field's metres. */
	TArray<FVector> GetFeet() const;
	/** Every machine that stands, but the belts. */
	TArray<AKraterMachine*> GetMachines() const;
	/** How many are broken. The belts count as one. */
	int32 CountBroken() const;
	/** Puts a machine on its list below, or takes it off. */
	void Enlist(AKraterMachine& Machine, bool bStands);

	/** Which cheats are on, as 0 or 1: the engine shares no arrays of bool. Not kept in the save. */
	UPROPERTY(Transient, Replicated)
	uint8 bCheat[EKraterCheat::Toggles] = {};
	/** Seconds after dawn at which the game started. */
	UPROPERTY(Transient, Replicated)
	double DayStart = 0;
	UPROPERTY(SaveGame, Replicated)
	double Money = 0;
	UPROPERTY(SaveGame, Replicated)
	FKraterUpgrades Upgrades;
	UPROPERTY(SaveGame, Replicated)
	FKraterStock Stock;
	/** The lamps that hang are in it too. */
	UPROPERTY(SaveGame, Replicated)
	FKraterGear Gear;
	/** Whether the gear shop has this EKraterGear: the mirrors come with the star. */
	bool IsSold(int32 Kind) const { return Kind != EKraterGear::Mirror || Star.GetJoin(GetServerWorldTimeSeconds(), *GetDefault<UKraterTuning>()) >= 1; }
	/** Metres under the crater floor that anybody of the crew has been. */
	UPROPERTY(SaveGame, Replicated)
	float Deepest = 0;
	/** The hoists that stand, and the bridge cranes. */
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
	/** The gates that stand: one at the most. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<AKraterGate>> Gates;
	/** The gate of which only the ring on the surface stands, or null. */
	AKraterGate* GetHalfGate() const;
	/** The drones' nests that stand. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<AKraterNest>> Nests;
	/** The asteroid catchers that stand. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<AKraterCatcher>> Catchers;
	/** The posts of the orbital lasers that stand. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<AKraterLaser>> Lasers;
	/** What the gate has stored. It fills up only while the gate stands. */
	UPROPERTY(SaveGame, Replicated)
	FKraterGateWork Gate;
	/** How far the crew is in the star labyrinth. */
	UPROPERTY(SaveGame, Replicated)
	FKraterMazeWork Maze;
	/** Where the core is that the labyrinth seals. */
	UPROPERTY(SaveGame, Replicated)
	FKraterCoreWork Core;
	/** All the ground that was sold, as the moon that stands in the sky. */
	UPROPERTY(SaveGame, Replicated)
	FKraterMoonWork Moon;
	/** The ring that leads up to it. */
	UPROPERTY(SaveGame, Replicated)
	FKraterMoonGateWork Ring;
	/** The light in the moon's ground. */
	UPROPERTY(SaveGame, Replicated)
	FKraterVeinWork Veins;
	/** What becomes of the moon after that. */
	UPROPERTY(SaveGame, Replicated)
	FKraterStarWork Star;
	/** What its light is to wake far down. */
	UPROPERTY(SaveGame, Replicated)
	FKraterSealWork Seal;
	/** What the giant behind the sky does, and whether the crew has its crystal. */
	UPROPERTY(SaveGame, Replicated)
	FKraterGiantWork Giant;
	UPROPERTY(SaveGame, Replicated)
	FKraterRelics Relics;
	UPROPERTY(SaveGame, Replicated)
	FKraterSwarmWork Swarm;
	/** Stored only by the host until the matching ball lands. */
	UPROPERTY(SaveGame)
	TArray<FKraterLoad> SandBalls;
	/** The belts that are laid, and all that is on them. */
	UPROPERTY(SaveGame, Replicated)
	FKraterBelts Belt;

private:
	/** So much that no price can be seen in it. */
	double Endless = UE_BIG_NUMBER;
};
