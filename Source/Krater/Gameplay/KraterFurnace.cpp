#include "KraterFurnace.h"
#include "KraterGameState.h"
#include "KraterShapes.h"
#include "KraterSpeaker.h"
#include "KraterTuning.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AKraterFurnace::AKraterFurnace()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Model(TEXT("/Game/Krater/Machines/SM_Furnace.SM_Furnace"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sheet(TEXT("/Engine/BasicShapes/Plane.Plane"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Fire(TEXT("/Game/Krater/Effects/M_Fire.M_Fire"));
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(RootComponent);
	Body->SetStaticMesh(Model.Object);
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Plain boxes to walk against, so that nobody catches on a screw or climbs into the fire. Size and middle in metres.
	const FBox Walls[] = {
		FBox(FVector(-2.52, -1.52, 0), FVector(2.52, 1.56, 0.44)), // what it stands on
		FBox(FVector(-2.05, -1.35, 0.44), FVector(2.05, 1.10, 3.5)),
		FBox(FVector(-1.53, 1.10, 0.44), FVector(1.53, 1.54, 3.55)), // the front with the door
		FBox(FVector(-2.7, -0.35, 0.44), FVector(2.7, 1.15, 1.58)), // the ways in for a belt
		FBox(FVector(-1.62, -0.98, 3.5), FVector(-0.18, 0.46, 6.06)),
		FBox(FVector(0.6, -0.7, 3.5), FVector(1.4, 0.1, 5.4)),
	};
	for (int32 N = 0; N < UE_ARRAY_COUNT(Walls); N++)
	{
		UBoxComponent* Wall = CreateDefaultSubobject<UBoxComponent>(*FString::Printf(TEXT("Wall%d"), N));
		Wall->SetupAttachment(RootComponent);
		Wall->SetRelativeLocation(Walls[N].GetCenter() * 100);
		Wall->SetBoxExtent(Walls[N].GetExtent() * 100);
		Wall->SetCollisionProfileName(TEXT("BlockAll"));
	}

	for (int32 N = 0; N < 3; N++)
	{
		UStaticMeshComponent* Flame = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Flame%d"), N));
		Flame->SetupAttachment(RootComponent);
		Flame->SetStaticMesh(Sheet.Object);
		Flame->SetMaterial(0, Fire.Object);
		Flame->SetRelativeLocationAndRotation(FVector(0, 35 + N * 25, 137), FRotationMatrix::MakeFromZY(FVector::YAxisVector, FVector::ZAxisVector).Rotator());
		Flame->SetRelativeScale3D(FVector(1.45, 1.15, 1));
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
		UMaterialInstanceDynamic* Fire = Flame->CreateDynamicMaterialInstance(0);
		Fire->SetScalarParameterValue(TEXT("Seed"), 1.3f + Fires.Num() * 4.1f);
		Fires.Add(Fire);
	}
}

void AKraterFurnace::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Flare = FMath::Max(0.f, Flare - DeltaSeconds * 2);
	const float Time = GetWorld()->GetTimeSeconds();
	for (int32 N = 0; N < Fires.Num(); N++)
	{
		Fires[N]->SetScalarParameterValue(TEXT("Tall"), 0.68f + 0.07f * FMath::Sin(Time * (2 + N) + N * 2) + 0.35f * Flare);
		Fires[N]->SetScalarParameterValue(TEXT("Bright"), 1 + 0.4f * Flare);
	}
	const float Flicker = FMath::Sin(Time * 11);
	Embers->SetScalarParameterValue(TEXT("EmissiveStrength"), 1.3f + 0.2f * FMath::Sin(Time * 1.7f) + Flare);
	Glow->SetIntensity(4 + 0.7f * Flicker + 8 * Flare);
	Hearth->SetIntensity(1.2f + 0.2f * Flicker + 1.5f * Flare);
	Speaker->Run(EKraterSound::Fire, 0.6f + 0.6f * Flare, 1 + 0.15f * Flare);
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
	Flare = 1;
	GetWorld()->GetGameStateChecked<AKraterGameState>()->Money += GetPrice(Load);
}
