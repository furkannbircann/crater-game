#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "KraterShapes.generated.h"

class FKraterField;
class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;

/** One painted part of a model. Sizes and places are in metres. */
struct FKraterShape
{
	enum EForm { Box, Cylinder };

	EForm Form = Box;
	FVector Size = FVector::OneVector;
	FColor Colour = FColor::White;
	FVector Place = FVector::ZeroVector;
	FRotator Turn = FRotator::ZeroRotator;
	/** Above zero the part shines by itself. */
	float Glow = 0;
};

/** Shows a machine that is still in the hand: see-through, green where it can stand and red where it cannot, with a ring of posts round the ground it would work on, if there is any. */
USTRUCT()
struct FKraterSketch
{
	GENERATED_BODY()

	/** Paints all of an actor, which nothing bumps into from then on, and puts the posts up. The middle and the radius are in metres. With no radius there are no posts. */
	void Show(AActor* Owner, bool bCanStand, const FKraterField& Field, const FVector& Middle, double Radius);

private:
	/** Can stand, cannot. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInterface>> Paints;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Posts;
};

/** Ropes, posts and other plain parts made of the engine's own shapes, and paints for them. */
UCLASS()
class UKraterShapes : public UObject
{
	GENERATED_BODY()

public:
	UKraterShapes();

	static UStaticMesh* GetForm(FKraterShape::EForm Form) { return GetDefault<UKraterShapes>()->Forms[Form]; }

	/** Adds one part to an actor that is already in the world. */
	static UStaticMeshComponent* Add(USceneComponent* Parent, const FKraterShape& Shape);

	/** Plain boxes to walk against in a model's place, so that nobody catches on its small parts. In metres; for an actor's constructor. They move with a part, or stand still. */
	static void AddWalls(AActor* Owner, TConstArrayView<FBox> Walls, USceneComponent* Part = nullptr);

	/** Stands something big on a shop's roof, which says from afar what is sold there, with a lamp that lights it or shines out of it. In centimetres, the lamp's place from the piece's foot; for an actor's constructor. */
	static UStaticMeshComponent* AddShowpiece(AActor* Owner, UStaticMesh* Model, const FVector& Place, const FVector& LampPlace, const FRotator& LampTurn, float Strength, float Reach);

	/** Fills something round that is wider at the top with a mound of ground, up to a share of it. The places are X for its radius and Y for its height, in metres. */
	static void Fill(UStaticMeshComponent* Mound, double Share, const FVector2D& Bottom, const FVector2D& Brim);

	/** A lit material of one colour that can shine by itself, and be seen through. */
	static UMaterialInterface* Paint(UObject* Owner, const FColor& Colour, float Glow, float Roughness, float Opacity = 1);

	/** A piece of a ring round the middle, in metres: from one radius to another, through a turn in radians from X on, and from one height to another. Its sheet is in metres too: along the ring and across it, or up its sides. */
	static UStaticMesh* MakeArc(UObject* Owner, double Inner, double Outer, double Turn, double Low, double High, int32 Steps = 8);

	/** A mesh whose light is painted on: its points in centimetres, where each is on the picture, and three points for each side. */
	static UStaticMesh* MakePainted(UObject* Owner, TConstArrayView<FVector> Places, TConstArrayView<FVector2f> Sheet, TConstArrayView<int32> Corners);

	/** A bunch of pointed crystals, about a metre across. */
	static UStaticMesh* MakeCrystal(UObject* Owner);

private:
	/** Held here so that a packaged game keeps them. */
	UPROPERTY()
	TArray<TObjectPtr<UStaticMesh>> Forms;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> Lit;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> SeeThrough;
};
