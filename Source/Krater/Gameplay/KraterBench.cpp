#include "KraterBench.h"
#include "KraterShapes.h"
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
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ToolsModel(TEXT("/Game/Krater/Camp/SM_BigTools.SM_BigTools"));
	Tools = UKraterShapes::AddShowpiece(this, ToolsModel.Object, FVector(0, 55, 316.5), FVector(0, 38, 156), FRotator(-60, -90, 0), 9, 450); // the crossed hammer and spanner
	Tools->SetRelativeScale3D(FVector(1.3));
	UKraterShapes::AddWalls(this, {
		FBox(FVector(-1.55, -0.68, 0), FVector(1.55, 0.68, 0.98)), // the table
		FBox(FVector(-1.25, -0.55, 0.98), FVector(1.25, 0, 1.95)), // the drill, the bins and the grinder
		FBox(FVector(-1.68, -0.76, 0), FVector(1.68, -0.55, 2.95)), // the board and the posts
		FBox(FVector(-1.93, -0.9, 3.0), FVector(1.93, 1.42, 3.2)), // the roof
		FBox(FVector(-0.95, 0.3, 3.2), FVector(0.95, 0.8, 4.75)), // the tools on it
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
	Tools->SetMaterial(1, UKraterShapes::Paint(this, FColor::FromHex("ffd9a0"), 5, 0.5f));
	Tablet = GetWorld()->SpawnActor<AKraterTablet>(GetActorLocation() + FVector(-53, 12, 98), FRotator(0, -12, 0)); // beside the plan, turned to whoever stands in the middle
}

bool AKraterBench::IsInReach(const FVector& Place) const
{
	const FVector Way = Place - GetActorLocation();
	return Way.Size2D() < GetDefault<UKraterTuning>()->BenchReach * 100 && FMath::Abs(Way.Z) < 250;
}
