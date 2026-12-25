#pragma once

#include "CoreMinimal.h"
#include "KraterStand.generated.h"

class FKraterField;

/** The room a machine takes on the ground. In metres. */
struct FKraterBulk
{
	/** Half its width, how tall it is, and the room it needs above its foot. */
	double Half = 0.65, Tall = 2, Room = 2.5;
	/** How far it leans with the ground, in metres up for each metre along. */
	double Steepest = 0.21;
};

/** How a machine rests on the ground. In metres and degrees. */
USTRUCT()
struct FKraterStand
{
	GENERATED_BODY()

	/** The middle of its foot. */
	UPROPERTY(SaveGame)
	FVector Foot = FVector::ZeroVector;
	/** How far it leans forward along X and to the side along Y. */
	UPROPERTY(SaveGame)
	FVector2D Lean = FVector2D::ZeroVector;
	/** How much higher the ground is under one side of it than under the other. A wall in its way counts as steep. */
	double Slope = 0;
	/** Degrees its front is turned, in quarter turns. */
	UPROPERTY(SaveGame)
	double Face = 0;

	/** Lets it down onto the ground below a place: it leans with the ground and nothing of the ground comes through its foot. */
	static FKraterStand On(const FKraterField& Field, const FVector& From, const FKraterBulk& Bulk);

	/** Why nothing of this size can stand like this, or null when it can. */
	const TCHAR* Problem(const FKraterField& Field, const FVector& Player, const FKraterBulk& Bulk) const;
	/** Whether something that takes this many metres to every side of its middle comes too near. */
	bool IsNear(const FVector2D& Place, double Metres) const { return FVector2D::Distance(FVector2D(Foot), Place) < Metres; }
};
