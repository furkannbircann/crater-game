#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterVendor.generated.h"

class AKraterTablet;
class UKraterSpeaker;
class UStaticMeshComponent;

/**
 * The machine seller's stand: a cut open container with a clerk behind the counter, and the machine on show behind a grille until its
 * lock is paid for. Implements design/game-brief.md, Features: "Makine satıcısı".
 */
UCLASS()
class AKraterVendor : public AActor
{
	GENERATED_BODY()

public:
	AKraterVendor();
	virtual void Tick(float DeltaSeconds) override;

	/** Whether someone standing here can trade. */
	bool IsInReach(const FVector& Place) const;
	/** What its shop is run from. */
	AKraterTablet* GetTablet() const { return Tablet; }

protected:
	virtual void BeginPlay() override;

private:
	/** Winds the grille up, from 0 for shut to 1 for open. */
	void Wind(float Open);

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Front;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Clerk;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Padlock;
	/** The pieces of the grille, from the lowest up. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TArray<TObjectPtr<UStaticMeshComponent>> Grille;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterSpeaker> Speaker;
	UPROPERTY(Transient)
	TObjectPtr<AKraterTablet> Tablet;
	/** How far the grille is wound up, from 0 to 1. */
	float Opened = 0;
};
