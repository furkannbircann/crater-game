#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraActor.h"
#include "KraterWarmUp.generated.h"

class SWidget;
class UMeshComponent;
class UPrimitiveComponent;
struct FStreamableHandle;

/**
 * What goes on behind the loading screen, so that nothing has to be made ready in the middle of the game: it loads all that the game has, draws each thing and each light once in every way
 * the game draws it, looks round the whole camp, and waits until all of that is done and the pictures come evenly. The graphics card's driver readies a thing when it is first drawn, and
 * that is what would stall the game. It is there once, before the start menu.
 */
UCLASS()
class AKraterWarmUp : public ACameraActor
{
	GENERATED_BODY()

public:
	AKraterWarmUp();
	/** Lays the loading screen over the game and begins. Ready is called when the game may come, still under the screen, which melts away once the pictures come evenly again. */
	void Begin(const TSharedPtr<SWidget>& InScreen, TFunction<void()> InReady);
	virtual void Tick(float Seconds) override;

	/** Whether the player still sees the loading screen instead of the game. */
	static bool IsOn(const UObject& Context);
	/** How many different things there are to draw. */
	int32 CountPieces() const { return Pieces.Num(); }

protected:
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	enum EStage { Loads, Draws, LooksAround, Settles, Opens, Melts };

	void Next(EStage To);
	/** Lists what there is to draw: every model and paint of the game, and every part that waits hidden in the world or in a class for its turn. */
	void Gather();
	/** Adds a part that is drawn as this one is, unless there is one already. */
	void Take(const UPrimitiveComponent& Like);
	/** Puts the next thing up before the camera. */
	void Put(int32 Nth);
	/** Lists the places to look from. */
	void FindViews();
	/** Whether nothing is being compiled or readied any more, and the last pictures took about equally long. */
	bool IsSteady() const;
	/** Whether all this has gone on for long enough on a computer where it never gets steady. */
	bool IsLate(double Most) const { return FPlatformTime::Seconds() - StageStart > Most; }

	/** Shown once each and then taken away. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<USceneComponent>> Pieces;
	TSet<uint32> Known;
	TArray<FTransform> Views;
	TArray<FPostProcessSettings> Tints;
	TArray<float> Times;
	TSharedPtr<FStreamableHandle> Load;
	TSharedPtr<SWidget> Screen;
	UPROPERTY(Transient)
	TObjectPtr<class UAudioComponent> BootSound;
	UPROPERTY(Transient)
	TObjectPtr<class USoundWaveProcedural> BootWave;
	TArray<uint8> BootPCM;
	TFunction<void()> Ready;
	EStage Stage = Loads;
	double StageStart = 0;
	bool bWords = true;
	int32 Shown = 0, Pictures = 0;
};
