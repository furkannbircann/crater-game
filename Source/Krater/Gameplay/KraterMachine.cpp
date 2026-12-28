#include "KraterMachine.h"
#include "KraterGameState.h"
#include "KraterGround.h"
#include "KraterSpeaker.h"
#include "Components/LightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"

AKraterMachine::AKraterMachine()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	bAlwaysRelevant = true; // a friend at the bottom of the pit still sees the money its belt brings
	SetNetUpdateFrequency(TKraterEase<double>::Tellings);
}

void AKraterMachine::BeginPlay()
{
	Super::BeginPlay();
	Ground = AKraterGround::InCamp(*this);
	if (IsTold())
	{
		GetWorld()->GetGameStateChecked<AKraterGameState>()->Enlist(*this, true);
	}
}

void AKraterMachine::EndPlay(const EEndPlayReason::Type Reason)
{
	AKraterGameState* Crew = GetWorld()->GetGameState<AKraterGameState>();
	if (IsTold() && Crew)
	{
		Crew->Enlist(*this, false);
	}
	Super::EndPlay(Reason);
}

void AKraterMachine::Go()
{
	if (!IsTold())
	{
		SetReplicates(true);
	}
	SetActorTickEnabled(true);
}

void AKraterMachine::TickActor(float DeltaSeconds, ELevelTick Type, FActorTickFunction& Function)
{
	if (bRan && bHalted != Damage.bBroken)
	{
		bHalted = Damage.bBroken;
		Halt(bHalted);
		if (UKraterSpeaker* Voice = FindComponentByClass<UKraterSpeaker>(); Voice && GetGameTimeSinceCreation() > 1) // not for one that a save or the host's game had like that
		{
			Voice->Play(bHalted ? EKraterSound::MachineBreak : EKraterSound::MachineMend);
		}
	}
	if (bHalted)
	{
		Idle(DeltaSeconds);
		return;
	}
	Super::TickActor(DeltaSeconds, Type, Function);
	bRan = true;
}

void AKraterMachine::Halt(bool bOn)
{
	ForEachComponent<USceneComponent>(false, [this, bOn](USceneComponent* Part)
	{
		if (ULightComponent* Light = Cast<ULightComponent>(Part))
		{
			Light->SetHiddenInGame(bOn);
		}
		else if (UKraterSpeaker* Voice = Cast<UKraterSpeaker>(Part); Voice && bOn)
		{
			Voice->Silence();
		}
		else if (const UStaticMeshComponent* Model = Cast<UStaticMeshComponent>(Part); Model && bOn)
		{
			for (int32 N = 0; N < Model->GetNumMaterials(); N++)
			{
				float Bright = 0;
				UMaterialInstanceDynamic* Paint = Cast<UMaterialInstanceDynamic>(Model->GetMaterial(N));
				if (Paint && Paint->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("EmissiveStrength")), Bright) && Bright > 0)
				{
					Dimmed.Emplace(Paint, Bright);
					Paint->SetScalarParameterValue(TEXT("EmissiveStrength"), 0);
				}
			}
		}
	});
	if (!bOn)
	{
		for (const auto& [Paint, Bright] : Dimmed)
		{
			if (Paint.IsValid())
			{
				Paint->SetScalarParameterValue(TEXT("EmissiveStrength"), Bright); // some are only set when they change
			}
		}
		Dimmed.Reset();
	}
}

void AKraterMachine::Idle(float DeltaSeconds)
{
	if (IsTold())
	{
		ShownHurried.Show(Hurried, DeltaSeconds);
		return;
	}
	Hurried -= DeltaSeconds; // its clock stands still, so that it goes on where it stopped
}

void AKraterMachine::Wind(float DeltaSeconds)
{
	if (IsTold())
	{
		ShownHurried.Show(Hurried, DeltaSeconds);
		return;
	}
	const double World = GetWorld()->GetTimeSeconds();
	Hurried += World == Worked ? DeltaSeconds : 0; // again in the same moment: it is being hurried
	Worked = World;
}

double AKraterMachine::GetClock() const
{
	return GetWorld()->GetGameStateChecked<AKraterGameState>()->GetServerWorldTimeSeconds() + (IsTold() ? ShownHurried.Get() : Hurried);
}
