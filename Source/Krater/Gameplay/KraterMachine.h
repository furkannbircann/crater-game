#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterLoad.h"
#include "KraterStock.h"
#include "KraterMachine.generated.h"

class AKraterGround;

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

	/** How often a second the friends' games hear of a machine. */
	static constexpr float Tellings = 10;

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

	UPROPERTY(Transient)
	TObjectPtr<AKraterGround> Ground;
};

/** A number or a place that the host's game tells now and then. Shown like this it goes evenly from one telling to the next, a little behind, and never jumps. */
template <typename T>
struct TKraterEase
{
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
	T Get() const { return FMath::Lerp(From, To, FMath::Min(1.0, Since * AKraterMachine::Tellings / 1.5)); } // longer than from telling to telling, for those that come late

private:
	T From = T(0), To = T(0);
	double Since = 0;
	bool bAny = false;
};
