#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterSave.h"
#include "Tasks/Task.h"
#include "KraterKeeper.generated.h"

class AKraterDigger;
class AKraterGround;

/**
 * Keeps the dig: opens the save when the game starts, and saves every few seconds and when the game ends. Only the game that hosts has one.
 * A new machine marks what is to be kept with SaveGame, and gets a line in Take and one in Resume.
 * Implements design/game-brief.md, Features: "Otomatik kayıt; çekirdekten sonra da oynanır".
 */
UCLASS()
class AKraterKeeper : public AActor
{
	GENERATED_BODY()

public:
	/** Opens the save and puts its ground back, before that is drawn. */
	void Open(AKraterGround& NewGround);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	/** The file of this game, or nothing when it is not kept. */
	static FString ChooseFile();
	AKraterDigger* GetDigger() const;
	/** Gives everybody what was kept of them, and puts the machines up again. */
	void Resume();
	/** Saves in the background. */
	void Keep();
	/** Copies the dig as it is now, and gives what writes that copy to the disk. */
	TUniqueFunction<bool()> Take();
	void OnTearDown(UWorld* World);
	void Tell(const FString& Line) const;

	/** Seconds since the first dawn. */
	UPROPERTY(SaveGame)
	TOptional<double> Day;
	/** Where the player was, and looked. */
	UPROPERTY(SaveGame)
	TOptional<FVector> Place;
	UPROPERTY(SaveGame)
	FRotator View = FRotator::ZeroRotator;

	UPROPERTY(Transient)
	TObjectPtr<AKraterGround> Ground;
	FString File;
	/** What was opened, until everybody has it. */
	FKraterSave Save;
	/** What the player has to know about that. */
	FString News;
	UE::Tasks::TTask<bool> Writing;
	FTimerHandle Timer;
	FDelegateHandle TearDown;
};
