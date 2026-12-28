#pragma once

#include "CoreMinimal.h"
#include "KraterDamage.generated.h"

/**
 * Whether a machine is broken, and how far it has been mended. All that is in a broken one stays there, and it goes on where it stopped.
 * Implements docs/superpowers/specs/2026-12-28-star-design.md, "Bozulan makineler ve tamir".
 */
USTRUCT()
struct FKraterDamage
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	bool bBroken = false;
	/** From 0 to 1. It stays when somebody lets go. */
	UPROPERTY()
	float Mended = 0;

	/** False when it was broken already. */
	bool Break()
	{
		const bool bNew = !bBroken;
		bBroken = true;
		Mended = bNew ? 0 : Mended;
		return bNew;
	}
	/** One pair of hands works on it for a while, as a share of what one alone needs. True when it runs again. */
	bool Mend(float Share)
	{
		if (!bBroken)
		{
			return false;
		}
		Mended = FMath::Min(1.f, Mended + Share);
		bBroken = Mended < 1;
		return !bBroken;
	}
};
