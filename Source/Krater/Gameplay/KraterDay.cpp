#include "KraterDay.h"
#include "KraterTuning.h"

FKraterDay FKraterDay::At(double Seconds, const UKraterTuning& Tune)
{
	constexpr float Noon = 52, Midnight = -27; // chosen so that the sun goes down as fast as it sinks on
	const double Day = Tune.DayMinutes * 60, Night = Tune.NightMinutes * 60;
	const double Now = FMath::Fmod(Seconds, Day + Night);
	const bool bDay = Now < Day;
	const float Share = bDay ? Now / Day : (Now - Day) / Night;
	FKraterDay Out;
	Out.Hour = FMath::Fmod(bDay ? FMath::Lerp(Dawn, Dusk, Share) : FMath::Lerp(Dusk, Dawn + 24, Share), 24.f);
	Out.Height = (bDay ? Noon : Midnight) * FMath::Sin(Share * UE_PI);
	Out.Heading = 90 - 180 * (bDay ? Share : Share + 1);
	Out.Light = FMath::SmoothStep(-9.f, 9.f, Out.Height);
	if (!bDay && IsColourful(FMath::FloorToInt64(Seconds / (Day + Night))))
	{
		Out.Aurora = FMath::SmoothStep(0.08f, 0.28f, Share) * (1 - FMath::SmoothStep(0.74f, 0.92f, Share));
	}
	return Out;
}

int32 FKraterDay::Count(double Seconds, const UKraterTuning& Tune)
{
	return 1 + FMath::Max(0, FMath::FloorToInt32(Seconds / ((Tune.DayMinutes + Tune.NightMinutes) * 60)));
}

bool FKraterDay::IsColourful(int64 Night)
{
	return Night >= 0 && Night % 3 == 1 + (MurmurFinalize32(uint32(Night / 3)) & 1);
}

double FKraterDay::Until(float Hour, const UKraterTuning& Tune)
{
	const float Since = FMath::Fmod(Hour - Dawn + 24, 24.f), Long = Dusk - Dawn;
	return 60 * (Since < Long ? Tune.DayMinutes * Since / Long : Tune.DayMinutes + Tune.NightMinutes * (Since - Long) / (24 - Long));
}

double FKraterDay::Left(float Hour, double Seconds, const UKraterTuning& Tune)
{
	const double Round = (Tune.DayMinutes + Tune.NightMinutes) * 60;
	return FMath::Fmod(Until(Hour, Tune) - FMath::Fmod(Seconds, Round) + Round, Round);
}
