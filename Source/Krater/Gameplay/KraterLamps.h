#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterGear.h"
#include "KraterShapes.h"
#include "KraterLamps.generated.h"

class AKraterGround;
class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;

/**
 * Draws the lamps that hang, in everybody's game and out of the crew's list. In the host's game it also gives back the ones whose ground is dug.
 * The one in the hand is shown by another of these. Implements docs/superpowers/specs/2026-12-26-gear-design.md, "Kurallar".
 */
UCLASS()
class AKraterLamps : public AActor
{
	GENERATED_BODY()

public:
	AKraterLamps();
	virtual void Tick(float DeltaSeconds) override;

	/** Shows a lamp that would be hung, instead of those that hang. */
	void Preview(const FKraterLamp& Lamp, bool bCanHang, const FKraterField& Field);

protected:
	virtual void BeginPlay() override;

private:
	/** Puts the model that has this number to its lamp in Shown, or hides it when there is none. */
	void Draw(int32 Number);

	UPROPERTY()
	TObjectPtr<UStaticMesh> Mesh;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> Glow;
	/** Each with its light. One that is not needed is hidden, and used again. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Models;
	UPROPERTY(Transient)
	FKraterSketch Sketch;
	UPROPERTY(Transient)
	TObjectPtr<AKraterGround> Ground;
	/** What is drawn now. */
	TArray<FKraterLamp> Shown;
	/** FKraterGear::Fallen when it was looked at last. */
	int32 Fallen = 0;
	bool bPreview = false;
	bool bDug = false;
};
