#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterBlast.generated.h"

class AKraterDigger;
class UInstancedStaticMeshComponent;
class UKraterDust;
class UKraterSpeaker;
class ULightComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;

/**
 * The wave of air that comes from the burst moon: a wall of dust that rolls over the camp, and breaks one machine after another as it passes them.
 * It also shows what is broken, with smoke, sparks and a red lamp. The host's game breaks; all of them draw, by the clock that they share.
 * Implements docs/superpowers/specs/2026-12-28-star-design.md, "Hava dalgası".
 */
UCLASS()
class AKraterBlast : public AActor
{
	GENERATED_BODY()

public:
	AKraterBlast();
	virtual void Tick(float DeltaSeconds) override;

	/** The way the wave goes over the ground: from the moon to the camp. */
	static FVector GetWay();

private:
	/** Breaks what the front has passed. Only in the host's game. */
	void Break(float Front);
	/** Lets the wall of dust roll. */
	void Roll(float Front);
	/** What the player hears and feels as it passes them. */
	void Pass(AKraterDigger& Own, float Front, float DeltaSeconds);
	/** Lets the lights of the camp fail for a moment. */
	void Flicker();
	void ShowBroken(float DeltaSeconds);

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterDust> Wall;
	/** Of what is broken: the nearest, and all others. One alone has no room for so many. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterDust> Smoke;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterDust> FarSmoke;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterDust> Sparks;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UInstancedStaticMeshComponent> Alarms;
	/** For the broken machines that are nearest. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TArray<TObjectPtr<UPointLightComponent>> Glows;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterSpeaker> Speaker;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> Glass;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> AlarmPaint;

	TArray<TWeakObjectPtr<ULightComponent>> Lights;
	/** Where the front was at the last look, as metres past the player and past the camp's middle. */
	float LastPast = MAX_flt, LastFront = MAX_flt;
	/** Seconds since it passed the player. */
	float Hit = MAX_flt;
	float UntilSmoke = 0, UntilFar = 0, UntilSpark = 0, UntilHaze = 0;
};
