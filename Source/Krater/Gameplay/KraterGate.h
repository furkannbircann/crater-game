#pragma once

#include "CoreMinimal.h"
#include "KraterGateWork.h"
#include "KraterRig.h"
#include "KraterGate.generated.h"

class AKraterDigger;
class AKraterGameState;
class UPointLightComponent;
class UWidgetComponent;

/** One of the two rings of a gate. */
USTRUCT()
struct FKraterGateEnd
{
	GENERATED_BODY()

	/** The middle of its foot. Its front looks along Y. */
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> Foot;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Ring;
	/** The disc of light in the ring, and what falls from it on the ground. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Disc;
	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> Lamp;
	UPROPERTY(Transient)
	TObjectPtr<UKraterSpeaker> Speaker;
};

/**
 * The teleport gate: one ring stands in the pit and comes down with its ground, the other appears in the camp. While it is open, whoever walks through one of them
 * comes out of the other. What it has stored is the crew's: AKraterGameState::Gate.
 * Implements docs/superpowers/specs/2026-12-26-gate-design.md.
 */
UCLASS()
class AKraterGate : public AKraterRig
{
	GENERATED_BODY()

public:
	/** The two ends. */
	enum EEnd : int32 { InPit, InCamp, Ends };

	AKraterGate();
	virtual void Tick(float DeltaSeconds) override;
	/** The engine tells of everything that is marked Replicated by itself, and still wants this. */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override { Super::GetLifetimeReplicatedProps(OutLifetimeProps); }
	virtual int32 GetKind() const override { return EKraterMachine::Gate; }
	/** Whether somebody is near one of its rings. */
	virtual bool IsInReach(const FVector& Place) const override { return FindEnd(Place) != INDEX_NONE; }

	/** Says where its end in the camp stands, before it is started: X and Y in metres, Z the degrees that its front looks. */
	void SetCamp(const FVector& NewCamp) { Camp = NewCamp; }
	const FVector& GetCamp() const { return Camp; }
	/** Shows where it would stand, in green or red. */
	void Preview(const FKraterStand& NewStand, bool bCanStand);
	/** The end that a place in the world is near to, or INDEX_NONE. */
	int32 FindEnd(const FVector& Place) const;
	/** The middle of an end's foot, in the world. Its front looks along Y. */
	FTransform GetEnd(int32 End) const { return Rings[End].Foot->GetComponentTransform(); }
	/** Metres from the camp down to the ring in the pit. */
	double GetDepth() const { return -Stand.Foot.Z; }

	/** Opens it for everybody, if there is an opening. Only for the host's game. */
	bool Open();
	bool IsOpen() const { return GetOpenTime() > 0; }
	/** Seconds that it is still open, or zero. */
	double GetOpenTime() const;
	/** Seconds until an opening is ready, or zero when one is. */
	double GetWait() const;

protected:
	virtual void BeginPlay() override;
	virtual void Place(const FKraterStand& NewStand) override;

private:
	AKraterGameState& Crew() const;
	/** Builds an end around its foot; for the constructor. */
	void AddEnd(int32 End, USceneComponent* Foot);
	/** Finds who has gone through one of the rings since the last moment, and puts them at the other one. */
	void Watch();
	void Pass(AKraterDigger& Digger, int32 From);
	/** Lets everybody see and hear that somebody went through. */
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastPass(AKraterDigger* Who);

	/** Where an end leads to. */
	FText GetSign(int32 End) const;
	virtual void Halt(bool bOn) override;
	/** Shows and sounds what the gate does. */
	void Glow(float DeltaSeconds);

	/** The place of the end in the camp. In a save from before one could choose it, it is where it always was: beside the fuel pump, behind the edge of the pit. */
	UPROPERTY(SaveGame, Replicated)
	FVector Camp = FVector(-6.1, -29.05, -8);
	UPROPERTY(Transient)
	FKraterGateEnd Rings[Ends];
	UPROPERTY(Transient)
	TArray<TObjectPtr<UWidgetComponent>> Signs;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> DiscPaint;
	/** The light in both rings, and the band around it. */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Light;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Band;
	/** How far the light has opened, from 0 to 1, and how much brighter it is because somebody went through. */
	float Opened = 0;
	float Flash = 0;
	bool bWasOpen = false;
	/** Where the players were a moment ago. */
	TMap<TWeakObjectPtr<AKraterDigger>, FVector> Were;
};
