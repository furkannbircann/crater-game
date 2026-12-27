#include "KraterBoreWork.h"
#include "KraterTuning.h"

FKraterBorePower FKraterBorePower::At(int32 Level, const UKraterTuning& Tuning)
{
	const TArray<int32>& Layers = Tuning.BoreMaxLayer;
	return { Tuning.BoreTime * FMath::Pow(double(Tuning.BoreTimeStep), Level - 1), Tuning.BoreRadius + (Level - 1) * Tuning.BoreRadiusStep, Tuning.BoreCap * FMath::Pow(double(Tuning.BoreCapStep), Level - 1), Layers.IsEmpty() ? 0 : Layers[FMath::Clamp(Level, 1, Layers.Num()) - 1] };
}

namespace
{
	/** A place this many degrees round the foot. */
	FVector Beside(const FVector& Foot, double Degrees, double Out)
	{
		return Foot + FVector(Out, 0, 0).RotateAngleAxis(Degrees, FVector::UpVector);
	}

	bool IsInClaim(const FVector& Place)
	{
		return FVector2D(Place).GetAbsMax() < FKraterField::Edge;
	}
}

bool FKraterBoreWork::IsNarrow(const FKraterField& Field, const FVector& Foot)
{
	for (int32 N = 0; N < RingBites * 2; N++)
	{
		const FVector At = Beside(Foot, N * 180.0 / RingBites, Ring);
		if (IsInClaim(At) && Surface(Field, Foot, At) > Foot.Z + 0.6)
		{
			return true;
		}
	}
	return false;
}

void FKraterBoreWork::Seek(const FKraterField& Field, const FVector& Foot, TFunctionRef<bool(const FVector&)> IsFree)
{
	constexpr double Deepest = 0.7; // as far down as the arm goes
	const bool bNarrow = IsNarrow(Field, Foot);
	bBusy = false;
	for (int32 Tries = 0; Tries < RoundBites && !bBusy; Tries++)
	{
		Nth = (Nth + 1) % RoundBites;
		bBetween ^= Nth == 0;
		const int32 Cores = Nth * CoreBites / RoundBites; // the crown's bites lie between the arm's
		bArm = (Nth + 1) * CoreBites / RoundBites == Cores;
		const double Way = bArm ? (Nth - Cores + (bBetween ? 0.5 : 0)) * 360.0 / RingBites : (Cores + (bBetween ? 0.5 : 0)) * 360.0 / CoreBites;
		Place = Beside(Foot, Way, bArm ? Ring : Core);
		Place.Z = Surface(Field, Foot, Place);
		if (Place.Z < Foot.Z - Deepest || !IsInClaim(Place) || (bArm ? !IsFree(Place) : bNarrow))
		{
			continue;
		}
		bBusy = true;
		Turn = bArm ? Way : Turn;
	}
}

bool FKraterBoreWork::Run(double Seconds, const FKraterField& Field, const FVector& Foot, const FKraterBorePower& Power, TFunctionRef<bool(const FVector&)> IsFree, FKraterBite& Out)
{
	if (Load.Kg >= Power.Cap)
	{
		State = Full;
		return false;
	}
	if (State == Full)
	{
		State = Cuts;
	}
	Spent += Seconds;
	if (!bBusy) // everything around it is cut: it has to sink first
	{
		if (Spent > 0.25)
		{
			Spent = 0;
			Seek(Field, Foot, IsFree);
		}
		return false;
	}
	if (Spent < (State == Cuts ? Power.Time : FMath::Max(Power.Time, Rest)))
	{
		return false;
	}
	Spent = 0;
	Place.Z = Surface(Field, Foot, Place); // the bite before this one may have lowered it
	Under = Field.LayerAt(Place - FVector(0, 0, Power.Radius));
	Out = { Place - FVector(0, 0, Power.Radius * 0.25), float(Power.Radius), Power.MaxLayer };
	Seek(Field, Foot, IsFree);
	return true;
}

void FKraterBoreWork::Restart()
{
	const FKraterLoad Kept = Load;
	*this = FKraterBoreWork();
	Load = Kept;
}

void FKraterBoreWork::Take(const FKraterBiteResult& Result, const FKraterBorePower& Power)
{
	Load.Add(Result.Load);
	if (Result.Volume > 0.03)
	{
		Failed = 0;
		State = Cuts;
		HardLayer = INDEX_NONE;
		return;
	}
	HardLayer = FMath::Max3(HardLayer, Result.BlockedLayer, Under);
	if (++Failed >= RingBites)
	{
		State = HardLayer == EKraterLayer::Bedrock ? Bottom : Hard;
	}
}
