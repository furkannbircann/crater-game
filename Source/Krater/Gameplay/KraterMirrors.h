#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterGear.h"
#include "KraterLight.h"
#include "KraterShapes.h"
#include "KraterMirrors.generated.h"

class AKraterGround;
class UKraterBeam;
class UKraterSpeaker;
class UMaterialInstanceDynamic;
class UStaticMesh;
class UStaticMeshComponent;

/**
 * Draws the mirrors that stand and the star's light on its way over them, in everybody's game and out of the crew's list. In the host's game it also gives back
 * the ones whose ground is dug. The one in the hand is shown by another of these. Implements docs/superpowers/specs/2026-12-28-mirrors-design.md, "Aynanın kuralları".
 */
UCLASS()
class AKraterMirrors : public AActor
{
	GENERATED_BODY()

public:
	AKraterMirrors();
	virtual void Tick(float DeltaSeconds) override;

	/** The one that shows what stands in the world. */
	static AKraterMirrors* Of(const UObject& Context);
	/** Shows a mirror that would be put up, instead of those that stand. */
	void Preview(const FKraterLamp& Mirror, bool bCanStand, const FKraterField& Field);
	/** The way of the light as it is shown now. */
	const FKraterLight& GetLight() const { return Light; }

protected:
	virtual void BeginPlay() override;

private:
	/** The parts of one mirror. One that is not needed is hidden, and used again. */
	struct FModel
	{
		UStaticMeshComponent* Foot = nullptr;
		UStaticMeshComponent* Dish = nullptr;
		UMaterialInstanceDynamic* Glass = nullptr;
		UKraterSpeaker* Speaker = nullptr;
		/** How much light is in its glass, from 0 to 1. */
		float Glow = 0;
	};
	void Draw(int32 Number, float DeltaSeconds);
	void ShowBeams(float DeltaSeconds);

	UPROPERTY()
	TObjectPtr<UStaticMesh> FootMesh;
	UPROPERTY()
	TObjectPtr<UStaticMesh> DishMesh;
	/** They belong to this actor, which keeps them. */
	TArray<FModel> Models;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UKraterBeam>> Beams;
	/** Which look each of them has now. */
	TArray<int32> Dressed;
	UPROPERTY(Transient)
	FKraterSketch Sketch;
	UPROPERTY(Transient)
	TObjectPtr<AKraterGround> Ground;
	/** What is drawn now: a friend's hand turns a mirror smoothly here, however seldom word of it comes. */
	UPROPERTY(Transient)
	TArray<FKraterMirror> Shown;
	FKraterLight Light;
	TOptional<FVector> Star;
	/** FKraterGear::Lost when it was looked at last. */
	int32 Lost = 0;
	bool bPreview = false;
	bool bDug = false;
	bool bKnown = false;
	/** Whether the sky is open, and light goes on without an end. */
	bool bSkyOpen = false;
};
