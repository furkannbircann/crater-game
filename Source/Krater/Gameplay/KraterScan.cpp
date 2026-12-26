#include "KraterScan.h"
#include "KraterField.h"
#include "KraterTuning.h"

FKraterScanPower FKraterScanPower::At(int32 Level, const UKraterTuning& Tuning)
{
	return { Tuning.ScanRange + (Level - 1) * double(Tuning.ScanRangeStep), Tuning.ScanWait * FMath::Pow(double(Tuning.ScanWaitStep), Level - 1) };
}

void FKraterScan::Look(const TArray<FKraterCrystal>& Crystals, const FVector& Place, double Range, const UKraterTuning& Tuning)
{
	Age = 0;
	Found.Reset();
	for (int32 N = 0; N < Crystals.Num(); N++)
	{
		const double Far = FVector::Dist(Crystals[N].Place, Place);
		if (!Crystals[N].bDug && Far < Range)
		{
			Found.Add({ N, Far });
		}
	}
	Found.Sort([](const FOre& A, const FOre& B) { return A.Far < B.Far; });
	Found.SetNum(FMath::Min(Found.Num(), Tuning.ScanMost));
}

double FKraterScan::Shine(double Far, const UKraterTuning& Tuning) const
{
	constexpr double Rise = 0.2; // seconds until something shines fully once the light has come to it
	return FMath::Clamp(FMath::Min((Age - Far / Tuning.ScanSpeed) / Rise, (Tuning.ScanShow - Age) / Tuning.ScanFade), 0.0, 1.0);
}

bool FKraterScan::IsOver(const UKraterTuning& Tuning) const
{
	return Age >= Tuning.ScanShow;
}

FString FKraterScan::Tell(const TArray<FKraterCrystal>& Crystals) const
{
	int32 Best = INDEX_NONE;
	for (const FOre& Ore : Found)
	{
		Best = FMath::Max(Best, Crystals[Ore.Crystal].Kind); // the kinds go from the cheapest to the dearest
	}
	return Best == INDEX_NONE ? FString(TEXT("Tarayıcı: yakında cevher yok")) : FString::Printf(TEXT("Tarayıcı: %d cevher, en değerlisi %s"), Found.Num(), KraterCrystalNames[Best]);
}
