#pragma once

#include "CoreMinimal.h"
#include "KraterStand.h"
#include "KraterGateWork.generated.h"

class UKraterTuning;

/** Where somebody comes out of a gate, in the field's metres, and the degrees they look then. */
struct FKraterWayOut
{
	FVector Feet = FVector::ZeroVector;
	double Face = 0;
};

/**
 * The teleport gate, without its looks: how many openings it has stored, how long it is open, who goes through its ring and where they come out.
 * The crew's own and not the machine's, so that taking the gate down and putting it up again does not fill it.
 * Implements docs/superpowers/specs/2026-12-26-gate-design.md, "Kurallar".
 */
USTRUCT()
struct FKraterGateWork
{
	GENERATED_BODY()

	/** The ring as make_gate.py has it, in metres: how wide it is inside from its middle, and how high that middle is over the foot. */
	static constexpr double Radius = 1.0, Middle = 1.15;
	/** How far before the ring in the camp one comes out, in metres. */
	static constexpr double Before = 1.5;

	/** The room it takes. It always stands upright: the posts under it reach down to lower ground. */
	static FKraterBulk Bulk() { return { 1.0, 2.5, 2.6, 0 }; }

	/** Seconds until one opening has filled up again, at a level. */
	static double GetSeconds(int32 Level, const UKraterTuning& Tuning);
	/** How many openings are ready. What is over the last whole one is the next, filling up. */
	UPROPERTY(SaveGame)
	double Stored = 0;
	/** Until when it is open, by the clock that all players share. */
	UPROPERTY()
	double OpenUntil = 0;

	bool IsOpen(double Now) const { return Now < OpenUntil; }
	/** Spends an opening. False, and nothing has changed, when it is open already or none is ready. */
	bool Open(double Now, const UKraterTuning& Tuning);
	/** Lets the openings fill up for some seconds, one after the other. */
	void Fill(double Seconds, int32 Level, const UKraterTuning& Tuning);
	/** Seconds until an opening is ready, or zero when one is. */
	double GetWait(int32 Level, const UKraterTuning& Tuning) const;

	/** Whether the middle of a body has gone through the ring between two moments. The places are in metres from the gate's foot: X to its side, Y out of its front, Z up. */
	static bool Crosses(const FVector& Was, const FVector& Is);
	/** Whether the ring touches no ground here, and somebody can walk through it. Face is where its front looks, in degrees. */
	static bool Fits(const FKraterField& Field, const FVector& Foot, double Face);
	/** Where somebody comes out who went in at the other end: in front of it, or behind it where the ground is in the way there, or else within the ring. They look away from it. */
	static FKraterWayOut FindWayOut(const FKraterField& Field, const FVector& Foot, double Face);
};
