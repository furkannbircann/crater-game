#include "KraterVeinWork.h"
#include "KraterField.h"
#include "KraterTuning.h"

FKraterVeinWork::FKraterVeinWork()
{
	for (double& When : Since)
	{
		When = -1e6;
	}
}

void FKraterVeinWork::PostSerialize(const FArchive& Ar)
{
	if (Ar.IsLoading() && Awake >> Count != 0)
	{
		Awake = (1 << FMath::Min(GetAwake(), Count)) - 1;
	}
}

bool FKraterVeinWork::Wake(int32 Vein, double Now)
{
	if (IsAwake(Vein))
	{
		return false;
	}
	Awake |= 1 << Vein;
	Since[Vein] = Now;
	return true;
}

bool FKraterVeinWork::LightHeart(double Now, const UKraterTuning& Tuning)
{
	if (bHeart || GetCrack(Now, Tuning) < 1)
	{
		return false;
	}
	bHeart = true;
	HeartSince = Now;
	return true;
}

float FKraterVeinWork::GetFlow(int32 Vein, double Now, const UKraterTuning& Tuning) const
{
	return IsAwake(Vein) ? FMath::Clamp(float((Now - Since[Vein]) / Tuning.VeinFlows), 0.f, 1.f) : 0;
}

float FKraterVeinWork::GetCrack(double Now, const UKraterTuning& Tuning) const
{
	if (GetAwake() < Count)
	{
		return 0;
	}
	double Last = Since[0];
	for (const double When : Since)
	{
		Last = FMath::Max(Last, When);
	}
	return FMath::Clamp(float((Now - Last - Tuning.VeinFlows) / Tuning.HeartCracks), 0.f, 1.f);
}

float FKraterVeinWork::GetGlow(double Now, const UKraterTuning& Tuning) const
{
	return bHeart ? FMath::SmoothStep(0.f, 1.f, float((Now - HeartSince) / Tuning.HeartWakes)) : 0;
}

FVector FKraterVeinWork::GetWay(int32 Vein)
{
	return FRotator(0, 360.0 / Count * Vein, 0).Vector();
}

FVector FKraterVeinWork::GetPlace(int32 Vein, double Share, const UKraterTuning& Tuning)
{
	FVector Side, Other;
	const FVector Way = GetWay(Vein);
	Way.FindBestAxisVectors(Side, Other);
	const double Bend = FMath::Sin(UE_PI * Share); // it winds on its way, but not at its ends
	return Way * FMath::Lerp(FKraterField::Ball - Tuning.VeinDeep, FKraterField::Heart, Share) + Side * 1.1 * Bend * FMath::Sin(Share * 5 + Vein) + Other * 0.9 * Bend * FMath::Cos(Share * 7 + 2 * Vein);
}

int32 FKraterVeinWork::FindAsleep(const FVector& Place, const UKraterTuning& Tuning) const
{
	int32 Nearest = INDEX_NONE;
	double Least = UE_BIG_NUMBER;
	for (int32 Vein = 0; Vein < Count; Vein++)
	{
		const double Far = FVector::Dist(GetPlace(Vein, 0, Tuning), Place);
		if (!IsAwake(Vein) && Far < Least)
		{
			Least = Far;
			Nearest = Vein;
		}
	}
	return Nearest;
}
