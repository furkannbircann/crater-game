#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterSealWork.h"
#include "KraterSeal.generated.h"

class AKraterGameState;
class AKraterGround;
class UBoxComponent;
class UDecalComponent;
class UKraterSpeaker;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class UProceduralMeshComponent;
class UStaticMeshComponent;

/**
 * Shows the golden seal far down, the shining floor round it and the lines that run up from it, in everybody's game and out of what the crew shares.
 * The host's game also lays it as soon as the core is found, and wakes it. The rules are FKraterSealWork's.
 */
UCLASS()
class AKraterSeal : public AActor
{
	GENERATED_BODY()

public:
	AKraterSeal();
	virtual void Tick(float DeltaSeconds) override;
	/** How many points the golden lines are drawn with now, all together, and how high the highest is, in the field's metres. */
	int32 CountKnots() const;
	double GetTop() const { return Top; }

protected:
	virtual void BeginPlay() override;

private:
	AKraterGameState& Crew() const;
	/** Lays it and wakes it. Only in the host's game. */
	void Watch(double Now);
	/** Draws one line after the other, one in each frame, once it is awake and when the ground beside them has changed. */
	void Lay();
	/** Makes the strip of a line, so many metres wide to each side and so far over the ground. */
	void Draw(int32 Strip, TConstArrayView<FKraterSealKnot> Line, double Half, double Over);
	void Show(double Now);

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Disc;
	/** What one stands on: two squares that make an eight-pointed round. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UBoxComponent> Steps[2];
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UDecalComponent> Floor;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPointLightComponent> Lamp;
	/** Goes up with the light. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPointLightComponent> Runner;
	/** Stay behind it on its way. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UPointLightComponent>> Lamps;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UProceduralMeshComponent>> Strips;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterSpeaker> Speaker;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterSpeaker> Climber;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> GlowBase;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> FloorBase;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> LineBase;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> GlowPaint;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> FloorPaint;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> LinePaint;
	UPROPERTY(Transient)
	TObjectPtr<AKraterGround> Ground;

	/** The lines as they lie. */
	TArray<FKraterSealKnot> Knots[FKraterSealWork::Lines], Land[FKraterSealWork::Lines];
	double Top = 0;
	/** The line that is laid next, those on the land after those in the pit, or none, and when the ground beside them was changed. */
	int32 Next = INDEX_NONE;
	double ChangedAt = -1;
	/** Where the seal lies, looked up again when the ground changes. */
	FVector Place = FVector::ZeroVector;
	bool bMoved = true;
	/** What this game showed a moment ago. */
	int32 Was = INDEX_NONE;
	double WayWas = 0;
	float UntilLook = 0;
};
