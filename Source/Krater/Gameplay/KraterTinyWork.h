#pragma once

#include "CoreMinimal.h"

class FKraterField;
class UKraterTuning;
struct FKraterChunkMesh;

/**
 * The small world in the core: the players' own pit as it looks from above, in the bowl of the shell.
 * Its heights are in the shell's own centimetres, from the shell's middle. Plain rules without an actor, so they can be tested.
 * Implements docs/superpowers/specs/2026-12-27-labyrinth-design.md, "Minik dünya".
 */
struct FKraterTinyPit
{
	/** Places read along each side, and how many metres of the real ground there are from the middle to the edge. The corners of the claim still fit in. */
	static constexpr int32 Side = 133;
	static constexpr double Span = 39;
	/** Centimetres: how wide the small world is from its middle, how high its ground lies in the shell, and how far inside the shell reaches. */
	static constexpr double Wide = 30.5, Level = -4, Inside = 31;
	/** Small centimetres for each real metre, sideways and down. It is flatter than the real one, or its deepest place would not fit into the shell. */
	static constexpr double Across = Wide / Span, Down = 0.363;

	/** Begins to read the ground again. What was there before stays until all of it is read. */
	void Begin() { Row = 0; }
	bool IsReading() const { return Row < Side; }
	/** Whether there is anything to show. */
	bool IsThere() const { return !Real.IsEmpty(); }
	/** Reads so many rows more. True when that was the last one, and the new ground has taken the place of the old. */
	bool Read(const FKraterField& Field, int32 Rows);

	/** Where something in the field's metres is in the small world, not counting its height. */
	static FVector2D ToTiny(const FVector& Place) { return FVector2D(Place) * Across; }
	/** How high the small ground is at a place. */
	double HeightAt(double X, double Y) const;
	/** How deep the real ground is at a place of the small one, in metres from the crater floor, below zero in the pit. */
	double RealAt(double X, double Y) const;
	/** Its surface, with the textures of the real one. */
	FKraterChunkMesh Draw() const;

private:
	/** The heights of the real ground in metres, row by row, and those that are being read. */
	TArray<float> Real, Next;
	int32 Row = Side;
};

/** One of the small robots: it runs from place to place in the pit, digs a little and runs on. Its jetpack takes it up and down the walls. */
struct FKraterTinyDigger
{
	/** Where it stands, in the shell's centimetres, and where it looks, in degrees. */
	FVector Place = FVector::ZeroVector;
	double Yaw = 0;
	/** The same way it goes, in centimetres a second. */
	FVector Velocity = FVector::ZeroVector;
	bool bFlies = false, bDigs = false;
	/** How far its stroke is, from 0 to 1. */
	float Phase = 1;

	void Step(const FKraterTinyPit& Pit, const UKraterTuning& Tuning, FRandomStream& Random, float Seconds);
	/** Stops what it does, comes down to the ground if it is in the air, and turns to something. */
	void Watch(const FKraterTinyPit& Pit, const UKraterTuning& Tuning, const FVector& At, float Seconds);

private:
	FVector2D Goal = FVector2D::ZeroVector;
	/** Seconds that it still digs here, and that it is on its way. */
	float Stays = 0, Goes = 0;
	bool bStarted = false;
};
