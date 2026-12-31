#include "KraterPitGameMode.h"
#include "KraterParty.h"
#include "Engine/NetConnection.h"
#include "KraterBelt.h"
#include "KraterBench.h"
#include "KraterBlast.h"
#include "KraterBurst.h"
#include "KraterQuake.h"
#include "KraterStar.h"
#include "KraterCheats.h"
#include "KraterCore.h"
#include "KraterDemo.h"
#include "KraterDigger.h"
#include "KraterFurnace.h"
#include "KraterGameState.h"
#include "KraterGearShop.h"
#include "KraterGround.h"
#include "KraterHUD.h"
#include "KraterKeeper.h"
#include "KraterLamps.h"
#include "KraterMirrors.h"
#include "KraterSeal.h"
#include "KraterLid.h"
#include "KraterGift.h"
#include "KraterGallery.h"
#include "KraterSwarm.h"
#include "KraterMaze.h"
#include "KraterMoon.h"
#include "KraterMoonGate.h"
#include "KraterMoonGround.h"
#include "KraterScene.h"
#include "KraterSky.h"
#include "KraterStation.h"
#include "KraterVendor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameSession.h"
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
	bUseSeamlessTravel = true; // the friends keep their lines: Steam lets nobody back in while a level changes, and does not open the same door twice
}

APlayerController* AKraterPitGameMode::Login(UPlayer* NewPlayer, ENetRole InRemoteRole, const FString& Portal, const FString& Options, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage)
{
	// Only the transport identifies the peer. Login options are supplied by the client.
	if (UNetConnection* Line = Cast<UNetConnection>(NewPlayer))
	{
		if (!GetGameInstance()->GetSubsystem<UKraterParty>()->AllowsConnection(Line->LowLevelGetRemoteAddress(false)))
		{
			ErrorMessage = TEXT("InviteRequired");
			return nullptr;
		}
	}
	APlayerController* Player = Super::Login(NewPlayer, InRemoteRole, Portal, Options, UniqueId, ErrorMessage);
	if (Player && Cast<UNetConnection>(NewPlayer) && !GetGameState<AKraterGameState>()->bInLobby)
	{
		CastChecked<AKraterPitController>(Player)->bJoiningDig = GetGameInstance()->GetSubsystem<UKraterParty>()->HasService();
	}
	return Player;
}

void AKraterPitGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	BuildCamp(*GetWorld());
	// Inside the claim, so the first stroke already digs, looking over it. Friends come when that place may be gone: they start where nobody can dig
	for (const FVector& Place : { FVector(0, -2580, 100), FVector(-150, -2790, 110), FVector(150, -2790, 110), FVector(300, -2790, 110) })
	{
		Starts.Add(GetWorld()->SpawnActor<APlayerStart>(Place, FRotator(0, 90, 0)));
	}
}

void AKraterPitGameMode::BuildCamp(UWorld& World)
{
	AKraterGround* Ground = World.SpawnActor<AKraterGround>();
	World.SpawnActor<AKraterSky>();
	World.SpawnActor<AKraterScene>();
	World.SpawnActor<AKraterMoon>();
	World.SpawnActor<AKraterQuake>();
	World.SpawnActor<AKraterBurst>();
	World.SpawnActor<AKraterBlast>();
	World.SpawnActor<AKraterStar>();
	World.SpawnActor<AKraterFurnace>(FVector(0, -3140, 0), FRotator::ZeroRotator);
	World.SpawnActor<AKraterBench>(FVector(600, -3460, 0), FRotator::ZeroRotator);
	World.SpawnActor<AKraterVendor>(FVector(1260, -3900, 0), FRotator::ZeroRotator);
	World.SpawnActor<AKraterGearShop>(FVector(-640, -3460, 0), FRotator::ZeroRotator);
	World.SpawnActor<AKraterPump>(FVector(-310, -2950, 0), FRotator(0, -20, 0));
	World.SpawnActor<AKraterCharger>(FVector(310, -2950, 0), FRotator(0, 20, 0));
	World.SpawnActor<AKraterBelt>();
	World.SpawnActor<AKraterLamps>();
	World.SpawnActor<AKraterMirrors>();
	World.SpawnActor<AKraterSeal>();
	World.SpawnActor<AKraterLid>();
	World.SpawnActor<AKraterGift>();
	World.SpawnActor<AKraterSwarm>();
	World.SpawnActor<AKraterGallery>(AKraterGallery::Place, FRotator::ZeroRotator);
	World.SpawnActor<AKraterMaze>();
	World.SpawnActor<AKraterCore>();
	World.SpawnActor<AKraterMoonGate>();
	World.SpawnActor<AKraterMoonGround>();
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

void AKraterPitGameMode::Welcome(AKraterPitController& Friend, const FString& Who)
{
	AKraterKeeper& Keeper = *AKraterKeeper::In(*this);
	for (TActorIterator<AKraterPitController> It(GetWorld()); It; ++It)
	{
		if (!Who.IsEmpty() && *It != &Friend && It->Who == Who)
		{
			Keeper.Remember(**It);
			GameSession->KickPlayer(*It, FText::GetEmpty());
		}
	}
	Friend.Who = Who;
	RestartPlayer(&Friend);
	AKraterDigger* Digger = Friend.GetPawn<AKraterDigger>();
	if (Digger && Friend.bJoiningDig)
	{
		Friend.bJoiningDig = false;
		Digger->LobbyPaint = Keeper.LastPaint(Who);
		Digger->SetDesign(Digger->LobbyPaint);
		Digger->bChoosingForDig = true;
		Digger->ForceNetUpdate();
	}
	const FKraterFriend* Had = Keeper.Recall(Who);
	if (!Digger || !Had)
	{
		return;
	}
	Digger->SetBag(Had->Bag);
	Digger->SetFuel(Had->Fuel);
	Digger->SetBattery(Had->Battery);
	Digger->ReachRing(Had->MazeRing);
	if (AKraterScene::IsInside(Had->Place) && Digger->TeleportTo(Had->Place, FRotator(0, Had->View.Yaw, 0))) // or they stay at the start: something stands there now
	{
		Friend.SetControlRotation(Had->View);
		Friend.ClientSetRotation(Had->View);
	}
}

bool AKraterPitGameMode::AllowCheats(APlayerController* Player)
{
	return Player && Player->IsLocalController();
}
