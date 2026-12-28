#pragma once

#include "CoreMinimal.h"

/**
 * Where the moon that can be walked on lies, far beside the pit, and which way is up there: away from its middle, all round it.
 * Implements the round moon of docs/superpowers/specs/2026-12-27-ending-design.md, scene 4.
 */
struct FKraterMoonPlace
{
	/** Metres from its middle to its ground. */
	static constexpr double Radius = 20;
	/** Metres from its middle within which it pulls. */
	static constexpr double Pull = 60;

	static FVector GetMiddle() { return FVector(-500000, 0, 300000); }
	static bool Holds(const FVector& World) { return FVector::DistSquared(World, GetMiddle()) < FMath::Square(Pull * 100); }
	static FVector Up(const FVector& World) { return (World - GetMiddle()).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector); }
	/** Turns what is said for somebody who stands upright in the camp to one who stands at this place on the moon. It jumps at the lowest point, so nothing may be kept in it from one moment to the next. */
	static FQuat Stand(const FVector& World) { return FQuat::FindBetweenNormals(FVector::UpVector, Up(World)); }
};
