#pragma once

#include "CoreMinimal.h"
#include "KraterLaserWork.h"
#include "KraterRig.h"
#include "KraterLaser.generated.h"

class UKraterBeam;

/**
 * The orbital laser: a post in the pit, and a satellite high over it that burns a shaft down round the post. What it burns goes up the beam and is sold in the sky:
 * there is nothing to carry. The post is taken down and put up elsewhere for nothing.
 * Implements docs/superpowers/specs/2026-12-27-sky-machines-design.md, "Yörünge lazeri".
 */
UCLASS()
class AKraterLaser : public AKraterRig
{
	GENERATED_BODY()

public:
	AKraterLaser();
	virtual void Tick(float DeltaSeconds) override;
	/** The engine tells of everything that is marked Replicated by itself, and still wants this. */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override { Super::GetLifetimeReplicatedProps(OutLifetimeProps); }

	/** Puts the post up and calls the satellite. */
	void Start(const FKraterStand& NewStand);
	/** Shows where it would stand, in green or red, with posts round its circle. */
	void Preview(const FKraterStand& NewStand, bool bCanStand);

	virtual int32 GetKind() const override { return EKraterMachine::Laser; }
	/** From the edge of its shaft too, however deep that is. */
	virtual bool IsInReach(const FVector& Place) const override;
	virtual bool IsStuck() const override { return Work.State == FKraterLaserWork::Hard || Work.State == FKraterLaserWork::Bottom; }
	virtual int32 GetHardest() const override { return GetPower().MaxLayer; }
	virtual FKraterPlan PlanMove(const FKraterSite& Site, const FVector& Aim, const FVector& Player) const override;
	/** The satellite comes after it. */
	virtual void Leave() override;
	/** What is on its way up. */
	virtual FKraterLoad TakeAll() override { return Work.Load.Take(Work.Load.Kg); }

	const FKraterLaserWork& GetWork() const { return Work; }
	FKraterLaserPower GetPower() const;
	/** Where the satellite is shown, in the world. */
	FVector GetSatellitePlace() const { return Satellite->GetComponentLocation(); }

protected:
	virtual void BeginPlay() override;

private:
	virtual void Halt(bool bOn) override;
	/** Whether nobody is in its circle, at any height. */
	bool IsClear() const;
	/** Sells what has come up. */
	void Sell(const FKraterLoad& Load);

	UPROPERTY(SaveGame, Replicated)
	FKraterLaserWork Work;
	/** What it did a moment ago. */
	uint8 Known = FKraterLaserWork::Comes;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Post;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Satellite;
	/** The wide soft light, as wide as the shaft, and its bright heart. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Column;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterBeam> Beam;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> Haze;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> ColumnPaint;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Glass;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Lens;
	/** How strong the beam is, from 0 to 1. */
	float Going = 0;
	float UntilLump = 0;
};
