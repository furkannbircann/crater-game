#include "KraterFurnace.h"
#include "KraterGameState.h"
#include "KraterShapes.h"
#include "KraterSpeaker.h"
#include "KraterTuning.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

AKraterFurnace::AKraterFurnace()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(RootComponent);
	Glow->SetRelativeLocation(FVector(0, 210, 130));
	Glow->SetIntensityUnits(ELightUnits::Candelas);
	Glow->SetLightColor(FLinearColor(1.f, 0.42f, 0.12f));
	Glow->SetAttenuationRadius(1400.f);
	Glow->SetCastShadows(false);
	Speaker = CreateDefaultSubobject<UKraterSpeaker>(TEXT("Speaker"));
	Speaker->SetupAttachment(RootComponent);
	Speaker->SetRelativeLocation(FVector(0, 120, 130));
	Speaker->SetReach(3, 32);
}

void AKraterFurnace::BeginPlay()
{
	Super::BeginPlay();
	using S = FKraterShape;
	const FColor Dark = FColor::FromHex("4a3a44"), Red = FColor::FromHex("b8402c"), Black = FColor::FromHex("2b2027"), Cream = FColor::FromHex("f3d9b0"), Steel = FColor::FromHex("8d97a3"), Orange = FColor::FromHex("ff8a2b");
	TArray<S> Parts = {
		{ S::Box, { 5, 3, 0.4 }, Dark, { 0, 0, 0.2 } },
		{ S::Box, { 4, 2.4, 2.6 }, Red, { 0, -0.1, 1.6 } },
		{ S::Box, { 4.4, 2.7, 0.45 }, Black, { 0, -0.1, 3.05 } },
		{ S::Box, { 0.5, 0.6, 2.3 }, Cream, { -1.35, 1.05, 1.5 } },
		{ S::Box, { 0.5, 0.6, 2.3 }, Cream, { 1.35, 1.05, 1.5 } },
		{ S::Box, { 3.2, 0.6, 0.5 }, Cream, { 0, 1.05, 2.45 } },
		{ S::Cylinder, { 1.5, 1.5, 2.4 }, Red, { -0.9, -0.4, 4.3 } },
		{ S::Cylinder, { 1.7, 1.7, 0.3 }, Black, { -0.9, -0.4, 5.5 } },
		{ S::Cylinder, { 0.9, 0.9, 1.6 }, Steel, { 1, -0.4, 3.9 } },
		{ S::Box, { 0.7, 1.3, 0.9 }, Steel, { -2.25, 0.4, 0.95 } },
		{ S::Box, { 0.7, 1.3, 0.9 }, Steel, { 2.25, 0.4, 0.95 } },
		{ S::Box, { 0.8, 1.4, 0.14 }, Orange, { -2.25, 0.4, 1.45 } },
		{ S::Box, { 0.8, 1.4, 0.14 }, Orange, { 2.25, 0.4, 1.45 } },
		{ S::Box, { 2.2, 0.1, 1.7 }, FColor::FromHex("ff7a1c"), { 0, 1.12, 1.3 }, FRotator::ZeroRotator, 0.3f },
		{ S::Box, { 1.6, 0.12, 1.1 }, FColor::FromHex("ffc04a"), { 0, 1.14, 1.05 }, FRotator::ZeroRotator, 0.5f },
	};
	constexpr int32 Stripes = 11;
	constexpr double Wide = 4.42 / Stripes;
	for (int32 N = 0; N < Stripes; N++)
	{
		Parts.Add({ S::Box, { Wide, 2.72, 0.2 }, N % 2 ? Black : Orange, { (N + 0.5) * Wide - 2.21, -0.1, 2.72 } });
	}
	for (const S& Part : Parts)
	{
		UKraterShapes::Add(RootComponent, Part);
	}
	for (int32 N = 0; N < 5; N++)
	{
		const double Width = 0.55 + N % 2 * 0.15;
		UStaticMeshComponent* Flame = UKraterShapes::Add(RootComponent, { S::Cone, { Width, Width * 0.5, 1 }, FColor::FromHex(N % 2 ? "ffe28a" : "ff9a2b"), { N * 0.4 - 0.8, 1.3, 0.9 }, FRotator::ZeroRotator, 0.7f });
		Flame->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Flame->SetCastShadow(false);
		Flames.Add(Flame);
	}
}

void AKraterFurnace::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Flare = FMath::Max(0.f, Flare - DeltaSeconds * 2);
	const float Time = GetWorld()->GetTimeSeconds();
	for (int32 N = 0; N < Flames.Num(); N++)
	{
		const float Tall = (0.6f + 0.4f * FMath::Sin(Time * (7 + N) + N * 2)) * (1 + Flare * 0.9f);
		FVector Size = Flames[N]->GetRelativeScale3D();
		FVector Place = Flames[N]->GetRelativeLocation();
		Size.Z = Tall;
		Place.Z = 42 + Tall * 50; // the cone grows from its foot
		Flames[N]->SetRelativeScale3D(Size);
		Flames[N]->SetRelativeLocation(Place);
	}
	Glow->SetIntensity(4 + 0.7f * FMath::Sin(Time * 11) + 8 * Flare);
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
