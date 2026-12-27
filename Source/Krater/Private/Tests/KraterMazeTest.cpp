#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "KraterTestPit.h"
#include "KraterMazeWork.h"
#include "KraterTuning.h"

// The star labyrinth: docs/superpowers/specs/2026-12-27-labyrinth-design.md
namespace
{
	/** The labyrinth of another seed. */
	FKraterMaze Draw(int32 Seed)
	{
		UKraterTuning* Tune = DuplicateObject(GetDefault<UKraterTuning>(), GetTransientPackage());
		Tune->MazeSeed = Seed;
		return FKraterMaze::Make(*Tune);
	}

	/** Every cell of a ring that somebody can get to from its start, when anybody may press any switch at any time. */
	TSet<int32> FindPlaces(const FKraterMazeRing& Ring)
	{
		TSet<int32> Places = { Ring.Start };
		TArray<int32> Open = { Ring.Start };
		while (!Open.IsEmpty())
		{
			const int32 Cell = Open.Pop();
			for (int32 Side = 0; Side < 3; Side++)
			{
				uint8 Between;
				const int32 Next = Ring.GetNext(Cell, Side, Between);
				if (Between != FKraterMazeRing::Wall && !Places.Contains(Next))
				{
					Places.Add(Next);
					Open.Add(Next);
				}
			}
		}
		return Places;
	}
	constexpr int32 Seeds = 12;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMazeShapeTest, "Krater.Maze.ARingIsRoundAndLooksTheSameFromBothSides", KraterTest::Kind)
bool FKraterMazeShapeTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const FKraterMaze Maze = FKraterMaze::Make(Tune);
	for (int32 N = 0; N < FKraterMaze::Rings; N++)
	{
		const FKraterMazeRing& Ring = Maze.Ring[N];
		TestEqual(TEXT("cells"), Ring.Count, Tune.MazeCells[N]);
		TestTrue(TEXT("in at the outer lane, out at the inner one"), Ring.Start < Ring.Count && Ring.Door >= Ring.Count && Ring.Door < 2 * Ring.Count);
		TestTrue(TEXT("its cells fit into the bits that are kept"), 2 * Ring.Count <= 64);
		bool bSame = true;
		for (int32 Cell = 0; Cell < 2 * Ring.Count; Cell++)
		{
			for (int32 Side = 0; Side < 3; Side++)
			{
				constexpr int32 Back[] = { 1, 0, 2 };
				uint8 There, Here;
				const int32 Next = Ring.GetNext(Cell, Side, There);
				bSame &= Next != Cell && Ring.GetNext(Next, Back[Side], Here) == Cell && There == Here;
			}
		}
		TestTrue(FString::Printf(TEXT("ring %d: back the way one came"), N), bSame);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMazeWayTest, "Krater.Maze.EveryRingTakesThePressesOfThePlan", KraterTest::Kind)
