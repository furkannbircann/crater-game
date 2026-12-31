#include "KraterGuest.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/NetDriver.h"
#include "Engine/PendingNetGame.h"
#include "Engine/World.h"
#include "Misc/ConfigCacheIni.h"

void UKraterGuest::Initialize(FSubsystemCollectionBase& Others)
{
	Super::Initialize(Others);
	GEngine->OnNetworkFailure().AddUObject(this, &UKraterGuest::OnFailure);
}

void UKraterGuest::Deinitialize()
{
	GEngine->OnNetworkFailure().RemoveAll(this);
	Super::Deinitialize();
}

FGuid UKraterGuest::GetWho()
{
	if (Who.IsValid())
	{
		return Who;
	}
	const TCHAR* Section = TEXT("Krater");
	const TCHAR* Key = TEXT("Player");
	const bool bShared = GetWorld()->IsPlayInEditor(); // several games in one editor have the same settings, and are different players
	FString Kept;
	if (bShared || !GConfig->GetString(Section, Key, Kept, GGameUserSettingsIni) || !FGuid::Parse(Kept, Who) || !Who.IsValid())
	{
		Who = FGuid::NewGuid();
		if (!bShared)
		{
			GConfig->SetString(Section, Key, *Who.ToString(), GGameUserSettingsIni);
			GConfig->Flush(false, GGameUserSettingsIni);
		}
	}
	return Who;
}

void UKraterGuest::Leave(const FString& Why)
{
	News = News.IsEmpty() ? Why : News;
}

FString UKraterGuest::TakeNews()
{
	return MoveTemp(News);
}

const TCHAR* UKraterGuest::Explain(ENetworkFailure::Type Kind, bool bWasIn, const FString& Said)
{
	if (Said == TEXT("InviteRequired")) { return TEXT("Davet geçersiz. Ev sahibinden yeni bir davet iste."); }
	switch (Kind)
	{
	case ENetworkFailure::OutdatedClient:
	case ENetworkFailure::OutdatedServer:
		return TEXT("Oyun sürümleriniz farklı: ikinizde de aynısı olmalı");
	case ENetworkFailure::ConnectionTimeout:
		return bWasIn ? TEXT("Bağlantı koptu: kendi kazındasın") : TEXT("Oyuna ulaşılamadı: açık olduğuna bak");
	case ENetworkFailure::PendingConnectionFailure:
		return Said == TEXT("Server full.") ? TEXT("Oyun dolu") : TEXT("Oyuna girilemedi"); // what AGameSession::ApproveLogin says
	default:
		return bWasIn ? TEXT("Oyunu kuran çıktı: kendi kazındasın") : TEXT("Oyuna girilemedi");
	}
}

void UKraterGuest::OnFailure(UWorld* World, UNetDriver* Driver, ENetworkFailure::Type Kind, const FString& Said)
{
	// The engine tells every game in the process, and the host's own of each friend it loses. Without a world it is about a game that this one has not got into
	const FWorldContext* Context = GetGameInstance()->GetWorldContext();
	const bool bOwn = World ? World->GetGameInstance() == GetGameInstance() : Context && Context->PendingNetGame && Context->PendingNetGame->NetDriver == Driver;
	if (bOwn && Driver && !Driver->IsServer())
	{
		Leave(Explain(Kind, World != nullptr, Said));
	}
}
