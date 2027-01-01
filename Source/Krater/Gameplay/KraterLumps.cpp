#include "KraterLumps.h"
#include "KraterGround.h"
#include "KraterDust.h"
#include "KraterShapes.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

UKraterLumps::UKraterLumps()
{
	PrimaryComponentTick.bCanEverTick = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Model(TEXT("/Game/Krater/Machines/SM_SoilClod.SM_SoilClod"));
	Clod = Model.Object;
}

void UKraterLumps::Throw(const FVector& From, const FVector& To, float Delay, float Arc, int32 Layer)
{
	Lumps.Add({ From, To, -Delay, FMath::FRandRange(0.09f, 0.18f), Arc, Layer });
}

void UKraterLumps::TickComponent(float DeltaSeconds, ELevelTick Type, FActorComponentTickFunction* Function)
{
	Super::TickComponent(DeltaSeconds, Type, Function);
	int32 Flying = 0;
	for (FLump& Lump : Lumps)
	{
		Lump.Time += DeltaSeconds;
		if (Lump.Time <= 0 || Lump.Time >= Flight)
		{
			continue;
		}
		if (Flying == Drawn.Num())
		{
			UStaticMeshComponent* New = NewObject<UStaticMeshComponent>(GetOwner());
			New->SetupAttachment(this);
			New->SetStaticMesh(Clod);
			New->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			New->SetCastShadow(false);
			New->RegisterComponent();
			Drawn.Add(New);
		}
		const double Way = Lump.Time / Flight;
		const FVector Place = FMath::Lerp(Lump.From, Lump.To, Way) + FVector(0, 0, Lump.Arc * FMath::Sin(Way * UE_PI));
		Drawn[Flying]->SetWorldTransform(FTransform(FRotator(Way * 400, Lump.Size * 3000, Way * 250), Place, FKraterSpray::ChipScale(Lump.Layer) * Lump.Size));
		UMaterialInterface* Paint = nullptr;
		if (Lump.Layer >= 0 && Lump.Layer < EKraterLayer::Bedrock)
		{
			if (LayerPaints.IsEmpty()) { LayerPaints.SetNum(EKraterLayer::Bedrock); }
			auto& Slot = LayerPaints[Lump.Layer];
			if (!Slot) { Slot = UKraterShapes::Paint(this, AKraterGround::GetPaint(Lump.Layer).ToFColor(true), 0, Lump.Layer == EKraterLayer::VoidGlass ? .3f : Lump.Layer == EKraterLayer::MeteorIron ? .52f : .95f); }
			Paint = Slot;
		}
		Drawn[Flying]->SetMaterial(0, Paint);
		Drawn[Flying]->SetVisibility(true);
		Flying++;
	}
	for (; Flying < Drawn.Num() && Drawn[Flying]->IsVisible(); Flying++)
	{
		Drawn[Flying]->SetVisibility(false);
	}
	Lumps.RemoveAllSwap([](const FLump& Lump) { return Lump.Time >= Flight; });
}
