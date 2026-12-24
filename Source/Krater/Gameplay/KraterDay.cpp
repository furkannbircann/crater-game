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
	return Out;
}

double FKraterDay::Until(float Hour, const UKraterTuning& Tune)
{
	const float Since = FMath::Fmod(Hour - Dawn + 24, 24.f), Long = Dusk - Dawn;
	return 60 * (Since < Long ? Tune.DayMinutes * Since / Long : Tune.DayMinutes + Tune.NightMinutes * (Since - Long) / (24 - Long));
}
