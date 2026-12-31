#pragma once
#include "CoreMinimal.h"

namespace KraterDance
{
	inline constexpr const TCHAR* Names[] = { TEXT("Boogie Down"), TEXT("Piston"), TEXT("Dalga"), TEXT("Disko"), TEXT("Yay"), TEXT("Makas"), TEXT("Yürüyüş"), TEXT("Pervane") };
	inline constexpr int32 Count = UE_ARRAY_COUNT(Names);
	inline constexpr double Sector = 2 * UE_DOUBLE_PI / Count;
	inline int32 Selection(FVector2D Cursor)
	{
		if (Cursor.SizeSquared() < .04) { return INDEX_NONE; }
		return (FMath::RoundToInt(FMath::Atan2(Cursor.X, -Cursor.Y) / Sector) + Count) % Count;
	}

	// Shoulder to elbow, elbow to wrist, ankle offset and lift, in robot space.
	struct FStep { FVector Arm, Wrist, Ankle; };
	inline FStep Step(int32 Style, int32 Side, double T)
	{
		const double S = Side ? 1. : -1., A = T * UE_DOUBLE_PI * (1 + Style * .045);
		const double X = FMath::Sin(A), Y = FMath::Cos(A), Beat = FMath::Max(0., S * X);
		switch (Style)
		{
		case 1: return {{.4,S*.4,-.7},{1,0,S*X},{S*Y*10,S*15,Beat*11}};
		case 2: return {{.1,S,.7*S*X},{.3,S,S*Y},{0,S*19,Beat*5}};
		case 3: return {{.2,S*.7,S*X},{.1,S*.45,S*X+.16},{0,S*(15+12*Beat),0}};
		case 4: return {{.1,S*.7,-Y},{.25,S*.4,-Y+.2},{0,S*(16+9*X),0}};
		case 5: return {{.8,S*X,-.1},{.65,-S*.75,Y*.4},{S*Y*21,S*12,Beat*9}};
		case 6: return {{-S*X,S*.22,-.6},{.6,0,S*Y},{S*X*21,S*12,Beat*30}};
		case 7: return {{S*X,S*.45,S*Y},{S*X,S*.2,S*Y},{0,S*20,Beat*6}};
		default: return {{.2,S*.8,S*.6},{.2,S*.25,1},{0,S*16,Beat*10}};
		}
	}
}
