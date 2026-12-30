#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterRelics.h"
#include "KraterGallery.generated.h"

class AKraterGround;
class UKraterSpeaker;
class UStaticMeshComponent;
struct FKraterChange;

/** Built locally with the other camp buildings. Only the host decides what has been found. */
UCLASS()
class AKraterGallery : public AActor
{
	GENERATED_BODY()

public:
	AKraterGallery();
	static inline const FVector Place = FVector(1950, -3700, -3);
	/** Highlights buried silhouettes for a local scanner pulse, returning how many it reached. */
	int32 Scan(const FVector& From, double Range, UMaterialInterface* Through);
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	void CheckGround(const FKraterChange& Change);

	UPROPERTY()
	TObjectPtr<AKraterGround> Pit;
	UPROPERTY()
	TObjectPtr<UKraterSpeaker> Chime;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Pieces;

	int32 Seen = INDEX_NONE;
	float LitFor[FKraterRelics::Count] = {};
	float Rising[FKraterRelics::Count] = {};
};
