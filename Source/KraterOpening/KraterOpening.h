#pragma once

#include "CoreMinimal.h"

class SWidget;

/**
 * The loading screen: in the crew's camp at night a pot pours molten metal into a mould, and the letters of the game's name fill as the loading goes on. The engine shows it while it starts, long before the game's own module is there,
 * and then it lies over the game until everything has been drawn once (see AKraterWarmUp).
 */
struct KRATEROPENING_API FKraterOpening
{
	/** How much of the letters the engine's own start fills. Nobody knows how long that takes, so it only comes close to this. */
	static constexpr float EngineShare = 0.4f;

	/** The screen, as long as it has not gone. None where nobody waits for it: in the editor, in tests, and in games that play themselves without -KraterOpening. */
	static TSharedPtr<SWidget> GetScreen();
	/** How much of the game's own work is done, from 0 to 1. The metal never runs back. */
	static void Reach(float Share);
	/** The mould is full to the eye too. */
	static bool IsFull();
	/** Lets the screen melt away into what is under it. */
	static void Leave();
	static bool HasLeft();

	/** What is said under the mould, one after the other. */
	static TConstArrayView<const TCHAR*> GetLines();
	/** How far the engine's start is taken to be after this many seconds, of all. */
	static float EngineAt(double Seconds) { return EngineShare * float(1 - FMath::Exp(-Seconds / 7)); }
};
