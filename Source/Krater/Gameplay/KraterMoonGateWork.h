#pragma once

#include "CoreMinimal.h"
#include "KraterMoonWork.h"
#include "KraterMoonGateWork.generated.h"

class UKraterTuning;

/**
 * The way to the moon, without its looks: a ring of six moon stones that comes up beside the altar by itself, hangs there dull, and is open for good once somebody has let the light of the small world into it.
 * Implements the way up of docs/superpowers/specs/2026-12-27-ending-design.md, scene 4.
 */
USTRUCT()
struct FKraterMoonGateWork
{
	GENERATED_BODY()

	enum EState : uint8
	{
		/** The moon stands high, and nothing is there. */
		Away,
		/** The moon has come down, or does so now, and the ring is there without light. */
		Risen,
		/** The light flows into it, or has done so: it is open. */
		Lit
	};

	/** The ring, in metres: from its middle to the middles of its stones, how high its middle is over the ground, and how far from it one still walks through. */
	static constexpr double Radius = 1.95, Middle = 2.0, Way = 1.5;
	static constexpr int32 Stones = 6;
	/** Where the one in the camp stands, in metres: beside the altar, on the side where no shop is. */
	static inline const FVector2D Foot = FVector2D(-20.1, -34.4);

	UPROPERTY(SaveGame)
	uint8 State = Away;
	/** When it came into this state, by the clock that all players share. A save does not have it: there all of it was long ago. */
	UPROPERTY()
	double Since = -1e6;
	/** What the moon was made of when it came down: its ground is made of that, whatever is sold later. Empty in a dig that was opened again, whose save has the ground itself. */
	UPROPERTY()
	TArray<FKraterMoonBand> Bands;

	/** The moon comes down and the ring up. */
	void Rise(double Now);
	/** Lets the light in. False, and nothing has changed, when the ring is not there yet or has it already. */
	bool Light(double Now, const UKraterTuning& Tuning);

	/** How much of the coming is over, from 0 to 1. */
	float GetRise(double Now, const UKraterTuning& Tuning) const;
	/** How far the moon has come down: it does that first. */
	float GetSink(double Now, const UKraterTuning& Tuning) const;
	/** How far this stone is up. They come one after the other. */
	float GetStone(int32 Stone, double Now, const UKraterTuning& Tuning) const;
	/** How much light is in it, from 0 to 1. */
	float GetFill(double Now, const UKraterTuning& Tuning) const;
	/** Whether somebody can give it light now. */
	bool IsDull(double Now, const UKraterTuning& Tuning) const { return State == Risen && GetRise(Now, Tuning) == 1; }
	bool IsOpen(double Now, const UKraterTuning& Tuning) const { return GetFill(Now, Tuning) == 1; }

	/** Where the middle of a stone hangs, in metres from the ring's foot: X to its side, Y out of its front, Z up. One walks through between the two lowest. */
	static FVector GetPlace(int32 Stone);
	/** Whether the middle of a body has gone through the ring between two moments, in the same metres. */
	static bool Crosses(const FVector& Was, const FVector& Is);
};
