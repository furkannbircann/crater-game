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
#include "GameFramework/PlayerController.h"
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
	BuildCamp(*GetWorld());
	// Inside the claim, so the first stroke already digs, looking over it. Friends come when that place may be gone: they start where nobody can dig
	for (const FVector& Place : { FVector(0, -2180, 100), FVector(-150, -2390, 110), FVector(150, -2390, 110), FVector(300, -2390, 110) })
	{
		Starts.Add(GetWorld()->SpawnActor<APlayerStart>(Place, FRotator(0, 90, 0)));
	}
}

void AKraterPitGameMode::BuildCamp(UWorld& World)
{
	AKraterGround* Ground = World.SpawnActor<AKraterGround>();
	World.SpawnActor<AKraterSky>();
	World.SpawnActor<AKraterFurnace>(FVector(0, -2740, 0), FRotator::ZeroRotator);
	World.SpawnActor<AKraterBench>(FVector(600, -3060, 0), FRotator::ZeroRotator);
	World.SpawnActor<AKraterVendor>(FVector(1260, -3500, 0), FRotator::ZeroRotator);
	World.SpawnActor<AKraterBelt>();
	if (World.GetNetMode() != NM_Client) // the dig belongs to the host
	{
		World.SpawnActor<AKraterKeeper>()->Open(*Ground);
	}
#if !UE_BUILD_SHIPPING
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterDemo")))
	{
		World.SpawnActor<AKraterDemo>();
	}
#endif
}

AActor* AKraterPitGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	const APlayerController* Own = Cast<APlayerController>(Player);
	if (Own && Own->IsLocalController())
	{
		return Starts[0];
	}
	LastStart = LastStart % (Starts.Num() - 1) + 1;
	return Starts[LastStart];
}

bool AKraterPitGameMode::AllowCheats(APlayerController* Player)
{
	return Player && Player->IsLocalController();
}
