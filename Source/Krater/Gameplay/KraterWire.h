#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "KraterBeltWork.h"
#include "KraterField.h"
#include "Tasks/Task.h"
#include "KraterWire.generated.h"

class AKraterGround;
class AKraterMoonGround;

/**
 * The line between the host's game and one friend's, for the ground. When the friend joins it brings all of it, and from then on everything that is done to it.
 * Now and then it also brings a number for the whole ground. A friend's game that has another one asks for all of it again.
 * The ground of the moon comes in the same way, as soon as there is any.
 * What lies on the belts comes with it once.
 * Implements docs/superpowers/specs/2026-12-25-coop-design.md, "Zemin hattı".
 */
UCLASS()
class UKraterWire : public UActorComponent
{
	GENERATED_BODY()

public:
	UKraterWire();
	virtual void TickComponent(float DeltaSeconds, ELevelTick Kind, FActorComponentTickFunction* Function) override;

	/** Whether this player has the ground of the host's game. The host's own game always has. */
	bool IsReady() const;
	/** How much of the ground has come, from 0 to 1. */
	float GetShare() const { return bReady ? 1.f : Total > 0 ? float(Coming.Num()) / Total : 0.f; }

protected:
	virtual void BeginPlay() override;

private:
	/** The friend's game wants all of the ground. */
	UFUNCTION(Server, Reliable)
	void ServerAsk();
	/** The friend's game has it, and is solid enough to walk on. Who is UKraterGuest::GetWho. */
	UFUNCTION(Server, Reliable)
	void ServerReady(FGuid Who);
	/** The next bytes of the packed ground, and how many there are in all. */
	UFUNCTION(Client, Reliable)
	void ClientPiece(int32 InTotal, const TArray<uint8>& Piece);
	/** What was done to the ground next. */
	UFUNCTION(Client, Reliable)
	void ClientChange(const TArray<FKraterChange>& Changes);
	/** The numbers of the host's two grounds after all that has been told. That of the moon is zero until somebody can go there. */
	UFUNCTION(Client, Reliable)
	void ClientCheck(uint64 Hash, uint64 MoonHash);
	/** How far one of the belts has run, and what lies on it. */
	UFUNCTION(Client, Reliable)
	void ClientBelt(int32 Side, double Run, const TArray<FKraterPile>& Piles);

	void Ask();
	/** Does to the friend's ground all that has been told. */
	void Follow();
	/** Sends what waits to be sent, as far as the connection has room for it. */
	void Send(float DeltaSeconds);

	/** None once that dig has ended: the player goes on to the next one with this line, and has it until the new one is there. It is silent then. */
	UPROPERTY(Transient)
	TObjectPtr<AKraterGround> Ground;
	UPROPERTY(Transient)
	TObjectPtr<AKraterMoonGround> Moon;
	bool bReady = false;

	// In the host's game
	UE::Tasks::TTask<TArray<uint8>> Packing;
	TArray<uint8> Packed;
	int32 Sent = 0;
	/** Bytes of the ground that may still be sent now. Below zero when the last piece was more than its share. */
	double Room = 0;
	/** What was done to the ground since it was packed, or since it was last told. */
	TArray<FKraterChange> Queue;
	/** Seconds until the next check. */
	double CheckIn = 0;

	// In the friend's game
	bool bAsked = false;
	/** When it did, by the real clock. */
	double AskedAt = 0;
	TArray<uint8> Coming;
	int32 Total = 0;
	/** What was done since the ground that is on its way was packed. */
	TArray<FKraterChange> Since;
	/** What this game has been told and has not done yet. */
	TArray<FKraterChange> Told;
};
