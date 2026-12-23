#include "KraterSky.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"

AKraterSky::AKraterSky()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	UDirectionalLightComponent* Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
	Sun->SetupAttachment(RootComponent);
	Sun->SetMobility(EComponentMobility::Movable);
	Sun->SetRelativeRotation(FRotator(-32, 52, 0));
	Sun->SetIntensity(9.f);
	Sun->SetLightColor(FLinearColor(1.f, 0.78f, 0.55f));
	Sun->SetAtmosphereSunLight(true);

	USkyAtmosphereComponent* Air = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Air"));
	Air->SetupAttachment(RootComponent);

	USkyLightComponent* Sky = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyLight"));
	Sky->SetupAttachment(RootComponent);
	Sky->SetMobility(EComponentMobility::Movable);
	Sky->bRealTimeCapture = true;

	UExponentialHeightFogComponent* Haze = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Haze"));
	Haze->SetupAttachment(RootComponent);
	Haze->SetFogDensity(0.012f);
	Haze->SetFogHeightFalloff(0.08f);

	// The eye adapts a little, but a deep hole must stay dark enough for the lamp to matter
	UPostProcessComponent* Eye = CreateDefaultSubobject<UPostProcessComponent>(TEXT("Eye"));
	Eye->SetupAttachment(RootComponent);
	Eye->bUnbound = true;
	Eye->Settings.bOverride_AutoExposureMinBrightness = true;
	Eye->Settings.AutoExposureMinBrightness = 0.9f;
	Eye->Settings.bOverride_AutoExposureMaxBrightness = true;
	Eye->Settings.AutoExposureMaxBrightness = 4.f;
	Eye->Settings.bOverride_AutoExposureSpeedUp = true;
	Eye->Settings.AutoExposureSpeedUp = 4.f;
}
