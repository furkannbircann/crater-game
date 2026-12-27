#pragma once

#include "CoreMinimal.h"
#include "KraterMazeWork.h"

/**
 * Where the parts of the star labyrinth are. Places are in metres from its middle, X and Y on the floor of the outermost ring. A turn is an angle round the middle, in radians.
 * Every ring lies lower than the one round it, and the heart in the middle lowest of all.
 * Implements docs/superpowers/specs/2026-12-27-labyrinth-design.md, "Yıldız labirenti: kurallar".
 */
struct FKraterMazeShape
{
	/** Half as wide as the opening of a door. */
	static constexpr double HalfDoor = 0.85;
	/** How far a switch stands from the edge of its lane. */
	static constexpr double FromEdge = 0.32;

	/** One cell of one ring. */
	struct FSpot
	{
		int32 Ring = 0, Cell = 0;
		bool operator==(const FSpot& Other) const = default;
	};

	FKraterMazeShape(const FKraterMaze& InMaze, const UKraterTuning& Tuning);

	/** Its middle in the world, in centimetres: far beside the pit and high over it, where nothing else is. */
	static FVector GetMiddle() { return FVector(500000, 0, 300000); }
	/** Whether a place in the world belongs to the labyrinth and the space round it. */
	static bool Holds(const FVector& World);
	static FVector FromWorld(const FVector& World) { return (World - GetMiddle()) / 100; }
	static FVector ToWorld(const FVector& Place) { return GetMiddle() + Place * 100; }

	/** How far from the middle a ring's edge is: 0 its outer one, 1 between its lanes, 2 its inner one. */
	double GetEdge(int32 Ring, int32 Edge) const { return Core + Lane * (2 * (FKraterMaze::Rings - Ring) - Edge); }
	/** How high its floor is. One more than the last ring is the floor round the heart. */
	double GetFloor(int32 Ring) const { return -Drop * Ring; }
	/** The turn at which a cell begins. */
	double GetTurn(int32 Ring, int32 Cell) const { return UE_DOUBLE_TWO_PI * (Cell % Maze.Ring[Ring].Count) / Maze.Ring[Ring].Count; }
	/** The middle of a cell's floor. */
	FVector GetCell(const FSpot& Spot) const;
	/** Where the switch of a cell stands: at the edge that no other lane is on, so that it is in nobody's way. */
	FVector GetSwitch(const FSpot& Spot) const;
	/** The turn in the middle of the door of a ring. The whole opening is in the door's cell, and over the cell in which the next ring starts. */
	double GetDoorTurn(int32 Ring) const;

	/** The cell that a place is in or over, or nothing round the heart and outside. */
	TOptional<FSpot> Find(const FVector& Place) const;
	/** Whether a place is on the round floor under the heart. */
	bool IsAtHeart(const FVector& Place) const { return Place.Size2D() < Core && FMath::Abs(Place.Z - GetFloor(FKraterMaze::Rings)) < 3; }

	static FVector At(double Turn, double Radius, double Height) { return FVector(FMath::Cos(Turn) * Radius, FMath::Sin(Turn) * Radius, Height); }

	const FKraterMaze& Maze;
	/** How wide a lane is, how far the floor of a ring lies under the one round it, and how far the round floor under the heart goes. */
	double Lane, Drop, Core;
};
