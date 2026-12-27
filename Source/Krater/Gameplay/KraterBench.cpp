#include "KraterBench.h"
#include "KraterShapes.h"
#include "KraterSign.h"
#include "KraterTablet.h"
#include "KraterTuning.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

AKraterBench::AKraterBench()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Model(TEXT("/Game/Krater/Machines/SM_Bench.SM_Bench"));
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(RootComponent);
	Body->SetStaticMesh(Model.Object);
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	UKraterShapes::AddWalls(this, {
		FBox(FVector(-1.55, -0.68, 0), FVector(1.55, 0.68, 0.98)), // the table
		FBox(FVector(-1.25, -0.55, 0.98), FVector(1.25, 0, 1.95)), // the drill, the bins and the grinder
		FBox(FVector(-1.68, -0.76, 0), FVector(1.68, -0.55, 2.95)), // the board and the posts
		FBox(FVector(-1.93, -0.9, 3.0), FVector(1.93, 1.42, 3.2)), // the roof
	});

	Lamp = CreateDefaultSubobject<USpotLightComponent>(TEXT("Lamp"));
	Lamp->SetupAttachment(RootComponent);
	Lamp->SetRelativeLocationAndRotation(FVector(0, 45, 252), FRotator(-90, 0, 0));
	Lamp->SetInnerConeAngle(45.f);
	Lamp->SetOuterConeAngle(80.f); // as wide as its shade lets it
	Lamp->SetIntensityUnits(ELightUnits::Candelas);
	Lamp->SetIntensity(6.f);
	Lamp->SetLightColor(FLinearColor(1.f, 0.8f, 0.52f));
	Lamp->SetAttenuationRadius(700.f);
	Lamp->SetCastShadows(false);
}

void AKraterBench::BeginPlay()
{
	Super::BeginPlay();
	Body->SetMaterial(1, UKraterShapes::Paint(this, FColor::FromHex("ffd9a0"), 5, 0.5f)); // the second material of a model is for the game to colour
	// Its sign stands on the edge of the roof
	const FColor Iron = FColor::FromHex("1d1716");
	UKraterShapes::Add(RootComponent, { FKraterShape::Box, FVector(1.9, 0.07, 0.56), Iron, FVector(0, 1.2, 3.58) });
	for (const double Side : { -0.7, 0.7 })
	{
		UKraterShapes::Add(RootComponent, { FKraterShape::Box, FVector(0.06, 0.05, 0.3), Iron, FVector(Side, 1.17, 3.2) });
	}
	UKraterSign::Hang(RootComponent, NSLOCTEXT("KraterBench", "Sign", "Tezgâh"), FColor::FromHex("25e6e0"), FVector(0, 124.5, 358), 90, 50);
	Tablet = GetWorld()->SpawnActor<AKraterTablet>(GetActorLocation() + FVector(-53, 12, 98), FRotator(0, -12, 0)); // beside the plan, turned to whoever stands in the middle
}

bool AKraterBench::IsInReach(const FVector& Place) const
{
	const FVector Way = Place - GetActorLocation();
	return Way.Size2D() < GetDefault<UKraterTuning>()->BenchReach * 100 && FMath::Abs(Way.Z) < 250;
}
