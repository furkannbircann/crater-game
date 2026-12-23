#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "KraterField.h"
#include "KraterDigger.generated.h"

class AKraterGround;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class USpotLightComponent;
struct FInputActionValue;

/** The first-person player: walks, digs with the tool in hand, and climbs out with the jetpack. */
UCLASS()
class AKraterDigger : public ACharacter
{
	GENERATED_BODY()

public:
	AKraterDigger();
	virtual void Tick(float DeltaSeconds) override;
	virtual void PawnClientRestart() override;

	/** Starts or stops digging where the player looks. */
	void SetDigging(bool bOn) { bDigging = bOn; }
	/** Starts or stops the jump key: a jump from the ground, the jetpack while it is held in the air. */
	void SetJumping(bool bOn);

	/** Metres under the crater floor, and the layer the feet stand in. */
	float GetDepth() const;
	int32 GetLayer() const;
	/** What just turned the tool away: a layer that is too hard, OutsideClaim, or INDEX_NONE. */
	int32 GetRefusal() const { return RefusalTime > 0 ? Refusal : INDEX_NONE; }
	static constexpr int32 OutsideClaim = EKraterLayer::Count;
	AKraterGround* GetGround() const { return Ground; }

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

private:
	void Bite();
	void OnMove(const FInputActionValue& Value);
	void OnLook(const FInputActionValue& Value);
	void SetRunning(bool bOn);

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UCameraComponent> Camera;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USpotLightComponent> Lamp;
	/** Turns with each stroke; the shovel's parts hang from it. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> Hand;

	UPROPERTY(Transient)
	TObjectPtr<AKraterGround> Ground;
	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> Keys;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> MoveAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> LookAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> JumpAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> RunAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> DigAction;

	bool bDigging = false;
	bool bJumping = false;
	/** Seconds until the next bite, and the seconds that bite takes in all. */
	float Cooldown = 0;
	float StrokeTime = 1;
	int32 Refusal = INDEX_NONE;
	float RefusalTime = 0;
};
