#include "KraterLumps.h"
#include "KraterShapes.h"
#include "Components/StaticMeshComponent.h"

namespace
{
	constexpr float Flight = 0.42f;
}

UKraterLumps::UKraterLumps()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UKraterLumps::Throw(const FVector& From, const FVector& To, float Delay)
{
	Lumps.Add({ From, To, -Delay, FMath::FRandRange(0.09f, 0.18f) });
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
			UStaticMeshComponent* New = UKraterShapes::Add(this, { FKraterShape::Box, FVector::OneVector, KraterSoil });
			New->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			New->SetCastShadow(false);
			Drawn.Add(New);
		}
		const double Way = Lump.Time / Flight;
		const FVector Place = FMath::Lerp(Lump.From, Lump.To, Way) + FVector(0, 0, 60 * FMath::Sin(Way * UE_PI));
		Drawn[Flying]->SetWorldTransform(FTransform(FRotator(Way * 400, Lump.Size * 3000, Way * 250), Place, FVector(Lump.Size)));
		Drawn[Flying]->SetVisibility(true);
		Flying++;
	}
	for (; Flying < Drawn.Num() && Drawn[Flying]->IsVisible(); Flying++)
	{
		Drawn[Flying]->SetVisibility(false);
	}
	Lumps.RemoveAllSwap([](const FLump& Lump) { return Lump.Time >= Flight; });
}
