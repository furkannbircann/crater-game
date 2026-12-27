#pragma once

#include "CoreMinimal.h"
#include "KraterField.h"
#include "KraterStand.h"
#include "KraterBoreWork.generated.h"

class UKraterTuning;

/** What an automatic drill can do at a level. */
struct FKraterBorePower
{
	/** Seconds for a bite, the bite's radius in metres, and the kilos its hold takes. */
	double Time = 1, Radius = 0, Cap = 0;
	/** The hardest layer it breaks. */
	int32 MaxLayer = 0;

	static FKraterBorePower At(int32 Level, const UKraterTuning& Tuning);
};

/**
 * An automatic drill's round, without its looks. It cuts bite after bite around itself with its arm and under itself with its crown, and so sinks a shaft
 * that is wide enough to walk round it: the crown waits until the arm has cleared all the way round.
 *
 *   Cuts  -> Full   when its hold is full        -> Cuts when something was taken out
 *   Cuts  -> Hard   when bite after bite fails   -> Cuts when a bite goes in again, as in ground that a shaker has broken up
 *   Cuts  -> Bottom when that is the bedrock
 *
 * Implements design/game-brief.md, Features: "Kademeli otomasyon".
 */
USTRUCT()
struct FKraterBoreWork
{
	GENERATED_BODY()

	enum EState { Cuts, Hard, Full, Bottom };

	/** How far from its middle the arm cuts and the crown cuts, in metres, and the bites of each in one round. */
	static constexpr double Ring = 1.42, Core = 0.48;
	static constexpr int32 RingBites = 9, CoreBites = 4, RoundBites = RingBites + CoreBites;

	UPROPERTY()
	uint8 State = Cuts;
	UPROPERTY(SaveGame)
	FKraterLoad Load;
	/** The hardest layer that its last bites failed at, or INDEX_NONE. */
	UPROPERTY()
	int32 HardLayer = INDEX_NONE;
	/** Where it cuts now, on the surface in the field's metres, and whether with its arm. */
	UPROPERTY()
	FVector Place = FVector::ZeroVector;
	UPROPERTY()
	bool bArm = true;
	/** Degrees the arm is turned to, or has to turn to for its next bite. */
	UPROPERTY()
	double Turn = 0;
	/** Whether there is anything to cut from where it stands. */
	UPROPERTY()
	bool bBusy = false;

	/** The room it takes. */
	static FKraterBulk Bulk() { return { 0.8, 2.25, 3, 0.05 }; }

	/** Goes on for a moment. IsFree tells whether the arm may come to a place. True when Out has to be cut now. */
	bool Run(double Seconds, const FKraterField& Field, const FVector& Foot, const FKraterBorePower& Power, TFunctionRef<bool(const FVector&)> IsFree, FKraterBite& Out);
	/** Begins anew at another place, with what is in its hold. */
	void Restart();
	/** Takes in what that bite gave. */
	void Take(const FKraterBiteResult& Result, const FKraterBorePower& Power);

private:
	/** Seconds until it tries again in ground that was too hard. */
	static constexpr double Rest = 2;

	/** Finds the next place that is worth a bite. */
	void Seek(const FKraterField& Field, const FVector& Foot, TFunctionRef<bool(const FVector&)> IsFree);
	/** The surface where it cuts, as high as the arm goes. */
	static double Surface(const FKraterField& Field, const FVector& Foot, const FVector& At) { return Field.TopAt(At.X, At.Y, Foot.Z + 1.7); }

	/** Whether the arm still has ground to clear above the foot. */
	static bool IsNarrow(const FKraterField& Field, const FVector& Foot);

	int32 Nth = INDEX_NONE;
	/** Every other round cuts between the bites of the one before. */
	bool bBetween = false;
	int32 Failed = 0;
	/** The layer under the last bite, which can stop it without being touched. */
	int32 Under = 0;
	double Spent = 0;
};
