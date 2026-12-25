#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "KraterField.h"
#include "KraterDigger.generated.h"

class AKraterBench;
class AKraterBore;
class AKraterFurnace;
class AKraterGameState;
class AKraterGround;
class AKraterHoist;
class AKraterMole;
class AKraterRig;
class AKraterShaker;
class AKraterVendor;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class UKraterBuilder;
class UKraterSpeaker;
class UKraterTool;
class AKraterTablet;
class UReverbEffect;
class USpotLightComponent;
enum class EKraterSound : uint8;
struct FInputActionValue;

/** The screens a player can be at. The cheats have no place of their own: their screen opens wherever the player is. */
enum class EKraterShop : uint8 { None, Bench, Machines, Cheats };

/** The first-person player: digs with the tool in hand, carries the bag, and climbs out with the jetpack. */
UCLASS()
class AKraterDigger : public ACharacter
{
	GENERATED_BODY()

public:
	AKraterDigger();
	virtual void Tick(float DeltaSeconds) override;
	virtual void PawnClientRestart() override;
	virtual void Landed(const FHitResult& Hit) override;
	/** A player never belongs to what they stand on: it has no name that the other games know, so a place relative to it would mean nothing there. */
	virtual void SetBase(FMovementBaseInterfaceData* NewBase, const FName BoneName = NAME_None, bool bNotifyActor = true) override;
	using ACharacter::SetBase;

	/** Starts or stops digging where the player looks. */
	void SetDigging(bool bOn) { bDigging = bOn; }
	/** Starts or stops the jump key: a jump from the ground, the jetpack while it is held in the air. */
	void SetJumping(bool bOn);

	/** Metres under the crater floor, and the layer the feet stand in. */
	float GetDepth() const;
	int32 GetLayer() const;
	const FKraterLoad& GetBag() const { return Bag; }
	/** The furnace, when the bag can be emptied into it from here. */
	AKraterFurnace* GetFurnaceInReach() const;
	/** Kilos the bag holds. */
	double GetBagCap() const;
	/** The workbench, when it can be used from here. */
	AKraterBench* GetBenchInReach() const;

	/** The seller, when it can be traded with from here. */
	AKraterVendor* GetVendorInReach() const;
	/** The hoist whose hopper can be reached from here. */
	AKraterHoist* GetHopperInReach() const;
	/** The shaker and the automatic drill that can be reached from here, and the one of them that would be taken down: the nearer one, or the one on top. */
	AKraterShaker* GetShakerInReach() const;
	AKraterBore* GetBoreInReach() const;
	AKraterRig* GetRigInReach() const;
	/** The mole whose station can be reached from here. */
	AKraterMole* GetMoleInReach() const;
	/** Whether a hoist's bucket collects from here. */
	bool IsUnderHoist() const;
	/** The bag, when a hoist may take from it. */
	FKraterLoad* GetBagForHoist() { return Bag.Kg > 0.5 && Selling <= 0 ? &Bag : nullptr; }

