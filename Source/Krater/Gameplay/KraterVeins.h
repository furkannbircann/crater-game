#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "KraterVeins.generated.h"

class AKraterGameState;
class UDecalComponent;
class UKraterSpeaker;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class UProceduralMeshComponent;
class UStaticMeshComponent;

/** How one vein is shown. */
USTRUCT()
struct FKraterVein
{
	GENERATED_BODY()

	/** What is seen of it where the ground is dug away, and what shines through the ground for some seconds. */
	UPROPERTY()
	TObjectPtr<UProceduralMeshComponent> Root;
	UPROPERTY()
	TObjectPtr<UProceduralMeshComponent> Through;
	/** The glowing cracks in the ground over its tip. */
	UPROPERTY()
	TObjectPtr<UDecalComponent> Cracks;
	UPROPERTY()
	TObjectPtr<UPointLightComponent> Lamp;
	UPROPERTY()
	TObjectPtr<UKraterSpeaker> Speaker;
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> RootPaint;
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> ThroughPaint;
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> CrackPaint;
	/** Which rounds of it hang in the open, and are not drawn. */
	TBitArray<> Gone;
	/** Seconds that it still shines through the ground because of a scanner. */
	float Shown = 0;
};

/**
 * The veins of light in the moon's ground, and its heart. FKraterVeinWork, which the crew shares, says how far they are. The host's game also looks whether a tip was dug free.
 * Implements the veins of docs/superpowers/specs/2026-12-27-ending-design.md, scene 4.
 */
UCLASS()
class UKraterVeins : public USceneComponent
{
	GENERATED_BODY()

public:
	UKraterVeins();
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Lets the nearest sleeping vein shine through the ground for a while, in this game alone, or all when none sleeps. Gives what to tell the player. The place is in the world. */
	FString Show(const FVector& World);
	/** Whether somebody here can light the heart. */
	bool IsHeartInReach(const FVector& World) const;

protected:
	virtual void BeginPlay() override;

private:
	AKraterGameState& Crew() const;
	/** Draws the threads of a vein. Wider makes them that many times as thick. Gone says which of its rounds have been dug away. */
	void Lay(UProceduralMeshComponent& Mesh, int32 Vein, double Wider, const TBitArray<>& Gone) const;
	/** Draws again what digging has taken a piece from. */
	void Trim();
	/** Wakes the veins whose tips are free. Only in the host's game. */
	void Watch(double Now);
	/** Sounds, trembling and words, once for each thing that happens. */
	void Tell(double Now);

	UPROPERTY()
	FKraterVein Veins[5];
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Heart;
	UPROPERTY()
	TObjectPtr<UPointLightComponent> HeartLamp;
	UPROPERTY()
	TObjectPtr<UKraterSpeaker> HeartSpeaker;
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> HeartPaint;
	/** The fire that lies over the heart once it burns. */
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> FirePaint;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> RootBase;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> ThroughBase;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> CrackBase;

	/** Seconds until it looks again what was dug away: the ground changes by the player, by friends and by a save. */
	float TrimTime = 0;
	/** What this game knew a moment ago. Nothing before the first look. */
	uint8 LastAwake = 0;
	float LastCrack = -1;
	bool bLastHeart = false, bLastQuake = false;
	/** Seconds that were left to go home a moment ago. */
	float LastLeft = 0;
};
