#include "KraterRise.h"

bool FKraterRise::Feed(const FKraterLoad& Load)
{
	float Kg = 0;
	for (int32 Layer = 0; Layer < UE_ARRAY_COUNT(Mix); Layer++)
	{
		Mix[Layer] += Load.Ground[Layer];
		Kg += Load.Ground[Layer];
	}
	const bool bNew = Kg > 0 && Left <= -5;
	Left = Kg > 0 ? 0.6f : Left;
	return bNew;
}

int32 FKraterRise::Pick(float Luck)
{
	float All = 0;
	for (const float Kg : Mix)
	{
		All += Kg;
	}
	int32 Found = 0;
	float Sum = 0;
	for (int32 Layer = 0; Layer < UE_ARRAY_COUNT(Mix); Layer++)
	{
		if (Mix[Layer] > 0 && Sum <= Luck * All)
		{
			Found = Layer;
		}
		Sum += Mix[Layer];
		Mix[Layer] *= 0.9f;
	}
	return Found;
}

FVector FKraterRise::PlaceAt(const FVector& Chimney, const FVector& Moon, float Share, double Climb)
{
	const FVector Way = Moon - Chimney;
	const double Far = Way.Size(), Along = 100 * (FMath::Pow(Far / 100, double(Share)) - 1); // so many times farther in every moment: seen from the camp, it is never too fast nor too slow
	return Chimney + Way / Far * Along + FVector(0, 0, Climb * (1 - FMath::Exp(-4 * Share)));
}