	/** The E key: empties the bag into the furnace, steps up to a shop or fills the bag from a hopper or an automatic drill. Walking away stops the first two. */
	void Use();
	/** Shakes the view for a moment, by a strength up to 1. */
	void Jolt(float Strength) { Shaken = FMath::Max(Shaken, FMath::Min(1.f, Strength)); }
	/** Takes down the machine in reach. What is in it is sold. */
	void TakeDown();
	/** Lets the hands go of everything for a screen. */
	void StepUp(EKraterShop To);
	/** The shop the player stands at. Its screen shows while this is so. */
	EKraterShop GetShop() const { return Shop; }
	/** What a shop is run from, or null for the cheats. */
	AKraterTablet* GetTablet(EKraterShop At) const;
	/** Ends the shopping. A machine just bought goes into the hand. */
	void LeaveShop();
	/** Buys the next level of an EKraterUpgrade with the crew's money, at the shop that has it. */
	bool Buy(int32 Kind);
	/** Opens the lock of an EKraterMachine, or buys one more. */
	bool BuyMachine(int32 Machine);
	/** Lets the click of a finger on the tablet be heard. */
	void Tap();
	const UKraterBuilder& GetBuilder() const { return *Builder; }
	/** Tells the player something, for this many seconds. */
	void Say(const FString& Line, bool bBad, float Seconds = 2);
	/** The last thing the player was told, or an empty line once it is old. */
	const FString& GetNotice() const { return Notice; }
	bool IsNoticeBad() const { return bNoticeBad; }
	AKraterGround* GetGround() const { return Ground; }
	/** How loud the whole game is, from 0 to 1, and whether it is silent for now. */
	void SetVolume(float NewVolume, bool bSilent);

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

private:
	/**
	 * Tells a friend in the host's game that their hands cannot do this yet, and whether that is so.
	 * shortcut: friends only walk and look, until steps 2 and 3 of docs/superpowers/specs/2026-12-25-coop-design.md
	 */
	bool IsOnlyVisiting();
	void Bite();
	/** What the left button does with a machine in hand: builds it, or sends the mole. */
	void Build();
	/** Fills the bag out of a machine. */
	void TakeFrom(FKraterLoad& Store);
	/** Sells what is left in a machine that is taken down, and tells the player that it waits to be built again. */
	void Clear(const FKraterLoad& Left, const FString& Line);
	/** The crew's money and levels. */
	AKraterGameState& Crew() const;
	void OnMove(const FInputActionValue& Value);
	void OnLook(const FInputActionValue& Value);
	void SetRunning(bool bOn);
	/** The volume keys: a step up or down is remembered, no step turns the sound off and on. */
	void ChangeVolume(float Step);
	/** Tells the player's ears whether something could be bought, with this sound if so, and passes the answer on. */
	bool Answer(bool bBought, EKraterSound Yes);
	/** Runs the sounds of the tool, the jetpack, the boots and the place around. */
	void Sound(float DeltaSeconds);

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UCameraComponent> Camera;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USpotLightComponent> Lamp;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterTool> Tool;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterBuilder> Builder;
	/** What sounds in the player's own ears. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterSpeaker> Ears;
	UPROPERTY(Transient)
	TObjectPtr<UReverbEffect> Cave;

	UPROPERTY(Transient)
	TObjectPtr<AKraterGround> Ground;
	UPROPERTY(Transient)
	TObjectPtr<AKraterFurnace> Furnace;
	UPROPERTY(Transient)
	TObjectPtr<AKraterBench> Bench;
	UPROPERTY(Transient)
	TObjectPtr<AKraterVendor> Vendor;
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
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> UseAction;

	UPROPERTY(SaveGame)
	FKraterLoad Bag;
	/** Kilos a second going into the furnace, or zero. */
	double Selling = 0;

	float LumpTime = 0;
	float Shaken = 0;

	EKraterShop Shop = EKraterShop::None;
	/** What was bought last at the seller, to be taken in the hand on the way out. */
	int32 BoughtMachine = INDEX_NONE;
	/** How far the tool is put away while the hands are at a shop, from 0 to 1. */
	float Away = 0;
	bool bDigging = false;
	/** Whether the last bite went into the ground, and where. */
	bool bCutting = false;
	FVector CutAt = FVector::ZeroVector;
	/** What it cut, and whether it was too hard. */
	FLinearColor CutColour = FLinearColor::Black;
	bool bBounced = false;
	bool bJumping = false;
	/** Seconds until the next bite, and the seconds that bite takes in all. */
	float Cooldown = 0;
	float StrokeTime = 1;
	FString Notice;
	float NoticeTime = 0;
	bool bNoticeBad = false;

	float Volume = 1;
	bool bMuted = false;
	/** How hard the ground being cut is for the tool, and what the ear makes of it. */
	float Hardness = 0;
	float Strain = 0;
	float JetRun = 0;
	/** Metres walked since the last step. */
	float Stride = 0;
	float Echo = 0;
};
