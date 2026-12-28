#pragma once

#include "CoreMinimal.h"
#include "KraterGround.h"
#include "KraterMoonGround.generated.h"

class UKraterVeins;
class UPostProcessComponent;

/**
 * The ground of the moon: a ball of all that the crew has sold, what was sold first in its middle. It is made when the ring comes up, and dug like the pit.
 * What lies round it, the stars and the light, is only there for who is on it.
 * Implements the round moon of docs/superpowers/specs/2026-12-27-ending-design.md, scene 4.
 */
UCLASS()
class AKraterMoonGround : public AKraterGround
{
	GENERATED_BODY()

public:
	AKraterMoonGround();
	virtual void Tick(float DeltaSeconds) override;

	/** The one of this game. */
	static AKraterMoonGround* Of(const UObject& Context);

	/** Makes it untouched, out of these. It is drawn over the next moments, unless somebody has to stand on it at once. */
	void Make(TConstArrayView<FKraterMoonBand> Bands, bool bAtOnce = false);
	/** Metres from its middle to the ground under a place that is over it, both in the world. */
	double GetHeight(const FVector& World) const;
	/** The light in it. */
	UKraterVeins& GetVeins() const { return *Veins; }

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPostProcessComponent> Eye;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Space;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterVeins> Veins;
};
