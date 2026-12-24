#pragma once

#include "CoreMinimal.h"
#include "Components/WidgetComponent.h"
#include "GameFramework/Actor.h"
#include "KraterTablet.generated.h"

class APlayerController;
class SWidget;
class UCameraComponent;
class UStaticMeshComponent;

/** A picture in the world that the real mouse can click on. */
UCLASS()
class UKraterScreen : public UWidgetComponent
{
	GENERATED_BODY()

public:
	UKraterScreen(const FObjectInitializer& Init) : Super(Init) { bReceiveHardwareInput = true; }
};

/**
 * The tough tablet on its stand that a shop is run from. The player leans in to it, and its screen takes the mouse and the keys.
 * Whoever owns the interface puts the picture on the screen.
 */
UCLASS()
class AKraterTablet : public AActor
{
	GENERATED_BODY()

public:
	AKraterTablet();

	/** The screen's size, for the picture on it. */
	static constexpr int32 Wide = 1600, Tall = 1000;

	/** Puts a picture on the screen. */
	void Show(const TSharedRef<SWidget>& Picture);
	/** Moves this player's eyes up to the screen. */
	void LeanIn(APlayerController* Player);
	/** Moves them back into the player's own head. */
	void LeanOut(APlayerController* Player);
	/** Whether somebody is leaning in to it. */
	bool IsInUse() const { return bInUse; }

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Body;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterScreen> Screen;
	/** Where the eyes go. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UCameraComponent> View;
	bool bInUse = false;
};
