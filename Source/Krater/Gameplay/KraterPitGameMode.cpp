#include "KraterPitGameMode.h"
#include "KraterBelt.h"
#include "KraterBench.h"
#include "KraterCheats.h"
#include "KraterDemo.h"
#include "KraterDigger.h"
#include "KraterFurnace.h"
#include "KraterGameState.h"
#include "KraterGround.h"
#include "KraterHUD.h"
#include "KraterKeeper.h"
#include "KraterSky.h"
#include "KraterVendor.h"
#include "Engine/World.h"
#include "GameFramework/PlayerStart.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

AKraterPitGameMode::AKraterPitGameMode()
{
	DefaultPawnClass = AKraterDigger::StaticClass();
	HUDClass = AKraterHUD::StaticClass();
	PlayerControllerClass = AKraterPitController::StaticClass();
	GameStateClass = AKraterGameState::StaticClass();
}

void AKraterPitGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	UWorld* World = GetWorld();
	AKraterGround* Ground = World->SpawnActor<AKraterGround>();
	World->SpawnActor<AKraterSky>();
	World->SpawnActor<AKraterFurnace>(FVector(0, -2740, 0), FRotator::ZeroRotator);
	World->SpawnActor<AKraterBench>(FVector(600, -3060, 0), FRotator::ZeroRotator);
	World->SpawnActor<AKraterVendor>(FVector(1260, -3500, 0), FRotator::ZeroRotator);
	World->SpawnActor<AKraterBelt>();
	// Inside the claim, so the first stroke already digs, looking over it
	Start = World->SpawnActor<APlayerStart>(FVector(0, -2180, 100), FRotator(0, 90, 0));
	World->SpawnActor<AKraterKeeper>()->Open(*Ground);
#if !UE_BUILD_SHIPPING
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterDemo")))
	{
		World->SpawnActor<AKraterDemo>();
	}
#endif
}

AActor* AKraterPitGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	return Start ? Start.Get() : Super::ChoosePlayerStart_Implementation(Player);
}
