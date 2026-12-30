#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterMoonGate.generated.h"

class AKraterDigger;
class AKraterGameState;
class UInstancedStaticMeshComponent;
class UKraterDust;
class UKraterPortal;
class UKraterSpeaker;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class UStaticMesh;
class UStaticMeshComponent;

/** One of the two rings. */
USTRUCT()
struct FKraterMoonRing
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<USceneComponent> Foot;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Stones;
	/** Crumbs of the stones that hang among them and lie under them. */
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Crumbs;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Disc;
	UPROPERTY()
	TObjectPtr<UKraterPortal> Portal;
	UPROPERTY()
	TObjectPtr<UPointLightComponent> Lamp;
	UPROPERTY()
	TObjectPtr<UKraterSpeaker> Speaker;
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> Light;
};

/**
 * The way to the moon: one ring beside the altar and one up there. FKraterMoonGateWork, which the crew shares, says how far it is.
 * Every game makes its own and shows it. The host's also lets it come up at night, and takes along whoever walks through.
 * Implements the way up of docs/superpowers/specs/2026-12-27-ending-design.md, scene 4.
 */
UCLASS()
class AKraterMoonGate : public AActor
{
	GENERATED_BODY()

public:
	AKraterMoonGate();
	virtual void Tick(float DeltaSeconds) override;

	enum EEnd : int32 { InCamp, OnMoon, Ends };

	/** Where a ring stands: X to its side, Y out of its front, Z up. */
	static FTransform GetFoot(int32 End);
	/** Where somebody comes out of a ring: the middle of their body, looking away from it. */
	static FTransform GetWayOut(int32 End, double HalfHeight);
	/** Whether somebody here can let the light into it. */
	bool IsInReach(const FVector& World) const;
	/** Whether a machine from before there was a ring stands in its place. It comes once that is taken down. */
	bool IsBlocked() const;

protected:
	virtual void BeginPlay() override;

private:
	AKraterGameState& Crew() const;
	/** Lets it come up in the first calm night after the seed has lit the moon. Only in the host's game, as the next two. */
	void Wake(float DeltaSeconds);
	/** Gives the moon its ground as soon as the ring comes up. A friend who comes later gets it as it is by then: UKraterWire brings it. */
	void MakeMoon();
	/** Sees that nobody stays on the moon when it breaks. */
	void Empty();
	/** Looks who walks through. */
	void Watch();
	void Pass(AKraterDigger& Digger, int32 From);
	void ShowStones(double Now);
	/** The pale light that falls from the moon, the dust and the trembling while the stones come up. */
	void ShowComing(float DeltaSeconds, double Now);
	/** The light over the ring that shows the way home while the moon breaks. */
	void ShowBeacon(double Now);
	/** The light of the small world on its way, and in the ring. */
	void ShowLight(float DeltaSeconds, double Now);

	UPROPERTY()
	FKraterMoonRing Rings[Ends];
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Beam;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Beacon;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterDust> Dust;
	/** The light that flows out of the small world. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterDust> Stream;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> BeamPaint;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> BeaconPaint;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> StonePaint;
	/** What lies over a stone whose vein is awake, one for each vein and the last for the heart. */
	UPROPERTY()
	TObjectPtr<UMaterialInterface> StoneLight;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> StoneLights;

	/** Where everybody was a moment ago. */
	TMap<TWeakObjectPtr<AKraterDigger>, FVector> Were;
	/** Seconds of night since the moon burns. */
	float Calm = 0;
	/** What this game showed a moment ago: below zero, nothing yet. */
	float LastRise = -1, LastFill = -1, Shown = 0;
	float StreamTime = 0, DustTime = 0;
};
