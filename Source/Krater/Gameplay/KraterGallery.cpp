#include "KraterGallery.h"
#include "KraterDigger.h"
#include "KraterGameState.h"
#include "KraterGround.h"
#include "KraterShapes.h"
#include "KraterSpeaker.h"
#include "KraterTuning.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

AKraterGallery::AKraterGallery()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	const auto Mesh = [this](const TCHAR* Name)
	{
		const FString Path = FString::Printf(TEXT("/Game/Krater/Gallery/SM_%s.SM_%s"), Name, Name);
		ConstructorHelpers::FObjectFinder<UStaticMesh> Model(*Path);
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(RootComponent);
		Part->SetStaticMesh(Model.Object);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return Part;
	};
	Mesh(TEXT("Gallery"));
	UKraterShapes::AddWalls(this, {
		FBox(FVector(-2.88, -.65, 0), FVector(2.88, .66, 2.76)),
		FBox(FVector(-1.19, -.21, 2.76), FVector(.35, .21, 4.37))
	});
	for (const TCHAR* Name : { TEXT("Watcher"), TEXT("Orrery"), TEXT("Urn"), TEXT("SunDial"), TEXT("Scarab"), TEXT("Hourglass") })
	{
		Pieces.Add(Mesh(Name));
		Pieces.Last()->SetVisibility(false);
	}
	check(Pieces.Num() == FKraterRelics::Count);
	for (int32 I = 0; I < 2; ++I)
	{
		UPointLightComponent* Lamp = CreateDefaultSubobject<UPointLightComponent>(I ? TEXT("East") : TEXT("West"));
		Lamp->SetupAttachment(RootComponent);
		Lamp->SetRelativeLocation(FVector(I ? 132 : -132, 50, 202));
		Lamp->SetLightColor(FLinearColor(1.f, .72f, .42f));
		Lamp->SetIntensityUnits(ELightUnits::Candelas);
		Lamp->SetIntensity(26);
		Lamp->SetAttenuationRadius(215);
		Lamp->SetCastShadows(false);
	}
	Chime = CreateDefaultSubobject<UKraterSpeaker>(TEXT("Chime"));
	Chime->SetupAttachment(RootComponent);
}

void AKraterGallery::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() != NM_Client)
	{
		Pit = AKraterGround::InCamp(*this);
		Pit->OnChanged.AddUObject(this, &AKraterGallery::CheckGround);
	}
}

void AKraterGallery::CheckGround(const FKraterChange& Change)
{
	if (!Change.bLoosens)
	{
		AKraterGameState* Crew = GetWorld()->GetGameStateChecked<AKraterGameState>();
		if (Crew->Relics.Recover(Pit->GetField()))
		{
			Crew->ForceNetUpdate();
		}
	}
}

int32 AKraterGallery::Scan(const FVector& From, double Range, UMaterialInterface* Through)
{
	const FKraterRelics& Finds = GetWorld()->GetGameStateChecked<AKraterGameState>()->Relics;
	int32 Hits = 0;
	for (int32 I = 0; I < Finds.Count && I < Finds.Places.Num(); ++I)
	{
		if (!Finds.Has(I) && FVector::Dist(From, Finds.Places[I]) < Range)
		{
			UMaterialInstanceDynamic* Glow = UMaterialInstanceDynamic::Create(Through, this);
			Glow->SetVectorParameterValue(TEXT("Colour"), FLinearColor(1.f, .52f, .05f));
			Pieces[I]->SetMaterial(0, Glow);
			LitFor[I] = GetDefault<UKraterTuning>()->ScanShow;
			++Hits;
		}
	}
	return Hits;
}

void AKraterGallery::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AKraterGameState* Crew = GetWorld()->GetGameState<AKraterGameState>();
	if (!Crew || Crew->Relics.Places.Num() != FKraterRelics::Count)
	{
		return;
	}
	const FKraterRelics& Finds = Crew->Relics;
	if (Seen == INDEX_NONE && Pit && Pit->GetField().IsMade())
	{
		// Old saves may already have a shaft through a newly assigned site.
		Crew->Relics.Recover(Pit->GetField());
	}
	for (int32 I = 0; I < Finds.Count; ++I)
	{
		UStaticMeshComponent& Part = *Pieces[I];
		if (LitFor[I] > 0)
		{
			LitFor[I] = Finds.Has(I) ? 0.f : LitFor[I] - DeltaSeconds;
			if (LitFor[I] <= 0)
			{
				Part.SetMaterial(0, nullptr);
			}
		}
		const bool bChanged = Seen == INDEX_NONE || ((Seen ^ Finds.Found) & (1 << I));
		if (bChanged)
		{
			Part.SetVisibility(true);
			Part.SetWorldLocation(Finds.Places[I] * 100 - FVector(0, 0, 32));
			if (Finds.Has(I) && Seen != INDEX_NONE)
			{
				Rising[I] = 1.8f;
				if (AKraterDigger* Player = Cast<AKraterDigger>(UGameplayStatics::GetPlayerPawn(this, 0)))
				{
					Player->Say(FString::Printf(TEXT("%s vitrinde (%d/6) • %s%s"), Finds.Name(I), Finds.Total(), Finds.Bonus(I), Finds.Total() == Finds.Count ? TEXT(" • G ile sürüyü çağır") : TEXT("")), false, 4);
					Chime->Play(EKraterSound::CrystalTake, .6f, 1.12f);
				}
			}
		}
		if (Rising[I] > 0)
		{
			Rising[I] = FMath::Max(0.f, Rising[I] - DeltaSeconds);
			const float T = 1 - Rising[I] / 1.8f;
			Part.SetWorldLocationAndRotation(Finds.Places[I] * 100 + FVector(0, 0, 85 * T - 32), FRotator(0, T * 360, 0));
			Part.SetWorldScale3D(FVector(FMath::Min(1.f, Rising[I] * 3)));
		}
		else if (!bChanged)
		{
			continue;
		}
		if (Finds.Has(I) && Rising[I] <= 0)
		{
			Part.SetRelativeTransform(FTransform(FVector((I - 2.5) * 88, 5, 104)));
		}
	}
	Seen = Finds.Found;
}
