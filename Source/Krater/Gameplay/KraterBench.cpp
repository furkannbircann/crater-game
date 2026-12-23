#include "KraterBench.h"
#include "KraterShapes.h"
#include "KraterTuning.h"
#include "Components/PointLightComponent.h"

AKraterBench::AKraterBench()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	UPointLightComponent* Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(RootComponent);
	Light->SetRelativeLocation(FVector(0, 90, 270));
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(5.f);
	Light->SetLightColor(FLinearColor(1.f, 0.8f, 0.52f));
	Light->SetAttenuationRadius(700.f);
	Light->SetCastShadows(false);
}

void AKraterBench::BeginPlay()
{
	Super::BeginPlay();
	using S = FKraterShape;
	const FColor Wood = FColor::FromHex("8a5535"), Dark = FColor::FromHex("4a3a44"), Board = FColor::FromHex("3b5f79"), Steel = FColor::FromHex("8d97a3"), Orange = FColor::FromHex("ff8a2b"), Cream = FColor::FromHex("f3d9b0"), Red = FColor::FromHex("b8402c"), Black = FColor::FromHex("2b2027");
	TArray<S> Parts = {
		{ S::Box, { 3, 1.3, 0.18 }, Wood, { 0, 0, 1.05 } },
		{ S::Box, { 0.18, 0.18, 1 }, Dark, { -1.3, -0.5, 0.5 } },
		{ S::Box, { 0.18, 0.18, 1 }, Dark, { 1.3, -0.5, 0.5 } },
		{ S::Box, { 0.18, 0.18, 1 }, Dark, { -1.3, 0.5, 0.5 } },
		{ S::Box, { 0.18, 0.18, 1 }, Dark, { 1.3, 0.5, 0.5 } },
		// The board with a hammer, a wrench and a wheel on it
		{ S::Box, { 3.2, 0.14, 1.5 }, Board, { 0, -0.62, 2.1 } },
		{ S::Box, { 0.12, 0.1, 1 }, Steel, { -1, -0.5, 2.1 }, { -28, 0, 0 } },
		{ S::Box, { 0.34, 0.1, 0.3 }, Orange, { -0.75, -0.5, 2.55 }, { -28, 0, 0 } },
		{ S::Box, { 0.9, 0.1, 0.08 }, Steel, { 0.1, -0.5, 2.35 }, { 23, 0, 0 } },
		{ S::Cylinder, { 0.4, 0.4, 0.1 }, Orange, { 0.95, -0.5, 2.2 }, { 0, 0, 90 } },
		{ S::Cylinder, { 0.16, 0.16, 0.14 }, Dark, { 0.95, -0.49, 2.2 }, { 0, 0, 90 } },
		// Work on the table
		{ S::Box, { 0.7, 0.5, 0.1 }, Cream, { 0.3, 0.1, 1.18 }, { 0, 17, 0 } },
		{ S::Box, { 0.4, 0.4, 0.4 }, Red, { -0.9, 0.1, 1.34 }, { 0, 23, 0 } },
		// The roof
		{ S::Box, { 0.14, 0.14, 3 }, Dark, { -1.6, -0.7, 1.5 } },
		{ S::Box, { 0.14, 0.14, 3 }, Dark, { 1.6, -0.7, 1.5 } },
		{ S::Box, { 3.7, 2.3, 0.12 }, Orange, { 0, 0.15, 3.15 }, { 0, 0, 9 } },
	};
	constexpr int32 Stripes = 8;
	constexpr double Wide = 3.72 / Stripes;
	for (int32 N = 0; N < Stripes; N++)
	{
		Parts.Add({ S::Box, { Wide, 0.12, 0.26 }, N % 2 ? Black : Orange, { (N + 0.5) * Wide - 1.86, 1.3, 2.94 } });
	}
	for (const S& Part : Parts)
	{
		UKraterShapes::Add(RootComponent, Part);
	}
}

bool AKraterBench::IsInReach(const FVector& Place) const
{
	const FVector Way = Place - GetActorLocation();
	return Way.Size2D() < GetDefault<UKraterTuning>()->BenchReach * 100 && FMath::Abs(Way.Z) < 250;
}
