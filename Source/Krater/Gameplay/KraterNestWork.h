#pragma once

#include "CoreMinimal.h"
#include "KraterLoad.h"
#include "KraterNestWork.generated.h"

class FKraterField;
class UKraterTuning;

/** What the drones of a nest can do at a level. */
struct FKraterDronePower
{
	/** How many each nest has, the kilos one carries, and its metres a second. */
	int32 Count = 1;
	double Cap = 0, Speed = 0;

	static FKraterDronePower At(int32 Level, const UKraterTuning& Tuning);
};

/** The way of a drone from one place to another: straight up, across at its own height, and straight down, with round corners. In metres. */
struct FKraterFlight
{
	/** Seconds in which a drone gets up to its speed, and in which it stops again. */
	static constexpr double Ramp = 1.2;
	/** The widest corner. */
	static constexpr double Corner = 3;

	FVector From = FVector::ZeroVector, To = FVector::ZeroVector;
	/** The height at which it goes across. */
	double Cruise = 0;

	double GetLength() const;
	/** The place after so many metres. */
	FVector GetPlace(double Metres) const;
	/** How long it takes at a pace, in metres a second. */
	double GetSeconds(double Pace) const;
	/** Where the drone is so many seconds after it has set off. */
	FVector At(double Seconds, double Pace) const;

private:
	/** The metres it goes up, across and down along its straight pieces, and the radius of the corners between them. */
	struct FPieces { double Up, Over, Down, Round; };
	FPieces Split() const;
};

/** One drone and what it does. */
USTRUCT()
struct FKraterDrone
{
	GENERATED_BODY()

	/**
	 *   Rests   on its pad                      -> Fetches when there is a machine worth the way
	 *   Fetches flies to a machine              -> Takes   over it
	 *   Takes   hangs there with its new load   -> Brings
	 *   Brings  flies to the furnace            -> Pours   in front of it
	 *   Pours   hangs there                     -> Fetches the next load, or Returns
	 *   Returns flies home                      -> Rests
	 *
	 * A machine that is to stand elsewhere is no load, but hangs under the drone itself:
	 *   Fetches flies to it                     -> Lifts   over it
	 *   Lifts   hangs there with its light on   -> Hauls
	 *   Hauls   flies to the new place          -> Sets    over it
	 *   Sets    hangs there                     -> Fetches the next load, or Returns
	 */
	enum EState { Rests, Fetches, Takes, Brings, Pours, Returns, Lifts, Hauls, Sets };

	UPROPERTY()
	uint8 State = Rests;
	/** Where it flies, in the field's metres. Where it hangs or rests, it is at the end of its last way. */
	UPROPERTY()
	FVector From = FVector::ZeroVector;
	UPROPERTY()
	FVector To = FVector::ZeroVector;
	/** When it began with this, by its nest's clock, and how fast it flies. */
	UPROPERTY()
	double Began = 0;
	UPROPERTY()
	float Pace = 1;
	/** Where its light reaches down to while it takes a load. */
	UPROPERTY()
	FVector Mark = FVector::ZeroVector;
	/** What it carries. The only thing that a save keeps of it. */
	UPROPERTY(SaveGame)
	FKraterLoad Load;
	/** The machine it is on its way to or hangs over, or INDEX_NONE. Only the host's game knows it. */
	int32 Source = INDEX_NONE;
	/** The machine that hangs under it, or that it has its light on to lift it. */
	UPROPERTY()
	TObjectPtr<AActor> Cargo;

	bool Flies() const { return State == Fetches || State == Brings || State == Returns || State == Hauls; }
	/** Whether it moves a whole machine just now. */
	bool Holds() const { return State == Lifts || State == Hauls || State == Sets; }
	/** Whether no other drone should go to its machine. */
	bool IsBusyAt(int32 Machine) const { return Source == Machine && (State == Fetches || State == Takes || Holds()); }
};

/** A machine that a drone can take a load from, or that is to be moved itself. */
struct FKraterDroneSource
{
	/** A number for the machine, which stays the same while it stands. */
	int32 Id = INDEX_NONE;
	/** Where a drone hangs over it, and where its load comes out, in the field's metres. */
	FVector Hover = FVector::ZeroVector, Mark = FVector::ZeroVector;
	FKraterLoad* Load = nullptr; // null only when it is to be moved
	/** Kilos it holds when it is full. */
	double Cap = 0;
	/** Whether it has stopped, so that nothing more comes into it. */
	bool bStopped = false;
	/** Whether another drone sees to it. */
	bool bTaken = false;
	/** Where a drone hangs when it has brought the machine to its new place, if it is to be moved. That comes before any load. */
	TOptional<FVector> Goal;
};

/**
 * The drones of a nest, without their looks. All that a drone does follows from what it began and when, by a clock that all games share: that is
 * all a friend's game has to be told.
 * Implements docs/superpowers/specs/2026-12-26-nest-design.md, "Kurallar".
 */
USTRUCT()
struct FKraterNestWork
{
	GENERATED_BODY()

	/** The most drones that a nest has. */
	static constexpr int32 Most = 3;
	/** How high over a machine's foot a drone hangs, in metres: over a shaker that stands on a drill too. */
	static constexpr double Height = 4.8;

	/** Where the drones of a nest rest and pour, in the field's metres. */
	struct FPlaces
	{
		FVector Pads[Most], Fire[Most];
	};

	UPROPERTY(SaveGame)
	FKraterDrone Drones[Most];
	/** Which of the crew's nests it is, counted from 0. Its drones fly at heights of their own. */
	UPROPERTY()
	int32 Slot = 0;

	/** Puts every drone on its pad, with what it carried. */
	void Start(const FPlaces& Places);
	/** Whether there is anything to do at a moment of the nest's clock. Until then nobody has to look for machines. */
	bool IsDue(double Now, const UKraterTuning& Tuning) const;
	/** Goes on up to a moment of the nest's clock. Burn sells a load. */
	void Run(double Now, const FKraterDronePower& Power, const FPlaces& Places, TArrayView<FKraterDroneSource> Sources, TFunctionRef<void(const FKraterLoad&)> Burn, const UKraterTuning& Tuning);
	/** Where a drone is at a moment of the nest's clock. */
	FVector At(int32 Drone, double Now, const UKraterTuning& Tuning) const;
	/** All that is on its way, and is not any more. */
	FKraterLoad TakeAll();

	/** Whether a drone can come down to a machine's foot from the sky. */
	static bool IsOpen(const FKraterField& Field, const FVector& Foot);
	/** Where the drones of a nest pour, counted from the furnace's own place. Its front looks along Y. */
	static FVector GetFire(int32 Slot, int32 Drone);

private:
	FKraterFlight GetFlight(int32 Drone, const UKraterTuning& Tuning) const;
	/** When a drone is done with what it does. */
	double GetEnd(int32 Drone, const UKraterTuning& Tuning) const;
	/** Sends it off to somewhere. */
	void Fly(FKraterDrone& Drone, uint8 State, const FVector& To, double Now, const FKraterDronePower& Power);
	/** Gives it its next thing to do. */
	void Seek(int32 Drone, double Now, const FKraterDronePower& Power, const FPlaces& Places, TArrayView<FKraterDroneSource> Sources, const UKraterTuning& Tuning);

	/** When the resting drones look for work again. */
	double NextLook = 0;
};
