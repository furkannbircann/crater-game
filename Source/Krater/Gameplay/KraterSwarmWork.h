#pragma once

#include "CoreMinimal.h"
#include "KraterSwarmWork.generated.h"

class FKraterField;

/** A round of throws. Only the host cuts ground and records successful baskets. */
USTRUCT()
struct FKraterSwarmWork
{
	GENERATED_BODY()

	static constexpr int32 Count = 12;
	/** Inside the wider chimney of the furnace, in world centimetres. */
	static inline const FVector Goal = FVector(-90,-3166,572);
	static constexpr double Flight = 2.1;
	static double Release(int32 I) { return 5.2 + .255 * I; }
	static FVector Fly(const FVector& Start, double T);
	bool Place(const FKraterField& Field, const FVector& Aim, int32 Seed, double Now);
	double Wait(double Now) const { return Feet.IsEmpty() ? 0 : FMath::Max(0., Started + 60 - Now); }

	UPROPERTY(SaveGame)
	TArray<FVector> Feet;
	UPROPERTY()
	double Started = 0;
	UPROPERTY(SaveGame)
	int32 Dug = 0;
	UPROPERTY(SaveGame)
	int32 Filled = 0;
	UPROPERTY(SaveGame)
	int32 Scored = 0;
};
