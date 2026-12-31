#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "KraterLumps.generated.h"

class UStaticMesh;
class UStaticMeshComponent;

/** Clods of ground on their way from one place to another. Only for the eye: what is carried is counted elsewhere. */
UCLASS()
class UKraterLumps : public USceneComponent
{
	GENERATED_BODY()

public:
	UKraterLumps();

	/** Seconds a clod is on its way. */
	static constexpr float Flight = 0.42f;

	/** Throws one clod between two places in the world, after a delay in seconds and in an arc of this many centimetres. */
	void Throw(const FVector& From, const FVector& To, float Delay = 0, float Arc = 60, int32 Layer = INDEX_NONE);

	virtual void TickComponent(float DeltaSeconds, ELevelTick Type, FActorComponentTickFunction* Function) override;

private:
	struct FLump
	{
		FVector From, To;
		float Time;
		float Size;
		float Arc;
		int32 Layer;
	};
	TArray<FLump> Lumps;

	UPROPERTY()
	TObjectPtr<UStaticMesh> Clod;
	UPROPERTY(Transient)
	TArray<TObjectPtr<class UMaterialInterface>> LayerPaints;
	/** Clods that have been drawn before and can be drawn again. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Drawn;
};
