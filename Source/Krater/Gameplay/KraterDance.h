#pragma once
#include "CoreMinimal.h"

namespace KraterDance
{
	inline constexpr const TCHAR* Names[] = { TEXT("Kıvılcım"), TEXT("Sarsıntı"), TEXT("Fındık"), TEXT("Kozmik Toz"), TEXT("Cıvata"), TEXT("Paslı Ritim"), TEXT("Yörünge") };
	inline constexpr int32 Count = UE_ARRAY_COUNT(Names);
	inline constexpr double Sector = 2 * UE_DOUBLE_PI / Count;
	inline int32 Selection(FVector2D Cursor)
	{
		if (Cursor.SizeSquared() < .04) { return INDEX_NONE; }
		return (FMath::RoundToInt(FMath::Atan2(Cursor.X, -Cursor.Y) / Sector) + Count) % Count;
	}
}
