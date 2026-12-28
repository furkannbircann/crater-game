#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterMoon.generated.h"

class AKraterCore;
class AKraterGameState;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class UTexture2D;

/**
 * The moon that all sold ground has gone into, as it stands in the sky over the camp. It is drawn on a flat sheet that faces the crater, so its rim is always round.
 * Implements docs/superpowers/specs/2026-12-27-moon-design.md, "Oyuncu ne yaşar".
 */
UCLASS()
class AKraterMoon : public AActor
{
	GENERATED_BODY()

public:
	AKraterMoon();
	virtual void Tick(float DeltaSeconds) override;

	/** Where its middle is in the world. It comes down once the ring that leads to it comes up: by this share of the way. */
	static FVector GetMiddle(float Sunk = 0);
	/** Where its middle is now. What the burst leaves of it climbs back to where the moon once stood, out from behind the crater's wall. */
	static FVector GetMiddle(const AKraterGameState& Crew);
	/** How wide it is once it has all its ground, in degrees. */
	static float GetFullWidth(const AKraterGameState& Crew, float Sunk);
	/** Whether only a crescent of it is left. */
	bool IsBroken() const { return bBroken; }
	/** How wide it is in the sky now, in degrees. */
	float GetWidth() const { return Width; }
	/** How bright the light in it is, from 0 to 1. It burns from when the seed has come out of the core. */
	float GetHeart() const { return Heart; }
	/** The way to the sun as the moon's face sees it: to the right, up, and towards the crater. */
	static FVector ToFace(const FVector& Way, float Sunk = 0);

protected:
	virtual void BeginPlay() override;

private:
	/** Lays the colours of the bands into the chart, from the bottom to the top. */
	void PaintBands();

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Sheet;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Paint;
	/** The looks of the whole moon and of what the burst leaves of it. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Paints;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> Crescent;
	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> Chart;
	UPROPERTY(Transient)
	TObjectPtr<AKraterCore> Core;
	/** The kilos that the chart shows, and the seconds until it may be painted again. */
	double Painted = -1;
	float Wait = 0;
	float Width = 0;
	/** How far down it was drawn last: below zero, nowhere yet. */
	float Sunk = -1;
	float Heart = 0;
	bool bBroken = false;
	/** The first moon that is seen has its size at once. */
	bool bKnown = false;
};
