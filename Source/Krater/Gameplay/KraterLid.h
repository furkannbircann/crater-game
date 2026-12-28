#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterLid.generated.h"

class AKraterGameState;
class UKraterRobot;
class UKraterSpeaker;
class UKraterTool;
class UKraterTuning;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMeshComponent;

/**
 * The sky as the lid of the core that the crater itself lies in. The golden lines run up it from the mountains, it opens on a hinge behind the star, and the world that ours
 * lies in comes into view: with a robot a kilometre tall that digs there, its back to us. Every game shows it by itself, out of when the seal woke.
 * Implements docs/superpowers/specs/2026-12-28-mirrors-design.md, "Oyuncu ne yaşar", 3 and 4.
 */
UCLASS()
class AKraterLid : public AActor
{
	GENERATED_BODY()

public:
	AKraterLid();
	virtual void Tick(float DeltaSeconds) override;

	/** The way on the horizon to its hinge: under the star, which so stays before it. */
	static FVector GetHinge(const UKraterTuning& Tuning);
	/** How many degrees it is open so many seconds after it began to. */
	static double GetAngle(double Seconds, const UKraterTuning& Tuning);
	/** Whether it is seen that way from the crater, and not what is behind it. M_SkyLid and M_Giant have the same sum. */
	static bool Covers(const FVector& Way, const FVector& Hinge, double Angle);
	/** The way from the crater to the head of the giant. */
	static FVector GetHeadWay(const UKraterTuning& Tuning);
	/** Whether the giant is in the sky now. */
	bool IsGiantSeen() const;

protected:
	virtual void BeginPlay() override;

private:
	/** Paints all that the giant is made of anew: no light of the crater reaches it. */
	void PaintGiant();

	/** A ball round the world on which the lid and the other sky are seen. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Dome;
	/** Where the giant stands, far below our horizon. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> Feet;
	/** So far away it would be nowhere, so it is in the player's ears. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterSpeaker> Speaker;
	UPROPERTY(Transient)
	TObjectPtr<UKraterRobot> Giant;
	UPROPERTY(Transient)
	TObjectPtr<UKraterTool> Shovel;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> GiantBase;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> DomePaint;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> GiantPaints;
	/** Seconds since it began to open, and the bites of the giant's shovel, at the last look. */
	double WasOpen = MAX_dbl;
	int32 Bites = INDEX_NONE;
	float UntilShake = 0;
};
