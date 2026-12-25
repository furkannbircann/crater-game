#include "KraterShakerWork.h"
#include "KraterTuning.h"

FKraterShakerPower FKraterShakerPower::At(int32 Level, const UKraterTuning& Tuning)
{
	const TArray<int32>& Layers = Tuning.ShakerMaxLayer;
	return { Tuning.ShakerRadius + (Level - 1) * Tuning.ShakerRadiusStep, Tuning.ShakerWind * FMath::Pow(double(Tuning.ShakerWindStep), Level - 1), Layers.IsEmpty() ? 0 : Layers[FMath::Clamp(Level, 1, Layers.Num()) - 1] };
}

void FKraterShakerWork::Fall()
{
	Weight = 1;
	Falling = 0;
	bFalls = true;
	Falls++;
}

bool FKraterShakerWork::Run(double Seconds, const FKraterShakerPower& Power, TFunctionRef<bool()> HasWork)
{
	if (bFalls)
	{
		Falling += Seconds;
		Weight = FMath::Max(0.0, 1 - FMath::Square(Falling / Drop));
		bFalls = Weight > 0;
		return !bFalls;
	}
	Weight = FMath::Min(1.0, Weight + Seconds / FMath::Max(0.1, Power.Wind));
	UntilLook -= Seconds;
	if (Weight >= 1 && UntilLook <= 0)
	{
		UntilLook = 0.5;
		bWaits = !HasWork();
		if (!bWaits)
		{
			Fall();
		}
	}
	return false;
}
