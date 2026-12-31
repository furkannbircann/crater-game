#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraActor.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "KraterStage.generated.h"

class AKraterDigger;
class AKraterGround;

/**
 * The player's own camp as the start menu shows it: a robot of their design before the furnace, and the camera that looks at it. All else there is the game itself.
 * Implements docs/superpowers/specs/2026-12-27-interface-design.md, "Menü".
 */
UCLASS()
class AKraterStage : public ACameraActor
{
	GENERATED_BODY()

public:
	AKraterStage();
	/** Puts the robot up and the camera before it. */
	void Set(const AKraterGround& Ground, int32 Design);
	AKraterDigger* GetRobot() const { return Robot; }
	class AKraterTrio* GetTrio() const { return Trio; }

protected:
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	UPROPERTY(Transient)
	TObjectPtr<AKraterDigger> Robot;
	/** The robots on the painted picture that the start menu puts before all this. */
	UPROPERTY(Transient)
	TObjectPtr<class AKraterTrio> Trio;
	/** Shows the robot's face at every hour: the sun is behind it for half the day. */
	UPROPERTY()
	TObjectPtr<class USpotLightComponent> Lamp;
};

/** Remembers over the levels that the start menu has had its turn: it comes once, when the game has just been started. */
UCLASS()
class UKraterWelcome : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** Whether the start menu comes now. Not when nobody is there to use it, nor for a player who opens the dig to friends or is on the way to one: and then it does not come later either. */
	bool TakeTurn(bool bNobodyThere);
	void ShowOnReturn() { bReturning = true; TravelPaint.Reset(); }
	// The local player and remote connections survive the map change, unlike pawns.
	TMap<TWeakObjectPtr<UPlayer>, uint8> TravelPaint;
	/** Loads these behind the game's back, and keeps them for as long as it runs. */
	TSharedPtr<struct FStreamableHandle> Keep(const TArray<FSoftObjectPath>& Paths);

private:
	bool bOver = false;
	bool bReturning = false;
	TSharedPtr<struct FStreamableHandle> Kept;
};
