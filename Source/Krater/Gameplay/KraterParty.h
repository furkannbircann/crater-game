#pragma once

#include "CoreMinimal.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "OnlineSessionSettings.h"
#include "OnlineSubsystemNames.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "KraterParty.generated.h"

/** A friend of the player who is online now, as Steam tells of them. */
struct FKraterPal
{
	FString Name;
	/** The number of their account, which is AKraterPitController::Who when they are in the dig. */
	FString Account;
	/** They play this game now. */
	bool bPlays = false;
	/** What an invitation is sent to. Null for somebody who is made up. */
	FUniqueNetIdPtr Id;

	bool operator==(const FKraterPal& Other) const { return Name == Other.Name && Account == Other.Account && bPlays == Other.bPlays; }
};

/**
 * Brings Steam friends together: opens the running dig to them with the first invitation, closes it again, and goes along when the player accepts one.
 * Whoever plays alone has no door to the network. Without Steam all of this does nothing.
 * Implements docs/superpowers/specs/2026-12-25-coop-design.md, "Steam".
 */
UCLASS()
class UKraterParty : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Others) override;
	virtual void Deinitialize() override;

	/** Takes the service that knows the friends: Steam from the first dig on, another one in tests. */
	void Use(FName NewService);
	/** False when Steam is not running, or the game was started without it. */
	bool HasService() const;

	/** Asks for the friends once more. The answer comes a little later. */
	void AskFriends();
	/** Those who are online, whoever plays this game first. Unset until the first answer. */
	const TOptional<TArray<FKraterPal>>& GetFriends() const { return Friends; }
	/** Shows these in place of real friends, for pictures. Nothing is sent to them. */
	void Pretend(const TArray<FKraterPal>& MadeUp);
	static void Arrange(TArray<FKraterPal>& All);

	/** Invites somebody, and opens the dig for that if it is not open yet. */
	void Invite(const FKraterPal& Friend);
	bool AllowsConnection(const FString& Address) const
	{
		return Service != STEAM_SUBSYSTEM || (IsOpen() && IsInvitedPeer(Address));
	}
	bool IsInvitedPeer(const FString& Address) const
	{
		const FString Account = AccountOf(Address);
		return !Account.IsEmpty() && Invited.Contains(Account);
	}
	bool HasInvited(const FKraterPal& Friend) const { return Invited.Contains(Friend.Account); }
	/** Whether friends can come into the dig that runs here. */
	bool IsOpen() const;
	/** Lets nobody in any more. Friends who are here go back to their own digs. */
	void Close();
	/** From the dig of somebody else back to the own one. */
	void GoHome();

	/** The account at the other end of a line over Steam, which Steam has checked. Empty for any other line. */
	static FString AccountOf(const FString& Address);

private:
	IOnlineSessionPtr GetSessions() const;
	void OnDig(UWorld* World);
	void Open();
	void OnOpened(FName Name, bool bMade);
	void SendInvitations();
	void OnAccepted(const bool bGood, const int32 Player, FUniqueNetIdPtr Id, const FOnlineSessionSearchResult& Found);
	void Join();
	void OnJoined(FName Name, EOnJoinSessionCompleteResult::Type Result);
	class AKraterDigger* GetDigger() const;
	void Tell(const FString& Line, bool bBad) const;

	FName Service;
	TOptional<TArray<FKraterPal>> Friends;
	bool bPretends = false;
	/** Whose invitation goes out as soon as the dig is open. */
	TArray<FKraterPal> Waiting;
	/** The accounts that were invited into this dig. */
	TSet<FString> Invited;
	/** The dig of the friend whose invitation was accepted, until the way there is known. */
	TOptional<FOnlineSessionSearchResult> Next;
};
