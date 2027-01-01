#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterField.h"
#include "KraterGround.generated.h"

class UMaterialInterface;
class UKraterDust;
class UKraterLumps;
class UProceduralMeshComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UTexture2D;

/**
 * The diggable ground in the world: one mesh for each chunk of the field, and the crater around it.
 * Only the chunks a bite changed are drawn again.
 */
UCLASS()
class AKraterGround : public AActor
{
	GENERATED_BODY()

public:
	AKraterGround();

	/** The ground of the pit, and not that of the moon. */
	static AKraterGround* InCamp(const UObject& Context);

	/** Puts back the ground of a save, or that of the host's game with what was done to it since it was packed: what was done to the other ground is left out, here and in Follow. False when that ground cannot be used. It is untouched then. */
	bool Restore(const TArray<uint8>& Packed, TConstArrayView<FKraterChange> Since = {});
	/** Does what was done in the host's game, and lets the dust of that fly. */
	void Follow(TConstArrayView<FKraterChange> Changes);
	/** Told of everything that Dig and Loosen do to the ground. */
	TMulticastDelegate<void(const FKraterChange&)> OnChanged;

	/** Cuts a bite and redraws the chunks it changed. The one way into the ground, for every player and machine. The new surface carries nobody for a frame or two, unless it has to at once. */
	FKraterBiteResult Dig(const FKraterBite& Bite, bool bSolidAtOnce = false);

	/** Breaks up the firm ground in a ball without taking any away, and redraws it. */
	void Loosen(const FKraterBite& Where);

	/** Finds the ground along a line, in world centimetres. OutHit is in the field's metres. */
	bool Aim(const FVector& From, const FVector& Direction, float ReachMetres, FVector& OutHit) const;

	/** World centimetres to the field's metres. */
	FVector ToField(const FVector& World) const { return (World - GetActorLocation()) / 100; }

	/** Throws clods through the air. */
	UKraterLumps* GetLumps() const { return Lumps; }
	/** Bits and dust that fly out of it. */
	UKraterDust* GetDust() const { return Dust; }
	/** Sample the layer in field metres and eject fragments at a world position in cm. */
	void Scatter(const FVector& World, const FVector& Away, const FVector& Place, float Amount);
	FVector GetSlope(const FVector& Place) const { return Field.Slope(Place); }
	/** How what flies up at such a place is pulled down again, in centimetres and seconds. */
	FVector GetPull(const FVector& Place) const;
	/** The colour of a layer. */
	static FLinearColor GetPaint(int32 Layer);
	/** The colour of the ground with its bands, at a height in metres from the crater floor. */
	static FLinearColor GetStrata(double Height);
	/** The same for one layer, wherever that lies. Calm says how weak its bands are, up to 1. */
	static FLinearColor GetStrata(int32 Layer, double Height, double Calm);
	/** What the ground is made of. */
	UMaterialInterface* GetMaterial() const { return GroundMaterial; }
	/** How often this ground has been put back from a save or from the host's game. */
	int32 GetRestored() const { return Restored; }
	UStaticMesh* GetCrystalMesh() const { return CrystalMesh; }
	UMaterialInterface* GetCrystalPaint(int32 Kind) const { return CrystalPaints[Kind]; }
	static FLinearColor GetCrystalColour(int32 Kind);
	/** How one of the field's crystals sits in the ground, in centimetres from the ground's middle. */
	FTransform GetCrystalPose(int32 Crystal) const;
	const FKraterField& GetField() const { return Field; }

	/** What the last redraw after a bite cost: chunks, and milliseconds on the game thread. */
	int32 GetLastRedrawChunks() const { return LastRedrawChunks; }
	double GetLastRedrawMs() const { return LastRedrawMs; }

protected:
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	/** Draws the ground as it is now, as if it had never been drawn. Slowly, when nobody is near it yet: then Redraw has to be called until nothing is left. */
	void Renew(bool bSlowly = false);
	/** Draws the chunks that have changed, or so many of them. */
	void Redraw(bool bSolidAtOnce = false, int32 Most = MAX_int32);

	FKraterField Field;
	/** Whether it is the moon's, which is only made later. */
	bool bOnMoon = false;

private:
	/** The colours of all its layers, for the material. */
	UTexture2D* PaintLayers() const;
	void BuildCrater(UMaterialInterface* Paint);
	/** Gives a mesh its surface, with the fine grain of the soil laid over it from its middle, in metres. That has to stay the same however the surface changes, or the grain would jump. */
	void Show(UProceduralMeshComponent* Mesh, const FKraterChunkMesh& Surface, const FVector& Middle) const;
	UProceduralMeshComponent* AddMesh();
	/** Draws the crystals in a space that the digging has come close to. */
	void ShowCrystals(const FBox& Space);
	/** Takes away the crystals that a bite has dug, and draws those that it has come close to. */
	void ShowCrystals(const FKraterBiteResult& Result);

	/** The material the ground's textures go into. It draws cracks where the ground is loose. */
	UPROPERTY()
	TObjectPtr<UMaterialInterface> BaseMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> GroundMaterial;
	/** The same for the ground that is never dug: its mountains are of more than one rock. */
	UPROPERTY()
	TObjectPtr<UMaterialInterface> MountainMaterial;

	/** One for each chunk, empty until the chunk has a surface. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UProceduralMeshComponent>> Meshes;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterLumps> Lumps;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterDust> Dust;
	UPROPERTY(Transient)
	TObjectPtr<UKraterDust> Sparks;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> CrystalMesh;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInterface>> CrystalPaints;
	/** The crystals on show, by their place in the field's list. */
	UPROPERTY(Transient)
	TMap<int32, TObjectPtr<UStaticMeshComponent>> CrystalsShown;

	bool bReady = false;
	int32 Restored = 0;
	int32 LastRedrawChunks = 0;
	double LastRedrawMs = 0;
};
