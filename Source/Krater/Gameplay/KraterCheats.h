#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CheatManager.h"
#include "GameFramework/PlayerController.h"
#include "KraterCheats.generated.h"

class AKraterDigger;
class AKraterKeeper;
class UKraterWire;

/** Listens for the word that opens the cheat screen among all the keys that are pressed. */
struct FKraterWord
{
	/** Hears the next key, by the letter that the keyboard has on it. True when it ends the word. */
	bool Hear(uint32 Letter);

private:
	int32 Heard = 0;
};

/**
 * What the buttons of the cheat screen do, for trying the game out. The engine makes one only for a player who may cheat, and none in a shipping build.
 * Implements design/game-brief.md, Features: "Hile ekranı".
 */
UCLASS()
class UKraterCheats : public UCheatManager
{
	GENERATED_BODY()

public:
	/** Does one of EKraterCheat. The first one in a dig puts a copy of that dig aside. False when nothing was done, and the player has been told why. */
	bool Use(int32 Cheat);

	/** When the dig that GoBack brings back was left, or nothing when there is none. Asks the disk. */
	TOptional<FDateTime> GetAside() const;

private:
	AKraterDigger* GetDigger() const;
	AKraterKeeper* GetKeeper() const;
	/** Puts the player into a small hollow in the ground of a layer, or in front of the furnace for the topmost one. */
	void Jump(int32 Layer) const;
	/** Hangs the core in its room, freed, wherever it was before, and puts the player before it. */
	void ShowCore() const;
	/** Adds a lot of every layer to the moon, and puts the player before the stand with the core in the hands. */
	void GrowMoon() const;
	/** Adds a lot of every layer to the moon. */
	void FeedMoon() const;
	/** Lets the moon burst, and puts the player to where it is seen. */
	void BurstMoon() const;
	/** Leads the star's light down to the seal, and takes the player there. */
	void WakeSeal() const;
	/** Lets the sky open a few seconds from now, and puts the player where it is seen best. */
	void OpenSky() const;
	/** Lets the giant see the player at once, under an open sky. */
	void CallGiant() const;
	/** Has the giant's crystal in the crew's belt, and the player before the small world. */
	void BringCrystal() const;
	/** Has the ring stand open, as in a save where all of it was long ago. */
	void LightRing() const;
	/** Opens the ring with whatever was sold so far, and puts the player onto the moon. */
	void OpenRing() const;
	/** Lets every machine work on, as often as it takes to make them that much faster. */
	void Rush(UWorld* World, ELevelTick Kind, float DeltaSeconds) const;

	FDelegateHandle Rushing;
};

/** A player of the pit, with the cheats and the line to the host's game. */
UCLASS()
class AKraterPitController : public APlayerController
{
	GENERATED_BODY()

public:
	AKraterPitController();
	virtual bool InputKey(const FInputKeyEventArgs& Params) override;
	/** A friend waits for the ground before there is a body to stand on it. */
	virtual bool CanRestartPlayer() override;
	virtual void OnPossess(APawn* InPawn) override;
	/** A friend goes, or their line broke: the keeper remembers what they had. */
	virtual void PawnLeavingGame() override;
	/** Carries the look along round the moon, where up is another way at every place. */
	virtual void UpdateRotation(float DeltaSeconds) override;
	const UKraterWire& GetWire() const { return *Wire; }

	/** Who a friend is, in the host's game: it knows them again by this. Empty for the player whose game it is. */
	FString Who;
	// Only a fresh invitation connection needs the picker, never seamless travel.
	bool bJoiningDig = false;

private:
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterWire> Wire;
	/** Which way was up a moment ago on the moon. */
	TOptional<FVector> WasUp;
};
