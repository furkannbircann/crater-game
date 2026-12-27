#include "KraterMoon.h"
#include "KraterCore.h"
#include "KraterField.h"
#include "KraterGameState.h"
#include "KraterGround.h"
#include "KraterMazeShape.h"
#include "KraterTuning.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** Centimetres to it: nearer than the ball with the stars. */
	constexpr double MoonFar = 190000;
	/** How much wider than the moon its sheet is, for the light round it. */
	constexpr float MoonRoom = 1.6f;
	constexpr int32 ChartTall = 1024;

	/** The way from the crater to it. */
	FRotator GetMoonWay()
	{
		const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
		return FRotator(Tune.MoonHigh, Tune.MoonHeading, 0);
	}
}

AKraterMoon::AKraterMoon()
{
	PrimaryActorTick.bCanEverTick = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Flat(TEXT("/Engine/BasicShapes/Plane.Plane"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Look(TEXT("/Game/Krater/Effects/M_MoonHeart.M_MoonHeart"));
	Sheet = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Sheet"));
	RootComponent = Sheet;
	Sheet->SetStaticMesh(Flat.Object);
	Sheet->SetMaterial(0, Look.Object);
	Sheet->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Sheet->SetCastShadow(false);
	Sheet->SetAffectDistanceFieldLighting(false);
	Sheet->SetVisibleInRayTracing(false);
	Sheet->SetTranslucentSortPriority(-9); // over the stars, and behind smoke and fire
	Sheet->SetVisibility(false);
}

FVector AKraterMoon::GetMiddle()
{
	return GetMoonWay().Vector() * MoonFar;
}

FVector AKraterMoon::ToFace(const FVector& Way)
{
	const FRotationMatrix Eye(GetMoonWay());
	return FVector(Way | Eye.GetScaledAxis(EAxis::Y), Way | Eye.GetScaledAxis(EAxis::Z), -(Way | Eye.GetScaledAxis(EAxis::X)));
}

void AKraterMoon::BeginPlay()
{
	Super::BeginPlay();
	const FRotationMatrix Eye(GetMoonWay());
	SetActorLocationAndRotation(GetMiddle(), FRotationMatrix::MakeFromZX(-Eye.GetScaledAxis(EAxis::X), Eye.GetScaledAxis(EAxis::Y)).Rotator());
	Sheet->GetMaterial(0)->EnsureIsComplete(); // or the editor would draw a grey square, while it still readies the shaders
	Paint = Sheet->CreateDynamicMaterialInstance(0);
	Chart = UTexture2D::CreateTransient(1, ChartTall, PF_B8G8R8A8);
	Chart->AddressX = Chart->AddressY = TA_Clamp;
	Paint->SetTextureParameterValue(TEXT("Bands"), Chart);
	Paint->SetScalarParameterValue(TEXT("Room"), MoonRoom);
}

void AKraterMoon::PaintBands()
{
	const FKraterMoonWork& Moon = GetWorld()->GetGameStateChecked<AKraterGameState>()->Moon;
	FTexture2DMipMap& Mip = Chart->GetPlatformData()->Mips[0];
	FColor* Out = static_cast<FColor*>(Mip.BulkData.Lock(LOCK_READ_WRITE));
	for (int32 N = 0; N < ChartTall; N++)
	{
		Out[N] = AKraterGround::GetPaint(Moon.LayerAt((N + 0.5) / ChartTall)).ToFColor(true);
	}
	Mip.BulkData.Unlock();
	Chart->UpdateResource();
}

void AKraterMoon::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	Core = Core ? Core.Get() : Cast<AKraterCore>(UGameplayStatics::GetActorOfClass(this, AKraterCore::StaticClass()));
	const float Burns = Core && Core->GetFlight() == 1 ? 1 : 0;
	Heart = bKnown ? FMath::FInterpConstantTo(Heart, Burns, DeltaSeconds, 0.3f) : Burns;
	const float To = Tune.MoonWide * Crew.Moon.GetSize(Tune);
	Width = bKnown ? FMath::FInterpTo(Width, To, DeltaSeconds, 1.5f) : To;
	bKnown = true;
	const APlayerCameraManager* Eyes = UGameplayStatics::GetPlayerCameraManager(this, 0);
	const bool bSeen = Width > 0.01f && !(Eyes && FKraterMazeShape::Holds(Eyes->GetCameraLocation()));
	Sheet->SetVisibility(bSeen);
	Wait -= DeltaSeconds;
	if (!bSeen)
	{
		return;
	}
	Sheet->SetWorldScale3D(FVector(2 * MoonFar * FMath::Tan(FMath::DegreesToRadians(Width / 2)) * MoonRoom / 100));
	if (const double Kg = Crew.Moon.GetKg(); Kg != Painted && Wait <= 0)
	{
		PaintBands();
		Painted = Kg;
		Wait = 0.25f;
	}
	const FKraterDay Day = Crew.GetDay();
	Paint->SetVectorParameterValue(TEXT("Sun"), FLinearColor(ToFace(-FRotator(-Day.Height, Day.Heading, 0).Vector())));
	Paint->SetScalarParameterValue(TEXT("Day"), Day.Light);
	Paint->SetScalarParameterValue(TEXT("Heart"), FMath::SmoothStep(0.f, 1.f, Heart) * FMath::Lerp(0.8f, 0.3f, Day.Light) * (0.88f + 0.12f * FMath::Sin(GetWorld()->GetTimeSeconds() * 0.9f))); // it breathes, and leaves the rock its colours
}
