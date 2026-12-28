#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterDamage.h"
#include "KraterLoad.h"
#include "KraterStock.h"
#include "KraterMachine.generated.h"

class AKraterGround;
class UMaterialInstanceDynamic;
class USceneComponent;

/** A number or a place that the host's game tells now and then. Shown like this it goes evenly from one telling to the next, a little behind, and never jumps. */
template <typename T>
struct TKraterEase
{
	/** How often a second a machine is told about. */
	static constexpr float Tellings = 10;

	/** Takes what was told last, and gives what to show this many seconds later. */
	T Show(const T& Told, double Seconds)
	{
		if (!bAny || Told != To)
		{
			From = bAny ? Get() : Told;
			To = Told;
			Since = 0;
			bAny = true;
		}
		Since += Seconds;
		return Get();
	}
	/** What was shown last. */
	T Get() const { return FMath::Lerp(From, To, FMath::Min(1.0, Since * Tellings / 1.5)); } // longer than from telling to telling, for those that come late

private:
	T From = T(0), To = T(0);
	double Since = 0;
	bool bAny = false;
};

/**
 * A machine of the crew. The host's game works it, and tells the friends' games ten times a second where it stands and what it does. Theirs show that:
 * they change neither the ground nor a load, and write nothing into what they are told, or it would stay wrong until the host's changes again.
 * Implements docs/superpowers/specs/2026-12-25-coop-design.md, "Makineler".
 */
UCLASS(Abstract)
class AKraterMachine : public AActor
{
	GENERATED_BODY()

public:
	AKraterMachine();
	/** The engine tells of everything that is marked Replicated by itself, and still wants this. */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override { Super::GetLifetimeReplicatedProps(OutLifetimeProps); }

	/** Lets it work, unless it is broken: then nothing of it moves, whatever its own Tick does. */
	virtual void TickActor(float DeltaSeconds, ELevelTick Type, FActorTickFunction& Function) override;

	bool IsBroken() const { return Damage.bBroken; }
	FKraterDamage& GetDamage() { return Damage; }
	const FKraterDamage& GetDamage() const { return Damage; }
	/** Where a broken one smokes, in the world. */
	virtual FVector GetHurt() const { return GetActorLocation() + FVector(0, 0, 200); }

	/** Which EKraterMachine it is. */
	virtual int32 GetKind() const PURE_VIRTUAL(AKraterMachine::GetKind, return INDEX_NONE;);
	/** Whether somebody here can take its load, or take it down. */
	virtual bool IsInReach(const FVector& Place) const PURE_VIRTUAL(AKraterMachine::IsInReach, return false;);
	/** What a player can fill the bag from, or null. */
	virtual FKraterLoad* GetStore() { return nullptr; }
	/** All that is in it, for when it is taken down. */
	virtual FKraterLoad TakeAll() { return FKraterLoad(); }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	/** Sets it to work. From then on the friends' games have it too: one that only shows where it would stand never gets here. */
	void Go();
	/** Whether this is the host's machine, in a friend's game. */
	bool IsTold() const { return !HasAuthority(); }
	/** It has just broken, or runs again: its lamps, lights and sounds go out, or come back. For what else would stay in the air. */
	virtual void Halt(bool bOn);
	/** What a broken one still does. */
	virtual void Idle(float DeltaSeconds);
	/** Moves its clock on, first thing in every Tick, for a machine that goes by it: such a one tells what it does and since when, and every game works out the rest. */
	void Wind(float DeltaSeconds);
	/** Seconds by its clock: the one that all games share, and what it has hurried ahead of that. */
	double GetClock() const;

	UPROPERTY(Transient)
	TObjectPtr<AKraterGround> Ground;

private:
	UPROPERTY(SaveGame, Replicated)
	FKraterDamage Damage;
	/** Whether it has worked here at all, and whether it stands still now. */
	bool bRan = false, bHalted = false;
	/** How bright its lamps were when it broke. */
	TArray<TPair<TWeakObjectPtr<UMaterialInstanceDynamic>, float>> Dimmed;
	/** How far its clock is ahead of the shared one. */
	UPROPERTY(Transient, Replicated)
	double Hurried = 0;
	TKraterEase<double> ShownHurried;
	/** The moment of the world it has worked last. */
	double Worked = -1;
};
