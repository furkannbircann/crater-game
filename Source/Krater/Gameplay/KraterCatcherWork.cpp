#include "KraterCatcherWork.h"
#include "KraterField.h"
#include "KraterTuning.h"

FKraterCatcherPower FKraterCatcherPower::At(int32 Level, const UKraterTuning& Tuning)
{
	return { Tuning.CatchTime * FMath::Pow(double(Tuning.CatchTimeStep), Level - 1), Tuning.CatchKg, Tuning.CatchValue * FMath::Pow(double(Tuning.CatchValueStep), Level - 1), double(Tuning.CatchKg) * Tuning.CatchStones };
}

void FKraterCatcherWork::Start(double Now)
{
	State = Waits;
	Began = Now;
}

double FKraterCatcherWork::Takes(const FKraterCatcherPower& Power, const UKraterTuning& Tuning) const
{
	return State == Falls ? Tuning.CatchFall : State == Grinds ? Tuning.CatchGrind : FMath::Max(0.0, Power.Time - Tuning.CatchFall - Tuning.CatchGrind);
}

void FKraterCatcherWork::Run(double Now, const FKraterCatcherPower& Power, const UKraterTuning& Tuning)
{
	const auto HasRoom = [&] { return Hopper.Kg + Power.Kg < Power.Cap + 0.01; };
	if (State == Full)
	{
		if (HasRoom())
		{
			Start(Now);
		}
		return;
	}
	while (State != Full && Now >= Began + Takes(Power, Tuning))
	{
		Began += Takes(Power, Tuning);
		if (State == Waits)
		{
			State = Falls;
			Stones++;
		}
		else if (State == Falls)
		{
			State = Grinds;
		}
		else
		{
			FKraterLoad Stone;
			Stone.Kg = Power.Kg;
			Stone.Value = Power.Value;
			Stone.Ground[EKraterLayer::MeteorIron] = Power.Kg;
			Hopper.Add(Stone);
			State = HasRoom() ? Waits : Full;
		}
	}
}

double FKraterCatcherWork::GetShare(double Now, const FKraterCatcherPower& Power, const UKraterTuning& Tuning) const
{
	return State == Full ? 1 : FMath::Clamp((Now - Began) / FMath::Max(0.1, Takes(Power, Tuning)), 0.0, 1.0);
}

FVector FKraterCatcherWork::GetStone(double Share) const
{
	const double Side = Stones * 137.5, High = 48 + 5 * (Stones % 4); // degrees: round by the golden angle, no two after each other come from near the same side
	return FRotator(High, Side, 0).Vector() * Sight * FMath::Pow(1 - FMath::Clamp(Share, 0.0, 1.0), 1.6);
}
