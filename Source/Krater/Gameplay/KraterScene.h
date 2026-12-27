#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterScene.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UStaticMesh;

/**
 * What makes the crater a place: flags along the edge of the claim, the yard behind the furnace, rocks and stones on the walls, and an old digger in the sand.
 * It also holds the border that nobody walks or flies over. None of it moves or can be used, and every game builds the same for itself.
 * Implements docs/superpowers/specs/2026-12-27-crater-scenery-design.md, "Çevre" and "Sınırlar".
 */
UCLASS()
class AKraterScene : public AActor
{
	GENERATED_BODY()

public:
	AKraterScene();

	/** Whether a place in the world is on this side of the border. A save from before there was one may have somebody on the crater's wall. */
	static bool IsInside(const FVector& Place);
	/** The rocks beyond the border, or the tall ones among them. In the world's centimetres. */
	static TArray<FTransform> PlaceRocks(bool bSpires);
	/** What the small stones on the mountains are made of: the crater's own rock, basalt, salt and copper ore. */
	static constexpr int32 StoneKinds = 4;
	/** The small stones of one kind, in heaps on the slope beyond the border. Their size is their radius in metres. */
	static TArray<FTransform> PlaceStones(int32 Kind);
	/** The flags round the ground that can be dug, bigger ones at its corners. */
	static TArray<FTransform> PlaceFlags();

private:
	/** Shows a model at all of these places at once. */
	UInstancedStaticMeshComponent* AddAll(const TCHAR* Name, UStaticMesh* Model, UMaterialInterface* Paint, const TArray<FTransform>& Places);
};
