#include "KraterCoreWork.h"
#include "KraterTuning.h"

FVector FKraterCoreWork::ChooseRoom(TConstArrayView<FVector> Feet, const UKraterTuning& Tuning)
{
	FVector Best = FVector::ZeroVector;
	double Most = -1;
	for (const FVector2D& Side : { FVector2D(0, 0), FVector2D(1, 0), FVector2D(-1, 0), FVector2D(0, 1), FVector2D(0, -1) })
	{
		const FVector Middle(Side * Tuning.CoreAside, -Tuning.CoreDepth);
		double Free = Tuning.CoreClear;
		for (const FVector& Foot : Feet)
		{
			Free = FMath::Min(Free, FVector::Dist2D(Foot, Middle));
		}
		if (Free > Most) // the first of those that are as good
		{
			Most = Free;
			Best = Middle;
		}
	}
	return Best;
}

FKraterBite FKraterCoreWork::CutRoom(const FVector& Middle, const UKraterTuning& Tuning)
{
	const float Hard = Tuning.LayerHardness.IsValidIndex(EKraterLayer::VoidGlass) ? Tuning.LayerHardness[EKraterLayer::VoidGlass] : 1.f; // or the room would be smaller than that
	return { Middle, Tuning.CoreRoom / FMath::Max(Hard, 0.1f), EKraterLayer::VoidGlass };
}

void FKraterCoreWork::Find(const FKraterField& Field, const FVector& Middle)
{
	State = Waits;
	Place = FVector(Middle.X, Middle.Y, Field.TopAt(Middle.X, Middle.Y, Middle.Z));
}

void FKraterCoreWork::Take(AKraterDigger* Who)
{
	State = Carried;
	Carrier = Who;
}

void FKraterCoreWork::PutDown(const FKraterField& Field, const FVector& Feet, const FVector& Way)
{
	constexpr double Ahead = 0.8, Step = 0.9;
	const FVector Before = Feet + Way.GetSafeNormal2D() * Ahead, Over = Before + FVector(0, 0, Step);
	State = Lies;
	Carrier = nullptr;
	const bool bRoom = Field.Sample(Over) < 0 && Field.Sample(Feet + FVector(0, 0, Step)) < 0;
	Place = bRoom ? FVector(Before.X, Before.Y, Field.TopAt(Before.X, Before.Y, Over.Z)) : Feet;
}

bool FKraterCoreWork::Settle(const FKraterField& Field)
{
	if (State != Waits && State != Lies)
	{
		return false;
	}
	const double Top = Field.TopAt(Place.X, Place.Y, Place.Z + 0.3);
	if (Top > Place.Z - 0.02) // it never climbs
	{
		return false;
	}
	Place.Z = Top;
	return true;
}
