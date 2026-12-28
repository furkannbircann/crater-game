#include "KraterFurnace.h"
#include "KraterDust.h"
#include "KraterGameState.h"
#include "KraterGround.h"
#include "KraterMoon.h"
#include "KraterShapes.h"
#include "KraterSpeaker.h"
#include "KraterTuning.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr int32 Sheets = 3, Licks = 2; // in the mouth, and out of it
	const FVector Chimneys[] = { FVector(-90, -26, 590), FVector(100, -30, 520) };
}

AKraterFurnace::AKraterFurnace()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Model(TEXT("/Game/Krater/Machines/SM_Furnace.SM_Furnace"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sheet(TEXT("/Engine/BasicShapes/Plane.Plane"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> FirePaint(TEXT("/Game/Krater/Effects/M_Fire.M_Fire"));
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(RootComponent);
	Body->SetStaticMesh(Model.Object);
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	UKraterShapes::AddWalls(this, {
		FBox(FVector(-2.52, -1.52, 0), FVector(2.52, 1.56, 0.44)), // what it stands on
		FBox(FVector(-2.05, -1.35, 0.44), FVector(2.05, 1.10, 3.5)),
		FBox(FVector(-1.53, 1.10, 0.44), FVector(1.53, 1.54, 3.55)), // the front with the door
		FBox(FVector(-2.7, -0.35, 0.44), FVector(2.7, 1.15, 1.58)), // the ways in for a belt
		FBox(FVector(-1.62, -0.98, 3.5), FVector(-0.18, 0.46, 6.06)),
		FBox(FVector(0.6, -0.7, 3.5), FVector(1.4, 0.1, 5.4)),
	});

	for (int32 N = 0; N < Sheets + Licks; N++)
	{
		UStaticMeshComponent* Flame = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Flame%d"), N));
		Flame->SetupAttachment(RootComponent);
		Flame->SetStaticMesh(Sheet.Object);
		Flame->SetMaterial(0, FirePaint.Object);
		const bool bOut = N >= Sheets;
		const FVector Up = bOut ? FVector(0, 0.62 + 0.14 * (N - Sheets), 1).GetSafeNormal() : FVector::ZAxisVector;
		Flame->SetRelativeLocationAndRotation(bOut ? FVector(0, 145 + 8 * (N - Sheets), 179 - 5 * (N - Sheets)) : FVector(0, 35 + N * 25, 137), FRotationMatrix::MakeFromYZ(Up, FVector::YAxisVector).Rotator());
		Flame->SetRelativeScale3D(bOut ? FVector(1.5, 2.1, 1) : FVector(1.45, 1.15, 1));
		Flame->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Flame->SetCastShadow(false);
		Flames.Add(Flame);
	}
	const auto Light = [this](const TCHAR* Name, const FVector& Place, float Reach)
	{
		UPointLightComponent* Lamp = CreateDefaultSubobject<UPointLightComponent>(Name);
		Lamp->SetupAttachment(RootComponent);
		Lamp->SetRelativeLocation(Place);
		Lamp->SetIntensityUnits(ELightUnits::Candelas);
		Lamp->SetLightColor(FLinearColor(1.f, 0.42f, 0.12f));
		Lamp->SetAttenuationRadius(Reach);
		Lamp->SetCastShadows(false);
		return Lamp;
	};
	Glow = Light(TEXT("Glow"), FVector(0, 210, 130), 1400);
	Hearth = Light(TEXT("Hearth"), FVector(0, 70, 130), 180); // without shadows, so it must not reach through the walls
	Smoke = CreateDefaultSubobject<UKraterDust>(TEXT("Smoke"));
	Smoke->SetupAttachment(RootComponent);
	Trail = CreateDefaultSubobject<UKraterDust>(TEXT("Trail"));
	Trail->SetupAttachment(RootComponent);
	Trail->bShines = true;
	Speaker = CreateDefaultSubobject<UKraterSpeaker>(TEXT("Speaker"));
	Speaker->SetupAttachment(RootComponent);
	Speaker->SetRelativeLocation(FVector(0, 120, 130));
	Speaker->SetReach(3, 32);
}

void AKraterFurnace::BeginPlay()
{
	Super::BeginPlay();
	Embers = CastChecked<UMaterialInstanceDynamic>(UKraterShapes::Paint(this, FColor::FromHex("ff6418"), 1.3f, 0.6f));
	Body->SetMaterial(1, Embers); // the second material of a model is for the game to colour
	for (UStaticMeshComponent* Flame : Flames)
	{
		UMaterialInstanceDynamic* Paint = Flame->CreateDynamicMaterialInstance(0);
		Paint->SetScalarParameterValue(TEXT("Seed"), 1.3f + Fires.Num() * 4.1f);
		Fires.Add(Paint);
	}
	Trail->Spray.Path = [Chimney = GetActorTransform().TransformPosition(Chimneys[0]), World = GetWorld()](FKraterSpray::FPuff& Puff)
	{
		const AKraterGameState& Crew = *World->GetGameStateChecked<AKraterGameState>();
		const FVector Moon = AKraterMoon::GetMiddle(Crew.Ring.GetSink(Crew.GetServerWorldTimeSeconds(), *GetDefault<UKraterTuning>()));
		const FVector Place = FKraterRise::PlaceAt(Chimney, Moon, FMath::Min(1.f, Puff.Age / Puff.Life));
		Puff.Size = Puff.Grown = 80 + 0.024 * FVector::Dist(Place, Chimney); // far away it would be too small to be seen
		Puff.Place = Place + FRotator(360 * Puff.Seed, 977 * Puff.Seed, 0).Vector() * Puff.Size * 0.3;
	};
}

void AKraterFurnace::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Fire.Step(DeltaSeconds);
	const float Heat = Fire.Heat, Time = GetWorld()->GetTimeSeconds();
	for (int32 N = 0; N < Fires.Num(); N++)
	{
		const float Dance = 0.07f * FMath::Sin(Time * (2 + N) + N * 2);
		const bool bOut = N >= Sheets;
		Fires[N]->SetScalarParameterValue(TEXT("Tall"), bOut ? (1.7f + 2 * Dance) * Heat : 0.68f + Dance + 0.6f * Heat);
		Fires[N]->SetScalarParameterValue(TEXT("Bright"), bOut ? 1.6f * Heat : 1 + 0.7f * Heat);
		Fires[N]->SetScalarParameterValue(TEXT("Speed"), bOut ? 1.35f : 1.f);
		Flames[N]->SetVisibility(!bOut || Heat > 0.05f);
	}
	const float Flicker = FMath::Sin(Time * 11) + 0.6f * Heat * FMath::Sin(Time * 17.3f);
	Embers->SetScalarParameterValue(TEXT("EmissiveStrength"), 1.3f + 0.2f * FMath::Sin(Time * 1.7f) + 1.6f * Heat);
	Glow->SetIntensity(4 + 0.7f * Flicker + Heat * (16 + 2 * Flicker));
	Hearth->SetIntensity(1.2f + 0.2f * Flicker + 2.5f * Heat);
	Speaker->Run(EKraterSound::Fire, 0.6f + 0.9f * Heat, 1 + 0.12f * Heat);

	Rise.Left -= DeltaSeconds;
	if (RiseTime > 0 && (RiseTime -= DeltaSeconds) <= 0)
	{
		Speaker->Play(EKraterSound::DustRise);
	}
	for (TrailTime = Rise.Left > 0 ? TrailTime + DeltaSeconds : 0; TrailTime > 0; TrailTime -= 0.03f)
	{
		const float Bright = FMath::Lerp(1.1f, 4.f, GetWorld()->GetGameStateChecked<AKraterGameState>()->GetDay().Light); // the eye is used to more by day
		Trail->Spray.Add({ GetActorLocation(), FVector::ZeroVector, AKraterGround::GetPaint(Rise.Pick(FMath::FRand())) * Bright, 1, 1, 1, 3.4f, 0, 0, 0.45f });
	}

	SmokeTime -= DeltaSeconds;
	if (Heat > 0.08f && SmokeTime <= 0)
	{
		SmokeTime = 0.1f;
		for (const FVector& Top : Chimneys)
		{
			const FVector Way(FMath::FRandRange(35.f, 75.f), FMath::FRandRange(5.f, 35.f), FMath::FRandRange(190.f, 250.f) * (0.6f + 0.4f * Heat)); // a light wind takes it
			Smoke->Spray.Add({ GetActorTransform().TransformPosition(Top + FMath::VRand() * 10), Way, FLinearColor(0.045f, 0.042f, 0.042f), 55, FMath::FRandRange(230.f, 330.f), 0.75f * Heat, FMath::FRandRange(3.8f, 5.2f) });
		}
	}
}

bool AKraterFurnace::IsInReach(const FVector& Place) const
{
	const FVector Way = Place - GetActorLocation();
	return Way.Size2D() < GetDefault<UKraterTuning>()->FurnaceReach * 100 && FMath::Abs(Way.Z) < 300;
}

double AKraterFurnace::GetPrice(const FKraterLoad& Load) const
{
	return Load.Value * GetWorld()->GetGameStateChecked<AKraterGameState>()->Give(EKraterUpgrade::Furnace);
}

void AKraterFurnace::Burn(const FKraterLoad& Load)
{
	if (Fire.Heat < 0.2f)
	{
		Speaker->Play(EKraterSound::Flare);
	}
	Fire.Feed(Load.Kg);
	if (Rise.Feed(Load))
	{
		RiseTime = 0.7f; // or the flames that shoot up would drown it
	}
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	if (Crew.HasAuthority())
	{
		Crew.Sell(Load);
	}
}
