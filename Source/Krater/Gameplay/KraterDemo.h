#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterDemo.generated.h"

class AKraterDigger;

/**
 * Plays a short dig by itself, takes pictures, writes what it measured to the log, then quits.
 * Development builds only: start the game with -KraterDemo -KraterShots=<folder>.
 * -KraterLast=<step> stops it early. -KraterHoist, -KraterBelt, -KraterShaker, -KraterBore and -KraterMole play with that machine instead, and -KraterTools digs with every tool.
 * -KraterTaps opens and closes the workbench with short and long presses of E, and says which went wrong.
 * -KraterSound also writes what was heard in each step, as raw 32-bit floats, and tries the volume keys, which changes the volume that is kept.
 */
UCLASS()
class AKraterDemo : public AActor
{
	GENERATED_BODY()

public:
	AKraterDemo();
	virtual void Tick(float DeltaSeconds) override;

private:
	/** Holds a key down or lets it go, the way the keyboard does. */
	void Hold(const FKey& Key, bool bDown);
	/** Presses keys on whatever screen has the focus, one every quarter of a second. */
	void Press(const TArray<FKey>& Keys, float From);
	/** Clicks with the mouse as the Nth thing pressed in this step, at this share of the view across and down. */
	void Click(float X, float Y, float From, int32 Nth);
	void MoveMouse(float X, float Y) const;
	void Look(float Yaw, float Pitch) const;
	void Walk(const FVector& To) const;
	/** Takes the step's picture once its time has come. */
	void ShootAt(float Seconds, const TCHAR* Name);
	/** Writes the step's measurements and goes to the next one. */
	void Next(const TCHAR* Measured);
	/** Writes what was heard in the step that ends, and listens on. */
	void Record(const FString& Name) const;
	void PlayHoist();
	void PlayBelt();
	void PlayShaker();
	void PlayBore();
	void PlayMole();
	void PlayTools();
	void PlayTaps();
	void PlayWork();
	/** Takes a picture of every frame from a moment on. Only with -UseFixedTimeStep do they show even steps. */
	void Film(float From, int32 Count, const TCHAR* Name);
	void DigBigPit() const;
	void Put(const FVector& Place) const;

	UPROPERTY(Transient)
	TObjectPtr<AKraterDigger> Digger;

	FVector Shaft = FVector::ZeroVector;
	FVector StepStart = FVector::ZeroVector;
	int32 Step = 0;
	int32 Pressed = 0;
	float StepTime = 0;
	float ShotTime = -1;
	/** The hopper's kilos a moment ago, and when the bucket was tipped into it. */
	double HopperWas = 0;
	float Poured = 0;
	int32 Frames = 0;
	float FrameSeconds = 0;
	float WorstFrame = 0;
	/** When in the step that was. */
	float WorstAt = 0;
	/** The real clock at the last frame: the game's own never shows a frame longer than 0.4 s. */
	double LastClock = 0;
	double WorstRedraw = 0;
	int32 MostChunks = 0;
};
