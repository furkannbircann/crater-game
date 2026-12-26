#include "KraterLamps.h"
#include "KraterDigger.h"
#include "KraterGameState.h"
#include "KraterGround.h"
#include "KraterTuning.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

AKraterLamps::AKraterLamps()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Model(TEXT("/Game/Krater/Machines/SM_Lamp.SM_Lamp"));
	Mesh = Model.Object;
}

void AKraterLamps::BeginPlay()
{
	Super::BeginPlay();
	Glow = UKraterShapes::Paint(this, FColor::FromHex("ffd9a0"), 6, 0.5f);
	Ground = Cast<AKraterGround>(UGameplayStatics::GetActorOfClass(this, AKraterGround::StaticClass()));
	Fallen = GetWorld()->GetGameStateChecked<AKraterGameState>()->Gear.Fallen;
	if (Ground)
	{
		Ground->OnChanged.AddWeakLambda(this, [this](const FKraterChange&) { bDug = true; });
	}
}

void AKraterLamps::Draw(int32 Number)
{
	if (!Models.IsValidIndex(Number))
	{
		const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
		UStaticMeshComponent* Model = NewObject<UStaticMeshComponent>(this);
		Model->SetupAttachment(RootComponent);
		Model->SetStaticMesh(Mesh);
		Model->SetMaterial(1, Glow); // the second material of a model is for the game to colour
		Model->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Model->RegisterComponent();
		Models.Add(Model);
		if (!bPreview)
		{
			UPointLightComponent* Light = NewObject<UPointLightComponent>(this);
			Light->SetupAttachment(Model);
			Light->SetRelativeLocation(FVector(0, 0, 25)); // before its glass
			Light->SetIntensityUnits(ELightUnits::Candelas);
			Light->SetIntensity(Tune.LampGlow);
			Light->SetLightColor(FLinearColor(1.f, 0.78f, 0.5f));
			Light->SetAttenuationRadius(Tune.LampLight * 100);
			Light->SetSourceRadius(8.f);
			Light->SetCastShadows(false); // measured: with them, 24 lamps take as long as all the rest of the picture
			Light->RegisterComponent();
		}
	}
	Models[Number]->SetVisibility(Shown.IsValidIndex(Number), true);
	if (Shown.IsValidIndex(Number))
	{
		Models[Number]->SetRelativeLocationAndRotation(Shown[Number].Place * 100, FRotationMatrix::MakeFromZ(Shown[Number].Out).Rotator());
	}
}

void AKraterLamps::Preview(const FKraterLamp& Lamp, bool bCanHang, const FKraterField& Field)
{
	bPreview = true;
	Shown = { Lamp };
	Draw(0);
	Sketch.Show(this, bCanHang, Field, Lamp.Place, 0);
}

void AKraterLamps::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bPreview)
	{
		return;
	}
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	if (bDug && !IsNetMode(NM_Client))
	{
		bDug = false;
		if (Crew.Gear.Shed(Ground->GetField(), *GetDefault<UKraterTuning>()) > 0)
		{
			Crew.ForceNetUpdate();
		}
	}
	if (Fallen != Crew.Gear.Fallen)
	{
		Fallen = Crew.Gear.Fallen;
		if (AKraterDigger* Digger = Cast<AKraterDigger>(UGameplayStatics::GetPlayerPawn(this, 0)))
		{
			Digger->Say(TEXT("Bir fenerin zemini kazıldı: stoğa döndü"), false);
		}
	}
	if (Shown != Crew.Gear.Lamps)
	{
		Shown = Crew.Gear.Lamps;
		for (int32 N = 0; N < FMath::Max(Shown.Num(), Models.Num()); N++)
		{
			Draw(N);
		}
	}
}
