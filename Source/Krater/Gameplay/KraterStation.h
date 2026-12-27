#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterStationWork.h"
#include "KraterStation.generated.h"

class AKraterDigger;
class UCableComponent;
class UKraterSpeaker;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class UStaticMeshComponent;
enum class EKraterSound : uint8;

/** One hose or cable of a station: it hangs at its hook, or is plugged into a robot. */
USTRUCT()
struct FKraterHose
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TObjectPtr<UCableComponent> Line;
	/** The end that goes into the robot. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Plug;
	TWeakObjectPtr<AKraterDigger> User;
	/** Where the plug was when it was taken or let go, and how much of the way from there it has gone, from 0 to 1. */
	FTransform From;
	float Way = 1;
};

/**
 * A place in the camp where robots fill up. Whoever is plugged in is the players' own matter: this only shows it, the same way in every game.
 * Implements docs/superpowers/specs/2026-12-26-stations-design.md.
 */
UCLASS(Abstract)
class AKraterStation : public AActor
{
	GENERATED_BODY()

public:
	AKraterStation();
	virtual void Tick(float DeltaSeconds) override;

	/** An EKraterStation. */
	int32 GetKind() const { return Kind; }
	/** Whether someone standing here can fill up. */
	bool IsInReach(const FVector& Place) const;
	/** The first one is always there. The others come out when more than one robot fills up at once. */
	const TArray<FKraterHose>& GetHoses() const { return Hoses; }
	/** Where the plug hangs. */
	FTransform GetHook() const { return Hook * GetActorTransform(); }

protected:
	virtual void BeginPlay() override;
	/** Loads the models. Only for the constructors. */
	void Dress(int32 InKind, const TCHAR* BodyPath, const TCHAR* PlugPath);

	/** What makes one station differ from the other: where the hose leaves it, where its plug hangs, and how long it is at least and how thick, in centimetres. */
	FVector Outlet = FVector::ZeroVector;
	FTransform Hook;
	float Long = 150, Thick = 4;
	FColor Skin = FColor::Black, Glow = FColor::White;
	/** The colour of its sign. */
	FColor Neon = FColor::White;
	FText Name;
	EKraterSound Hum;

private:
	void AddHose();

	int32 Kind = 0;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Body;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterSpeaker> Speaker;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPointLightComponent> Lamp;
	UPROPERTY()
	TObjectPtr<UStaticMesh> PlugModel;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> Rubber;
	UPROPERTY(Transient)
	TArray<FKraterHose> Hoses;
	/** Its light, which beats while it fills somebody. */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Light;
	/** How hard it works, from 0 to 1. */
	float Busy = 0;
};

/** The fuel pump, on the left of the furnace. */
UCLASS()
class AKraterPump : public AKraterStation
{
	GENERATED_BODY()

public:
	AKraterPump();
};

/** The charging station for the head lamps, on the right of the furnace. */
UCLASS()
class AKraterCharger : public AKraterStation
{
	GENERATED_BODY()

public:
	AKraterCharger();
};
