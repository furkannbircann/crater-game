#include "KraterSky.h"
#include "KraterGameState.h"
#include "KraterMazeShape.h"
#include "KraterMoonPlace.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** Where the far world stands, across the sky from the crew's own moon. */
	const FRotator FarWorldWay(25, 71, 0);
}

AKraterSky::AKraterSky()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	const auto Light = [this](const TCHAR* Name, int32 Index)
	{
		UDirectionalLightComponent* New = CreateDefaultSubobject<UDirectionalLightComponent>(Name);
		New->SetupAttachment(RootComponent);
		New->SetMobility(EComponentMobility::Movable);
		New->SetAtmosphereSunLight(true);
		New->SetAtmosphereSunLightIndex(Index);
		New->SetForwardShadingPriority(2 - Index); // before the flash of the moon
		return New;
	};
	Sun = Light(TEXT("Sun"), 0);
	Sun->SetIntensity(9.f);
	Starlight = Light(TEXT("Starlight"), 1);
	Starlight->SetRelativeRotation(FRotator(-58, 20, 0));
	Starlight->SetLightColor(FLinearColor(0.5f, 0.66f, 1.f));
	Starlight->SetAtmosphereSunDiskColorScale(FLinearColor::Black); // it comes from no one place

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Ball(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Paint(TEXT("/Game/Krater/Effects/M_Stars.M_Stars"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> DayPaint(TEXT("/Game/Krater/Effects/M_CloudSky.M_CloudSky"));
	const auto Dome = [this](const TCHAR* Name, UMaterialInterface* Look, double Size, int32 Order)
	{
		UStaticMeshComponent* New = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		New->SetupAttachment(RootComponent);
		New->SetStaticMesh(Ball.Object);
		New->SetMaterial(0, Look);
		New->SetRelativeScale3D(FVector(Size));
		New->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		New->SetCastShadow(false);
		New->SetAffectDistanceFieldLighting(false);
		New->SetVisibleInRayTracing(false);
		New->SetTranslucentSortPriority(Order); // smoke and fire are in front of them
		return New;
	};
	Stars = Dome(TEXT("Stars"), Paint.Object, 4000, -10); // two kilometres to every side
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Curtains(TEXT("/Game/Krater/Effects/M_Aurora.M_Aurora"));
	Aurora = Dome(TEXT("Aurora"), Curtains.Object, 3850, -9);
	Aurora->SetVisibility(false);
	Clouds = Dome(TEXT("Clouds"), DayPaint.Object, 3700, -8); // before the moon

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

void AKraterSky::BeginPlay()
{
	Super::BeginPlay();
	Stars->GetMaterial(0)->EnsureIsComplete(); // or the editor would draw a grey sky, while it still readies the shaders
	StarPaint = Stars->CreateDynamicMaterialInstance(0);
	Aurora->GetMaterial(0)->EnsureIsComplete();
	AuroraPaint = Aurora->CreateDynamicMaterialInstance(0);
	Clouds->GetMaterial(0)->EnsureIsComplete();
	CloudPaint = Clouds->CreateDynamicMaterialInstance(0);
	CloudPaint->SetScalarParameterValue(TEXT("Bright"), 2.2f);
	CloudPaint->SetScalarParameterValue(TEXT("Far"), 2.6f);
	CloudPaint->SetVectorParameterValue(TEXT("Way"), FLinearColor(FarWorldWay.Vector()));
}

void AKraterSky::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const APlayerCameraManager* Eyes = UGameplayStatics::GetPlayerCameraManager(this, 0);
	const bool bAway = Eyes && (FKraterMazeShape::Holds(Eyes->GetCameraLocation()) || FKraterMoonPlace::Holds(Eyes->GetCameraLocation())); // the star labyrinth and the moon have a sky of their own, and there is only one sun, air and haze for the whole world
	if (RootComponent->GetVisibleFlag() == bAway)
	{
		RootComponent->SetVisibility(!bAway, true);
	}
	if (bAway)
	{
		return;
	}
	const FKraterDay Day = GetWorld()->GetGameStateChecked<AKraterGameState>()->GetDay();
	Sun->SetVisibility(Day.Height > -9); // it lights the air for a while after it has set
	Sun->SetRelativeRotation(FRotator(-Day.Height, Day.Heading, 0));
	Sun->SetLightColor(FMath::Lerp(FLinearColor(0.8f, 0.9f, 0.9f), FLinearColor(1.f, 0.78f, 0.55f), FMath::SmoothStep(1.f, 14.f, Day.Height))); // the air reddens it by itself, too much when it stands low

	const float Dark = 1 - FMath::SmoothStep(-9.f, -1.f, Day.Height);
	Starlight->SetVisibility(Dark > 0);
	Starlight->SetIntensity(0.7f * Dark * (1 + 0.5f * Day.Aurora));
	Starlight->SetLightColor(FMath::Lerp(FLinearColor(0.5f, 0.66f, 1.f), FLinearColor(0.36f, 1.f, 0.68f), 0.6f * Day.Aurora)); // the ground is a little green under them
	Aurora->SetVisibility(Day.Aurora > 0);
	AuroraPaint->SetScalarParameterValue(TEXT("Show"), Day.Aurora);
	Stars->SetVisibility(Dark > 0);
	Stars->SetRelativeRotation(FQuat(FVector(0, -0.77, 0.64), FMath::DegreesToRadians(Day.Hour * 15))); // they turn round one that stands over the camp
	StarPaint->SetScalarParameterValue(TEXT("Show"), Dark);

	CloudPaint->SetVectorParameterValue(TEXT("Sun"), FLinearColor(-FRotator(-Day.Height, Day.Heading, 0).Vector()));
	CloudPaint->SetScalarParameterValue(TEXT("Day"), 1 - Dark);
	CloudPaint->SetScalarParameterValue(TEXT("Low"), 1 - FMath::SmoothStep(2.f, 22.f, Day.Height));
}
