#pragma once

#include "CoreMinimal.h"
#include "KraterBridgeWork.h"
#include "KraterHoist.h"
#include "KraterBridge.generated.h"

/**
 * The bridge crane: a hoist whose boom rests on the opposite rim too, so that its bucket comes down wherever along it the crew sends it.
 * Implements docs/superpowers/specs/2026-12-27-bridge-crane-design.md.
 */
UCLASS()
class AKraterBridge : public AKraterHoist
{
	GENERATED_BODY()

public:
	AKraterBridge();
	virtual void Tick(float DeltaSeconds) override;
	/** The engine tells of everything that is marked Replicated by itself, and still wants this. */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override { Super::GetLifetimeReplicatedProps(OutLifetimeProps); }

	virtual bool CanSwing() const override { return false; }
	virtual int32 GetKind() const override { return EKraterMachine::Bridge; }
	virtual bool IsInReach(const FVector& Place) const override { return Super::IsInReach(Place) || IsAtPost(Place); }
	virtual FVector2D GetBoomEnd() const override { return FKraterBridgeWork::GetFarFoot(Spot); }

	/** Whether somebody here reaches its control post. */
	bool IsAtPost(const FVector& Place) const;
	/** Whether somebody at the post looks at its panel, so that the tool in their hand would be in the way. */
	bool IsPanelAimed(const FVector& Eye, const FVector& Way) const;
	/** Whether somebody at the post looks at the switch, and not at the button. */
	bool IsSwitchAimed(const FVector& Eye, const FVector& Way) const;
	/** What the button does: sends its bucket to the next stop in that direction where it hits nothing. False when there is none. Only the host's game does this. */
	bool Advance();
	/** What the switch does: from then on the button sends it the other way. Only the host's game does this. */
	void Turn() { bBack = !bBack; }
	/** Whether the next press sends it towards the post. */
	bool IsTurned() const { return bBack != 0; }
	/** How far its stop is from the foot at the post, in metres. */
	double GetStop() const { return FVector2D::Distance(Spot.Stand, Spot.Bucket); }

protected:
	virtual FKraterHoistPower GetPower() const override;
	virtual FKraterHoistModel MakeModel() override;
	virtual float Roll(float Share, float DeltaSeconds) override;

private:
	/** What stands on the tower, a piece of the girder, the other foot, the control post, and its switch and button. */
	UPROPERTY()
	TArray<TObjectPtr<UStaticMesh>> Parts;
	/** Where the trolley is heard. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterSpeaker> Wheels;
	/** What the crew walks on. It never moves. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> Deck;
	UPROPERTY(SaveGame, Replicated)
	uint8 bBack = 0;
	/** On the control post. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Panel;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Switch;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Button;
	/** For its arrows: the one that shines, and the other. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInterface>> Lamps;
	/** How far the switch is over, and the button in, from 0 to 1, and the stop when that was looked at last. */
	float Turned = 0, Pushed = 0;
	double WasStop = 0;
	/** How fast its trolley runs, as a share of its full speed. */
	float Rolling = 0;
};
