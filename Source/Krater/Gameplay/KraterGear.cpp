#include "KraterGear.h"
#include "KraterField.h"
#include "KraterTuning.h"

namespace
{
	/** The nearest thing of a list that an eye looks at. Wide is how far beside it one may look and still mean it. */
	template <typename T, typename F>
	int32 FindSeen(const TArray<T>& Things, double Wide, F GetPlace, const FKraterField& Field, const FVector& Eye, const FVector& Way, double Reach)
	{
		int32 Found = INDEX_NONE;
		double Nearest = Reach;
		for (int32 N = 0; N < Things.Num(); N++)
		{
			const FVector To = GetPlace(Things[N]) - Eye;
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
}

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

const TCHAR* FKraterGear::Plan(int32 Gear, const FKraterField& Field, const FVector& Eye, const FVector& Way, const UKraterTuning& Tuning, FKraterLamp& OutPlace) const
{
	const bool bLamp = Gear == EKraterGear::Lamp;
	FVector Hit;
	const bool bGround = Field.Ray(Eye, Way, Tuning.LampReach, Hit);
	OutPlace = bGround ? FKraterLamp{ Hit, Field.Slope(Hit) } : FKraterLamp{ Eye + Way * Tuning.LampReach / 2, -Way };
	const auto IsNear = [&](const FKraterLamp& Other) { return FVector::Dist(Other.Place, OutPlace.Place) < (bLamp ? Tuning.LampApart : Tuning.MirrorApart); };
	return Held[Gear] <= 0 ? bLamp ? TEXT("Fener kalmadı: gereç dükkânından al") : TEXT("Ayna kalmadı: gereç dükkânından al")
		: !bGround ? TEXT("Duvara ya da zemine yaklaş")
		: !OutPlace.Holds(Field, Tuning) ? bLamp ? TEXT("Burası feneri tutmaz") : TEXT("Burası aynayı tutmaz")
		: bLamp ? Lamps.ContainsByPredicate(IsNear) ? TEXT("Başka bir fenere çok yakın") : TEXT("")
		: Mirrors.ContainsByPredicate(IsNear) ? TEXT("Başka bir aynaya çok yakın")
		: Field.Ray(OutPlace.Place + OutPlace.Out * 0.2, OutPlace.Out, FKraterMirror::Tall + 0.4, Hit) ? TEXT("Aynanın döneceği yer yok") : TEXT("");
}

void FKraterGear::Hang(const FKraterLamp& Lamp)
{
	Held[EKraterGear::Lamp]--;
	Lamps.Add(Lamp);
}

int32 FKraterGear::FindLamp(const FKraterField& Field, const FVector& Eye, const FVector& Way, const UKraterTuning& Tuning) const
{
	return FindSeen(Lamps, 0.35, [](const FKraterLamp& Lamp) { return Lamp.Place; }, Field, Eye, Way, Tuning.LampReach);
}

int32 FKraterGear::FindMirror(const FKraterField& Field, const FVector& Eye, const FVector& Way, const UKraterTuning& Tuning) const
{
	return FindSeen(Mirrors, 0.6, [](const FKraterMirror& Mirror) { return Mirror.GetGlass(); }, Field, Eye, Way, Tuning.MirrorReach);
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

void FKraterGear::PutUp(const FKraterLamp& Place)
{
	Held[EKraterGear::Mirror]--;
	FKraterMirror& New = Mirrors.AddDefaulted_GetRef();
	New.Place = Place.Place;
	New.Out = New.Way = Place.Out;
}

void FKraterGear::TakeUp(int32 Mirror)
{
	Mirrors.RemoveAt(Mirror);
	Held[EKraterGear::Mirror]++;
}

int32 FKraterGear::ShedMirrors(const FKraterField& Field, const UKraterTuning& Tuning)
{
	const int32 Gone = Mirrors.RemoveAll([&](const FKraterMirror& Mirror) { return !Mirror.Holds(Field, Tuning); });
	Held[EKraterGear::Mirror] += Gone;
	Lost += Gone;
	return Gone;
}
