#include "KraterMovement.h"
#include "KraterDigger.h"
#include "KraterMazeShape.h"
#include "KraterGameState.h"
#include "KraterTuning.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"

namespace
{
	/** The engine keeps four bits of a move for the game. */
	constexpr int32 FirstOwnFlag = 4;
	static_assert(1 << FirstOwnFlag == FSavedMove_Character::FLAG_Custom_0);

	/** A move with what the player was doing in it. */
	class FKraterMove : public FSavedMove_Character
	{
	public:
		uint8 Doing = 0;

		virtual void Clear() override
		{
			FSavedMove_Character::Clear();
			Doing = 0;
		}
		virtual void SetMoveFor(ACharacter* Player, float DeltaSeconds, const FVector& NewAccel, FNetworkPredictionData_Client_Character& Data) override
		{
			FSavedMove_Character::SetMoveFor(Player, DeltaSeconds, NewAccel, Data);
			Doing = CastChecked<UKraterMovement>(Player->GetCharacterMovement())->Doing;
		}
		virtual uint8 GetCompressedFlags() const override { return FSavedMove_Character::GetCompressedFlags() | Doing << FirstOwnFlag; }
	};

	class FKraterMoves : public FNetworkPredictionData_Client_Character
	{
	public:
		using FNetworkPredictionData_Client_Character::FNetworkPredictionData_Client_Character;
		virtual FSavedMovePtr AllocateNewMove() override { return MakeShared<FKraterMove>(); }
	};
}

UKraterMovement::UKraterMovement()
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	MaxWalkSpeed = Tune.Walk * 100;
	JumpZVelocity = Tune.Jump * 100;
	GravityScale = Tune.Gravity / 9.8f;
	MaxStepHeight = Tune.StepUp * 100;
	SetWalkableFloorAngle(Tune.WalkableAngle);
	AirControl = 0.6f;
	BrakingDecelerationWalking = 2400.f;
	bServerAcceptClientAuthoritativePosition = true;
}

bool UKraterMovement::IsJetting() const
{
	return Does(EKraterDoing::Jets) && IsFalling() && !FKraterMazeShape::Holds(UpdatedComponent->GetComponentLocation());
}

float UKraterMovement::GetMaxSpeed() const
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const AKraterDigger* Digger = Cast<AKraterDigger>(CharacterOwner);
	return Super::GetMaxSpeed() * (Does(EKraterDoing::Runs) ? Tune.RunFactor : 1.f) * (Digger && Digger->IsCarrying() ? Tune.CoreSpeed : 1.f);
}

void UKraterMovement::PhysFalling(float DeltaSeconds, int32 Iterations)
{
	constexpr double Easing = 2; // it slows down over the last metres, and hangs there
	const double Room = GetDefault<UKraterTuning>()->JetCeiling * 100 - UpdatedComponent->GetComponentLocation().Z;
	const double Rise = FMath::Min(GetWorld()->GetGameStateChecked<AKraterGameState>()->Give(EKraterUpgrade::Jet) * 100, Room * Easing);
	if (IsJetting() && Velocity.Z < Rise)
	{
		Velocity.Z = FMath::Min(Rise, Velocity.Z + GetDefault<UKraterTuning>()->JetPush * 100 * DeltaSeconds);
	}
	Super::PhysFalling(DeltaSeconds, Iterations);
}

void UKraterMovement::UpdateFromCompressedFlags(uint8 Flags)
{
	Super::UpdateFromCompressedFlags(Flags);
	Doing = Flags >> FirstOwnFlag;
}

FNetworkPredictionData_Client* UKraterMovement::GetPredictionData_Client() const
{
	if (!ClientPredictionData)
	{
		const_cast<UKraterMovement*>(this)->ClientPredictionData = new FKraterMoves(*this);
	}
	return ClientPredictionData;
}

bool UKraterMovement::ClientUpdatePositionAfterServerUpdate()
{
	const TGuardValue<uint8> Now(Doing, Doing); // going through the old moves again changes it
	return Super::ClientUpdatePositionAfterServerUpdate();
}

bool UKraterMovement::ServerExceedsAllowablePositionError(float TimeStamp, float DeltaSeconds, const FVector& Accel, const FVector& Place, const FVector& RelativePlace, FMovementBaseInterfaceData* Base, FName Bone, uint8 Mode)
{
	const bool bFar = FVector::Dist(UpdatedComponent->GetComponentLocation(), Place) > GetDefault<UKraterTuning>()->FriendLeash * 100;
	bNetworkLargeClientCorrection |= bFar;
	return bFar;
}
