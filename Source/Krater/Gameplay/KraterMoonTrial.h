#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterMoonTrial.generated.h"

class UPostProcessComponent;

/** A bare ball to try the moon's pull on, where the ring leads to. With -KraterBall everybody who comes into the game is put on it. Goes when the real moon is there. */
UCLASS()
class AKraterMoonTrial : public AActor
{
	GENERATED_BODY()

public:
	AKraterMoonTrial();
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPostProcessComponent> Eye;
	UPROPERTY()
	TObjectPtr<UStaticMesh> Ball;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> SpacePaint;
	int32 Came = 0;
};
