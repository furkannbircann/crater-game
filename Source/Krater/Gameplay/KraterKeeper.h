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

	/** Keeps a copy of the dig as it is now, unless there is one already. False when it could not be written. A game that is not kept needs none. */
	bool PutAside();
	/** When the dig in that copy was left, or nothing when there is none. Asks the disk. */
	TOptional<FDateTime> GetAside() const;
	/**
	 * Leaves this dig for the one in the copy, or for a new one, which begins when the level starts again. A dig that has no copy yet becomes it.
	 * One with a copy is put away under the time of day, and the game does not touch it again. False when nothing has changed.
	 */
	bool Leave(bool bForNew);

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
	/** Copies the dig as it is now, and gives what writes that copy into a file. */
	TUniqueFunction<bool()> Take(const FString& To);
	/** The file with the dig as it was before the first cheat. */
	FString GetClean() const;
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
	/** Empty when this game is not kept, or no longer. */
	FString File;
	/** What was opened, until everybody has it. */
	FKraterSave Save;
	/** What the player has to know about that. */
	FString News;
	UE::Tasks::TTask<bool> Writing;
	FTimerHandle Timer;
	FDelegateHandle TearDown;
};
