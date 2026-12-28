#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterStar.generated.h"

class AKraterGameState;
class UKraterSpeaker;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

/**
 * The star that is born of the burst moon. Its heart and its five veins hang where the moon was, draw together, and come to rest before the open side of the crescent.
 * All of it follows the clock that the players share.
 * Implements docs/superpowers/specs/2026-12-28-star-design.md, "Yıldız".
 */
UCLASS()
class AKraterStar : public AActor
{
	GENERATED_BODY()

public:
	AKraterStar();
	virtual void Tick(float DeltaSeconds) override;

	/** The way from the crater to where it comes to rest, once it is whole. Nothing before that: only then it gives light. */
	static TOptional<FVector> GetWay(const AKraterGameState& Crew);
	/** Its middle in the world, there where it comes to rest. */
	static FVector GetRest(const AKraterGameState& Crew);
	/** Whether it is in the sky now. */
	bool IsSeen() const;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Sheet;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterSpeaker> Speaker;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Paint;
	/** Seconds until it was whole, at the last look. */
	float LastLeft = -MAX_flt;
};
