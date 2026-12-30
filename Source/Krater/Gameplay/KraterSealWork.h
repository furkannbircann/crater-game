#pragma once

#include "CoreMinimal.h"
#include "KraterSealWork.generated.h"

class FKraterField;
class UKraterTuning;
struct FKraterBite;
struct FKraterLight;

/** One point of a golden line on the ground. */
struct FKraterSealKnot
{
	FVector Place = FVector::ZeroVector;
	/** Out of the ground. */
	FVector Out = FVector::UpVector;
	/** How many metres of light lie between it and the seal. */
	double Along = 0;
	/** Whether the line begins anew here, because the ground in between is too far away. */
	bool bFirst = false;
};

/**
 * The golden seal on the floor of the core's room, right under the core. It lies there dark from the moment the core is found, and the star's light wakes it: the floor shines, and golden lines run up the walls beside the
 * light's way. All places are in the field's metres. Implements docs/superpowers/specs/2026-12-28-mirrors-design.md, "Oyuncu ne yaşar", 2.
 */
USTRUCT()
struct FKraterSealWork
{
	GENERATED_BODY()

	enum EState : uint8
	{
		/** Nobody has found the core yet. */
		Away,
		Waits,
		/** The light has touched it. It stays awake whatever becomes of the mirrors. */
		Lit
	};

	UPROPERTY(SaveGame)
	uint8 State = Away;
	/** The middle of the room over it. */
	UPROPERTY(SaveGame)
	FVector Room = FVector::ZeroVector;
	/** The way that the light came, from the seal over the glass of each mirror up to the one that saw the star. */
	UPROPERTY(SaveGame)
	TArray<FVector> Way;
	/** When it woke, by the clock that all players share. A save does not have it: there it was long ago. */
	UPROPERTY()
	double Since = -1e6;

	/** How wide it is from its middle, and how many lines run out of it. */
	static constexpr double Wide = 1.5;
	static constexpr int32 Lines = 10;

	/** The room that the core hung in, if there is one, or else where it would be made now. */
	static FVector ChooseRoom(const FKraterField& Field, TConstArrayView<FVector> Feet, const UKraterTuning& Tuning);
	/** The bites that make its room, if it is not there yet, with a floor as flat as the bedrock lets it be. */
	TArray<FKraterBite> CutRoom(const FKraterField& Field, const UKraterTuning& Tuning) const;
	/** The middle of the seal on the ground. It sinks when somebody digs under it. */
	FVector GetPlace(const FKraterField& Field) const;
	/** Wakes when the light falls on it. True when it did now. */
	bool Wake(const FKraterField& Field, const FKraterLight& Light, double Now);

	/** How far the light has filled the seal, from 0 to 1, and how many metres of the lines it has gone. */
	float GetFill(double Now, const UKraterTuning& Tuning) const;
	double GetFront(double Now, const UKraterTuning& Tuning) const;
	/** The metres that the light came, all together, and the place on its way so far from the seal. */
	double GetLong() const;
	FVector GetOnWay(double Along) const;

	/** How far the light has run up the sky, from 0 to 1, once it has been over all of the land. */
	float GetRise(double Now, const UKraterTuning& Tuning) const;
	/** Seconds since the lid of the sky began to open. Less than nothing before that. */
	double GetOpening(double Now, const UKraterTuning& Tuning) const;

	/** Lays one of the lines: over the floor to the wall, and up beside the way of the light, wherever there is ground. */
	void Follow(const FKraterField& Field, int32 Line, TArray<FKraterSealKnot>& Out) const;
	/** Leads a line that came up on over the land in several branches, up to the crest of the mountains. All lines together go to every side. */
	void Scatter(const FKraterField& Field, int32 Line, TConstArrayView<FKraterSealKnot> From, TArray<FKraterSealKnot>& Out) const;
};
