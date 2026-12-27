#pragma once

#include "CoreMinimal.h"
#include "KraterBoreWork.h"
#include "KraterRig.h"
#include "KraterBore.generated.h"

class AKraterShaker;
class UStaticMeshComponent;

/**
 * The automatic drill: sinks a shaft by itself and keeps what it cuts in its hold, until a hoist or a player takes that out. A shaker can stand on its
 * deck and break the ground up under it, or a hoist's bucket can come down onto it.
 */
UCLASS()
class AKraterBore : public AKraterRig
{
	GENERATED_BODY()

public:
	AKraterBore();
	virtual void Tick(float DeltaSeconds) override;
	/** The engine tells of everything that is marked Replicated by itself, and still wants this. */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override { Super::GetLifetimeReplicatedProps(OutLifetimeProps); }

	/** Shows where it would stand, in green or red, with posts around the shaft it would sink. */
	void Preview(const FKraterStand& NewStand, bool bCanStand);

	const FKraterBoreWork& GetWork() const { return Work; }
	FKraterLoad& GetLoad() { return Work.Load; }
	virtual int32 GetKind() const override { return EKraterMachine::Bore; }
	virtual FKraterLoad* GetStore() override { return &Work.Load; }
	virtual FKraterLoad TakeAll() override { return Work.Load.Take(Work.Load.Kg); }
	/** Kilos its hold takes. */
	double GetCap() const { return GetPower().Cap; }
	/** Whether it does nothing more here: it is on the bedrock, or in ground that neither it nor the shaker on top of it breaks. */
	bool IsStuck() const;
	/** The shaker on top of it, or null. */
	AKraterShaker* GetRider() const;
	/** Asks the drones to bring it to another place. Only for the host's game. */
	void Call(const FKraterStand& NewGoal);
	/** Whether it waits for a drone that brings it to its goal. */
	bool IsCalled() const { return bCalled; }
	const FKraterStand& GetGoal() const { return Goal; }
	virtual bool IsHeld() const override;
	/** Belongs to its goal from now on, with the shaker on top, while a drone still has it in the air. Only for the host's game. */
	void Leave();
	/** Shows it in the air, with the shaker on top. */
	void Hang(const FVector& Foot, const FQuat& Lean);
	/** How something stands on top of it. */
	FKraterStand GetDeck() const;
	/** Where its load comes out, in the world. */
	FVector GetHatch() const;

protected:
	virtual void BeginPlay() override;
	virtual void Place(const FKraterStand& NewStand) override;

private:
	FKraterBorePower GetPower() const;
	/** Tells everybody that it has stopped for good, and what helps. */
	void TellStuck() const;
	/** Moves the arm on to where it has to cut. */
	void Pose(float DeltaSeconds);

	/** What stands still, with the lamps; the ring the arm hangs in; and what cuts under it. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Body;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Turret;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Crown;
	/** The arm: its boom, what slides out of that, and the head on the end. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Boom;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Arm;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Head;

	UPROPERTY(SaveGame, Replicated)
	FKraterBoreWork Work;
	/** Where a drone is to bring it. A save forgets that. */
	UPROPERTY(Replicated)
	FKraterStand Goal;
	UPROPERTY(Replicated)
	bool bCalled = false;
	/** What it was a moment ago. */
	bool bWasHeld = false;
	bool bWasStuck = true;
	/** Degrees the arm is turned and dips, and how far it is slid out, in metres. */
	double Turn = 0, Dip = 20, Out = 1;
	/** How fast it all runs, from 0 to 1. */
	float Going = 0;
	/** How freely its motor turns: the crown takes more out of it than the arm. */
	float Ease = 1;
	float UntilDust = 0;
};
