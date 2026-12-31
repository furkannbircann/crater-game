#include "KraterParty.h"
#include "KraterCheats.h"
#include "KraterDigger.h"
#include "KraterKeeper.h"
#include "Krater.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/NetDriver.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameSession.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/OnlineFriendsInterface.h"
#include "Interfaces/OnlinePresenceInterface.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"

void UKraterParty::Initialize(FSubsystemCollectionBase& Others)
{
	Super::Initialize(Others);
	FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &UKraterParty::OnDig);
}

void UKraterParty::Deinitialize()
{
	FCoreUObjectDelegates::PostLoadMapWithWorld.RemoveAll(this);
	Use(NAME_None);
	Super::Deinitialize();
}

IOnlineSessionPtr UKraterParty::GetSessions() const
{
	return Service.IsNone() ? nullptr : Online::GetSessionInterface(GetWorld(), Service);
}

bool UKraterParty::HasService() const
{
	return bPretends || GetSessions().IsValid();
}

void UKraterParty::Use(FName NewService)
{
	if (const IOnlineSessionPtr Old = GetSessions())
	{
		Old->ClearOnCreateSessionCompleteDelegates(this);
		Old->ClearOnJoinSessionCompleteDelegates(this);
		Old->ClearOnSessionUserInviteAcceptedDelegates(this);
	}
	Invited.Reset();
	Waiting.Reset();
	Service = NewService;
	if (const IOnlineSessionPtr Sessions = GetSessions())
	{
		Sessions->AddOnCreateSessionCompleteDelegate_Handle(FOnCreateSessionCompleteDelegate::CreateUObject(this, &UKraterParty::OnOpened));
		Sessions->AddOnJoinSessionCompleteDelegate_Handle(FOnJoinSessionCompleteDelegate::CreateUObject(this, &UKraterParty::OnJoined));
		Sessions->AddOnSessionUserInviteAcceptedDelegate_Handle(FOnSessionUserInviteAcceptedDelegate::CreateUObject(this, &UKraterParty::OnAccepted));
	}
	else
	{
		Service = NAME_None; // or the engine would try to start Steam again whenever somebody asks, and the view asks in every frame
	}
}

void UKraterParty::OnDig(UWorld* World)
{
	if (!World || World->GetGameInstance() != GetGameInstance())
	{
		return;
	}
	if (Service.IsNone() && !GIsEditor)
	{
		Use(STEAM_SUBSYSTEM); // not before there is a dig: an invitation that started the game is handed over right after this
	}
	const IOnlineSessionPtr Sessions = GetSessions();
	if (Sessions && !Next && World->IsNetMode(NM_Standalone) && Sessions->GetNamedSession(NAME_GameSession))
	{
		Sessions->DestroySession(NAME_GameSession); // back from the dig of a friend
	}
}

void UKraterParty::Arrange(TArray<FKraterPal>& All)
{
	All.Sort([](const FKraterPal& One, const FKraterPal& Other)
	{
		return One.bPlays != Other.bPlays ? One.bPlays : One.Name.Compare(Other.Name, ESearchCase::IgnoreCase) < 0;
	});
}

void UKraterParty::Pretend(const TArray<FKraterPal>& MadeUp)
{
	bPretends = true;
	Friends = MadeUp;
	Arrange(*Friends);
}

