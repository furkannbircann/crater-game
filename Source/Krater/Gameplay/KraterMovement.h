#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "KraterMovement.generated.h"

/** What a player's hands and feet are at, as bits. It goes to the host's game with every move, and from there to the others. */
namespace EKraterDoing
{
	enum Type : uint8
	{
		Runs = 1,
		/** Holds the jump key, which is the jetpack in the air. */
		Jets = 2,
		Digs = 4,
		/** The hands are at a screen or a machine, and not on the tool. */
		Away = 8
	};
}

/**
 * How a player gets about: walks, runs, and climbs with the jetpack.
 * A friend's game moves its player at once and the host's follows, for they fall into a pit a moment apart and the engine would pull the friend back each time.
 * Only one who is far from where the host's game has them is taken back.
 * Implements docs/superpowers/specs/2026-12-25-coop-design.md, "Oyuncular".
 */
UCLASS()
class UKraterMovement : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	UKraterMovement();

	/** EKraterDoing bits. The player's own game sets them, and the others are told. */
	uint8 Doing = 0;
	bool Does(EKraterDoing::Type What) const { return (Doing & What) != 0; }
	void Set(EKraterDoing::Type What, bool bOn) { Doing = bOn ? Doing | What : Doing & ~What; }
	/** Not in the star labyrinth: nobody flies over its walls. */
	bool IsJetting() const;

	virtual void TickComponent(float DeltaSeconds, ELevelTick Kind, FActorComponentTickFunction* Function) override;
	virtual float GetMaxSpeed() const override;
	virtual void UpdateFromCompressedFlags(uint8 Flags) override;
	virtual FNetworkPredictionData_Client* GetPredictionData_Client() const override;

protected:
	virtual void PerformMovement(float DeltaSeconds) override;
	virtual void PhysFalling(float DeltaSeconds, int32 Iterations) override;
	virtual bool ClientUpdatePositionAfterServerUpdate() override;
	virtual bool ServerExceedsAllowablePositionError(float TimeStamp, float DeltaSeconds, const FVector& Accel, const FVector& Place, const FVector& RelativePlace, FMovementBaseInterfaceData* Base, FName Bone, uint8 Mode) override;
	using UCharacterMovementComponent::ServerExceedsAllowablePositionError;

private:
	/** Lets the ground that the player is near pull: down in the crater, and to the middle of the moon there. Every game finds it from the place alone, so none has to be told. */
	void FindDown();

	/** Lets the player's eye follow the legs over a stair. The engine takes one within a frame, and a small shovel digs one with each bite. */
	void EaseEye(float DeltaSeconds);
	/** Where the body was then, and whether it stood. */
	FVector Last = FVector::ZeroVector;
	bool bStood = false;
	/** Centimetres that the eye is still over its place. */
	double Behind = 0;
};
