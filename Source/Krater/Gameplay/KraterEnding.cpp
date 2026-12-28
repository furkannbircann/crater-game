#include "KraterEnding.h"
#include "KraterDay.h"
#include "KraterText.h"

bool FKraterEnding::Step(double Over, double Giving, float Seconds, bool bPlaying, bool bShuts)
{
	if (Over < 0 || Over > Late || !bPlaying)
	{
		if (Over < 0)
		{
			Shown.Reset(); // the crystal is given once more, after a cheat
		}
		return false;
	}
	if (Seen != Giving)
	{
		Seen = Giving;
		Shown = 0;
		Ends = Stays;
		return true;
	}
	if (Shown)
	{
		*Shown += Seconds;
		if (bShuts && *Shown > Alone)
		{
			Ends = FMath::Min(Ends, *Shown + Fades);
		}
		if (*Shown > Ends)
		{
			Shown.Reset();
		}
	}
	return false;
}

float FKraterEnding::GetStrength() const
{
	return Shown ? FMath::Clamp(FMath::Min(*Shown / 1.2f, (Ends - *Shown) / Fades), 0.f, 1.f) : 0;
}

TArray<TPair<FString, FString>> FKraterEnding::Count(double Clock, double Kg, float Deepest, const TArray<FString>& Friends, const UKraterTuning& Tuning)
{
	TArray<TPair<FString, FString>> Out = {
		{ TEXT("Süre"), KraterText::Amount(FKraterDay::Count(Clock, Tuning)) + TEXT(" gün") },
		{ TEXT("Kazılan toprak"), Kg < 1000 ? KraterText::Amount(Kg) + TEXT(" kg") : KraterText::Amount(Kg / 1000) + TEXT(" ton") },
		{ TEXT("En derin nokta"), KraterText::Amount(Deepest) + TEXT(" m") } };
	if (Friends.Num() > 1)
	{
		Out.Add({ TEXT("Ekip"), FString::Join(Friends, TEXT(", ")) });
	}
	return Out;
}
