#include "KraterMoonGround.h"
#include "KraterMoonPlace.h"
#include "KraterTuning.h"
#include "KraterVeins.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

static_assert(FKraterField::Ball == FKraterMoonPlace::Radius);

AKraterMoonGround::AKraterMoonGround()
{
	PrimaryActorTick.bCanEverTick = true;
	bOnMoon = true;
	Eye = CreateDefaultSubobject<UPostProcessComponent>(TEXT("Eye"));
	Eye->SetupAttachment(RootComponent);
	Eye->bUnbound = true;
	Eye->bEnabled = false;
	Eye->Priority = 1;
	Eye->Settings.bOverride_AutoExposureMinBrightness = Eye->Settings.bOverride_AutoExposureMaxBrightness = true;
	Eye->Settings.AutoExposureMinBrightness = Eye->Settings.AutoExposureMaxBrightness = 2.3f;

	const FVector Middle(0, 0, FKraterField::BallMiddle * 100);
	constexpr double R = FKraterField::Ball * 100;
	const FVector Sides[] = { FVector(0.75, -0.45, 0.5), // the sun stands low over the ring, so that the craters have shadows
		FVector(0.58, 0.58, 0.58), FVector(-0.58, -0.58, 0.58), FVector(-0.58, 0.58, -0.58), FVector(0.58, -0.58, -0.58) }; // and a little light comes from all round
	for (int32 N = 0; N < UE_ARRAY_COUNT(Sides); N++)
	{
		UPointLightComponent* Light = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("Light%d"), N));
		Light->SetupAttachment(RootComponent);
		Light->SetRelativeLocation(Middle + Sides[N] * R * 2.4);
		Light->bUseInverseSquaredFalloff = false;
		Light->LightFalloffExponent = 1;
		Light->SetIntensity(N == 0 ? 12 : 2.6f);
		Light->SetAttenuationRadius(R * 5);
		Light->SetShadowBias(1); // or its shadows leave stripes on walls that it only grazes
		Light->SetShadowSlopeBias(1);
		Light->SetCastShadows(true); // or it would be as bright down in a hole as outside
	}
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Stars(TEXT("/Game/Krater/Effects/M_Space.M_Space"));
	Space = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Space"));
	Space->SetupAttachment(RootComponent);
	Space->SetStaticMesh(Sphere.Object);
	Space->SetMaterial(0, Stars.Object);
	Space->SetRelativeTransform(FTransform(FQuat::Identity, Middle, FVector(380)));
	Space->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Space->SetCastShadow(false);
	Space->SetAffectDistanceFieldLighting(false);
	Space->SetVisibleInRayTracing(false);
	Space->SetTranslucentSortPriority(-10);
	Veins = CreateDefaultSubobject<UKraterVeins>(TEXT("Veins"));
	Veins->SetupAttachment(RootComponent);
	Veins->SetRelativeLocation(Middle);
}

AKraterMoonGround* AKraterMoonGround::Of(const UObject& Context)
{
	return Cast<AKraterMoonGround>(UGameplayStatics::GetActorOfClass(&Context, StaticClass()));
}

void AKraterMoonGround::BeginPlay()
{
	SetActorLocation(FKraterMoonPlace::GetMiddle() - FVector(0, 0, FKraterField::BallMiddle * 100)); // before it is drawn
	SetActorHiddenInGame(true);
	Super::BeginPlay();
	Space->CreateDynamicMaterialInstance(0)->SetScalarParameterValue(TEXT("Clouds"), 0.45f);
}

void AKraterMoonGround::Make(TConstArrayView<FKraterMoonBand> Bands, bool bAtOnce)
{
	Field.ResetBall(*GetDefault<UKraterTuning>(), Bands);
	Renew(!bAtOnce);
}

double AKraterMoonGround::GetHeight(const FVector& World) const
{
	const FVector Middle(0, 0, FKraterField::BallMiddle), Up = FKraterMoonPlace::Up(World);
	FVector Hit;
	return Field.IsMade() && Field.Ray(ToField(World) + Up * 0.6, -Up, FKraterMoonPlace::Pull, Hit) ? FVector::Dist(Hit, Middle) : FKraterMoonPlace::Radius;
}

void AKraterMoonGround::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Redraw(false, 6); // nothing is left to draw but in the seconds after it was made
	const APlayerCameraManager* Eyes = UGameplayStatics::GetPlayerCameraManager(this, 0);
	const bool bHere = Eyes && FKraterMoonPlace::Holds(Eyes->GetCameraLocation());
	if (bHere == IsHidden())
	{
		Eye->bEnabled = bHere;
		SetActorHiddenInGame(!bHere);
	}
}
