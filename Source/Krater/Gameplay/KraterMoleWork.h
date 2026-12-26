#pragma once

#include "CoreMinimal.h"
#include "KraterField.h"
#include "KraterMoleWork.generated.h"

class UKraterTuning;

/** What a mole can do at a level. */
struct FKraterMolePower
{
	/** Metres a second through firm ground and through its own tunnels, and the kilos it carries. */
	double Dig = 0, Drive = 0, Cap = 0;
	/** The longest way from its station, and how far around its mark it smells crystals, in metres. */
	double Reach = 0, Scent = 0;
	/** The share of the ground it takes along. It presses the rest into the tunnel's wall. */
	double Keep = 1;
	/** The hardest layer it breaks. */
	int32 MaxLayer = 0;

	static FKraterMolePower At(int32 Level, const UKraterTuning& Tuning);
};

/** Where a mole's station stands on the ring, in metres. */
USTRUCT()
struct FKraterMoleSpot
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	double Along = 0;
	UPROPERTY(SaveGame)
	FVector2D Stand = FVector2D::ZeroVector;
	UPROPERTY(SaveGame)
	FVector2D Hopper = FVector2D::ZeroVector;
	/** Where the middle of the mole's cutter is while it rests, and the way from there into the pit. */
	UPROPERTY(SaveGame)
	FVector Home = FVector::ZeroVector;
	UPROPERTY(SaveGame)
	FVector2D Inward = FVector2D::ZeroVector;
	/** Degrees the station is turned. */
	UPROPERTY(SaveGame)
	double Face = 0;

	/** The spot nearest to where the player aims. */
	static FKraterMoleSpot Plan(const FVector2D& Aim);

	/** Why no station can stand here, or null when one can. Others are the places of the machines on the ring already. */
	const TCHAR* Problem(const FVector& Player, TConstArrayView<double> Others) const;
};

/** A tunnel that is still to be dug. */
struct FKraterMoleWay
{
	enum EProblem { None, TooHard, TooFar, InTheWay };

	EProblem Problem = None;
	/** The layer that is too hard. */
	int32 Layer = 0;
	/** The way from the station to its end, in metres. */
	double Metres = 0;
	/** The place in the tunnels it starts from. */
	int32 From = 0;
	/** Where the cutter goes, one step after the other. */
	TArray<FVector> Places;

	/** Why it cannot be dug, for the player, or empty when it can. Reach is as far as the mole goes. */
	FString Explain(double Reach) const;
};

/** One step of a mole's tunnels. */
USTRUCT()
struct FKraterMoleNode
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	FVector Place = FVector::ZeroVector;
	/** The one before it on the way home. The station has none. */
	UPROPERTY(SaveGame)
	int32 Parent = INDEX_NONE;
	/** Metres to the station. */
	UPROPERTY(SaveGame)
	double Way = 0;
};

/**
 * A mole's round, without its looks. Its tunnels are a tree that grows out of the station, so there is always one way home.
 *
 *   Waits -> Goes   when it has a tunnel to dig, or smells a crystal near its mark
 *   Goes  -> Digs   at the end of the tunnel
 *   Digs  -> Goes   to the next crystal     -> Back when it is full, or nothing is left that it can reach
 *   Goes, Digs -> Back when somebody stays in its way
 *   Back  -> Pours  at the station          -> Waits when it is empty
 *
 * Implements design/game-brief.md, Features: "Kademeli otomasyon".
 */
USTRUCT()
struct FKraterMoleWork
{
	GENERATED_BODY()

	/** The save keeps the number: a new one goes to the end. */
	enum EState { Waits, Goes, Digs, Back, Pours };

	/** Half the width of a tunnel, the length of a step, and how far the mole's tail is behind its cutter, in metres. */
	static constexpr double Half = 1.3, Step = 0.5, Tail = 2.6;

