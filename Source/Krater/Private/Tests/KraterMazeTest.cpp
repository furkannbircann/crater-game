#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "KraterTestPit.h"
#include "KraterFuel.h"
#include "KraterMaze.h"
#include "KraterMovement.h"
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
		TestTrue(TEXT("the next door"), Work.Walk(Maze, N, Maze.Ring[N].Door));
	}
	TestFalse(TEXT("the seal waits until they are at the heart"), Work.IsSealBroken());
	Work.Break();
	TestTrue(TEXT("the seal is broken"), Work.IsSealBroken());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMazePlaceTest, "Krater.Maze.EveryPartIsWhereItBelongs", KraterTest::Kind)
bool FKraterMazePlaceTest::RunTest(const FString& Parameters)
{
	for (int32 Seed = 1; Seed <= Seeds; Seed++)
	{
		const FKraterMaze Maze = Draw(Seed);
		const FKraterMazeShape Shape(Maze, *GetDefault<UKraterTuning>());
		bool bFound = true, bSwitches = true, bDoors = true;
		for (int32 Ring = 0; Ring < FKraterMaze::Rings; Ring++)
		{
			const FKraterMazeRing& Mine = Maze.Ring[Ring];
			for (int32 Cell = 0; Cell < 2 * Mine.Count; Cell++)
			{
				const FKraterMazeShape::FSpot Spot = { Ring, Cell };
				bFound &= Shape.Find(Shape.GetCell(Spot)) == Spot;
				bSwitches &= Shape.Find(Shape.GetSwitch(Spot)) == Spot;
			}
			const double Radius = Shape.GetEdge(Ring, 2), Half = FKraterMazeShape::HalfDoor / Radius;
			for (const double Side : { -Half, 0.0, Half })
			{
				const double Turn = Shape.GetDoorTurn(Ring) + Side;
				bDoors &= Shape.Find(FKraterMazeShape::At(Turn, Radius + 0.1, 0)) == FKraterMazeShape::FSpot{ Ring, Mine.Door };
				bDoors &= Ring + 1 == FKraterMaze::Rings ? !Shape.Find(FKraterMazeShape::At(Turn, Radius - 0.1, 0)).IsSet()
					: Shape.Find(FKraterMazeShape::At(Turn, Radius - 0.1, 0)) == FKraterMazeShape::FSpot{ Ring + 1, Maze.Ring[Ring + 1].Start };
			}
		}
		TestTrue(FString::Printf(TEXT("seed %d: every cell is found from its middle"), Seed), bFound);
		TestTrue(FString::Printf(TEXT("seed %d: a switch is in its own cell"), Seed), bSwitches);
		TestTrue(FString::Printf(TEXT("seed %d: a door leads from its cell to the start of the next ring"), Seed), bDoors);
		TestFalse(TEXT("under the heart is no cell"), Shape.Find(FVector(1, 1, 0)).IsSet());
		TestFalse(TEXT("nor outside"), Shape.Find(FVector(0, Shape.GetEdge(0, 0) + 0.1, 0)).IsSet());
	}
	TestFalse(TEXT("the pit is not in it"), FKraterMazeShape::Holds(FVector::ZeroVector));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMazeWallTest, "Krater.Maze.TheWallsStandWhereTheRulesSay", KraterTest::Kind)
