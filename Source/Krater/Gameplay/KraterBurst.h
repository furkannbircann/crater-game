#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterShards.h"
#include "KraterBurst.generated.h"

class UDirectionalLightComponent;
class UInstancedStaticMeshComponent;
class UKraterSpeaker;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

/**
 * How the moon bursts in the sky: a moment of stillness that draws the light in, one white flash, a ring of light, and pieces that fly off into space.
 * All of it follows the clock that the players share. What is left of the moon is drawn by AKraterMoon.
 * Implements docs/superpowers/specs/2026-12-28-star-design.md, "Patlama".
 */
UCLASS()
class AKraterBurst : public AActor
{
	GENERATED_BODY()

public:
	AKraterBurst();
	virtual void Tick(float DeltaSeconds) override;

	/** How many pieces are in the sky now. */
	int32 GetPieces() const;

protected:
	virtual void BeginPlay() override;

private:
	/** Gives each piece the ground it was cut from. */
	void PaintPieces();
	/** What the player hears, reads and feels of it. Seconds count from when the light is drawn in. */
	void Tell(float Seconds, float DeltaSeconds);

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Wave;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UInstancedStaticMeshComponent> Pieces;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UDirectionalLightComponent> Flash;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterSpeaker> Speaker;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> WavePaint;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> PiecePaint;

	TArray<FKraterShard> Shards;
	TArray<FTransform> Places;
	/** Half of how wide the model of a piece is, in centimetres. */
	double Half = 50;
	/** Seconds at the last look. */
	float Last = MAX_flt;
	bool bPainted = false;
};
