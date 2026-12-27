#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterCore.generated.h"

class AKraterDigger;
class AKraterGameState;
class AKraterGround;
class UKraterSpeaker;
class UMaterialInterface;
class UPointLightComponent;
class USphereComponent;
class UStaticMesh;
class UStaticMeshComponent;

/**
 * The core of the world: a shell that hangs sealed in its room far down, opens like a locket once the star labyrinth is done, and is carried to its stand in the camp.
 * Every game makes its own and follows what the crew's state says. The host's also makes the room, and lets the core fall and lie where it has to.
 * Implements docs/superpowers/specs/2026-12-27-labyrinth-design.md, "Çekirdek: kurallar".
 */
UCLASS()
class AKraterCore : public AActor
{
	GENERATED_BODY()

public:
	AKraterCore();
	virtual void Tick(float DeltaSeconds) override;

	/** The middle of the shell, in the world. */
	FVector GetMiddle() const;
	/** The middle of the shell once it is on the stand, in the world. */
	static FVector GetSeat();
	/** Whether somebody here can reach the shell where it hangs or lies, or the empty stand. */
	bool IsInReach(const FVector& World) const;
	bool IsStandInReach(const FVector& World) const;
	/** How it is held, from the eye of the player who carries it. */
	static FTransform GetOwnGrip();
	/** How a robot holds it, from what its hands hang on, and where one of the hands is then. */
	static FTransform GetRobotGrip();
	static FTransform GetHandle(int32 Hand);
	/** How far it is open, from 0 to 1. */
	float GetOpen() const { return Open; }

protected:
	virtual void BeginPlay() override;

private:
	AKraterGameState& Crew() const;
	/** Makes the room when somebody comes near, and looks after the core. Only in the host's game. */
	void Watch();
	/** Puts the shell where it belongs, in a hand or in the world. */
	void Follow(float DeltaSeconds);
	/** Opens and shuts it, and turns the seal. */
	void Show(float DeltaSeconds);

	/** All that moves with the shell. Its own place is the shell's middle. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> Shell;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> Hinge;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Bowl;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Lid;
	/** The light over the world inside. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Seed;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Stand;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPointLightComponent> Lamp;
	/** Nobody walks through it while it hangs. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USphereComponent> Block;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterSpeaker> Speaker;
	/** The seal: hoops that turn round it. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Hoops;

	UPROPERTY(Transient)
	TObjectPtr<AKraterGround> Ground;

	float Open = 0;
	/** Seconds that the player of this game has looked at the freed core, and whether it has opened for them. */
	float Seen = 0;
	bool bFreed = false;
	/** What this game showed a moment ago, and how high the shell is drawn over the ground of the field, in metres. */
	int32 Was = INDEX_NONE;
	double Height = 0, Fallen = 0;
};
