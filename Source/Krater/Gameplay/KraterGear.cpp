#include "KraterGear.h"
#include "KraterField.h"
#include "KraterTuning.h"

bool FKraterLamp::Holds(const FKraterField& Field, const UKraterTuning& Tuning) const
{
	return Field.Sample(Place - Out * Tuning.LampGrip) > 0;
}

TOptional<double> FKraterGear::Price(int32 Gear, const UKraterTuning& Tuning) const
{
	return Tuning.GearPrice.IsValidIndex(Gear) && GetOwned(Gear) < Tuning.GearPrice[Gear].Top ? double(Tuning.GearPrice[Gear].Each) : TOptional<double>();
}

bool FKraterGear::CanBuy(int32 Gear, double Money, const UKraterTuning& Tuning) const
{
	const TOptional<double> Cost = Price(Gear, Tuning);
	return Cost && Money >= *Cost;
}

bool FKraterGear::Buy(int32 Gear, double& Money, const UKraterTuning& Tuning)
{
	if (!CanBuy(Gear, Money, Tuning))
	{
		return false;
	}
	Money -= *Price(Gear, Tuning);
	Held[Gear]++;
	return true;
}

const TCHAR* FKraterGear::PlanLamp(const FKraterField& Field, const FVector& Eye, const FVector& Way, const UKraterTuning& Tuning, FKraterLamp& OutLamp) const
{
	FVector Hit;
	const bool bGround = Field.Ray(Eye, Way, Tuning.LampReach, Hit);
	OutLamp = bGround ? FKraterLamp{ Hit, Field.Slope(Hit) } : FKraterLamp{ Eye + Way * Tuning.LampReach / 2, -Way };
	const auto IsNear = [&](const FKraterLamp& Other) { return FVector::Dist(Other.Place, OutLamp.Place) < Tuning.LampApart; };
	return Held[EKraterGear::Lamp] <= 0 ? TEXT("Fener kalmadı: gereç dükkânından al")
		: !bGround ? TEXT("Duvara ya da zemine yaklaş")
		: !OutLamp.Holds(Field, Tuning) ? TEXT("Burası feneri tutmaz")
		: Lamps.ContainsByPredicate(IsNear) ? TEXT("Başka bir fenere çok yakın") : TEXT("");
}

void FKraterGear::Hang(const FKraterLamp& Lamp)
{
	Held[EKraterGear::Lamp]--;
	Lamps.Add(Lamp);
}

int32 FKraterGear::FindLamp(const FKraterField& Field, const FVector& Eye, const FVector& Way, const UKraterTuning& Tuning) const
{
	constexpr double Wide = 0.35; // how far beside a lamp one may look and still mean it
	int32 Found = INDEX_NONE;
	double Nearest = Tuning.LampReach;
	for (int32 N = 0; N < Lamps.Num(); N++)
	{
		const FVector To = Lamps[N].Place - Eye;
		const double Far = To | Way;
		FVector Hit;
		if (Far > 0 && Far < Nearest && (To - Way * Far).Size() < Wide && !Field.Ray(Eye, To.GetSafeNormal(), To.Size() - Wide, Hit))
		{
			Nearest = Far;
			Found = N;
		}
	}
	return Found;
}

void FKraterGear::TakeOff(int32 Lamp)
{
	Lamps.RemoveAt(Lamp);
	Held[EKraterGear::Lamp]++;
}

int32 FKraterGear::Shed(const FKraterField& Field, const UKraterTuning& Tuning)
{
	const int32 Gone = Lamps.RemoveAll([&](const FKraterLamp& Lamp) { return !Lamp.Holds(Field, Tuning); });
	Held[EKraterGear::Lamp] += Gone;
	Fallen += Gone;
	return Gone;
}
