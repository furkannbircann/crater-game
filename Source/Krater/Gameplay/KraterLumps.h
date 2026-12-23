#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "KraterLumps.generated.h"

class UStaticMeshComponent;

/** Clods of ground on their way from one place to another. Only for the eye: what is carried is counted elsewhere. */
UCLASS()
class UKraterLumps : public USceneComponent
{
	GENERATED_BODY()

public:
	UKraterLumps();

	/** Throws one clod in an arc between two places in the world, after a delay in seconds. */
	void Throw(const FVector& From, const FVector& To, float Delay = 0);

	virtual void TickComponent(float DeltaSeconds, ELevelTick Type, FActorComponentTickFunction* Function) override;

private:
	struct FLump
	{
		FVector From, To;
		float Time;
		float Size;
	};
	TArray<FLump> Lumps;

	/** Clods that have been drawn before and can be drawn again. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Drawn;
};
