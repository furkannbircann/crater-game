#include "KraterMazeWork.h"
#include "KraterTuning.h"

namespace
{
	/** Draws a ring that somebody comes into at this cell. It may be of no use. */
	FKraterMazeRing DrawRing(FRandomStream& Luck, int32 Count, int32 Start, int32 Presses)
	{
		FKraterMazeRing Ring;
		Ring.Count = Count;
		Ring.Start = Start;
		Ring.Door = Count + Luck.RandHelper(Count);
		Ring.Round.Init(FKraterMazeRing::Wall, 2 * Count);
		Ring.Across.Init(FKraterMazeRing::Wall, Count);
		// All that can be between two cells: round the lanes first, then across them.
		const auto Between = [&](int32 Wall) -> uint8& { return Wall < 2 * Count ? Ring.Round[Wall] : Ring.Across[Wall - 2 * Count]; };
		const auto WallOf = [&](int32 Cell, int32 Side) { uint8 Any; return Side == 0 ? Cell : Side == 1 ? Ring.GetNext(Cell, 1, Any) : 2 * Count + Cell % Count; };
		const auto Shuffle = [&](TArray<int32>& List)
		{
			for (int32 N = List.Num() - 1; N > 0; N--)
			{
				List.Swap(N, Luck.RandHelper(N + 1));
			}
		};

		TArray<bool> Been;
		Been.Init(false, 2 * Count);
		Been[Start] = true;
		TArray<int32> Path = { Start };
		while (!Path.IsEmpty()) // one way from every cell to every other
		{
			TArray<int32, TInlineAllocator<3>> Sides;
			for (int32 Side = 0; Side < 3; Side++)
			{
				uint8 Any;
				if (!Been[Ring.GetNext(Path.Last(), Side, Any)])
				{
					Sides.Add(Side);
				}
			}
			if (Sides.IsEmpty())
			{
				Path.Pop();
				continue;
			}
			const int32 Side = Sides[Luck.RandHelper(Sides.Num())];
			uint8 Any;
			Between(WallOf(Path.Last(), Side)) = FKraterMazeRing::Open;
			Path.Add(Ring.GetNext(Path.Last(), Side, Any));
			Been[Path.Last()] = true;
		}

		TArray<int32> Shut, Open;
		for (int32 Wall = 0; Wall < 3 * Count; Wall++)
		{
			(Between(Wall) == FKraterMazeRing::Wall ? Shut : Open).Add(Wall);
		}
		Shuffle(Shut);
		for (int32 N = 0; N < FMath::Min(Shut.Num(), FMath::Max(1, Count / 6)); N++) // and here and there another one
		{
			Between(Shut[N]) = FKraterMazeRing::Open;
			Open.Add(Shut[N]);
		}
		if (Presses > 0)
		{
			Shuffle(Open);
			for (int32 N = 0; N < Count / 2; N++)
			{
				Between(Open[N]) = N % 2 ? FKraterMazeRing::Pink : FKraterMazeRing::Turquoise;
			}
			TArray<int32> Cells;
			for (int32 Cell = 0; Cell < 2 * Count; Cell++)
			{
				if (Cell != Ring.Start && Cell != Ring.Door)
				{
					Cells.Add(Cell);
				}
			}
			Shuffle(Cells);
			Cells.SetNum(FMath::Min(3, Presses + 1));
			Ring.Switches = Cells;
		}
		return Ring;
	}

	/** Whether a ring is as the plan wants it: so many presses, not too short, and nobody can be locked in for good. */
	bool IsGood(const FKraterMazeRing& Ring, int32 Presses)
	{
		const TOptional<FKraterMazeWay> Way = Ring.FindWay(Ring.Start, false);
		if (!Way || Way->Presses != Presses || Way->Steps * 5 < Ring.Count * 3 || !Ring.FindWay(Ring.Start, true))
		{
			return false;
		}
		for (int32 Cell = 0; Presses > 0 && Cell < 2 * Ring.Count; Cell++)
		{
			if (!Ring.FindWay(Cell, false) && !Ring.FindWay(Cell, true))
			{
				return false;
			}
		}
		return true;
	}
}

int32 FKraterMazeRing::GetNext(int32 Cell, int32 Side, uint8& OutBetween) const
{
	const int32 Lane = Cell / Count * Count, At = Cell - Lane;
	if (Side == 2)
	{
		OutBetween = Across[At];
		return Count - Lane + At;
	}
	const int32 Next = Lane + (At + (Side == 0 ? 1 : Count - 1)) % Count;
	OutBetween = Round[Side == 0 ? Cell : Next];
	return Next;
}

