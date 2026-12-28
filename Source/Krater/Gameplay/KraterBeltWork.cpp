#include "KraterBeltWork.h"
#include "KraterHoistWork.h"
#include "KraterTuning.h"

FKraterBeltPower FKraterBeltPower::At(int32 Level, const UKraterTuning& Tuning)
{
	return { Tuning.BeltSpeed * FMath::Pow(double(Tuning.BeltSpeedStep), Level - 1), Tuning.BeltPile * FMath::Pow(double(Tuning.BeltPileStep), Level - 1) };
}

double FKraterBeltPower::Rate() const
{
	return Speed / FKraterBeltLine::Gap * Pile;
}

int32 FKraterBeltLine::TakeUp(TConstArrayView<double> Hoists, FKraterLoad& Left)
{
	int32 Count = 0;
	while (!Ends.IsEmpty())
	{
		const double From = Ends.Num() > 1 ? Ends[Ends.Num() - 2] : 0;
		if (Hoists.ContainsByPredicate([this, From](double Way) { return Way > From && Serves(Way); }))
		{
			break;
		}
		Ends.Pop();
		Count++;
	}
	if (Count > 0)
	{
		Piles.RemoveAll([this, &Left](const FKraterPile& Pile)
		{
			if (Serves(GetWay(Pile)))
			{
				return false;
			}
			Left.Add(Pile.Load);
			return true;
		});
	}
	return Count;
}

FKraterLoad FKraterBeltLine::Move(double Metres, double MostKg, TConstArrayView<FHopper> Hoppers)
{
	const double Was = Run;
	Run += Metres;
	for (const FHopper& Hopper : Hoppers)
	{
		// Every place on the rubber that came past below it
		for (int64 Slot = FMath::FloorToInt64((Hopper.Way + Was) / Gap) + 1; Slot <= FMath::FloorToInt64((Hopper.Way + Run) / Gap) && Hopper.Load->Kg > 0.01; Slot++)
		{
			FKraterPile* Pile = Piles.FindByPredicate([Slot](const FKraterPile& Other) { return Other.Slot == Slot; });
			const double Room = MostKg - (Pile ? Pile->Load.Kg : 0);
			if (Room > 0.01)
			{
				(Pile ? *Pile : Piles.Add_GetRef({ Slot })).Load.Add(Hopper.Load->Take(Room));
			}
		}
	}
	FKraterLoad Fallen;
	Piles.RemoveAll([this, &Fallen](const FKraterPile& Pile)
	{
		if (GetWay(Pile) > Mouth)
		{
			return false;
		}
		Fallen.Add(Pile.Load);
		return true;
	});
	return Fallen;
}

int32 FKraterBelts::SideOf(double Along)
{
	return KraterRing::Between(KraterRing::Furnace, Along) < 0 ? 1 : 0;
}

double FKraterBelts::WayOf(double Along)
{
	return FMath::Abs(KraterRing::Between(KraterRing::Furnace, Along));
}

FVector FKraterBelts::At(int32 Side, double Way, FVector& OutOutward)
{
	// Where make_belt.py has the rubber, and how it climbs into the furnace. Round the ring's corners it bends within a metre.
	constexpr double Low = 0.375, Rise = 0.27;
	const auto Ring = [Side](double At, FVector2D& OutAhead)
	{
		FVector2D Inward;
		const FVector2D Place = KraterRing::At(KraterRing::Furnace + (Side ? -At : At), Inward);
		OutAhead = FVector2D(Inward.Y, -Inward.X) * (Side ? -1 : 1);
		return Place;
	};
	const double Corner = KraterRing::Half + KraterRing::Side * FMath::Max(0.0, FMath::RoundToDouble((Way - KraterRing::Half) / KraterRing::Side));
	FVector2D Place, Ahead;
	if (FMath::Abs(Way - Corner) < 1)
	{
		FVector2D Then;
		Place = Ring(Corner - 1, Ahead);
		Ring(Corner + 1, Then);
		const double Turn = (Way - Corner + 1) / 2 * UE_DOUBLE_HALF_PI, Sin = FMath::Sin(Turn), Cos = FMath::Cos(Turn);
		Place += Ahead * Sin + Then * (1 - Cos);
		Ahead = Ahead * Cos + Then * Sin;
	}
	else
	{
		Place = Ring(Way, Ahead);
	}
	const double Share = FMath::Clamp((4.8 - Way) / 1.9, 0.0, 1.0);
	OutOutward = FVector(Ahead, -Rise * 6 * Share * (1 - Share) / 1.9).GetSafeNormal();
	return FVector(Place, Low + Rise * FMath::SmoothStep(0.0, 1.0, Share));
}

bool FKraterBelts::IsInReach(const FVector& Place) const
{
	const double Along = KraterRing::Nearest(FVector2D(Place) / 100), Way = WayOf(Along);
	const int32 Side = SideOf(Along);
	FVector Out;
	return Lines[Side].GetReach() > 0 && Lines[Side].Serves(Way) && FVector::Dist2D(At(Side, Way, Out) * 100, Place) < 230 && FMath::Abs(Place.Z) < 300;
}

TArray<FVector> FKraterBelts::GetHurts() const
{
	TArray<FVector> Places;
	for (int32 Side = 0; Side < 2; Side++)
	{
		if (const double Reach = Lines[Side].GetReach(); Reach > 0)
		{
			FVector Out;
			Places.Add((At(Side, Reach / 2, Out) * FVector(1, 1, 0) + FVector(0, 0, 1.5)) * 100);
		}
	}
	return Places;
}