bool FKraterMazeWallTest::RunTest(const FString& Parameters)
{
	KraterTest::FPit Pit;
	AKraterDigger& Digger = Pit.Join();
	const AKraterMaze& Built = *Digger.GetMaze();
	const FKraterMazeShape& Shape = Built.GetShape();
	const auto IsFree = [&](const FVector& From, const FVector& To) // for a body, over the floor
	{
		FHitResult Hit;
		const FVector Up(0, 0, 0.93);
		return !Pit.GetTestWorld()->SweepSingleByChannel(Hit, FKraterMazeShape::ToWorld(From + Up), FKraterMazeShape::ToWorld(To + Up), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(30, 88), FCollisionQueryParams(NAME_None, false, &Digger));
	};
	for (const bool bFlipped : { false, true })
	{
		Pit.Crew().Maze.Flipped = bFlipped ? 0xff : 0;
		Pit.Run(0.2);
		for (int32 Ring = 0; Ring < FKraterMaze::Rings; Ring++)
		{
			const FKraterMazeRing& Mine = Built.GetMaze().Ring[Ring];
			int32 Wrong = 0;
			for (int32 Cell = 0; Cell < 2 * Mine.Count; Cell++)
			{
				for (const int32 Side : { 0, 2 })
				{
					uint8 Between;
					const int32 Next = Mine.GetNext(Cell, Side, Between);
					const FVector From = Shape.GetCell({ Ring, Cell }), To = Shape.GetCell({ Ring, Next });
					bool bFree = true;
					FVector Last = From;
					const double Start = FMath::Atan2(From.Y, From.X), Turn = FMath::FindDeltaAngleRadians(Start, FMath::Atan2(To.Y, To.X));
					for (int32 N = 1; N <= 8; N++) // round the middle, as the lane goes
					{
						const FVector Place = FKraterMazeShape::At(Start + Turn * N / 8, FMath::Lerp(From.Size2D(), To.Size2D(), N / 8.0), From.Z);
						bFree &= IsFree(Last, Place);
						Last = Place;
					}
					Wrong += bFree == FKraterMazeRing::IsShut(Between, bFlipped);
				}
			}
			TestEqual(FString::Printf(TEXT("ring %d, turned over %d: ways that are not as drawn"), Ring, bFlipped), Wrong, 0);
		}
	}
	for (const int32 Done : { 0, int32(FKraterMaze::Rings) })
	{
		Pit.Crew().Maze.Done = Done;
		Pit.Run(0.2);
		for (int32 Ring = 0; Ring < FKraterMaze::Rings; Ring++)
		{
			const double Turn = Shape.GetDoorTurn(Ring), Radius = Shape.GetEdge(Ring, 2);
			TestEqual(FString::Printf(TEXT("door %d, with %d done"), Ring, Done), IsFree(FKraterMazeShape::At(Turn, Radius + 0.8, Shape.GetFloor(Ring)), FKraterMazeShape::At(Turn, Radius - 0.8, Shape.GetFloor(Ring))), Done > 0);
			TestTrue(TEXT("there is a floor beyond it"), !IsFree(FKraterMazeShape::At(Turn, Radius - 0.8, Shape.GetFloor(Ring)), FKraterMazeShape::At(Turn, Radius - 0.8, Shape.GetFloor(Ring + 1) - 0.2)));
		}
	}
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMazeVisitTest, "Krater.Maze.APlayerGoesInAndThroughAndOut", KraterTest::Kind)
bool FKraterMazeVisitTest::RunTest(const FString& Parameters)
{
	KraterTest::FPit Pit;
	AKraterDigger& Digger = Pit.Join();
	const AKraterMaze& Built = *Digger.GetMaze();
	const FKraterMazeShape& Shape = Built.GetShape();
	FKraterMazeWork& Work = Pit.Crew().Maze;
	const auto GoTo = [&](int32 Ring, int32 Cell) { Digger.SetActorLocation(FKraterMazeShape::ToWorld(Shape.GetCell({ Ring, Cell }) + FVector(0, 0, 0.9))); };
	const auto IsAt = [&](int32 Ring, int32 Cell) { return Built.Find(Digger.GetActorLocation()) == FKraterMazeShape::FSpot{ Ring, Cell }; };

	const FVector Pithole(300, 200, -400);
	Digger.SetActorLocation(Pithole);
	Digger.GetController()->SetControlRotation(FRotator(-50, 30, 0)); // down at the core
	Digger.ServerMaze(EKraterMazeWish::Leave);
	TestTrue(TEXT("who is not in cannot leave"), Digger.GetActorLocation().Equals(Pithole, 1) && !Digger.IsInMaze());
	Digger.ServerMaze(EKraterMazeWish::Enter);
	TestFalse(TEXT("nobody comes in from anywhere but the core"), Digger.IsInMaze());
	Digger.EnterMaze();
	TestTrue(TEXT("in, at the start of the first ring"), Digger.IsInMaze() && IsAt(0, Built.GetMaze().Ring[0].Start) && Digger.IsAtMazeExit());
	TestTrue(TEXT("a save keeps the place in the pit"), Digger.GetSpotToKeep().GetLocation().Equals(Pithole, 1));

	Digger.GetLegs().SetMovementMode(MOVE_Falling);
	Digger.GetLegs().Set(EKraterDoing::Jets, true);
	const bool bJets = Digger.GetLegs().IsJetting();
	Digger.GetLegs().Set(EKraterDoing::Jets, false);
	Digger.GetLegs().DisableMovement();
	TestFalse(TEXT("no jetpack in here"), bJets);
	const double Fuel = Digger.GetFuel().Full, Charge = Digger.GetBattery().Full;
	Pit.Run(3);
	TestTrue(TEXT("nothing burns"), Digger.GetFuel().Full == Fuel && Digger.GetBattery().Full == Charge);
	TestTrue(TEXT("the first cell is lit"), Work.HasSeen(0, Built.GetMaze().Ring[0].Start));

	GoTo(3, 0);
	Pit.Run(0.2);
	TestTrue(TEXT("who gets behind a shut door is taken back"), IsAt(0, Built.GetMaze().Ring[0].Start));
	for (int32 Ring = 0; Ring < FKraterMaze::Rings; Ring++)
	{
		const FKraterMazeRing& Mine = Built.GetMaze().Ring[Ring];
		if (!Mine.Switches.IsEmpty())
		{
			const int32 Switch = Mine.Switches[0];
			GoTo(Ring, (Switch + Mine.Count / 2) % Mine.Count);
			Digger.ServerPress(Ring, Switch);
			TestFalse(TEXT("too far from the switch"), Work.IsFlipped(Ring));
			GoTo(Ring, Switch);
			TestTrue(TEXT("the switch is in reach"), Digger.GetSwitchInReach().IsSet());
			Digger.Use();
			TestTrue(TEXT("pressed"), Work.IsFlipped(Ring));
			Digger.ServerPress(Ring, Mine.Door);
			TestTrue(TEXT("no switch there"), Work.IsFlipped(Ring));
		}
		GoTo(Ring, (Mine.Start + 3) % Mine.Count);
		TestTrue(TEXT("the way can be shown"), Built.GetWait() > 0 || const_cast<AKraterMaze&>(Built).ShowWay({ Ring, Mine.Start }));
		Digger.TakeDown();
		TestTrue(TEXT("X leads to the start of the ring"), IsAt(Ring, Mine.Start));
		GoTo(Ring, Mine.Door);
		Pit.Run(0.2);
		TestEqual(TEXT("the door opens"), Work.Done, Ring + 1);
	}
	TestFalse(TEXT("the last door alone does not break the seal"), Work.IsSealBroken());
	Digger.SetActorLocation(FKraterMazeShape::ToWorld(FVector(1, 0, Shape.GetFloor(FKraterMaze::Rings) + 0.9)));
	Pit.Run(0.2);
	TestTrue(TEXT("under the heart"), Built.IsAtHeart(Digger.GetActorLocation()) && Digger.IsAtMazeExit());
	TestTrue(TEXT("which breaks it"), Work.IsSealBroken());
	Digger.Use();
	TestTrue(TEXT("out, to where one came from"), Digger.GetActorLocation().Equals(Pithole, 60) && !Digger.IsInMaze());
	Digger.FaceRotation(Digger.GetControlRotation(), 0.01f);
	TestTrue(TEXT("who went in looking down stands upright"), Digger.GetControlRotation().Pitch != 0 && Digger.GetActorUpVector().Equals(FVector::UpVector, 0.001));
	Digger.EnterMaze();
	TestTrue(TEXT("and in again under the heart"), Built.IsAtHeart(Digger.GetActorLocation()));
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMazeAllTest, "Krater.Maze.TheSealWaitsForEverybody", KraterTest::Kind)
bool FKraterMazeAllTest::RunTest(const FString& Parameters)
{
	KraterTest::FPit Pit;
	AKraterDigger& One = Pit.Join();
	AKraterDigger& Two = Pit.Join();
	AKraterDigger& Three = Pit.Join();
	const AKraterMaze& Built = *One.GetMaze();
	const FKraterMazeShape& Shape = Built.GetShape();
	FKraterMazeWork& Work = Pit.Crew().Maze;
	const auto GoToHeart = [&](AKraterDigger& Who, double Aside)
	{
		Who.SetActorLocation(FKraterMazeShape::ToWorld(FVector(Aside, 0, Shape.GetFloor(FKraterMaze::Rings) + 0.9)));
		Pit.Run(0.2);
	};
	Work.Done = FKraterMaze::Rings; // the first one opens every door
	One.EnterMaze();
	GoToHeart(One, 1);
	TestTrue(TEXT("one of three is there"), !Work.IsSealBroken() && Built.CountAtHeart() == FIntPoint(1, 3));
	One.Use();
	Pit.Run(0.2);
	TestTrue(TEXT("who has been there may leave"), !One.IsInMaze() && Built.CountAtHeart() == FIntPoint(1, 3));

	Two.EnterMaze();
	TestTrue(TEXT("a friend begins at the first ring, whatever doors are open"), Built.Find(Two.GetActorLocation()) == FKraterMazeShape::FSpot{ 0, Built.GetMaze().Ring[0].Start });
	Two.SetActorLocation(FKraterMazeShape::ToWorld(Shape.GetCell({ 3, Built.GetMaze().Ring[3].Start }) + FVector(0, 0, 0.9)));
	Pit.Run(0.2);
	Two.ServerMaze(EKraterMazeWish::Leave);
	Two.EnterMaze();
	TestTrue(TEXT("and goes on where they were"), Built.Find(Two.GetActorLocation()) == FKraterMazeShape::FSpot{ 3, Built.GetMaze().Ring[3].Start });
	GoToHeart(Two, -1);
	TestTrue(TEXT("two of three"), !Work.IsSealBroken() && Built.CountAtHeart() == FIntPoint(2, 3));
	Three.GetController()->Destroy();
	Pit.Run(0.2);
	TestTrue(TEXT("nobody waits for who has left the game"), Work.IsSealBroken());
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMazeOldTest, "Krater.Maze.AnOldDigKeepsWhatOneWalkedForAll", KraterTest::Kind)
bool FKraterMazeOldTest::RunTest(const FString& Parameters)
{
	const KraterTest::FTrial Trial;
	for (const bool bOld : { false, true })
	{
		{
			KraterTest::FPit Pit;
			Pit.Join();
			Pit.Crew().Maze.Done = FKraterMaze::Rings;
			Pit.Crew().Maze.bForAll = !bOld;
			Pit.EndPlayInTestWorld();
			Pit.ForwardErrorMessages(this);
		}
		AddExpectedMessagePlain(TEXT("Nobody takes what was kept of /Script/Krater.KraterDigger"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 0); // the host joins later here
		KraterTest::FPit Pit;
		TestEqual(bOld ? TEXT("the last door broke the seal then") : TEXT("now it waits for the heart"), Pit.Crew().Maze.IsSealBroken(), bOld);
		TestTrue(TEXT("and from now on it is as it is now"), Pit.Crew().Maze.bForAll);
		Pit.EndPlayInTestWorld();
		Pit.ForwardErrorMessages(this);
		Trial.Forget();
	}
	return true;
}

#endif