TOptional<FKraterMazeWay> FKraterMazeRing::FindWay(int32 From, bool bFlipped) const
{
	// A state is a cell, and whether the light walls are turned over. A press costs more than any number of steps.
	constexpr int32 Press = 1000;
	TArray<int32> Cost, Before;
	Cost.Init(MAX_int32, 4 * Count);
	Before.Init(INDEX_NONE, 4 * Count);
	const int32 First = 2 * From + bFlipped;
	Cost[First] = 0;
	TArray<TPair<int32, int32>> Queue = { { 0, First } };
	const auto Nearer = [](const TPair<int32, int32>& A, const TPair<int32, int32>& B) { return A.Key != B.Key ? A.Key < B.Key : A.Value < B.Value; };
	while (!Queue.IsEmpty())
	{
		TPair<int32, int32> Now;
		Queue.HeapPop(Now, Nearer);
		const int32 State = Now.Value, Cell = State / 2;
		if (Now.Key > Cost[State])
		{
			continue;
		}
		if (Cell == Door)
		{
			FKraterMazeWay Way = { Now.Key / Press, Now.Key % Press };
			TArray<int32> States;
			for (int32 Back = State; Back != INDEX_NONE; Back = Before[Back])
			{
				States.Insert(Back, 0);
			}
			for (const int32 One : States)
			{
				if (One % 2 != First % 2)
				{
					break;
				}
				Way.Next.Add(One / 2);
			}
			return Way;
		}
		const auto Try = [&](int32 Next, int32 More)
		{
			if (Now.Key + More < Cost[Next])
			{
				Cost[Next] = Now.Key + More;
				Before[Next] = State;
				Queue.HeapPush({ Cost[Next], Next }, Nearer);
			}
		};
		if (Switches.Contains(Cell))
		{
			Try(State ^ 1, Press);
		}
		for (int32 Side = 0; Side < 3; Side++)
		{
			uint8 Between;
			const int32 Next = GetNext(Cell, Side, Between);
			if (!IsShut(Between, State % 2 != 0))
			{
				Try(2 * Next + State % 2, 1);
			}
		}
	}
	return {};
}

FKraterMaze FKraterMaze::Make(const UKraterTuning& Tuning)
{
	FKraterMaze Maze;
	int32 Start = 0;
	for (int32 N = 0; N < Rings; N++)
	{
		const int32 Count = FMath::Clamp(Tuning.MazeCells.IsValidIndex(N) ? Tuning.MazeCells[N] : 8, 6, 32); // the cells that were walked on are kept in 64 bits
		int32 Presses = Tuning.MazePresses.IsValidIndex(N) ? FMath::Max(0, Tuning.MazePresses[N]) : 0;
		FRandomStream Luck(int32(uint32(Tuning.MazeSeed) * 7919u + N)); // not one of the engine's hashes: they may change, and a save keeps which cells were walked on
		if (N > 0)
		{
			const FKraterMazeRing& Before = Maze.Ring[N - 1];
			Start = FMath::Min(Count - 1, int32((Before.Door - Before.Count + 0.5) / Before.Count * Count));
		}
		constexpr int32 Tries = 40000;
		for (int32 Try = 1;; Try++)
		{
			Maze.Ring[N] = DrawRing(Luck, Count, Start, Presses);
			if (IsGood(Maze.Ring[N], Presses))
			{
				break;
			}
			if (Try % Tries == 0) // a tuning that asks too much of a small ring: rather an easier one than none
			{
				Presses = FMath::Max(0, Presses - 1);
			}
		}
	}
	return Maze;
}

bool FKraterMazeWork::Walk(const FKraterMaze& Maze, int32 Ring, int32 Cell)
{
	if (Ring < 0 || Ring > Done || Ring >= FKraterMaze::Rings || Cell < 0 || Cell >= 2 * Maze.Ring[Ring].Count)
	{
		return false;
	}
	Seen[Ring] |= uint64(1) << Cell;
	if (Ring != Done || Cell != Maze.Ring[Ring].Door)
	{
		return false;
	}
	Done++;
	return true;
}

bool FKraterMazeWork::Press(const FKraterMaze& Maze, int32 Ring, int32 Cell)
{
	if (Ring < 0 || Ring > Done || Ring >= FKraterMaze::Rings || !Maze.Ring[Ring].Switches.Contains(Cell))
	{
		return false;
	}
	Flipped ^= 1 << Ring;
	return true;
}
