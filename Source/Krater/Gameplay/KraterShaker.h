#pragma once

#include "CoreMinimal.h"
#include "KraterRig.h"
#include "KraterShakerWork.h"
#include "KraterShaker.generated.h"

class AKraterBore;
class UStaticMeshComponent;

/**
 * The shaker: stands on the ground of the pit, winds up a heavy weight and drops it, which breaks up the ground around its foot. Loose ground is dug
 * much faster, by hand and by every machine. On the deck of an automatic drill it goes down with that and breaks up the ground under it.
 */
UCLASS()
class AKraterShaker : public AKraterRig
{
	GENERATED_BODY()

public:
	AKraterShaker();
	virtual void Tick(float DeltaSeconds) override;
	/** The engine tells of everything that is marked Replicated by itself, and still wants this. */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override { Super::GetLifetimeReplicatedProps(OutLifetimeProps); }
	virtual FVector GetWorkPlace() const override;

	/** Shows where it would stand, in green or red, with posts around the ground it would break up. */
	void Preview(const FKraterStand& NewStand, bool bCanStand);

	const FKraterShakerWork& GetWork() const { return Work; }
	virtual int32 GetKind() const override { return EKraterMachine::Shaker; }
	/** Whether it cracks a layer of this hardness. */
	bool Breaks(int32 Layer) const { return GetPower().MaxLayer >= Layer; }
	virtual bool IsHeld() const override;
	/** Whether all in its reach is loose and what comes under that is too hard. Where it only waits until somebody digs, it stays. */
	virtual bool IsStuck() const override;
	virtual int32 GetHardest() const override { return GetPower().MaxLayer; }
	virtual FKraterPlan PlanMove(const FKraterSite& Site, const FVector& Aim, const FVector& Player) const override;
	/** The drill it stands on, or null. */
	const AKraterBore* GetCarrier() const;

protected:
	virtual void BeginPlay() override;

private:
	FKraterShakerPower GetPower() const;
	void Strike(const FKraterShakerPower& Power);

	/** All that stands still, with its lamps, and the weight on its rails. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Frame;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Weight;

	UPROPERTY(SaveGame, Replicated)
	FKraterShakerWork Work;
	/** The drill it stood on last: while a drone has that, the two are told of one after the other, and stay together all the same. */
	TWeakObjectPtr<const AKraterBore> Carried;
	/** What a friend's game shows: it winds up by itself, and falls when the host's does. */
	FKraterShakerWork Shown;
};
