#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterGift.generated.h"

class AKraterLid;
class UCapsuleComponent;
class UKraterDust;
class UKraterSpeaker;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class UProceduralMeshComponent;
class UStaticMeshComponent;

/**
 * The crystal that the giant gives: in its hand, falling, as tall as a house in the crater floor, and then small on its way to whoever takes it.
 * Every game shows it by itself, out of the giant's state. Implements docs/superpowers/specs/2026-12-28-mirrors-design.md, "Oyuncu ne yaşar", 6.
 */
UCLASS()
class AKraterGift : public AActor
{
	GENERATED_BODY()

public:
	AKraterGift();
	virtual void Tick(float DeltaSeconds) override;
	/** Whether it is anywhere to be seen. */
	bool IsSeen() const;

protected:
	virtual void BeginPlay() override;

private:
	/** Makes its shape: six sides that are not quite alike, a long point and a short one, a metre tall. */
	void Cut();
	/** It has come down before the player's eyes. */
	void Land();

	/** The foot of the crystal, by which it is moved, turned and made small. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> Foot;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UProceduralMeshComponent> Crystal;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPointLightComponent> Lamp;
	/** The earth that it has thrown up. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Mound;
	/** Nobody walks through it. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UCapsuleComponent> Block;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterDust> Trail;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterSpeaker> Speaker;
	/** In the player's ears: it is too big for a place. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterSpeaker> Ears;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> Look;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Paint;
	UPROPERTY(Transient)
	TObjectPtr<AKraterLid> Lid;
	FVector MoundSize = FVector::OneVector;
	/** Where the hand last had it. */
	FVector Left = FVector::ZeroVector;
	double WasFall = MAX_dbl;
	float TrailTime = 0;
	uint8 WasState = MAX_uint8;
};
