#include "KraterMachine.h"
#include "KraterGameState.h"
#include "KraterGround.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

AKraterMachine::AKraterMachine()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	bAlwaysRelevant = true; // a friend at the bottom of the pit still sees the money its belt brings
	SetNetUpdateFrequency(Tellings);
}

void AKraterMachine::BeginPlay()
{
	Super::BeginPlay();
	Ground = Cast<AKraterGround>(UGameplayStatics::GetActorOfClass(this, AKraterGround::StaticClass()));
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
