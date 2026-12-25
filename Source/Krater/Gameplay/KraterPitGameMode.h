#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "KraterPitGameMode.generated.h"

/** Builds the pit in an empty level: ground, sky, furnace, workbench, machine seller and a place to start. Then goes on with the dig that was kept, if there is one. */
UCLASS()
class AKraterPitGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AKraterPitGameMode();
	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;

private:
	UPROPERTY(Transient)
	TObjectPtr<AActor> Start;
};
