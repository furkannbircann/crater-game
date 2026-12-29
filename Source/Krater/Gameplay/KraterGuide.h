#pragma once

#include "CoreMinimal.h"

/**
 * The first steps of a new dig, from the first bite to the belt that brings the load to the furnace by itself.
 * It comes from what the crew has right now, so nothing of it is saved, and a step that somebody takes early is skipped.
 * Implements docs/superpowers/specs/2026-12-27-interface-design.md, "Adım rehberi".
 */
struct FKraterGuide
{
	enum EStep : int32 { None, Dig, Sell, SaveForHoist, BuyHoist, BuildHoist, BetterTool, SaveForBelt, BuyBelt, BuildBelt, Last = BuildBelt };

	/** Whether one stands, and whether one waits to be built. */
	bool bHoist = false, bBelt = false, bHoistWaits = false, bBeltWaits = false;
	/** Whether the crew has a better tool than the first. */
	bool bBetterTool = false;
	/** Whether the crew has opened any other machine: they know their way by then. */
	bool bFurther = false;
	/** Whether the furnace has ever had a load, and whether the player's bag is full. */
	bool bSold = false, bFull = false;
	/** With the lock, as long as that is shut. */
	double Money = 0, HoistCost = 0, BeltCost = 0;

	EStep GetStep() const;
};
