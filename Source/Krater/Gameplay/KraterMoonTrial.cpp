#include "KraterMoonTrial.h"
#include "KraterDigger.h"
#include "KraterMoonPlace.h"
#include "KraterShapes.h"
#include "KraterSky.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AKraterMoonTrial::AKraterMoonTrial()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Eye = CreateDefaultSubobject<UPostProcessComponent>(TEXT("Eye"));
	Eye->SetupAttachment(RootComponent);
	Eye->bUnbound = true;
	Eye->Priority = 1;
	Eye->Settings.bOverride_AutoExposureMinBrightness = Eye->Settings.bOverride_AutoExposureMaxBrightness = true;
	Eye->Settings.AutoExposureMinBrightness = Eye->Settings.AutoExposureMaxBrightness = 2.3f;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	Ball = Sphere.Object;
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Space(TEXT("/Game/Krater/Effects/M_Space.M_Space"));
	SpacePaint = Space.Object;
}

void AKraterMoonTrial::BeginPlay()
{
	Super::BeginPlay();
	SetActorLocation(FKraterMoonPlace::GetMiddle());
	const auto Add = [this](UMaterialInterface* Paint, const FVector& Place, const FQuat& Turn, const FVector& Size, bool bSolid)
	{
		UStaticMeshComponent* Piece = NewObject<UStaticMeshComponent>(this);
		Piece->SetStaticMesh(Ball);
		Piece->SetMaterial(0, Paint);
		Piece->SetCollisionProfileName(bSolid ? TEXT("BlockAll") : TEXT("NoCollision"));
		Piece->SetupAttachment(RootComponent);
		Piece->SetRelativeTransform(FTransform(Turn, Place, Size));
		Piece->RegisterComponent();
		return Piece;
	};
	const auto Paint = [this](const TCHAR* Colour, float Glow) { return UKraterShapes::Paint(this, FColor::FromHex(Colour), Glow, 0.9f); };
	UMaterialInterface* Greys[] = { Paint(TEXT("6d6a72"), 0), Paint(TEXT("8f8b92"), 0), Paint(TEXT("4c4a52"), 0) };
	constexpr double R = FKraterMoonPlace::Radius * 100;
	Add(Greys[1], FVector::ZeroVector, FQuat::Identity, FVector(R / 50), true);

	// Stones and dark patches, to see by how far one has gone
	FRandomStream Random(7);
	for (int32 N = 0; N < 220; N++)
	{
		const FVector Up = Random.VRand();
		const bool bAtRing = Up.Z > 0.93; // that place is the ring's
		const bool bPatch = N % 4 == 0, bSolid = N % 6 == 1;
		const double Wide = bPatch ? Random.FRandRange(1.5f, 3.5f) : bSolid ? Random.FRandRange(0.9f, 1.8f) : Random.FRandRange(0.15f, 0.5f);
		const double Lift = Random.FRandRange(0.7f, 1.f);
		if (bAtRing && !bPatch) { continue; }
		Add(Greys[bPatch ? 2 : N % 2 * 2], Up * (R - (bPatch ? 3 : 0)), FQuat::FindBetweenNormals(FVector::UpVector, Up), FVector(Wide, Wide * Lift, bPatch ? 0.12 : Wide * 0.7), bSolid);
	}
	// A pillar on each of the six sides, each in its own colour
	const TCHAR* const Colours[] = { TEXT("ffbe1f"), TEXT("ff5a3c"), TEXT("0fcdb9"), TEXT("ff9fe0"), TEXT("5a8cff"), TEXT("8dff6b") };
	const FVector Sides[] = { FVector::UpVector, FVector::DownVector, FVector::ForwardVector, FVector::BackwardVector, FVector::RightVector, FVector::LeftVector };
	for (int32 N = 0; N < 6; N++)
	{
		if (N > 0) { Add(Paint(Colours[N], 1.5f), Sides[N] * (R + 100), FQuat::FindBetweenNormals(FVector::UpVector, Sides[N]), FVector(0.35, 0.35, 3), true); }
		UPointLightComponent* Light = NewObject<UPointLightComponent>(this);
		Light->SetupAttachment(RootComponent);
		Light->SetRelativeLocation((Sides[N] + FVector(0.35, 0.2, 0.3)) * R * 2.4);
		Light->bUseInverseSquaredFalloff = false;
		Light->LightFalloffExponent = 1;
		Light->SetIntensity(N == 0 ? 6 : 2.2f);
		Light->SetAttenuationRadius(R * 5);
		Light->SetCastShadows(false);
		Light->RegisterComponent();
	}
	UStaticMeshComponent* Space = Add(SpacePaint, FVector::ZeroVector, FQuat::Identity, FVector(380), false);
	Space->CreateDynamicMaterialInstance(0)->SetScalarParameterValue(TEXT("Clouds"), 0.45f);
	Space->SetAffectDistanceFieldLighting(false);
	Space->SetVisibleInRayTracing(false);
	Space->SetTranslucentSortPriority(-10);
}

void AKraterMoonTrial::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const APlayerCameraManager* Eyes = UGameplayStatics::GetPlayerCameraManager(this, 0);
	const bool bHere = Eyes && FKraterMoonPlace::Holds(Eyes->GetCameraLocation());
	for (TActorIterator<AKraterSky> Sky(GetWorld()); Sky; ++Sky) // the crater's air has no place up here
	{
		TInlineComponentArray<USceneComponent*> Parts(*Sky);
		for (USceneComponent* Part : Parts) { if (Part->IsVisible() == bHere) { Part->SetVisibility(!bHere); } }
	}
	Eye->bEnabled = bHere;
	SetActorHiddenInGame(!bHere);
	if (IsNetMode(NM_Client) || !FParse::Param(FCommandLine::Get(), TEXT("KraterBall")))
	{
		return;
	}
	for (TActorIterator<AKraterDigger> It(GetWorld()); It; ++It)
	{
		if (It->GetController() && !FKraterMoonPlace::Holds(It->GetActorLocation()))
		{
			const FVector Up = FRotator(80, Came++ * 90, 0).Vector();
			It->PutAt(FKraterMoonPlace::GetMiddle() + Up * (FKraterMoonPlace::Radius * 100 + 95), FRotator::ZeroRotator);
		}
	}
}
