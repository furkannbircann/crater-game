#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "KraterShapes.generated.h"

class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;

/** Dug ground, wherever it lies in a heap. */
inline const FColor KraterSoil(0xc4, 0x62, 0x2f);

/** One painted part of a model. Sizes and places are in metres. */
struct FKraterShape
{
	enum EForm { Box, Cylinder, Cone };

	EForm Form = Box;
	FVector Size = FVector::OneVector;
	FColor Colour = FColor::White;
	FVector Place = FVector::ZeroVector;
	FRotator Turn = FRotator::ZeroRotator;
	/** Above zero the part shines by itself. */
	float Glow = 0;
};

/** Builds models from the engine's own shapes, until the game has its own. */
UCLASS()
class UKraterShapes : public UObject
{
	GENERATED_BODY()

public:
	UKraterShapes();

	static UStaticMesh* GetForm(FKraterShape::EForm Form) { return GetDefault<UKraterShapes>()->Forms[Form]; }

	/** Adds one part to an actor that is already in the world. */
	static UStaticMeshComponent* Add(USceneComponent* Parent, const FKraterShape& Shape);

	/** Plain boxes to walk against in a model's place, so that nobody catches on its small parts. In metres; for an actor's constructor. */
	static void AddWalls(AActor* Owner, TConstArrayView<FBox> Walls);

	/** A lit material of one colour that can shine by itself. */
	static UMaterialInterface* Paint(UObject* Owner, const FColor& Colour, float Glow, float Roughness);

	/** A bunch of pointed crystals, about a metre across. */
	static UStaticMesh* MakeCrystal(UObject* Owner);

private:
	/** Held here so that a packaged game keeps them. */
	UPROPERTY()
	TArray<TObjectPtr<UStaticMesh>> Forms;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> Lit;
};
