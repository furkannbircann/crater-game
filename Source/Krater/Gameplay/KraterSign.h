#pragma once

#include "CoreMinimal.h"
#include "Components/WidgetComponent.h"
#include "KraterSign.generated.h"

class UPointLightComponent;

/**
 * A neon sign: letters of glass tube that glow, light what is before them a little, and flutter now and then.
 * Implements docs/superpowers/specs/2026-12-28-carry-gate-neon-aurora-design.md, "Neon tabelalar".
 */
UCLASS()
class UKraterSign : public UWidgetComponent
{
	GENERATED_BODY()

public:
	UKraterSign();
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Hangs one on a part of an actor that is already in the world. The place is of the middle of the letters, in centimetres; Tall is how high a line is. */
	static UKraterSign* Hang(USceneComponent* On, const TAttribute<FText>& Text, const FColor& Colour, const FVector& Place, double Yaw, double Tall, bool bLights = true);

	/** How bright a sign is at a moment, from 0 to 1. Seed makes each flutter at times of its own. */
	static float GetShine(double Seconds, int32 Seed);

private:
	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> Lamp;
	int32 Seed = 0;
	float Shown = -1;
};
