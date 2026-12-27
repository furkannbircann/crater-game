#include "KraterBridgeWork.h"
#include "KraterField.h"
#include "KraterTuning.h"

FKraterHoistSpot FKraterBridgeWork::Plan(const FVector2D& Aim, const UKraterTuning& Tuning, FBlocked Blocked)
{
	FKraterHoistSpot Spot = FKraterHoistSpot::Plan(Aim, 0, Tuning);
	const FVector2D Inward = GetInward(Spot);
	double Best = UE_BIG_NUMBER;
	for (const double Stop : GetStops(Tuning))
	{
		const FVector2D Place = Spot.Stand + Inward * Stop;
		const double Away = FMath::Abs(Stop - Long / 2) + (Blocked(Place) ? Long : 0);
		if (Away < Best)
		{
			Best = Away;
			Spot.Bucket = Place;
		}
	}
	return Spot;
}

FVector2D FKraterBridgeWork::GetPost(const FKraterHoistSpot& Spot)
{
	const FVector2D Inward = GetInward(Spot);
	return Spot.Stand + Inward * PostIn + FVector2D(Inward.Y, -Inward.X) * PostSide;
}

const TCHAR* FKraterBridgeWork::Problem(const FKraterHoistSpot& Spot, const FVector& Player, TConstArrayView<double> Others)
{
	if (const TCHAR* Near = KraterRing::Problem(Spot.Along, Player, Others))
	{
		return Near;
	}
	if (KraterRing::Problem(GetFarAlong(Spot), Player, Others))
	{
		return TEXT("Karşı ayağa yer yok: biraz yana kaydır");
	}
	const FVector2D Here(Player);
	const bool bInTheWay = FVector2D::Distance(Here, Spot.Stand) < 2.2 || FVector2D::Distance(Here, Spot.Hopper) < 1.6 || FVector2D::Distance(Here, GetPost(Spot)) < 1;
	return bInTheWay ? TEXT("Biraz geri çekil") : nullptr;
}

TArray<double> FKraterBridgeWork::GetStops(const UKraterTuning& Tuning)
{
	/** So far from the foot the claim begins, with room for the bucket. */
	constexpr double Begin = Long / 2 - FKraterField::Edge + 1;
	TArray<double> Stops;
	for (double Stop = FMath::CeilToDouble(Begin); Stop <= Long - Begin; Stop += FMath::Max(0.5, double(Tuning.BridgeStep)))
	{
		Stops.Add(Stop);
	}
	return Stops;
}

bool FKraterBridgeWork::Advance(FKraterHoistSpot& Spot, FKraterHoistWork& Work, bool bBack, const UKraterTuning& Tuning, FBlocked Blocked)
{
	const double Was = FVector2D::Distance(Spot.Stand, Spot.Bucket);
	const TArray<double> Stops = GetStops(Tuning);
	for (int32 N = 0; N < Stops.Num(); N++)
	{
		const double Stop = Stops[bBack ? Stops.Num() - 1 - N : N];
		const FVector2D Place = Spot.Stand + GetInward(Spot) * Stop;
		if ((bBack ? Stop < Was - 0.1 : Stop > Was + 0.1) && !Blocked(Place))
		{
			Work.Retarget(Was, Stop);
			Spot.Bucket = Place;
			return true;
		}
	}
	return false;
}
