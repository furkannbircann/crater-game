#pragma once

#include "CoreMinimal.h"

class UKraterTuning;

/** The time of day over the crater. It follows from the shared clock alone, so it is the same for the whole crew. */
struct FKraterDay
{
	/** When the sun crosses the horizon. */
	static constexpr float Dawn = 6, Dusk = 20;

	/** What the clock shows, from 0 to 24. The night's hours pass faster than the day's. */
	float Hour = 12;
	/** Degrees the sun stands above the horizon, below zero at night. */
	float Height = 45;
	/** The way its light travels, in degrees: over the camp in the morning, onto its fronts in the evening. */
	float Heading = 0;
	/** How light it is, from 0 at night to 1 by day. */
	float Light = 1;
	/** How strong the northern lights are, from 0 to 1: only in some nights, and then they come and go slowly. */
	float Aurora = 0;

	/** Seconds are counted from the first dawn. */
	static FKraterDay At(double Seconds, const UKraterTuning& Tune);
	/** Whether a night has northern lights, counted from the first night as 0: one of every three, and never the first. */
	static bool IsColourful(int64 Night);
	/** Which day of the dig it is, from 1 on. */
	static int32 Count(double Seconds, const UKraterTuning& Tune);
	/** The seconds from dawn until the clock shows this hour. */
	static double Until(float Hour, const UKraterTuning& Tune);
	/** The seconds until the clock shows this hour the next time. */
	static double Left(float Hour, double Seconds, const UKraterTuning& Tune);
};
