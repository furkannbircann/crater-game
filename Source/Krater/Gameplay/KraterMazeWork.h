#pragma once

#include "CoreMinimal.h"
#include "KraterMazeWork.generated.h"

class UKraterTuning;

/** The way from a cell of a ring to its door. */
struct FKraterMazeWay
{
	/** The fewest presses, and the steps from cell to cell with that many. */
	int32 Presses = 0, Steps = 0;
	/** The cells to go through up to the next switch to press, or to the door: the one it starts from first. */
	TArray<int32> Next;
};

/**
 * One ring of the star labyrinth: two lanes of cells round its middle. Cells are counted round the outer lane first, and then round the inner one.
 * Somebody comes in at a cell of the outer lane, and leaves through the door in a cell of the inner one.
 */
struct FKraterMazeRing
{
	/** What is between two cells. Of the two kinds of light walls one is open while the other is shut. */
	enum EWall : uint8 { Open, Wall, Turquoise, Pink };

	/** Cells in each lane. */
	int32 Count = 0;
	int32 Start = 0, Door = 0;
	/** What is between a cell and the next one round its lane, one for each cell. */
	TArray<uint8> Round;
	/** What is between the lanes, one for each cell of the outer one. */
	TArray<uint8> Across;
	/** The cells with a switch. */
	TArray<int32> Switches;

	/** Whether something lets nobody through. Turquoise is open until a switch is pressed. */
	static bool IsShut(uint8 Between, bool bFlipped) { return Between == Wall || Between == (bFlipped ? Turquoise : Pink); }
	/** The cell next to one: round its lane forwards, backwards, and in the other lane. OutBetween is what is between them. */
	int32 GetNext(int32 Cell, int32 Side, uint8& OutBetween) const;
	/** The way with the fewest presses from a cell to the door, or nothing when there is none. */
	TOptional<FKraterMazeWay> FindWay(int32 From, bool bFlipped) const;
};

/** The star labyrinth, without its looks: rings inside each other, one for each layer of the pit. The same seed gives the same one in every game. */
struct FKraterMaze
{
	static constexpr int32 Rings = 6;

	FKraterMazeRing Ring[Rings];

	/** Draws it. The way through every ring takes just as many presses as the tuning says, and from a ring's start there is always one, whatever friends have pressed. */
	static FKraterMaze Make(const UKraterTuning& Tuning);
};

/**
 * How far the crew is in the star labyrinth. Its switches turn only the light walls of their own ring.
 * Implements docs/superpowers/specs/2026-12-27-labyrinth-design.md, "Yıldız labirenti: kurallar".
 */
USTRUCT()
struct FKraterMazeWork
{
	GENERATED_BODY()

	/** How many rings are done. Their doors stay open, and with all of them done the way to the heart is. */
	UPROPERTY(SaveGame)
	int32 Done = 0;
	/** Whether everybody has come to the heart, which breaks the seal of the core. */
	UPROPERTY(SaveGame)
	bool bSealBroken = false;
	/** Whether everybody walks all of it. In a dig from before that the last door broke the seal. */
	UPROPERTY(SaveGame)
	bool bForAll = false;
	/** Whether the light walls of each ring are turned over, as bits. */
	UPROPERTY(SaveGame)
	uint8 Flipped = 0;
	/** The cells of each ring that somebody has walked on, as bits. */
	UPROPERTY(SaveGame)
	uint64 Seen[FKraterMaze::Rings] = {};

	bool IsFlipped(int32 Ring) const { return (Flipped >> Ring & 1) != 0; }
	bool IsSealBroken() const { return bSealBroken; }
	/** Opens every door and breaks the seal. */
	void Break() { Done = FKraterMaze::Rings; bSealBroken = true; }
	bool HasSeen(int32 Ring, int32 Cell) const { return (Seen[Ring] >> Cell & 1) != 0; }

	/** Somebody stands on a cell: it stays lit, and the door in it opens. True when that was the door of a ring that was not done. */
	bool Walk(const FKraterMaze& Maze, int32 Ring, int32 Cell);
	/** Somebody presses the switch in a cell. False when there is none, or the ring is not open to anybody yet. */
	bool Press(const FKraterMaze& Maze, int32 Ring, int32 Cell);
};
