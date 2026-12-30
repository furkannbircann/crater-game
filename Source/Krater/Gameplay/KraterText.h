#pragma once

#include "CoreMinimal.h"

/** Numbers written the Turkish way. */
namespace KraterText
{
	/** One place after the comma: 1,4. */
	inline FString Decimal(double Value)
	{
		return FString::Printf(TEXT("%.1f"), Value).Replace(TEXT("."), TEXT(","));
	}

	/** 14:20, in steps of ten minutes. */
	inline FString Clock(float Hour)
	{
		return FString::Printf(TEXT("%02d:%d0"), int32(Hour), int32(Hour * 6) % 6);
	}

	/** 11 dk, and in the last minute 45 sn. Rounded up: when it says nothing is left, nothing is. */
	inline FString Wait(double Seconds)
	{
		const int32 Whole = FMath::CeilToInt32(FMath::Max(0.0, Seconds));
		return Whole > 60 ? FString::Printf(TEXT("%d dk"), FMath::DivideAndRoundUp(Whole, 60)) : FString::Printf(TEXT("%d sn"), Whole);
	}

	/** 940, 9.400, 12,3 bin, 4,5 mn. Never rounded up, so it does not promise money that is not there. UE_BIG_NUMBER stands for no end. */
	inline FString Amount(double Value)
	{
		if (Value >= UE_BIG_NUMBER)
		{
			return TEXT("∞");
		}
		if (Value < 1e4)
		{
			const int32 Whole = FMath::FloorToInt32(Value);
			return Whole < 1000 ? FString::FromInt(Whole) : FString::Printf(TEXT("%d.%03d"), Whole / 1000, Whole % 1000);
		}
		const TCHAR* const Names[] = { TEXT("bin"), TEXT("mn"), TEXT("mr"), TEXT("tn") };
		int32 Step = 0;
		for (Value /= 1000; Value >= 1000 && Step < 3; Step++)
		{
			Value /= 1000;
		}
		return Decimal(FMath::Floor(Value * 10) / 10) + TEXT(" ") + Names[Step];
	}
}
