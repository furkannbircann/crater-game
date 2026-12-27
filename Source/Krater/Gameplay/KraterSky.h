#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterSky.generated.h"

class UDirectionalLightComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

/** The light over the crater: a warm sun that goes round, the air, haze, thin clouds and a far world with a ring, the stars, and the eye's exposure. There is no moon until the crew has sold one into the sky. */
UCLASS()
class AKraterSky : public AActor
{
	GENERATED_BODY()

public:
	AKraterSky();
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UDirectionalLightComponent> Sun;
	/** What the stars give, so that the way back to camp can be found. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UDirectionalLightComponent> Starlight;
	/** A ball round the whole world with the stars on its inside. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Stars;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> StarPaint;
	/** One between them with the northern lights. It is there only in the nights that have them. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Aurora;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> AuroraPaint;
	/** Another one inside it, with the clouds and the far world. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Clouds;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> CloudPaint;
};
