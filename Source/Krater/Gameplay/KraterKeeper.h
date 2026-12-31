#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterFuel.h"
#include "KraterStationWork.h"
#include "KraterLoad.h"
#include "KraterSave.h"
#include "Tasks/Task.h"
#include "KraterKeeper.generated.h"

class AKraterDigger;
class AKraterGround;
class AKraterPitController;

/** What a friend had when they were here last. */
USTRUCT()
struct FKraterFriend
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	FKraterLoad Bag;
	UPROPERTY(SaveGame)
	FVector Place = FVector::ZeroVector;
	UPROPERTY(SaveGame)
	FRotator View = FRotator::ZeroRotator;
	UPROPERTY(SaveGame)
	FKraterFuel Fuel;
	UPROPERTY(SaveGame)
	FKraterBattery Battery;
	/** See AKraterDigger::GetMazeRing. */
	UPROPERTY(SaveGame)
	int32 MazeRing = 0;
};

/**
 * Keeps the dig: opens the save when the game starts, and saves every few seconds and when the game ends. Only the game that hosts has one.
 * A new machine marks what is to be kept with SaveGame, and gets a line in Take and one in Resume.
 * It also remembers every friend who was here, for docs/superpowers/specs/2026-12-25-coop-design.md, "Kopma ve geri gelme".
 * Implements design/game-brief.md, Features: "Otomatik kayıt; çekirdekten sonra da oynanır".
 */
UCLASS()
class AKraterKeeper : public AActor
{
	GENERATED_BODY()

public:
	/** The one of the game that this belongs to, or null in a friend's game. */
	static AKraterKeeper* In(const UObject& Context);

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
	/** Leaves in that way and starts the level again. The friends come along. When it cannot, the player is told why, and it says false. */
	bool Restart(bool bForNew);
	bool HasSavedDig() const { return bLoadedDig; }
	bool LaunchLobby(bool bNewDig);

	/** Remembers what a friend carries and where they are, until they come back. Not for the player whose game this is, nor for somebody without a body. */
	void Remember(const AKraterPitController& Friend);
	/** What is remembered of a friend, or null when they were never here. */
	uint8 LastPaint(const FString& Who) const { return ReturningPaint.FindRef(Who); }
	const FKraterFriend* Recall(const FString& Who) const { return Friends.Find(Who); }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	/** Whether nobody sits before this game. */
	static bool PlaysItself();
	/** The first words to the player, and the start menu if it is its turn. */
	void Greet(bool bWelcome);
	/** The file of this game, or nothing when it is not kept. */
	static FString ChooseFile();
	AKraterDigger* GetDigger() const;
	/** Gives everybody what was kept of them, and puts the machines up again. */
	void Resume();
	/** Leaves a copy of the file as it was before the pit grew. */
	void KeepSmall() const;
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
	UPROPERTY(SaveGame)
	double SwarmAge = 0;
	/** Where the player was, and looked. */
	UPROPERTY(SaveGame)
	TOptional<FVector> Place;
	UPROPERTY(SaveGame)
	FRotator View = FRotator::ZeroRotator;
	/** Everybody else who was ever here, by AKraterPitController::Who. */
	UPROPERTY(SaveGame)
	TMap<FString, FKraterFriend> Friends;
	TMap<FString, uint8> ReturningPaint;
	/** Whether the pit is as wide as it is since 2026-12-30. In a dig from before that it was 48 m. */
	UPROPERTY(SaveGame)
	bool bWide = false;

	UPROPERTY(Transient)
	TObjectPtr<AKraterGround> Ground;
	/** Empty when this game is not kept, or no longer. */
	bool bLoadedDig = false;
	bool bTravelling = false;
	FString File;
	/** What was opened, until everybody has it. */
	FKraterSave Save;
	/** What the player has to know about that. */
	FString News;
	UE::Tasks::TTask<bool> Writing;
	FTimerHandle Timer;
	FDelegateHandle TearDown;
};
