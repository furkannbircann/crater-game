#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineBaseTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "KraterGuest.generated.h"

/**
 * The player of this game as a guest in the games of others: who they are there, and why the last one ended. Levels come and go, this stays.
 * Implements docs/superpowers/specs/2026-12-25-coop-design.md, "Kopma ve geri gelme".
 */
UCLASS()
class UKraterGuest : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Others) override;
	virtual void Deinitialize() override;

	/**
	 * The number by which a host's game knows this player again. It is made up once, says nothing about them, and stays in their own settings.
	 * Only for games that meet by address: over Steam the host takes the account at the other end of the line, whatever a game says.
	 */
	FGuid GetWho();
	/** Remembers why a shared game has ended, for the player to read in their own dig. The first reason stays: the engine tells of others that follow from it. */
	void Leave(const FString& Why);
	/** That reason, once. */
	FString TakeNews();

	/** What a lost connection means to the player. Whether they were in the game already, and what the host's game or the engine said about it. */
	static const TCHAR* Explain(ENetworkFailure::Type Kind, bool bWasIn, const FString& Said);

private:
	void OnFailure(UWorld* World, UNetDriver* Driver, ENetworkFailure::Type Kind, const FString& Said);

	FGuid Who;
	FString News;
};
