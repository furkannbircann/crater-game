#pragma once

#include "CoreMinimal.h"
#include "KraterRelics.generated.h"

class FKraterField;

/** Indices are permanent shelf positions, also used by the save. Places are in pit metres. */
USTRUCT()
struct FKraterRelics
{
	GENERATED_BODY()

	static constexpr int32 Count = 6;

	UPROPERTY(SaveGame)
	TArray<FVector> Places;

	UPROPERTY(SaveGame)
	int32 Found = 0;

	void Scatter(int32 Seed);
	bool Recover(const FKraterField& Field);
	bool Has(int32 I) const { return (Found & (1 << I)) != 0; }
	int32 Total() const { return FMath::CountBits(uint32(Found)); }
	double BagCapacity(double Base) const { return Base + Base * FMath::CountBits(uint32(Found & 0x15)) / 20; }
	double SaleFactor() const { return 1 + 0.02 * FMath::CountBits(uint32(Found & 0x2a)); }
	static const TCHAR* Name(int32 I);
	static const TCHAR* Bonus(int32 I);
};
