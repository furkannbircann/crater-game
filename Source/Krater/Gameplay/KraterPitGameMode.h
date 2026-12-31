#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "KraterPitGameMode.generated.h"

class AKraterPitController;

/** Builds the pit in an empty level: ground, sky, furnace, workbench, machine seller and the places to start. Then goes on with the dig that was kept, if there is one. */
UCLASS()
class AKraterPitGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AKraterPitGameMode();
	virtual APlayerController* Login(UPlayer* NewPlayer, ENetRole InRemoteRole, const FString& Portal, const FString& Options, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage) override;
	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
	/** Only the player whose game this is may cheat. */
	virtual bool AllowCheats(APlayerController* Player) override;

	/** Gives a friend a body, and what they had if they were here before. Whoever is still here under that name had a line that broke: they go. */
	void Welcome(AKraterPitController& Friend, const FString& Who);

	/** Builds all that stands in the pit from the start. A friend's game builds it too, so none of it has to be sent: docs/superpowers/specs/2026-12-25-coop-design.md. */
	static void BuildCamp(UWorld& World);

private:
	/** The first one is for the player whose game this is, the others for friends in turn. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<AActor>> Starts;
	int32 LastStart = 0;
};
