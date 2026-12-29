#pragma once

#include "CoreMinimal.h"
#include "KraterGiantWork.generated.h"

class AKraterDigger;
class UKraterTuning;
struct FKraterLight;
struct FKraterRay;

/** Where the giant is: its feet, how far it leans over towards the crater, and which way it looks. In the world's metres and degrees. */
struct FKraterGiantPose
{
	FTransform Feet;
	/** The way it looks before it leans. */
	double Yaw = 0;
	/** From 0 upright to 1 bent over the crater, and from 0 with its hands on the shovel to 1 with one over the crater. */
	double Near = 0, Gives = 0;
	/** How far the lean goes, in degrees. */
	double Lean = 0;
	bool bDigs = false;
	/** Whether it has stopped its work for good, and stands beside its shovel. */
	bool bRests = false;
	/** From 0 to 1 with its head up to its own sky. */
	double Wonders = 0;
	/** From 0 with its shovel as it digs to 1 when that is stuck in the ground beside it, and whether its hands are on it. */
	double Stuck = 0;
	bool bGrips = false;
	/** How far the hand is open that has the crystal, from 0 to 1. */
	double Open = 0;
	/** How far that hand has swung to where the crystal comes down, in metres. */
	double Swings = 0;
	/** The middle of its head. */
	FVector Head = FVector::ZeroVector;
};

/**
 * What the giant behind the sky does: the star's light on its shovel makes it turn round, light on its face lets it see the player. It bends down over the mountains, lets a crystal fall
 * into the crater, and digs on once that is taken. Every game works out the rest from when that began.
 * Implements docs/superpowers/specs/2026-12-28-mirrors-design.md, "Oyuncu ne yaşar", 5 and 6.
 */
USTRUCT()
struct FKraterGiantWork
{
	GENERATED_BODY()

	enum EState : uint8
	{
		/** Its back to us. */
		Digs,
		/** It has seen the glint on its shovel: it turns, and looks for where that came from. */
		Turns,
		/** It has seen the player. */
		Comes,
		/** The crew has the crystal. It digs on, until that is given on to the small world: then it rests, and looks up. */
		Given,
		/** The story has been told: it has come back to watch the player, and stays. */
		Watches
	};

	UPROPERTY(SaveGame)
	uint8 State = Digs;
	/** Which way it lets the crystal down, in degrees to the right of its own way: where nothing stood when it saw the player. */
	UPROPERTY(SaveGame)
	float Aside = 25;
	/** When that began, by the clock that all players share. A save does not have it: there it was long ago. */
	UPROPERTY()
	double Since = -1e6;
	/** When the giant had seen the player, once the crystal is taken: its hand may still be on its way back then. */
	UPROPERTY()
	double Came = -1e6;
	/** Who took the crystal, to whom it flies. */
	UPROPERTY()
	TObjectPtr<AKraterDigger> Taker;

	/** How tall the crystal is where it lies, and how far the earth that it throws up goes from its middle, in metres. */
	static constexpr double Tall = 22, Wide = 5;
	/** Seconds after the giant has seen the player: it starts to come, its hand reaches over the crater, and lets go. */
	static constexpr double Starts = 1.6, Reaches = 1.8, Holds = 3.4;

	/** Whether the crew has given the crystal on to the small world in the core, when that was, and who did it. Implements docs/superpowers/specs/2026-12-29-small-world-design.md. */
	UPROPERTY(SaveGame)
	bool bPassedOn = false;
	/** By the clock that all players share. A save does not have it: there it was long ago. */
	UPROPERTY()
	double PassedOn = -1e6;
	UPROPERTY()
	TObjectPtr<AKraterDigger> Giver;

	/** Seconds after that: the hand over the small world opens, and the crystal has come down there. */
	static constexpr double GiverOpens = 1.1, SmallLands = 1.6;

