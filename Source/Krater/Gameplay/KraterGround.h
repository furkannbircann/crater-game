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

	/** Puts the ground of a save back, before the game begins. False when that ground cannot be used. It is untouched then. */
	bool Restore(const TArray<uint8>& Packed);

	/** Cuts a bite and redraws the chunks it changed. The one way into the ground, for every player and machine. The new surface carries nobody for a frame or two, unless it has to at once. */
	FKraterBiteResult Dig(const FKraterBite& Bite, bool bSolidAtOnce = false);

	/** Breaks up the firm ground in a ball without taking any away, and redraws it. In the field's metres. */
	void Loosen(const FVector& Center, double Radius, int32 MaxLayer);

	/** Finds the ground along a line, in world centimetres. OutHit is in the field's metres. */
	bool Aim(const FVector& From, const FVector& Direction, float ReachMetres, FVector& OutHit) const;

	/** World centimetres to the field's metres. */
	FVector ToField(const FVector& World) const { return (World - GetActorLocation()) / 100; }

	/** Throws clods through the air. */
	UKraterLumps* GetLumps() const { return Lumps; }
	/** Bits and dust that fly out of it. */
	UKraterDust* GetDust() const { return Dust; }
	/** The colour of the ground, and the way straight out of it, at a place in the field's metres. */
	FLinearColor GetColour(const FVector& Place) const;
	FVector GetSlope(const FVector& Place) const;
	/** The colour of a layer. */
	static FLinearColor GetPaint(int32 Layer);
	UStaticMesh* GetCrystalMesh() const { return CrystalMesh; }
	UMaterialInterface* GetCrystalPaint(int32 Kind) const { return CrystalPaints[Kind]; }
	const FKraterField& GetField() const { return Field; }

	/** What the last redraw after a bite cost: chunks, and milliseconds on the game thread. */
	int32 GetLastRedrawChunks() const { return LastRedrawChunks; }
	double GetLastRedrawMs() const { return LastRedrawMs; }

protected:
	virtual void BeginPlay() override;

private:
	void Redraw(bool bSolidAtOnce = false);
	void BuildCrater();
	/** Gives a mesh its surface, with the fine grain of the soil laid over it. */
	void Show(UProceduralMeshComponent* Mesh, const FKraterChunkMesh& Surface) const;
	UProceduralMeshComponent* AddMesh();
	/** Draws the crystals in a space that the digging has come close to. */
	void ShowCrystals(const FBox& Space);

	/** The material the ground's textures go into. It draws cracks where the ground is loose. */
	UPROPERTY()
	TObjectPtr<UMaterialInterface> BaseMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> GroundMaterial;

	/** One for each chunk, empty until the chunk has a surface. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UProceduralMeshComponent>> Meshes;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterLumps> Lumps;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterDust> Dust;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> CrystalMesh;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInterface>> CrystalPaints;
	/** The crystals on show, by their place in the field's list. */
	UPROPERTY(Transient)
	TMap<int32, TObjectPtr<UStaticMeshComponent>> CrystalsShown;

	FKraterField Field;
	bool bReady = false;
	int32 LastRedrawChunks = 0;
	double LastRedrawMs = 0;
};
