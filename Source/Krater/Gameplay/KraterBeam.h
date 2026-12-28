#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "KraterBeam.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class UProceduralMeshComponent;
class UStaticMeshComponent;

/** One short bright stroke of a beam: of its lightning, its coils, its rings or its sparks. In world centimetres. */
struct FKraterStroke
{
	FVector A = FVector::ZeroVector;
	FVector B = FVector::ZeroVector;
	double Radius = 0;
};

/** What the beam of one cutter is made of. Lengths are in centimetres. */
struct FKraterBeamLook
{
	/** The rim of all that shines, and the heart of the straight beam. */
	FColor Colour = FColor::White;
	FColor Heart = FColor::White;
	/** Radius of the straight beam, and of the light round it. */
	double Core = 1;
	double Halo = 4;
	/** How many times wider than that the glow is where it ends. */
	double Flare = 2.6;
	/** It is as wide as that only this close to its end, and farther away the wider, so that it is seen all the way to a star. 0 for one that is as wide everywhere. */
	double Near = 0;
	/** Whether it thins out towards its end, where there is nothing that it falls on. */
	bool bFades = false;
	/** Lightning that jumps along it and over the ground. */
	int32 Arcs = 0;
	/** Strands that wind round it. */
	int32 Coils = 0;
	/** How far lightning and coils stand out. */
	double Width = 0;
	/** Rings pulled out of the ground to the lens, with chips of it between them. */
	int32 Rings = 0;
	/** Bits that fly from the ground, or into the hole. */
	int32 Sparks = 0;
	/** Radius of a black hole at its end, with a disc turning round it. */
	double Hole = 0;
	/** Light it throws on the ground, in candelas. Too much, and the layers lose their colours. */
	float Lamp = 0;
	/** How much thicker than on a hand tool its strokes are and how much farther its light on the ground reaches, and how fast its rings go up. */
	double Scale = 1;
	double Pace = 1;

	/** The most strokes one beam is drawn with. */
	static constexpr int32 MostStrokes = 220;

	/** Whether it is only the straight beam. */
	bool IsPlain() const { return Arcs + Coils + Rings + Sparks == 0 && Hole == 0; }

	/** The look of each cutter, from the first to the last. */
	static TConstArrayView<FKraterBeamLook> All();
	/** The heart of the beam that comes from the satellite. */
	static FKraterBeamLook Orbit();

	/** Draws everything but the straight beam as strokes. The same moment always gives the same strokes. */
	void Trace(const FVector& From, const FVector& To, double Time, TArray<FKraterStroke>& Out) const;
};

/** The beam of a cutter, from its lens to the ground. Every cutter has one of its own kind. */
UCLASS()
class UKraterBeam : public USceneComponent
{
	GENERATED_BODY()

public:
	UKraterBeam();
	virtual void BeginPlay() override;

	/** Takes on the look of a cutter, counted from 0. */
	void Dress(int32 Cutter);
	void Dress(const FKraterBeamLook& NewLook);

	/** Draws the beam while the tool cuts, and lets it die down after. Thin makes all of it finer, so that it does not cover the view of who stands in it. */
	void Fire(bool bOn, const FVector& From, const FVector& To, float DeltaSeconds, double Thin = 1);

private:
	UStaticMeshComponent* AddPiece(UStaticMesh* Mesh, UMaterialInterface* Material);
	/** Gives a piece its shape: a metre long, and Spread times as wide where it begins. */
	void Widen(UProceduralMeshComponent& Far) const;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> Rod;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> Ball;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> Point;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> Solid;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> Glow;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Core;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Halo;
	/** What of a fading one thins out. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> CoreTail;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> HaloTail;
	/** What of it is farther away than its look's Near, and grows wider up there. */
	UPROPERTY(Transient)
	TObjectPtr<UProceduralMeshComponent> CoreFar;
	UPROPERTY(Transient)
	TObjectPtr<UProceduralMeshComponent> HaloFar;
	/** How many times as wide as here that is at its far end. */
	double Spread = 0;
	/** The light at its end and at the lens. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Flare;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Muzzle;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Hole;
	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Lines;
	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> Lamp;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> HaloPaint;

	FKraterBeamLook Look;
	TArray<FKraterStroke> Strokes;
	TArray<FTransform> Places;
	FVector End = FVector::ZeroVector;
	/** How strong it is, from 0 to 1. */
	float Power = 0;
	double Time = 0;
};
