#pragma once

#include "CoreMinimal.h"
#include "KraterMachine.h"
#include "KraterMoleWork.h"
#include "KraterShapes.h"
#include "KraterMole.generated.h"

class UInstancedStaticMeshComponent;
class UKraterSpeaker;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UStaticMeshComponent;

/**
 * The mole and the station on the rim that it lives in. A player shows it a place under the ground; it digs a tunnel there, hunts the crystals around,
 * and brings what it carries back to the station's hopper, which a belt can empty.
 * Implements design/game-brief.md, Features: "Kademeli otomasyon".
 */
UCLASS()
class AKraterMole : public AKraterMachine
{
	GENERATED_BODY()

public:
	AKraterMole();
	virtual void Tick(float DeltaSeconds) override;
	/** The engine tells of everything that is marked Replicated by itself, and still wants this. */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override { Super::GetLifetimeReplicatedProps(OutLifetimeProps); }

	/** Puts the station on a spot, with the mole in it. */
	void Start(const FKraterMoleSpot& NewSpot);
	/** Goes on where a save has left it. */
	void Resume();
	/** Shows where it would stand, in green or red, with posts around the place where its tunnel would begin. */
	void Preview(const FKraterMoleSpot& NewSpot, bool bCanStand);

	const FKraterMoleSpot& GetSpot() const { return Spot; }
	const FKraterMoleWork& GetWork() const { return Work; }
	FKraterMolePower GetPower() const;
	FKraterLoad& GetHopper() { return Work.Hopper; }
	/** Kilos the hopper takes. */
	double GetHopperCap() const;
	virtual int32 GetKind() const override { return EKraterMachine::Mole; }
	virtual FVector GetHurt() const override { return GetActorTransform().TransformPosition(FVector(98, -232, 194)); }
	/** Whether somebody here is at the station. */
	virtual bool IsInReach(const FVector& Place) const override;
	virtual FKraterLoad* GetStore() override { return &Work.Hopper; }
	/** All that is in the mole and its hopper. */
	virtual FKraterLoad TakeAll() override;
	/** Where its front is, in the world. */
	FVector GetFront() const;

	/** In a friend's game: takes in the steps of its tunnels from this one on. */
	void Learn(int32 From, const TArray<FKraterMoleNode>& Steps) { Work.Learn(Spot, From, Steps); }
	/** The tunnel it would dig to a place in the field's metres, or as near to it as moles may go. It has to know its tunnels. */
	FKraterMoleWay Plan(const FVector& Target) const;
	/** Sends it down a planned way. */
	void Send(const FKraterMoleWay& Way);
	/** Draws its tunnels and a planned one through the ground, with a line up to the place on the surface that the player looks at. */
	void ShowMap(const FKraterMoleWay& Way, const FVector& Above);
	void HideMap();

protected:
	virtual void BeginPlay() override;

private:
	/** Lets everybody hear that it sets off. */
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastDepart();
	void Place(const FKraterMoleSpot& NewSpot);
	/** Lays the mole along its way. */
	void Pose(float DeltaSeconds);
	/** Whether somebody stands where it is about to drive. */
	bool IsBlocked() const;
	/** How much of its sound the ground between it and the listener swallows, from 0 to 1. */
	float Muffle() const;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Station;
	/** The front, which carries the cutter, and the rear, which hangs behind it. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Front;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Cutter;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Rear;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TArray<TObjectPtr<UStaticMeshComponent>> Wheels;
	/** The ground in the hopper. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Pile;
	/** Lights the tunnel behind it. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPointLightComponent> TailLight;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterSpeaker> Speaker;

	/** Lines through the ground: the tunnels there are, and the one that is planned. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UInstancedStaticMeshComponent> Tunnels;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UInstancedStaticMeshComponent> Planned;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> PlannedPaint;

	/** How full it is, from the first lamp to light up to the last; then the headlights, the tail lights, and on the station the state, the floodlights and the beacon. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Lamps;
	UPROPERTY(Transient)
	FKraterSketch Sketch;

	UPROPERTY(SaveGame, Replicated)
	FKraterMoleSpot Spot;
	UPROPERTY(SaveGame, Replicated)
	FKraterMoleWork Work;
	/** Where its front, its joint and its tail are along the tunnel, and in a friend's game how that is shown, with the metres it has driven. */
	UPROPERTY(Transient, Replicated)
	FVector Spine[3];
	TKraterEase<FVector> ShownSpine[3];
	TKraterEase<double> ShownDriven;
	/** How far its front, its joint and its tail have come down to the floor of a pit that was dug through its tunnel, in metres. */
	double Sunk[3] = {};
	/** How fast its cutter and its wheels turn, from 0 to 1. */
	float Cutting = 0;
	float Rolling = 0;
	float Muffled = 0;
	float UntilLook = 0;
	float LumpTime = 0;
	float UntilPour = 0;
};