void UKraterParty::AskFriends()
{
	const IOnlineFriendsPtr Asked = Service.IsNone() || bPretends ? nullptr : Online::GetFriendsInterface(GetWorld(), Service);
	if (!Asked)
	{
		return;
	}
	const FString List = EFriendsLists::ToString(EFriendsLists::Default);
	Asked->ReadFriendsList(0, List, FOnReadFriendsListComplete::CreateWeakLambda(this, [this, List](int32 Player, bool bRead, const FString& Name, const FString& Problem)
	{
		TArray<TSharedRef<FOnlineFriend>> All;
		const IOnlineFriendsPtr From = Online::GetFriendsInterface(GetWorld(), Service);
		if (!bRead || !From || !From->GetFriendsList(Player, List, All))
		{
			UE_LOG(LogKrater, Warning, TEXT("The friends cannot be read: %s"), *Problem);
			return;
		}
		Friends.Emplace();
		for (const TSharedRef<FOnlineFriend>& One : All)
		{
			const FOnlineUserPresence& Now = One->GetPresence();
			if (Now.bIsOnline)
			{
				Friends->Add({ One->GetDisplayName(), One->GetUserId()->ToString(), bool(Now.bIsPlayingThisGame), One->GetUserId() });
			}
		}
		Arrange(*Friends);
	}));
}

bool UKraterParty::IsOpen() const
{
	return GetWorld() && GetWorld()->GetNetDriver() && GetWorld()->GetNetDriver()->IsServer(); // the door itself: the editor's games keep their net mode without one
}

void UKraterParty::Invite(const FKraterPal& Friend)
{
	const IOnlineSessionPtr Sessions = GetSessions();
	if (!Sessions || GetWorld()->IsNetMode(NM_Client))
	{
		return;
	}
	auto* Mode = GetWorld()->GetAuthGameMode();
	if (Mode && Mode->GameSession && Mode->GetNumPlayers() >= Mode->GameSession->MaxPlayers)
	{
		Tell(TEXT("Oyun dolu"), true);
		return;
	}
	Waiting.Add(Friend);
	const FNamedOnlineSession* Dig = Sessions->GetNamedSession(NAME_GameSession);
	if (!Dig)
	{
		Open();
	}
	else if (!IsOpen())
	{
		Waiting.Reset();
		Tell(TEXT("Kazın daha kapanıyor: bir daha dene"), true);
	}
	else if (Dig->SessionState != EOnlineSessionState::Creating) // or they go out when that is done
	{
		SendInvitations();
	}
}

void UKraterParty::Open()
{
	FOnlineSessionSettings How;
	How.NumPublicConnections = GetWorld()->GetAuthGameMode()->GameSession->MaxPlayers;
	How.bUsesPresence = How.bUseLobbiesIfAvailable = How.bAllowInvites = How.bAllowJoinInProgress = true;
	How.bShouldAdvertise = How.bAllowJoinViaPresence = How.bAllowJoinViaPresenceFriendsOnly = false;
	if (!GetGameInstance()->EnableListenServer(true) || !GetSessions()->CreateSession(0, NAME_GameSession, How))
	{
		OnOpened(NAME_GameSession, false);
	}
}

void UKraterParty::OnOpened(FName Name, bool bMade)
{
	if (!bMade || !IsOpen()) // or it was closed while the answer was on its way
	{
		const bool bWanted = !Waiting.IsEmpty();
		Close();
		if (bWanted)
		{
			Tell(TEXT("Kazın açılamadı: Steam bağlantına bak"), true);
		}
		return;
	}
	UE_LOG(LogKrater, Display, TEXT("The dig is open to friends"));
	SendInvitations();
}

void UKraterParty::SendInvitations()
{
	for (const FKraterPal& Friend : Waiting)
	{
		if (bPretends || (Friend.Id && GetSessions()->SendSessionInviteToFriend(0, NAME_GameSession, *Friend.Id)))
		{
			Invited.Add(Friend.Id ? Friend.Id->ToString() : Friend.Account);
			Tell(FString::Printf(TEXT("Davet gitti: %s"), *Friend.Name), false);
		}
		else
		{
			Tell(FString::Printf(TEXT("Davet gönderilemedi: %s"), *Friend.Name), true);
		}
	}
	Waiting.Reset();
}

