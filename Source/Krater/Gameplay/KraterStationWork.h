#pragma once

#include "CoreMinimal.h"
#include "KraterStationWork.generated.h"

struct FKraterUpgrades;
class UKraterTuning;

/** What a robot fills up at in the camp. */
namespace EKraterStation
{
	enum Type : int32 { Fuel, Charge, Count };
}

/**
 * How fast a station fills, and how much there is to fill, at the levels the crew has bought.
 * Implements docs/superpowers/specs/2026-12-26-stations-design.md, "Kurallar".
 */
struct FKraterStationPower
{
	/** Units of fuel a second, or seconds of light a second. */
	double Rate = 1;
	/** Units in a full tank, or the seconds that a full battery lasts. */
	double Cap = 1;

	static FKraterStationPower At(int32 Kind, const FKraterUpgrades& Upgrades, const UKraterTuning& Tuning);
	/** How full a tank or a battery is after some time at the station, from 0 to 1. */
	float Fill(float Full, float DeltaSeconds) const { return FMath::Min(1.0, Full + Rate * DeltaSeconds / Cap); }
};

/**
 * The battery of a head lamp. It runs down in the pit while the lamp is on, and a little light stays when it is empty.
 * Implements docs/superpowers/specs/2026-12-26-stations-design.md, "Kurallar".
 */
USTRUCT()
struct FKraterBattery
{
	GENERATED_BODY()

	/** From 0 to 1. A share, so whoever is new, or comes from a save without a battery, has a full one. */
	UPROPERTY(SaveGame)
	float Full = 1;
	/** Whether the lamp is switched on. */
	UPROPERTY(SaveGame)
	bool bOn = true;

	/** Lets time go by at a depth in metres, with this many seconds of light in a full one. */
	void Step(float Depth, double Cap, const UKraterTuning& Tuning, float DeltaSeconds);
	/** The share of its brightness that the lamp has: all of it until the battery is nearly empty, and never nothing while it is on. */
	float GetLight(const UKraterTuning& Tuning) const;
};
