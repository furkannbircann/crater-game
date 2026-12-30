#include "KraterRelics.h"
#include "KraterField.h"

void FKraterRelics::Scatter(int32 Seed)
{
	FRandomStream Random(Seed);
	Places.Reset(Count);
	Found = 0;
	// One near the first shovel stroke. The remaining sites occupy separate depth bands.
	Places.Emplace(Random.FRandRange(-3.f, 3.f), Random.FRandRange(-24.f, -19.f), Random.FRandRange(-2.8f, -1.4f));
	for (int32 I = 1; I < Count; ++I)
	{
		const float Depth = Random.FRandRange(6.f, 13.f) + (I - 1) * 12;
		// Choose the most isolated of several candidates. The first five circles of
		// radius 12 cover less than the square, so there is always free space.
		FVector Best = FVector::ZeroVector;
		double BestDistance = 0;
		for (int32 N = 0; N < 12 || BestDistance < 12; ++N)
		{
			const FVector P(Random.FRandRange(-25.f, 25.f), Random.FRandRange(-25.f, 25.f), -Depth);
			double Near = UE_BIG_NUMBER;
			for (const FVector& Other : Places)
			{
				Near = FMath::Min(Near, FVector::Dist2D(P, Other));
			}
			if (Near > BestDistance)
			{
				BestDistance = Near;
				Best = P;
			}
		}
		Places.Add(Best);
	}
	for (int32 I = Count - 1; I > 0; --I)
	{
		Places.Swap(I, Random.RandRange(0, I));
	}
}

bool FKraterRelics::Recover(const FKraterField& Field)
{
	const int32 Before = Found;
	for (int32 I = 0; I < Count && I < Places.Num(); ++I)
	{
		if (!Has(I) && Field.Sample(Places[I]) <= 0)
		{
			Found |= 1 << I;
		}
	}
	return Before != Found;
}

const TCHAR* FKraterRelics::Name(int32 I)
{
	static const TCHAR* const Names[Count] = { TEXT("İlk Nöbetçi"), TEXT("Yörünge Küresi"), TEXT("Köz Testisi"), TEXT("Güneş Saati"), TEXT("Kanatlı Böcek"), TEXT("Kayıp Kum Saati") };
	return Names[I];
}

const TCHAR* FKraterRelics::Bonus(int32 I)
{
	return I % 2 ? TEXT("Fırın geliri +%2") : TEXT("Çanta kapasitesi +%5");
}