void UKraterParty::Close()
{
	Waiting.Reset();
	Invited.Reset();
	if (const IOnlineSessionPtr Sessions = GetSessions(); Sessions && Sessions->GetNamedSession(NAME_GameSession))
	{
		Sessions->DestroySession(NAME_GameSession);
	}
	if (IsOpen())
	{
		AKraterKeeper* Keeper = AKraterKeeper::In(*GetWorld());
		for (TActorIterator<AKraterPitController> Friend(GetWorld()); Friend && Keeper; ++Friend)
		{
			Keeper->Remember(**Friend); // the engine takes their bodies away before it says that they leave
		}
		GEngine->ShutdownWorldNetDriver(GetWorld());
	}
	GetGameInstance()->EnableListenServer(false); // or the next dig would begin with an open door
}

void UKraterParty::GoHome()
{
	if (GetWorld()->IsNetMode(NM_Client))
	{
		GetGameInstance()->ReturnToMainMenu(); // which is the own dig
	}
}

void UKraterParty::OnAccepted(const bool bGood, const int32 Player, FUniqueNetIdPtr Id, const FOnlineSessionSearchResult& Found)
{
	if (Next) { return; }
	if (!bGood || !Found.IsValid())
	{
		Tell(TEXT("Davet açılamadı: oyun kapanmış ya da sürümleriniz farklı"), true);
		return;
	}
	if (AKraterDigger* Digger = GetDigger(); Digger && Digger->GetShop() != EKraterShop::None)
	{
		Digger->LeaveShop();
	}
	Invited.Reset();
	Waiting.Reset();
	Next = Found;
	const IOnlineSessionPtr Sessions = GetSessions();
	if (Sessions->GetNamedSession(NAME_GameSession)) // one at a time
	{
		const auto Closed = FOnDestroySessionCompleteDelegate::CreateWeakLambda(this, [this](FName, bool bClosed)
		{
			if (bClosed) { Join(); }
			else
			{
				Next.Reset();
				Tell(TEXT("Mevcut oturum kapatılamadı"), true);
			}
		});
		if (!Sessions->DestroySession(NAME_GameSession, Closed) && Next)
		{
			Next.Reset();
			Tell(TEXT("Mevcut oturum kapatılamadı"), true);
		}
	}
	else
	{
		Join();
	}
}

void UKraterParty::Join()
{
	if (Next)
	{
		if (!GetSessions()->JoinSession(0, NAME_GameSession, FOnlineSessionSearchResult(*Next)) && Next)
		{
			OnJoined(NAME_GameSession, EOnJoinSessionCompleteResult::UnknownError);
		}
	}
}

void UKraterParty::OnJoined(FName Name, EOnJoinSessionCompleteResult::Type Result)
{
	Next.Reset();
	FString Address;
	APlayerController* Player = GetGameInstance()->GetFirstLocalPlayerController();
	if (Player && Result == EOnJoinSessionCompleteResult::Success && GetSessions()->GetResolvedConnectString(NAME_GameSession, Address))
	{
		Player->ClientTravel(Address, TRAVEL_Absolute); // the own dig is saved when its level ends
		return;
	}
	if (GetSessions()->GetNamedSession(NAME_GameSession))
	{
		GetSessions()->DestroySession(NAME_GameSession);
	}
	Tell(Result == EOnJoinSessionCompleteResult::SessionIsFull ? TEXT("Oyun dolu") : TEXT("Oyuna girilemedi"), true);
}

AKraterDigger* UKraterParty::GetDigger() const
{
	const APlayerController* Player = GetGameInstance()->GetFirstLocalPlayerController();
	return Player ? Player->GetPawn<AKraterDigger>() : nullptr;
}

void UKraterParty::Tell(const FString& Line, bool bBad) const
{
	if (AKraterDigger* Digger = GetDigger())
	{
		Digger->Say(Line, bBad, 6);
	}
}

FString UKraterParty::AccountOf(const FString& Address)
{
	bool bAccount = Address.Len() == 17;
	for (const TCHAR Letter : Address)
	{
		bAccount &= FChar::IsDigit(Letter);
	}
	return bAccount ? Address : FString();
}
