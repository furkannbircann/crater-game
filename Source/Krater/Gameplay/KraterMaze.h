#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterMazeShape.h"
#include "KraterMaze.generated.h"

class AKraterDigger;
class UInstancedStaticMeshComponent;
class UKraterSpeaker;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UPostProcessComponent;
class UStaticMesh;

/**
 * The star labyrinth itself: rings of glass and light round the shining heart, in a space of its own far beside the pit. Every game builds the same one, and shows it only to
 * a player who is in it. The crew's game state says how far they are, and the host's game watches who walks where.
 * Implements docs/superpowers/specs/2026-12-27-labyrinth-design.md, "Yıldız labirenti: kurallar".
 */
UCLASS()
class AKraterMaze : public AActor
{
	GENERATED_BODY()

public:
	AKraterMaze();
	virtual void Tick(float DeltaSeconds) override;

	const FKraterMaze& GetMaze() const { return Maze; }
	const FKraterMazeShape& GetShape() const { return *Shape; }
	/** The cell that somebody at this place in the world is in, or nothing. */
	TOptional<FKraterMazeShape::FSpot> Find(const FVector& World) const { return Shape->Find(FKraterMazeShape::FromWorld(World)); }
	/** Whether somebody at this place in the world stands under the heart. */
	bool IsAtHeart(const FVector& World) const { return Shape->IsAtHeart(FKraterMazeShape::FromWorld(World)); }
	/** How many of the players have been at the heart, and how many there are. The seal waits for all of them. */
	FIntPoint CountAtHeart() const;
	/** Where somebody stands who comes to the start of a ring, in the world, and the way they look. One more than the last ring is under the heart. */
	FTransform GetStart(int32 Ring) const;
	/** Where the switch of a cell is pressed, in the world. */
	FVector GetSwitch(const FKraterMazeShape::FSpot& Spot) const { return FKraterMazeShape::ToWorld(Shape->GetSwitch(Spot) + FVector(0, 0, 1.1)); }

	/** Shows the way from a cell to the next switch or to the door, in this game alone. False when there is none from here. */
	bool ShowWay(const FKraterMazeShape::FSpot& From);
	/** Seconds until it can be shown again. */
	float GetWait() const { return FMath::Max(0.f, Wait); }

protected:
	virtual void BeginPlay() override;

private:
	/** Instances of one piece, each turned round the middle. */
	UInstancedStaticMeshComponent* AddSet(UStaticMesh* Mesh, UMaterialInterface* Paint, double Height, const TArray<double>& Turns, int32 Numbers = 0);
	void BuildRing(int32 Ring);
	void BuildHeart();
	/** Boxes to walk against along a part of a circle, or across a lane. */
	void Block(UInstancedStaticMeshComponent& Blocks, double Radius, double From, double To, double Low, double High) const;
	UInstancedStaticMeshComponent* AddBlocks();
	/** Lights the cells that were walked on, and takes back whoever has left the rings. Only in the host's game. */
	void Watch();
	/** Follows what the crew has done. */
	void Show(float DeltaSeconds);

	struct FRingLook
	{
		/** How brightly each cell is lit, and its place on the way that is shown, from 1 on. */
		TArray<float> Lit, Way;
		/** How far the turquoise walls, the pink ones and the door are shut, from 0 to 1. */
		float Shut[3] = { 1, 0, 1 };
	};

	FKraterMaze Maze;
	TOptional<FKraterMazeShape> Shape;
	FRingLook Looks[FKraterMaze::Rings];
	/** How much of the way is left to be seen, in seconds, and until it can be shown again. */
	float WayTime = 0, Wait = 0;
	/** What this game showed a moment ago. */
	int32 Done = 0;
	bool bBroken = false;
	uint8 Flipped = 0;
	bool bKnown = false;
	/** How far the heart has come down, from 0 to 1. */
	float Sunk = 0;

	/** The outer and the inner lane of each ring. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Floors;
	/** For each ring: turquoise, pink, door. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Shutters;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> ShutterBlocks;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> FloorPaints;
	/** What the golden line is made of: it has to go on many pieces at once. */
	UPROPERTY()
	TObjectPtr<UMaterialInterface> LinePaint;
	/** The golden line along the way that is shown. */
	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Line;
	/** The crystals of the switches, for each ring. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> SwitchPaints;
	UPROPERTY(Transient)
	TArray<TObjectPtr<USceneComponent>> Hoops;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> Heart;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPointLightComponent> Lamp;
	/** How bright the eye takes it to be: it does not adapt to the light walls in here. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPostProcessComponent> Eye;
	/** The heart's hum, and what is heard from other places. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterSpeaker> Speaker;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterSpeaker> Voice;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> FloorPaint;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> WallPaint;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> SpacePaint;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> PadPaint;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> GlowPaint;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> ColumnPaint;
	UPROPERTY()
	TObjectPtr<UStaticMesh> Ball;
};
