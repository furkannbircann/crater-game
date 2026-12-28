#pragma once

#include "CoreMinimal.h"
#include "KraterCatcherWork.h"
#include "KraterRig.h"
#include "KraterCatcher.generated.h"

class UPointLightComponent;

/**
 * The asteroid catcher: stands behind the belts, takes a stone out of the sky every minute, and grinds it up. What it brings does not come out of the claim, so it
 * never runs out. Its bin is emptied by a player or by the drones.
 * Implements docs/superpowers/specs/2026-12-27-sky-machines-design.md, "Asteroit yakalayıcı".
 */
UCLASS()
class AKraterCatcher : public AKraterRig
{
	GENERATED_BODY()

public:
	AKraterCatcher();
	virtual void Tick(float DeltaSeconds) override;
	/** The engine tells of everything that is marked Replicated by itself, and still wants this. */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override { Super::GetLifetimeReplicatedProps(OutLifetimeProps); }

	/** Puts it on its place and lets it wait for the first stone. What is in its bin stays there. */
	void Start(const FKraterStand& NewStand);
	/** Shows where it would stand, in green or red. */
	void Preview(const FKraterStand& NewStand, bool bCanStand);

	virtual int32 GetKind() const override { return EKraterMachine::Catcher; }
	virtual bool IsInReach(const FVector& Place) const override;
	virtual FKraterLoad* GetStore() override { return &Work.Hopper; }
	virtual FKraterLoad TakeAll() override { return Work.Hopper.Take(Work.Hopper.Kg); }

	const FKraterCatcherWork& GetWork() const { return Work; }
	FKraterCatcherPower GetPower() const;
	/** Seconds until the next stone is in the claws, or zero when none is awaited. */
	double GetWait() const;
	/** The middle of its bin's brim, and where a drone hangs to draw it empty, in the field's metres. */
	FVector GetBin() const;
	FVector GetHover() const;
	/** Where the stone is shown, in the world. */
	FVector GetStonePlace() const;

protected:
	virtual void BeginPlay() override;
	virtual void Place(const FKraterStand& NewStand) override;

private:
	virtual void Halt(bool bOn) override;
	void ShowStone(double Share, float DeltaSeconds);
	void ShowClaws(double Share, float DeltaSeconds);

	static constexpr int32 Claws = 3;

	UPROPERTY(SaveGame, Replicated)
	FKraterCatcherWork Work;
	/** What it did a moment ago. */
	uint8 Known = FKraterCatcherWork::Waits;
	bool bAny = false;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Deck;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Arms[Claws];
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Pile;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Stone;
	/** The heat round the stone and behind it, and the light that brakes it. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Heat;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Trail;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Beam;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPointLightComponent> Lamp;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterSpeaker> StoneSpeaker;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> Haze;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> Streaks;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> HeatPaint;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> TrailPaint;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> BeamPaint;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Ring;

	/** Degrees that the claws are open, and how full the bin is shown, from 0 to 1. */
	double Open = 0, Full = 0;
	float UntilLump = 0, UntilSmoke = 0;
	/** Whether this stone has been heard to come, and to be crushed. */
	bool bFell = false, bCrushed = true;
};
