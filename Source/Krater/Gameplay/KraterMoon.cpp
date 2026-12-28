#include "KraterMoon.h"
#include "KraterCore.h"
#include "KraterField.h"
#include "KraterGameState.h"
#include "KraterGround.h"
#include "KraterMazeShape.h"
#include "KraterMoonPlace.h"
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

	/** Seconds after the flash when what is left of it begins to climb, and when it is up. */
	constexpr float ClimbsFrom = 7, ClimbsTo = 34;

	/** The share of the way down at which it stands now. */
	float GetHeight(const AKraterGameState& Crew)
	{
		const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
		const double Now = Crew.GetServerWorldTimeSeconds();
		return Crew.Ring.GetSink(Now, Tune) * (1 - FMath::SmoothStep(ClimbsFrom, ClimbsTo, Crew.Star.GetBurst(Now, Tune) - FKraterStarWork::Still));
	}

	/** The way from the crater to it. */
	FRotator GetMoonWay(float Sunk)
	{
		const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
		return FRotator(FMath::Lerp(Tune.MoonHigh, Tune.MoonLow, Sunk), Tune.MoonHeading, 0);
	}
}

AKraterMoon::AKraterMoon()
{
	PrimaryActorTick.bCanEverTick = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Flat(TEXT("/Engine/BasicShapes/Plane.Plane"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Look(TEXT("/Game/Krater/Effects/M_MoonHeart.M_MoonHeart"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Left(TEXT("/Game/Krater/Effects/M_MoonShell.M_MoonShell"));
	Crescent = Left.Object;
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

FVector AKraterMoon::GetMiddle(float Sunk)
{
	return GetMoonWay(Sunk).Vector() * MoonFar;
}

FVector AKraterMoon::GetMiddle(const AKraterGameState& Crew)
{
	return GetMiddle(GetHeight(Crew));
}

float AKraterMoon::GetFullWidth(const AKraterGameState& Crew, float Sunk)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	return Tune.MoonWide * Crew.Moon.GetSize(Tune) * FMath::Lerp(1.f, Tune.MoonGrows, Sunk);
}

FVector AKraterMoon::ToFace(const FVector& Way, float Sunk)
{
	const FRotationMatrix Eye(GetMoonWay(Sunk));
	return FVector(Way | Eye.GetScaledAxis(EAxis::Y), Way | Eye.GetScaledAxis(EAxis::Z), -(Way | Eye.GetScaledAxis(EAxis::X)));
}

void AKraterMoon::BeginPlay()
{
	Super::BeginPlay();
	Chart = UTexture2D::CreateTransient(1, ChartTall, PF_B8G8R8A8);
	Chart->AddressX = Chart->AddressY = TA_Clamp;
	for (UMaterialInterface* Look : { Sheet->GetMaterial(0), Crescent.Get() })
	{
		Look->EnsureIsComplete(); // or the editor would draw a grey square, while it still readies the shaders
		Paints.Add(UMaterialInstanceDynamic::Create(Look, this));
		Paints.Last()->SetTextureParameterValue(TEXT("Bands"), Chart);
		Paints.Last()->SetScalarParameterValue(TEXT("Room"), MoonRoom);
	}
	Paint = Paints[0];
	Sheet->SetMaterial(0, Paint);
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
	if (const float Sinks = GetHeight(Crew); Sinks != Sunk)
	{
		Sunk = Sinks;
		const FRotationMatrix Eye(GetMoonWay(Sunk));
		SetActorLocationAndRotation(GetMiddle(Sunk), FRotationMatrix::MakeFromZX(-Eye.GetScaledAxis(EAxis::X), Eye.GetScaledAxis(EAxis::Y)).Rotator());
	}
	Heart = bKnown ? FMath::FInterpConstantTo(Heart, Burns, DeltaSeconds, 0.3f) : Burns;
	const float To = GetFullWidth(Crew, Crew.Ring.GetSink(Crew.GetServerWorldTimeSeconds(), Tune));
	Width = bKnown ? FMath::FInterpTo(Width, To, DeltaSeconds, 1.5f) : To;
	bKnown = true;
	const float Burst = Crew.Star.GetBurst(Crew.GetServerWorldTimeSeconds(), Tune);
	if (const bool bNow = Burst >= FKraterStarWork::Still; bNow != bBroken)
	{
		bBroken = bNow;
		Paint = Paints[bBroken];
		Sheet->SetMaterial(0, Paint);
	}
	const float Drawn = bBroken ? 0 : FMath::SmoothStep(0.f, FKraterStarWork::Still, Burst); // the light goes into it, and it shrinks a little
	const APlayerCameraManager* Eyes = UGameplayStatics::GetPlayerCameraManager(this, 0);
	const bool bSeen = Width > 0.01f && !(Eyes && (FKraterMazeShape::Holds(Eyes->GetCameraLocation()) || FKraterMoonPlace::Holds(Eyes->GetCameraLocation()))); // or one is on it
	Sheet->SetVisibility(bSeen);
	Wait -= DeltaSeconds;
	if (!bSeen)
	{
		return;
	}
	Sheet->SetWorldScale3D(FVector(2 * MoonFar * FMath::Tan(FMath::DegreesToRadians(Width / 2)) * (1 - 0.07 * Drawn) * MoonRoom / 100));
	if (const double Kg = Crew.Moon.GetKg(); Kg != Painted && Wait <= 0)
	{
		PaintBands();
		Painted = Kg;
		Wait = 0.25f;
	}
	const FKraterDay Day = Crew.GetDay();
	Paint->SetVectorParameterValue(TEXT("Sun"), FLinearColor(ToFace(-FRotator(-Day.Height, Day.Heading, 0).Vector(), Sunk)));
	Paint->SetScalarParameterValue(TEXT("Day"), Day.Light);
	Paint->SetScalarParameterValue(TEXT("Heart"), (bBroken ? 0 : 1 - 0.95f * Drawn) * FMath::SmoothStep(0.f, 1.f, Heart) * FMath::Lerp(0.8f, 0.3f, Day.Light) * (0.88f + 0.12f * FMath::Sin(GetWorld()->GetTimeSeconds() * 0.9f))); // it breathes, and leaves the rock its colours
	Paint->SetScalarParameterValue(TEXT("Heat"), bBroken ? 0.10f + FMath::Exp(-0.03f * (Burst - FKraterStarWork::Still)) : 0); // the wound cools
}
