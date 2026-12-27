#include "KraterMazeShape.h"
#include "KraterTuning.h"

FKraterMazeShape::FKraterMazeShape(const FKraterMaze& InMaze, const UKraterTuning& Tuning)
	: Maze(InMaze), Lane(Tuning.MazeLane), Drop(Tuning.MazeDrop), Core(Tuning.MazeCore)
{
}

bool FKraterMazeShape::Holds(const FVector& World)
{
	return FVector::DistSquared(World, GetMiddle()) < FMath::Square(20000.0);
}

FVector FKraterMazeShape::GetCell(const FSpot& Spot) const
{
	const int32 Count = Maze.Ring[Spot.Ring].Count;
	return At(GetTurn(Spot.Ring, Spot.Cell) + UE_DOUBLE_PI / Count, GetEdge(Spot.Ring, Spot.Cell / Count) - Lane / 2, GetFloor(Spot.Ring));
}

FVector FKraterMazeShape::GetSwitch(const FSpot& Spot) const
{
	const int32 Count = Maze.Ring[Spot.Ring].Count;
	const bool bInner = Spot.Cell >= Count;
	return At(GetTurn(Spot.Ring, Spot.Cell) + UE_DOUBLE_PI / Count, bInner ? GetEdge(Spot.Ring, 2) + FromEdge : GetEdge(Spot.Ring, 0) - FromEdge, GetFloor(Spot.Ring));
}

double FKraterMazeShape::GetDoorTurn(int32 Ring) const
{
	const FKraterMazeRing& Mine = Maze.Ring[Ring];
	const double Cell = UE_DOUBLE_TWO_PI / Mine.Count, From = GetTurn(Ring, Mine.Door);
	if (Ring + 1 >= FKraterMaze::Rings)
	{
		return From + Cell / 2;
	}
	const double Next = UE_DOUBLE_TWO_PI / Maze.Ring[Ring + 1].Count, NextFrom = GetTurn(Ring + 1, Maze.Ring[Ring + 1].Start);
	const double Half = (HalfDoor + 0.2) / GetEdge(Ring, 2); // and the walls beside it
	return FMath::Clamp(From + Cell / 2, FMath::Max(From, NextFrom) + Half, FMath::Min(From + Cell, NextFrom + Next) - Half);
}

TOptional<FKraterMazeShape::FSpot> FKraterMazeShape::Find(const FVector& Place) const
{
	const int32 Lanes = FMath::FloorToInt32((GetEdge(0, 0) - Place.Size2D()) / Lane); // from the outermost one in
	if (Lanes < 0 || Lanes >= 2 * FKraterMaze::Rings)
	{
		return {};
	}
	const int32 Ring = Lanes / 2, Count = Maze.Ring[Ring].Count;
	const double Turn = FMath::Atan2(Place.Y, Place.X) / UE_DOUBLE_TWO_PI;
	return FSpot{ Ring, Lanes % 2 * Count + FMath::Min(Count - 1, FMath::FloorToInt32((Turn < 0 ? Turn + 1 : Turn) * Count)) };
}
