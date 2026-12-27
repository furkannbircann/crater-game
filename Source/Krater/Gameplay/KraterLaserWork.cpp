#include "KraterLaserWork.h"
#include "KraterTuning.h"

FKraterLaserPower FKraterLaserPower::At(int32 Level, const UKraterTuning& Tuning)
{
	const TArray<int32>& Layers = Tuning.LaserMaxLayer;
	return { Tuning.LaserRate * FMath::Pow(double(Tuning.LaserRateStep), Level - 1), Tuning.LaserBite, Layers.IsEmpty() ? 0 : Layers[FMath::Clamp(Level, 1, Layers.Num()) - 1] };
}

void FKraterLaserWork::Go(uint8 Next, double Now)
{
	State = Next;
	Began = Now;
	Failed = 0;
	NextBite = Now;
}

void FKraterLaserWork::Start(double Now)
{
	Go(Comes, Now);
	NextSale = Now;
}

FVector FKraterLaserWork::FindTop(const FKraterField& Field, const FVector& Foot, double Radius) const
{
	TArray<FVector, TInlineAllocator<Outer + Inner>> Tops;
	for (int32 N = 0; N < Outer + Inner; N++)
	{
		const bool bOuter = N < Outer;
		const FVector2D Spot = FVector2D(Foot) + FVector2D(bOuter ? Shaft + 0.1 - Radius : Radius * 0.55, 0).GetRotated(bOuter ? N * 360.0 / Outer : (N - Outer) * 360.0 / Inner);
		Tops.Emplace(Spot, Field.TopAt(Spot.X, Spot.Y));
	}
	Tops.StableSort([](const FVector& A, const FVector& B) { return A.Z > B.Z; });
	return Tops[Failed % Tops.Num()];
}

bool FKraterLaserWork::Run(double Now, const FKraterField& Field, const FVector& Foot, const FKraterLaserPower& Power, bool bClear, const UKraterTuning& Tuning, FKraterBite& Out)
{
	if (State == Comes && Now >= Began + Tuning.LaserCome)
	{
		Go(Aims, Began + Tuning.LaserCome);
	}
	else if ((State == Aims || State == Cuts) && !bClear)
	{
		Go(Waits, Now);
	}
	else if (State == Aims && Now >= Began + Tuning.LaserAim)
	{
		Go(Cuts, Now);
	}
	else if ((State == Waits && bClear) || (State == Hard && Power.MaxLayer >= HardLayer))
	{
		Go(Aims, Now);
	}
	if (State != Cuts || Now < NextBite)
	{
		return false;
	}
	NextBite = FMath::Max(NextBite, Now - Least); // after a moment that took long it does not make up for all of it at once
	const FVector Top = FindTop(Field, Foot, Power.Radius);
	Under = Field.LayerAt(Top - FVector(0, 0, Power.Radius));
	Out = { Top - FVector(0, 0, Power.Radius * 0.25), float(Power.Radius), Power.MaxLayer };
	return true;
}

void FKraterLaserWork::Take(const FKraterBiteResult& Result, const FKraterLaserPower& Power)
{
	Load.Add(Result.Load);
	NextBite += FMath::Max(Least, Result.Load.Kg / Power.Rate);
	if (Result.Volume > 0.03)
	{
		Failed = 0;
		HardLayer = INDEX_NONE;
		return;
	}
	HardLayer = FMath::Max3(HardLayer, Result.BlockedLayer, Under);
	if (++Failed >= Outer + Inner && HardLayer > Power.MaxLayer)
	{
		State = HardLayer == EKraterLayer::Bedrock ? Bottom : Hard;
	}
}

FKraterLoad FKraterLaserWork::Sell(double Now, const UKraterTuning& Tuning)
{
	if (Now < NextSale || Load.Kg <= 0)
	{
		return {};
	}
	NextSale = Now + Tuning.LaserSell;
	return Load.Take(Load.Kg);
}

FVector2D FKraterLaserWork::GetSweep(double Now)
{
	return FVector2D(FMath::Lerp(0.8, 2.1, 0.5 + 0.5 * FMath::Sin(Now * 0.37)), 0).GetRotated(FMath::RadiansToDegrees(FMath::Fmod(Now * 0.9, UE_DOUBLE_TWO_PI)));
}
