#include "KraterOptions.h"
#include "KraterTuning.h"

FKraterOptions FKraterOptions::Load(const UKraterTuning& Tuning, const FString& File)
{
	FKraterOptions Kept;
	Kept.Volume = Tuning.Volume;
	Kept.View = Tuning.ViewAngle;
	GConfig->GetFloat(TEXT("Krater"), TEXT("Volume"), Kept.Volume, File);
	GConfig->GetFloat(TEXT("Krater"), TEXT("Look"), Kept.Look, File);
	GConfig->GetFloat(TEXT("Krater"), TEXT("View"), Kept.View, File);
	GConfig->GetFloat(TEXT("Krater"), TEXT("Gauges"), Kept.Gauges, File);
	Kept.Fit(Tuning);
	return Kept;
}

void FKraterOptions::Keep(const FString& File) const
{
	GConfig->SetFloat(TEXT("Krater"), TEXT("Volume"), Volume, File);
	GConfig->SetFloat(TEXT("Krater"), TEXT("Look"), Look, File);
	GConfig->SetFloat(TEXT("Krater"), TEXT("View"), View, File);
	GConfig->SetFloat(TEXT("Krater"), TEXT("Gauges"), Gauges, File);
	GConfig->Flush(false, File);
}

void FKraterOptions::Fit(const UKraterTuning& Tuning)
{
	Volume = FMath::Clamp(Volume, 0.f, 1.f);
	Look = FMath::Clamp<float>(Look, Tuning.LookShares.X, Tuning.LookShares.Y);
	View = FMath::Clamp<float>(View, Tuning.ViewAngles.X, Tuning.ViewAngles.Y);
	Gauges = FMath::Clamp<float>(Gauges, Tuning.GaugeScales.X, Tuning.GaugeScales.Y);
}