	/** Whether the crew has the crystal with it now. */
	bool HasCrystal() const { return State == Given && !bPassedOn; }
	/** Gives it on. False when there is nothing to give. */
	bool PassOn(AKraterDigger* By, double Now);
	/** Seconds since it was given on. Less than nothing before. */
	double GetPassed(double Now) const { return bPassedOn ? Now - PassedOn : -1; }
	/** From 0 to 1: how far the giver's hand is over the small world, and how far it is open. */
	double GetGiving(double Now) const;
	double GetGiverOpen(double Now) const;
	/** Whether whoever gave it still has nothing in the way of what they look at. */
	bool IsShown(double Now) const { return bPassedOn && GetPassed(Now) < SmallLands + 4.4; }
	/** How tall the crystal is in that hand and in the small world, in metres: as tall as two of the small robots. */
	static constexpr double SmallTall = 0.13;
	/** From 0 to 1: how far the small furnace burns, and how much the small robots look up at who stands there. */
	double GetSmallFire(double Now) const;
	double GetSmallGaze(double Now) const;
	/** Then they nod: from 0 to 1 and back. */
	double GetSmallNod(double Now) const;
	/** Seconds since the giant stopped too, to stick its shovel in the ground. It waits with that until it digs again. Below zero before. */
	double GetRested(double Now, const UKraterTuning& Tuning) const;
	/** From 0 to 1: how far its head is up then, to a sky of its own. */
	double GetWonder(double Now, const UKraterTuning& Tuning) const;
	/** Seconds since it has looked up for long enough, which is the end of the story. Below zero before. */
	double GetOver(double Now, const UKraterTuning& Tuning) const;
	/** Lets it come to watch the player, once all of them have read the end or enough time has gone by. True when it begins. Only the host's game does this. */
	bool Watch(bool bAllHaveRead, double Now, const UKraterTuning& Tuning);

	/** What the light has to fall on now, if there is something. */
	TOptional<FVector> GetTarget(double Now, const UKraterTuning& Tuning) const;
	/** Whether light that is lost in the sky goes there. */
	static bool Touches(const FKraterRay& Ray, const FVector& Target);
	static bool Touches(const FKraterLight& Light, const FVector& Target);
	/** Goes on with the light as it is now. True when something new has begun. Only the host's game does this. */
	bool Step(const FKraterLight& Light, double Now, float Seconds, const UKraterTuning& Tuning);

	FKraterGiantPose GetPose(double Now, const UKraterTuning& Tuning) const;
	/** Where its shovel sticks in the ground: the ground there, and the way that it looks as it digs. */
	static FTransform GetDigging(const UKraterTuning& Tuning);
	/** Where the tips of its fingers hold the crystal: behind the place where that comes to stand, so that one sees it fall straight down. */
	FVector GetHand(const UKraterTuning& Tuning) const;
	/** How much of the crystal's height hangs under those tips. */
	static constexpr double Hangs = 0.93;

	/** Where the crystal comes to stand: on the crater floor on the giant's side, away from the pit and its machines. */
	FVector GetLanding(const UKraterTuning& Tuning) const;
	/** Finds the place for that nearest to its usual one where nothing stands, or the one with the most room. Feet has places on the crater floor, with the metres that each takes as Z. */
	void FindLanding(TConstArrayView<FVector> Feet, const UKraterTuning& Tuning);
	/** Whether something that takes so many metres round this place would be in the crystal's way, or stand in it. */
	bool Needs(const FVector2D& Place, double Metres, const UKraterTuning& Tuning) const;
	/** Seconds since the crystal was let go. Less than nothing while the giant has it. */
	double GetFall(double Now, const UKraterTuning& Tuning) const;
	/** The foot of the falling crystal, so many seconds after it left the hand at From. */
	FVector GetFalling(double Seconds, const FVector& From, const UKraterTuning& Tuning) const;
	bool IsLying(double Now, const UKraterTuning& Tuning) const { return State == Comes && GetFall(Now, Tuning) >= GetFallLasts(Tuning); }
	/** Whether somebody at that place can take it. */
	bool IsInReach(const FVector& Place, double Now, const UKraterTuning& Tuning) const;
	/** Takes it. False when there is nothing to take. */
	bool Take(AKraterDigger* By, double Now, const UKraterTuning& Tuning);

private:
	static double GetFallLasts(const UKraterTuning& Tuning);
	/** From 0 to 1: its hand over the crater, so many seconds after it has seen the player. */
	static double GetGives(double Gone, const UKraterTuning& Tuning);
	/** For how long the light has been on what it has to fall on. */
	float Lit = 0;
};
