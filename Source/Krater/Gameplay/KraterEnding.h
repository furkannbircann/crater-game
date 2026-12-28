#pragma once

#include "CoreMinimal.h"

class UKraterTuning;

/**
 * What tells a player that the story is over, once: a word, and then a card with what the crew has done. The game goes on behind it.
 * Implements docs/superpowers/specs/2026-12-29-small-world-design.md, "Son yazısı ve kart".
 */
struct FKraterEnding
{
	/** Seconds that the word stands alone, until the card has all its lines, and that all of it stays when nobody shuts it. */
	static constexpr float Alone = 3, Whole = 6, Stays = 60, Fades = 0.6f;

	/** What a line is about, and what it says. */
	TArray<TPair<FString, FString>> Lines;

	/**
	 * Goes on by so many seconds, and says whether it begins now: then the lines are needed.
	 * Over: seconds since the last of the story, or below zero before it. Giving: when the crystal was given, which tells one ending from another.
	 * bPlaying: the player sees the game and not a screen. bShuts: they press the key.
	 */
	bool Step(double Over, double Giving, float Seconds, bool bPlaying, bool bShuts);
	/** Seconds that it has been seen, or nothing while there is none. */
	TOptional<float> GetShown() const { return Shown; }
	/** From 0 to 1: how much of it is there. */
	float GetStrength() const;

	/** Clock: seconds since the first dawn of the dig. Friends: everybody who plays, or nobody when one digs alone. */
	static TArray<TPair<FString, FString>> Count(double Clock, double Kg, float Deepest, const TArray<FString>& Friends, const UKraterTuning& Tuning);

private:
	/** So long after the story it is no longer shown: as in a save. */
	static constexpr double Late = 600;
	TOptional<float> Shown;
	TOptional<double> Seen;
	/** When it goes, in the seconds that it is seen. */
	float Ends = Stays;
};
