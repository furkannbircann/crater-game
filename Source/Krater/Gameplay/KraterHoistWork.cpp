#include "KraterHoistWork.h"
#include "KraterField.h"
#include "KraterTuning.h"

FVector2D KraterRing::At(double Along, FVector2D& OutInward)
{
	Along = FMath::Fmod(FMath::Fmod(Along, Length) + Length, Length);
	const int32 Edge = FMath::Min(3, FMath::FloorToInt32(Along / Side));
	const double T = Along - Edge * Side - Half;
	switch (Edge)
	{
	case 0: OutInward = FVector2D(0, 1); return FVector2D(T, -Half);
	case 1: OutInward = FVector2D(-1, 0); return FVector2D(Half, T);
	case 2: OutInward = FVector2D(0, -1); return FVector2D(-T, Half);
	default: OutInward = FVector2D(1, 0); return FVector2D(-Half, -T);
	}
}

double KraterRing::Nearest(const FVector2D& Point)
{
	const double X = FMath::Clamp(Point.X, -Half, Half), Y = FMath::Clamp(Point.Y, -Half, Half);
	if (FMath::Abs(Point.X) > FMath::Abs(Point.Y))
	{
		return Point.X > 0 ? Side + Half + Y : Side * 3 + Half - Y;
	}
	return Point.Y < 0 ? Half + X : Side * 2 + Half - X;
}

double KraterRing::Between(double From, double To)
{
	const double Way = FMath::Fmod(FMath::Fmod(To - From, Length) + Length, Length);
	return Way > Length / 2 ? Way - Length : Way;
}

const TCHAR* KraterRing::Problem(double Along, const FVector& Player, TConstArrayView<double> Others)
{
	const double T = FMath::Fmod(Along, Side);
	if (Player.Z < -1.2)
	{
		return TEXT("Bu makine yüzeyden kurulur");
	}
	if (T < 4 || T > Side - 4)
	{
		return TEXT("Köşeye çok yakın");
	}
	if (FMath::Abs(Between(Along, Furnace)) < 8)
	{
		return TEXT("Fırına çok yakın");
	}
	if (Others.ContainsByPredicate([Along](double Other) { return FMath::Abs(Between(Along, Other)) < 5; }))
	{
		return TEXT("Başka bir makineye çok yakın");
	}
	return nullptr;
}

FKraterHoistSpot FKraterHoistSpot::Plan(const FVector2D& Aim, int32 Turn, const UKraterTuning& Tuning)
{
	FKraterHoistSpot Spot;
	Spot.Along = FMath::Fmod(FMath::RoundToDouble(KraterRing::Nearest(Aim)), KraterRing::Length);
	FVector2D Inward;
	Spot.Hopper = KraterRing::At(Spot.Along, Inward);
	Spot.Stand = Spot.Hopper + Inward * 1.8;
	Spot.Face = FMath::RadiansToDegrees(FMath::Atan2(-Inward.X, Inward.Y));
	Spot.BoomTurn = Turn * Tuning.HoistTurn;
	Spot.Bucket = Spot.Stand + Inward.GetRotated(Spot.BoomTurn) * Tuning.HoistBoom;
	return Spot;
}

const TCHAR* FKraterHoistSpot::Problem(const FVector& Player, TConstArrayView<double> Others) const
{
	if (const TCHAR* Ring = KraterRing::Problem(Along, Player, Others))
	{
		return Ring;
	}
	if (Bucket.GetAbsMax() + 1 > FKraterField::Edge)
	{
		return TEXT("Kova kazı alanının dışına iner: R ile kolu çevir");
	}
	const FVector2D Here(Player);
	if (FVector2D::Distance(Here, Stand) < 2.2 || FVector2D::Distance(Here, Hopper) < 1.6)
	{
		return TEXT("Biraz geri çekil");
	}
	return nullptr;
}

FKraterHoistPower FKraterHoistPower::At(int32 Level, const UKraterTuning& Tuning)
{
	return { Tuning.HoistCap * FMath::Pow(double(Tuning.HoistCapStep), Level - 1), Tuning.HoistSpeed * FMath::Pow(double(Tuning.HoistSpeedStep), Level - 1), double(Tuning.HoistCatch + (Level - 1) * Tuning.HoistCatchStep) };
}

FKraterHoistPower FKraterHoistPower::Bridge(int32 Level, const UKraterTuning& Tuning)
{
	return { Tuning.BridgeCap * FMath::Pow(double(Tuning.BridgeCapStep), Level - 1), Tuning.BridgeSpeed * FMath::Pow(double(Tuning.BridgeSpeedStep), Level - 1), double(Tuning.BridgeCatch + (Level - 1) * Tuning.BridgeCatchStep) };
}

void FKraterHoistWork::Retarget(double Boom, double NewBoom)
{
	if (RunIn < TipFrom) // otherwise it is over the chute, wherever it came from
	{
		RunIn = TipFrom * (NewBoom - GetOut(Boom)) / (NewBoom - PourAt);
	}
	State = State == Down || State == Fill ? uint8(Up) : State;
}

FKraterHoistWork::FStep FKraterHoistWork::Run(double Seconds, double Floor, const FKraterHoistPower& Power, TConstArrayView<FKraterLoad*> Bags, const UKraterTuning& Tuning, TOptional<double> Boom)
{
	FStep Step;
	const double Way = Power.Speed * Seconds, Share = Way / Boom.Get(Tuning.HoistBoom);
	switch (State)
	{
	case Down:
		Height = FMath::Max(Floor, Height - Way * 1.4);
		if (Height <= Floor)
		{
			State = Fill;
			Waited = 0;
		}
		break;
	case Fill:
		Height += FMath::Clamp(Floor - Height, -Way, Way); // the ground under it is being dug away
		for (int32 N = 0; N < Bags.Num(); N++)
		{
			const FKraterLoad Part = Bags[N]->Take(FMath::Min(Power.Cap - Load.Kg, Power.Cap * Tuning.HoistFill * Seconds));
			if (Part.Kg > 0)
			{
				Load.Add(Part);
				Step.Took.Add(N);
			}
		}
		if (Load.Kg > 3)
		{
			Waited += Seconds * (Bags.IsEmpty() ? 1 : 0.4); // more patient while somebody is digging beside it
		}
		if (Load.Kg >= Power.Cap * 0.98 || Waited > Tuning.HoistWait)
		{
			State = Up;
		}
		break;
	case Up:
		Height = FMath::Min(Top, Height + Way);
		if (Height >= Top)
		{
			State = Load.Kg > 0 ? In : Out;
		}
		break;
	case In:
		RunIn = FMath::Min(1.0, RunIn + Share);
		if (RunIn >= 1 && Hopper.Kg < Power.Cap * Tuning.HopperTrips)
		{
			Hopper.Add(Load);
			Load = FKraterLoad();
			State = Out;
			Step.bEmptied = true;
		}
		break;
	case Out:
		RunIn -= FMath::Clamp(RunIn, -Share, Share); // below zero when it was sent farther in than it stood
		if (RunIn == 0)
		{
			State = Down;
		}
		break;
	}
	return Step;
}
