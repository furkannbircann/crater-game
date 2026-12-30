#include "KraterScanner.h"
#include "KraterGameState.h"
#include "KraterGallery.h"
#include "EngineUtils.h"
#include "KraterGround.h"
#include "KraterTuning.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

UKraterScanner::UKraterScanner()
{
	PrimaryComponentTick.bCanEverTick = true;
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Game/Krater/Effects/M_Through.M_Through"));
	Through = Material.Object;
}

FKraterScanPower UKraterScanner::GetPower() const
{
	return FKraterScanPower::At(GetWorld()->GetGameStateChecked<AKraterGameState>()->Upgrades.Level[EKraterUpgrade::Scanner], *GetDefault<UKraterTuning>());
}

float UKraterScanner::GetWait() const
{
	return FMath::Max(0.0, GetPower().Wait - Look.Age);
}

float UKraterScanner::GetWaitShare() const
{
	return GetWait() / GetPower().Wait;
}

bool UKraterScanner::Scan(const AKraterGround& InGround, const FVector& Place)
{
	if (GetWait() > 0)
	{
		return false;
	}
	Ground = &InGround;
	RelicsSeen = 0;
	for (TActorIterator<AKraterGallery> Gallery(GetWorld()); Gallery; ++Gallery)
	{
		RelicsSeen += Gallery->Scan(Place, GetPower().Range, Through);
	}
	Look.Look(Ground->GetField().GetCrystals(), Place, GetPower().Range, *GetDefault<UKraterTuning>());
	for (int32 Kind = Shapes.Num(); Kind < EKraterCrystal::Count; Kind++)
	{
		UInstancedStaticMeshComponent* Shape = NewObject<UInstancedStaticMeshComponent>(GetOwner());
		Shape->SetUsingAbsoluteLocation(true);
		Shape->SetUsingAbsoluteRotation(true);
		Shape->SetUsingAbsoluteScale(true);
		Shape->SetupAttachment(GetOwner()->GetRootComponent());
		Shape->SetStaticMesh(Ground->GetCrystalMesh());
		UMaterialInstanceDynamic* Paint = UMaterialInstanceDynamic::Create(Through, this);
		Paint->SetVectorParameterValue(TEXT("Colour"), AKraterGround::GetCrystalColour(Kind));
		Shape->SetMaterial(0, Paint);
		Shape->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Shape->SetCastShadow(false);
		Shape->RegisterComponent();
		Shapes.Add(Shape);
	}
	return true;
}

bool UKraterScanner::Spend()
{
	if (GetWait() > 0)
	{
		return false;
	}
	Look.Found.Reset();
	Look.Age = 0;
	return true;
}

void UKraterScanner::Draw()
{
	if (Shapes.IsEmpty())
	{
		return;
	}
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const TArray<FKraterCrystal>& Crystals = Ground->GetField().GetCrystals();
	TArray<FTransform> Poses[EKraterCrystal::Count];
	for (const FKraterScan::FOre& Ore : Look.Found)
	{
		const FKraterCrystal& Crystal = Crystals[Ore.Crystal];
		const double Shine = Crystal.bDug ? 0 : Look.Shine(Ore.Far, Tune);
		if (Shine > 0)
		{
			FTransform Pose = Ground->GetCrystalPose(Ore.Crystal) * Ground->GetActorTransform();
			Pose.MultiplyScale3D(FVector(Shine));
			Poses[Crystal.Kind].Add(Pose);
		}
	}
	for (int32 Kind = 0; Kind < EKraterCrystal::Count; Kind++)
	{
		if (Shapes[Kind]->GetInstanceCount() == Poses[Kind].Num())
		{
			Shapes[Kind]->BatchUpdateInstancesTransforms(0, Poses[Kind], true, true, true);
			continue;
		}
		Shapes[Kind]->ClearInstances();
		Shapes[Kind]->AddInstances(Poses[Kind], false, true);
	}
}

void UKraterScanner::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const bool bShone = !Look.IsOver(*GetDefault<UKraterTuning>());
	Look.Age += DeltaTime;
	if (bShone) // once more when it is over, to put all of it out
	{
		Draw();
	}
}
