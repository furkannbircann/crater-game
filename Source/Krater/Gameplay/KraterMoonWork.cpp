#include "KraterMoonWork.h"
#include "KraterLoad.h"
#include "KraterTuning.h"

void FKraterMoonWork::Add(const FKraterLoad& Load, const UKraterTuning& Tuning)
{
	const double Soft = GetKg() * Tuning.MoonSoft;
	for (int32 Layer = 0; Layer < UE_ARRAY_COUNT(Load.Ground); Layer++)
	{
		if (Load.Ground[Layer] > 0)
		{
			Add(Layer, Load.Ground[Layer], Soft);
		}
	}
}

void FKraterMoonWork::Add(uint8 Layer, double Kg, double Soft)
{
	double Above = 0;
	for (int32 N = Bands.Num() - 1; N >= 0 && Above <= Soft; N--)
	{
		if (Bands[N].Layer == Layer)
		{
			Bands[N].Kg += Kg;
			return;
		}
		Above += Bands[N].Kg;
	}
	FKraterMoonBand& Top = Bands.AddDefaulted_GetRef();
	Top.Layer = Layer;
	Top.Kg = Kg;
	while (Bands.Num() > Most)
	{
		Fold();
	}
}

void FKraterMoonWork::Fold()
{
	int32 Thin = INDEX_NONE, Into = INDEX_NONE;
	for (int32 N = 0; N < Bands.Num() - 1; N++) // the newest one has yet to grow
	{
		if (Thin != INDEX_NONE && Bands[N].Kg >= Bands[Thin].Kg)
		{
			continue;
		}
		int32 Near = INDEX_NONE;
		for (int32 Other = 0; Other < Bands.Num(); Other++)
		{
			if (Other != N && Bands[Other].Layer == Bands[N].Layer && (Near == INDEX_NONE || FMath::Abs(Other - N) <= FMath::Abs(Near - N)))
			{
				Near = Other;
			}
		}
		if (Near != INDEX_NONE)
		{
			Thin = N;
			Into = Near;
		}
	}
	check(Thin != INDEX_NONE); // there are more bands than kinds of ground
	Bands[Into].Kg += Bands[Thin].Kg;
	Bands.RemoveAt(Thin);
	if (Thin > 0 && Bands[Thin].Layer == Bands[Thin - 1].Layer)
	{
		Bands[Thin - 1].Kg += Bands[Thin].Kg;
		Bands.RemoveAt(Thin);
	}
}

double FKraterMoonWork::GetKg() const
{
	double Kg = 0;
	for (const FKraterMoonBand& Band : Bands)
	{
		Kg += Band.Kg;
	}
	return Kg;
}

int32 FKraterMoonWork::LayerAt(double Share) const
{
	double Left = Share * GetKg();
	for (const FKraterMoonBand& Band : Bands)
	{
		if (Left < Band.Kg)
		{
			return Band.Layer;
		}
		Left -= Band.Kg;
	}
	return Bands.IsEmpty() ? 0 : Bands.Last().Layer;
}

double FKraterMoonWork::GetSize(const UKraterTuning& Tuning) const
{
	return FMath::Min(1.0, FMath::Pow(GetKg() / Tuning.MoonFull, 1.0 / 3));
}
