#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterSwarm.generated.h"

class AKraterFurnace;
class AKraterGround;
class UKraterSpeaker;
class UInstancedStaticMeshComponent;
struct FKraterSwarmWork;

UCLASS()
class AKraterSwarm : public AActor
{
	GENERATED_BODY()
public:
	AKraterSwarm();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY()
	TObjectPtr<AKraterGround> Ground;
	UPROPERTY()
	TObjectPtr<AKraterFurnace> Furnace;
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Parts;
	UPROPERTY()
	TArray<TObjectPtr<UKraterSpeaker>> Voices;

	void Pose(const FKraterSwarmWork& Team, int32 I, double Age);
	int32 Heard = 0;
	double RoundStart = -1;
};