	UPROPERTY(SaveGame)
	uint8 State = Waits;
	UPROPERTY(SaveGame)
	FKraterLoad Load;
	/** What it has brought to the station. */
	UPROPERTY(SaveGame)
	FKraterLoad Hopper;
	/** A friend's game is told of these on its own, by AKraterDigger::ClientTunnels: they grow too long for one message. Until then it has none. */
	UPROPERTY(SaveGame, NotReplicated)
	TArray<FKraterMoleNode> Nodes;
	/** Where the player sent it, once somebody has. */
	UPROPERTY(SaveGame)
	TOptional<FVector> Mark;
	/** The layer that stopped it on the way to its mark, or INDEX_NONE. */
	UPROPERTY(SaveGame)
	int32 HardLayer = INDEX_NONE;
	/** Whether somebody stands in its way. */
	UPROPERTY()
	bool bBlocked = false;
	/** Whether it has nothing to do until a player shows it another place. */
	UPROPERTY(SaveGame)
	bool bIdle = true;

	/** Puts it into its station. */
	void Start(const FKraterMoleSpot& Spot);
	/** In a friend's game: takes in the steps of its tunnels from this one on, as the host's game tells them. */
	void Learn(const FKraterMoleSpot& Spot, int32 From, const TArray<FKraterMoleNode>& Steps);

	/** The tunnel it would dig to a place. It has to know its tunnels. Avoid are the feet of the machines that it must not dig under. */
	FKraterMoleWay Plan(const FKraterField& Field, const FVector& Target, const FKraterMolePower& Power, TConstArrayView<FVector> Avoid) const;
	/** Sends it down a planned way. It sets off as soon as it can. */
	void Send(const FKraterMoleWay& Way);

	/** Goes on for a moment. Room is what still fits into the station's hopper. True when Out has to be cut now. */
	bool Run(double Seconds, const FKraterField& Field, const FKraterMolePower& Power, double Room, TConstArrayView<FVector> Avoid, FKraterBite& Out);
	/** Takes in what that bite gave. */
	void Take(const FKraterBiteResult& Result, const FKraterField& Field, const FKraterMolePower& Power);

	/** The middle of its cutter, or a place this far behind it along the tunnel. */
	FVector At(double Behind = 0) const;
	/** The way it drives now, or none when it stands. */
	FVector Heading() const;
	/** Whether it drives tail first. */
	bool IsBacking() const;
	/** Metres it has driven, below zero for the way back. */
	UPROPERTY()
	double Driven = 0;

	/** The lowest place for the middle of a tunnel in the open air: a mole does not fly. */
	static FVector Rest(const FKraterField& Field, const FVector& Place);

private:
	/** Seconds it waits for somebody to step aside, and between two looks around for work. */
	static constexpr double Patience = 3, Rests = 1;
	/** Tunnels branch off no nearer to the station than this. */
	static constexpr double Ramp = 4.5;

	/** Drives towards a node. True once it is there. */
	bool Drive(double Metres, int32 Goal);
	/** The next node on the way from Here to a goal, or Here at the goal. */
	int32 Toward(int32 Goal) const;
	/** Finds the next crystal it smells and plans the way there. */
	bool Seek(const FKraterField& Field, const FKraterMolePower& Power, TConstArrayView<FVector> Avoid);
	void Follow(const FKraterMoleWay& Way);

	UPROPERTY(SaveGame, NotReplicated)
	FVector2D Inward = FVector2D::ZeroVector;
	/** It is at Here, or this many metres from there on the way to Next. */
	UPROPERTY(SaveGame, NotReplicated)
	int32 Here = 0;
	UPROPERTY(SaveGame, NotReplicated)
	int32 Next = INDEX_NONE;
	UPROPERTY(SaveGame, NotReplicated)
	double Past = 0;
	/** Where the tunnel goes on, and the steps of it, the last one first. */
	UPROPERTY(SaveGame, NotReplicated)
	int32 Face = 0;
	UPROPERTY(SaveGame, NotReplicated)
	TArray<FVector> Leg;
	/** The crystal it digs to, or INDEX_NONE on the way to the mark. */
	UPROPERTY(SaveGame, NotReplicated)
	int32 Sought = INDEX_NONE;
	/** Crystals it could not get to, and what it could do then. */
	TSet<int32> Skipped;
	FKraterMolePower SkippedWith;
	/** Whether the last step went through open air. */
	bool bOpen = false;
	double Waited = 0;
};
