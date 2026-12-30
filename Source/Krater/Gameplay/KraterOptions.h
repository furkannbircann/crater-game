#pragma once

#include "CoreMinimal.h"
#include "Misc/ConfigCacheIni.h"

class UKraterTuning;

/**
 * What a player sets for themselves, beside what the engine keeps of the screen. It stays in their own settings file and is never sent to anybody.
 * Implements docs/superpowers/specs/2026-12-27-interface-design.md, "Ayarlar".
 */
struct FKraterOptions
{
	/** How loud the whole game is, from 0 to 1. */
	float Volume = 1;
	/** How far the view turns for the same move of the mouse: 1 is what the tuning says. */
	float Look = 1;
	/** Degrees that the player sees from left to right. */
	float View = 90;
	/** How big the gauges and boxes over the game are: 1 is as they were drawn. */
	float Gauges = 1;

	/** What was kept last. What was never set, or is out of its range, is as the tuning says. */
	static FKraterOptions Load(const UKraterTuning& Tuning, const FString& File = GGameUserSettingsIni);
	void Keep(const FString& File = GGameUserSettingsIni) const;
	/** Brings everything into its range. */
	void Fit(const UKraterTuning& Tuning);
};
