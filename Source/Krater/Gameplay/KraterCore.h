#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterTinyWork.h"
#include "KraterCore.generated.h"

class AKraterDigger;
class AKraterGameState;
class AKraterGround;
class UKraterDust;
class UKraterSpeaker;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class UKraterRobot;
class UKraterTool;
class UProceduralMeshComponent;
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
	/** Whether somebody here has an arm long enough to reach over the small world once it is on its stand, past its lid. Slack: centimetres more than that. */
	bool IsSmallWorldInReach(const FVector& World, double Slack = 0) const;
	/** Where the giant's crystal comes to stand in the small world, in the world's centimetres: where the big one came down in the real one, as far as the bowl reaches. */
	FVector GetSmallLanding() const;
	/** Where the hand that lets it fall has it between its fingers. */
	FVector GetSmallHand() const { return GetSmallLanding() + FVector(0, 0, 34); }
	/** How it is held, from the eye of the player who carries it. */
	static FTransform GetOwnGrip();
	/** How a robot holds it, from what its hands hang on, and where one of the hands is then. */
	static FTransform GetRobotGrip();
	static FTransform GetHandle(int32 Hand);
	/** How far it is open, from 0 to 1. */
	float GetOpen() const { return Open; }
	/** How far the seed of light has flown from the stand into the moon, from 0 to 1. Implements docs/superpowers/specs/2026-12-27-moon-design.md, "Tohum ve ayın kalbi". */
	float GetFlight() const;
	/** The small world in it, and the robots that dig there now: as many as there are players. */
	const FKraterTinyPit& GetTiny() const { return Tiny; }
	int32 CountTinyRobots() const { return Diggers.Num(); }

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
	/** Lets the seed fly into the moon once the core has stood open for a while. */
	void Send(float DeltaSeconds);
	/** Reads the pit for the small world when it is time to: at first, when the seal breaks and every morning. */
	void Copy();
	void AddRobot(int32 Design);
	/** Lets the small robots dig, while anybody can see them. */
	void Play(float DeltaSeconds);
	/** Lets the small furnace burn once the crystal is there. */
	void Burn(float DeltaSeconds);
	/** Tells the player of this game something, if they are near enough to see it. */
	void Tell(const TCHAR* Line) const;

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
	/** What the seed leaves behind it on its way to the moon. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterDust> Wake;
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

	/** The small world, its furnace, and its robots with their shovels. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UProceduralMeshComponent> Land;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Furnace;
	/** Its fire, the light of that, and its smoke. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TArray<TObjectPtr<UStaticMeshComponent>> Flames;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPointLightComponent> Glow;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterDust> Smoke;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Fires;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Embers;
	float SmokeTime = 0;
	/** How far it burned, and how much the small robots looked up, a moment ago. */
	float WasFire = 0, WasGaze = 0;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UKraterRobot>> Robots;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UKraterTool>> Shovels;
	FKraterTinyPit Tiny;
	TArray<FKraterTinyDigger> Diggers;
	FRandomStream Random;
	/** The design that each robot wears, the ground that was read, and what the clock showed a moment ago. */
	TArray<int32> Worn;
	int32 Restored = INDEX_NONE;
	float LastHour = 0;
	bool bWasBroken = false;

	UPROPERTY(Transient)
	TObjectPtr<AKraterGround> Ground;

	float Open = 0;
	/** Seconds that the player of this game has looked at the freed core, and whether it has opened for them. */
	float Seen = 0;
	bool bFreed = false;
	/** Seconds that it has been open on the stand. */
	float Rested = 0, WakeTime = 0;
	/** What this game showed a moment ago, and how high the shell is drawn over the ground of the field, in metres. */
	int32 Was = INDEX_NONE;
	double Height = 0, Fallen = 0;
};
