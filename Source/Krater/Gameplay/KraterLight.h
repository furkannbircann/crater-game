#pragma once

#include "CoreMinimal.h"

class FKraterField;
class UKraterTuning;
struct FKraterMirror;

/** One straight piece of the star's light, in the field's metres. */
struct FKraterRay
{
	FVector From = FVector::ZeroVector, To = FVector::ZeroVector;
	/** The mirror that it leaves and the one that it reaches, by their places in the list. It comes from the star when it leaves none. */
	int32 Source = INDEX_NONE, Mirror = INDEX_NONE;
	/** Whether it ends on the ground. Otherwise, without a mirror, it has faded in the air. */
	bool bGround = false;
};

/**
 * The way of the star's light over the mirrors. Every game works it out for itself: the mirrors and the ground are the same in all of them.
 * Plain rules without an actor, so they can be tested. Implements docs/superpowers/specs/2026-12-28-mirrors-design.md, "Aynanın kuralları".
 */
struct FKraterLight
{
	TArray<FKraterRay> Rays;
	/** The way in which the light comes to each mirror, or zero for one that is dark. */
	TArray<FVector> In;

	/** Star is the way to it, when there is one. Only the ground stops the light, and it reaches no further than Reach from one mirror to the next. */
	static FKraterLight Trace(const FKraterField& Field, TConstArrayView<FKraterMirror> Mirrors, const TOptional<FVector>& Star, double Reach);
	bool IsLit(int32 Mirror) const { return In.IsValidIndex(Mirror) && !In[Mirror].IsZero(); }
	/** How deep under the crater floor the light comes, in metres. */
	double GetDepth() const;

	/** What Aim gives when the light settles on the seal. */
	static constexpr int32 OnSeal = -2;
	/** And on the giant behind the open sky. */
	static constexpr int32 OnGiant = -3;
	/** Metres that light goes from a mirror when the sky is open. */
	static constexpr double SkyReach = 1500;
	/** The way that a mirror's light has to go for whoever looks along Look from Eye: to what they look at, or to the mirror or the seal close by that. OutTo is that mirror, OnSeal, OnGiant or INDEX_NONE. */
	static FVector Aim(const FKraterField& Field, TConstArrayView<FKraterMirror> Mirrors, int32 Which, const FVector& Eye, const FVector& Look, double Reach, int32& OutTo, const TOptional<FVector>& Seal = {},
		const TOptional<FVector>& Giant = {});
	/** The way a dish looks that throws light which comes along Came out along Gone. */
	static FVector Face(const FVector& Came, const FVector& Gone);
};