bool FKraterMazeWayTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	for (int32 Seed = 1; Seed <= Seeds; Seed++)
	{
		const double Began = FPlatformTime::Seconds();
		const FKraterMaze Maze = Draw(Seed);
		const double Ms = (FPlatformTime::Seconds() - Began) * 1000;
		AddInfo(FString::Printf(TEXT("seed %d drawn in %.1f ms"), Seed, Ms));
		TestTrue(TEXT("drawn within a moment"), Ms < 500);
		for (int32 N = 0; N < FKraterMaze::Rings; N++)
		{
			const FKraterMazeRing& Ring = Maze.Ring[N];
			const TOptional<FKraterMazeWay> Way = Ring.FindWay(Ring.Start, false);
			if (!TestTrue(FString::Printf(TEXT("seed %d, ring %d has a way"), Seed, N), Way.IsSet()))
			{
				continue;
			}
			TestEqual(FString::Printf(TEXT("seed %d, ring %d: presses"), Seed, N), Way->Presses, Tune.MazePresses[N]);
			TestTrue(TEXT("the door is not right beside the way in"), Way->Steps * 2 >= Ring.Count);
			TestTrue(TEXT("no switch at the way in nor at the door"), !Ring.Switches.Contains(Ring.Start) && !Ring.Switches.Contains(Ring.Door));
			const bool bLight = Ring.Round.Contains(FKraterMazeRing::Turquoise) || Ring.Across.Contains(FKraterMazeRing::Turquoise) || Ring.Round.Contains(FKraterMazeRing::Pink) || Ring.Across.Contains(FKraterMazeRing::Pink);
			TestTrue(TEXT("light walls and switches only where they are needed"), bLight == (Tune.MazePresses[N] > 0) && Ring.Switches.IsEmpty() == (Tune.MazePresses[N] == 0));
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMazeFollowTest, "Krater.Maze.WhoFollowsTheScannerComesToTheDoor", KraterTest::Kind)
bool FKraterMazeFollowTest::RunTest(const FString& Parameters)
{
	for (int32 Seed = 1; Seed <= Seeds; Seed++)
	{
		const FKraterMaze Maze = Draw(Seed);
		for (int32 N = 0; N < FKraterMaze::Rings; N++)
		{
			const FKraterMazeRing& Ring = Maze.Ring[N];
			int32 At = Ring.Start, Presses = 0, Steps = 0;
			bool bFlipped = false, bWalked = true;
			while (At != Ring.Door && Steps < 1000 && bWalked)
			{
				const TOptional<FKraterMazeWay> Way = Ring.FindWay(At, bFlipped);
				if (!TestTrue(TEXT("a way from here"), Way.IsSet() && Way->Next.Num() > 0 && Way->Next[0] == At))
				{
					break;
				}
				for (int32 Step = 1; Step < Way->Next.Num(); Step++, Steps++)
				{
					bool bNext = false;
					for (int32 Side = 0; Side < 3; Side++)
					{
						uint8 Between;
						bNext |= Ring.GetNext(At, Side, Between) == Way->Next[Step] && !FKraterMazeRing::IsShut(Between, bFlipped);
					}
					bWalked &= bNext;
					At = Way->Next[Step];
				}
				if (At != Ring.Door)
				{
					bWalked &= Ring.Switches.Contains(At);
					bFlipped = !bFlipped;
					Presses++;
				}
			}
			TestTrue(FString::Printf(TEXT("seed %d, ring %d: through no wall, to the door"), Seed, N), bWalked && At == Ring.Door);
			const TOptional<FKraterMazeWay> All = Ring.FindWay(Ring.Start, false);
			TestTrue(TEXT("as long as it was said to be"), All.IsSet() && Presses == All->Presses && Steps == All->Steps);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMazeStuckTest, "Krater.Maze.NobodyIsLockedInForGood", KraterTest::Kind)
bool FKraterMazeStuckTest::RunTest(const FString& Parameters)
{
	for (int32 Seed = 1; Seed <= Seeds; Seed++)
	{
		const FKraterMaze Maze = Draw(Seed);
		for (int32 N = 0; N < FKraterMaze::Rings; N++)
		{
			const FKraterMazeRing& Ring = Maze.Ring[N];
			TestTrue(FString::Printf(TEXT("seed %d, ring %d: from its start, whatever friends have pressed"), Seed, N), Ring.FindWay(Ring.Start, false).IsSet() && Ring.FindWay(Ring.Start, true).IsSet());
			int32 Lost = 0;
			for (const int32 Place : FindPlaces(Ring)) // a friend may have shut one in, and can let them out again
			{
				Lost += !Ring.FindWay(Place, false).IsSet() && !Ring.FindWay(Place, true).IsSet();
			}
			TestEqual(FString::Printf(TEXT("seed %d, ring %d: places without a way in either state"), Seed, N), Lost, 0);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMazeSameTest, "Krater.Maze.TheSameSeedGivesTheSameLabyrinth", KraterTest::Kind)
bool FKraterMazeSameTest::RunTest(const FString& Parameters)
{
	const FKraterMaze One = Draw(3), Two = Draw(3), Other = Draw(4);
	bool bSame = true, bOther = true;
	for (int32 N = 0; N < FKraterMaze::Rings; N++)
	{
		const FKraterMazeRing &A = One.Ring[N], &B = Two.Ring[N], &C = Other.Ring[N];
		bSame &= A.Round == B.Round && A.Across == B.Across && A.Switches == B.Switches && A.Start == B.Start && A.Door == B.Door;
		bOther &= A.Round == C.Round && A.Across == C.Across;
		if (N > 0 && A.Count > 0)
		{
			const FKraterMazeRing& Before = One.Ring[N - 1];
			const double Turn = FMath::Abs((A.Start + 0.5) / A.Count - (Before.Door - Before.Count + 0.5) / Before.Count);
			TestTrue(TEXT("one comes in where the door before was"), FMath::Min(Turn, 1 - Turn) <= 0.5 / A.Count + UE_KINDA_SMALL_NUMBER);
		}
	}
	TestTrue(TEXT("the same"), bSame);
	TestFalse(TEXT("another seed, another labyrinth"), bOther);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMazeProgressTest, "Krater.Maze.DoorsStayOpenAndASwitchTurnsOnlyItsOwnRing", KraterTest::Kind)
bool FKraterMazeProgressTest::RunTest(const FString& Parameters)
{
	const FKraterMaze Maze = FKraterMaze::Make(*GetDefault<UKraterTuning>());
	FKraterMazeWork Work;
	TestFalse(TEXT("sealed"), Work.IsSealBroken());
	TestFalse(TEXT("no door of a ring that nobody can be in yet"), Work.Walk(Maze, 1, Maze.Ring[1].Door));
	if (!TestTrue(TEXT("the second ring has a switch"), Maze.Ring[1].Switches.Num() > 0))
	{
		return false;
	}
	const int32 Switch = Maze.Ring[1].Switches[0];
	TestFalse(TEXT("nor its switch"), Work.Press(Maze, 1, Switch));
	TestFalse(TEXT("the way in is no door"), Work.Walk(Maze, 0, Maze.Ring[0].Start));
	TestTrue(TEXT("but it is lit now"), Work.HasSeen(0, Maze.Ring[0].Start) && !Work.HasSeen(0, Maze.Ring[0].Door));
	TestTrue(TEXT("the first door opens"), Work.Walk(Maze, 0, Maze.Ring[0].Door));
	TestFalse(TEXT("once"), Work.Walk(Maze, 0, Maze.Ring[0].Door));
	TestEqual(TEXT("one ring"), Work.Done, 1);
	TestTrue(TEXT("pressed"), Work.Press(Maze, 1, Switch));
	TestTrue(TEXT("turns its own ring"), Work.IsFlipped(1) && Work.Flipped == 2);
	TestTrue(TEXT("and back"), Work.Press(Maze, 1, Switch) && Work.Flipped == 0);
	TestFalse(TEXT("no switch at the door"), Work.Press(Maze, 1, Maze.Ring[1].Door));
	TestFalse(TEXT("no such cell, no such ring"), Work.Press(Maze, 1, 999) || Work.Press(Maze, 9, 0) || Work.Walk(Maze, 0, -1) || Work.Walk(Maze, -1, 0) || Work.Walk(Maze, 0, 64));
	for (int32 N = 1; N < FKraterMaze::Rings; N++)
	{
		TestFalse(TEXT("sealed until the last"), Work.IsSealBroken());
		TestTrue(TEXT("the next door"), Work.Walk(Maze, N, Maze.Ring[N].Door));
	}
	TestTrue(TEXT("the seal is broken"), Work.IsSealBroken());
	return true;
}

#endif
