#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "KraterTestPit.h"
#include "KraterCore.h"
#include "KraterCoreWork.h"
#include "KraterDay.h"
#include "KraterTinyWork.h"
#include "KraterMaze.h"
#include "KraterMovement.h"
#include "KraterRobot.h"
#include "KraterStation.h"
#include "KraterTuning.h"

using KraterTest::FPit;
using EState = FKraterCoreWork::EState;

// The core of the world: docs/superpowers/specs/2026-12-27-labyrinth-design.md, "Çekirdek: kurallar"
namespace
{
	/** Lets a player in who hangs beside the core, so that its room is there. */
	AKraterDigger& JoinAtCore(FPit& Pit)
	{
		AKraterDigger& Digger = Pit.Join();
		Digger.SetActorLocation(FVector(180, 0, -6600));
		Pit.Run(0.2);
		return Digger;
	}

	AKraterCore& CoreOf(const FPit& Pit) { return *CastChecked<AKraterCore>(UGameplayStatics::GetActorOfClass(Pit.GetTestWorld(), AKraterCore::StaticClass())); }
	/** Puts a player's middle this far beside the core, in centimetres. */
	void GoTo(AKraterDigger& Digger, const FPit& Pit, double Aside) { Digger.SetActorLocation(CoreOf(Pit).GetMiddle() + FVector(Aside, 0, 20)); }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterCoreRoomTest, "Krater.Core.TheRoomIsClosedAndKeepsAwayFromMachines", KraterTest::Kind)
bool FKraterCoreRoomTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const FVector Middle = FKraterCoreWork::ChooseRoom({}, Tune);
	TestEqual(TEXT("in the middle of the pit"), Middle, FVector(0, 0, -Tune.CoreDepth));
	const FVector Aside = FKraterCoreWork::ChooseRoom({ FVector(1, 1, -40) }, Tune);
	TestTrue(TEXT("away from a machine"), FVector::Dist2D(Aside, FVector(1, 1, 0)) >= Tune.CoreClear);
	const FVector Crowded = FKraterCoreWork::ChooseRoom({ FVector(0, 0, -20), FVector(8, 1, -20), FVector(-8, 1, -20), FVector(0, 8.5, -20), FVector(0, -11, -20) }, Tune);
	TestEqual(TEXT("as far from them as there is"), Crowded, FVector(0, -Tune.CoreAside, -Tune.CoreDepth));

	FKraterField Field = KraterTest::MakeGround();
	TestEqual(TEXT("it lies in void glass"), Field.LayerAt(Middle), int32(EKraterLayer::VoidGlass));
	Field.Dig(FKraterCoreWork::CutRoom(Middle, Tune));
	FKraterCoreWork Work;
	Work.Find(Field, Middle);
	TestTrue(TEXT("there is room for a player beside the core"), Field.Sample(Middle + FVector(2, 0, 0)) < 0 && Field.Sample(Middle + FVector(0, -2, 0)) < 0);
	TestTrue(TEXT("and none beyond it"), Field.Sample(Middle + FVector(0, 0, Tune.CoreRoom + 1)) > 0 && Field.Sample(Middle + FVector(Tune.CoreRoom + 1, 0, 0)) > 0);
	TestTrue(TEXT("its floor is over the bedrock"), Work.Place.Z < Middle.Z - 2 && Work.Place.Z >= -FKraterField::BedDepth);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterCoreRulesTest, "Krater.Core.ItIsSealedFirstAndFallsWithTheGround", KraterTest::Kind)
bool FKraterCoreRulesTest::RunTest(const FString& Parameters)
{
	FKraterField Field = KraterTest::MakeGround();
	FKraterCoreWork Work;
	TestFalse(TEXT("nobody takes what nobody has found"), Work.CanTake(true));
	Work.State = EState::Waits;
	TestTrue(TEXT("only once the seal is broken"), !Work.CanTake(false) && Work.CanTake(true));
	Work.Take(nullptr);
	TestFalse(TEXT("not out of a hand"), Work.CanTake(true));

	const FVector Feet(3, 3, Field.TopAt(3, 3));
	Work.PutDown(Field, Feet, FVector(1, 0, 0));
	TestTrue(TEXT("before the feet, on the ground"), Work.Place.X > 3.5 && FMath::Abs(Field.Sample(Work.Place)) < 0.1);
	TestTrue(TEXT("from there it can always be taken"), Work.CanTake(false));
	TestFalse(TEXT("it lies still"), Work.Settle(Field));
	Field.Dig({ Work.Place - FVector(0, 0, 1), 2, EKraterLayer::VoidGlass });
	const double Was = Work.Place.Z;
	TestTrue(TEXT("it falls when the ground goes"), Work.Settle(Field) && Work.Place.Z < Was - 1.5 && FMath::Abs(Field.Sample(Work.Place)) < 0.1);
	TestFalse(TEXT("once"), Work.Settle(Field));

	const FVector Cave(-6, 0, -20);
	Field.Dig({ Cave, 1.4f, EKraterLayer::VoidGlass });
	const FVector Floor(Cave.X, Cave.Y, Field.TopAt(Cave.X, Cave.Y, Cave.Z));
	Work.PutDown(Field, Floor + FVector(0.7, 0, 0.2), FVector(1, 0, 0));
	TestTrue(TEXT("never into a wall"), Field.Sample(Work.Place + FVector(0, 0, 0.3)) < 0);
	Work.State = EState::Stands;
	TestTrue(TEXT("the stand keeps it"), !Work.CanTake(true) && !Work.Settle(Field));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterCoreCarryTest, "Krater.Core.APlayerFreesItAndCarriesItToTheStand", KraterTest::Kind)
bool FKraterCoreCarryTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FPit Pit;
	FKraterCoreWork& Work = Pit.Crew().Core;
	AKraterDigger& Digger = Pit.Join();
	Pit.Run(0.3);
	TestEqual(TEXT("from the camp there is nothing"), int32(Work.State), int32(EState::Hidden));
	Digger.SetActorLocation(FVector(180, 0, -6600));
	Pit.Run(0.2);
	TestEqual(TEXT("near it is there"), int32(Work.State), int32(EState::Waits));
	Pit.Run(0.1);
	TestTrue(TEXT("and who stands before it has found it"), Work.bFound);
	{
		FPit Above;
		AKraterDigger& Other = Above.Join();
		Other.SetActorLocation(FVector(180, 0, 1000 - 100 * Tune.CoreDepth));
		Above.Run(0.2);
		TestTrue(TEXT("with rock between them it is there, but nobody has found it"), Above.Crew().Core.State == EState::Waits && !Above.Crew().Core.bFound);
	}

	Digger.ServerCore(true);
	TestEqual(TEXT("sealed"), int32(Work.State), int32(EState::Waits));
	GoTo(Digger, Pit, 900);
	Digger.ServerMaze(EKraterMazeWish::Enter);
	TestFalse(TEXT("too far to go in"), Digger.IsInMaze());
	GoTo(Digger, Pit, 150);
	Digger.ServerMaze(EKraterMazeWish::Enter);
	TestTrue(TEXT("in"), Digger.IsInMaze());
	Pit.Crew().Maze.Break();
	Digger.ServerMaze(EKraterMazeWish::Leave);
	TestTrue(TEXT("and back beside it"), CoreOf(Pit).IsInReach(Digger.GetActorLocation()));

	const float Speed = Digger.GetLegs().GetMaxSpeed(), Home = Digger.GetWayHome();
	Digger.ServerCore(true);
	TestTrue(TEXT("taken"), Digger.IsCarrying());
	TestTrue(TEXT("slower"), FMath::IsNearlyEqual(Digger.GetLegs().GetMaxSpeed(), Speed * Tune.CoreSpeed, 0.1f));
	TestTrue(TEXT("the way home takes more"), Digger.GetWayHome() > Home || Home >= 1);
	const TArray<float> Before = Pit.Ground().GetField().GetDensity();
	Digger.ServerBite(Digger.GetPawnViewLocation(), FVector(0, 0, -1));
	TestTrue(TEXT("both hands are full"), Pit.Ground().GetField().GetDensity() == Before);

	const auto Burnt = [&]
	{
		Digger.SetFuel({});
		Pit.Run(4);
		return 1.0 - Digger.GetFuel().Full;
	};
	const double Heavy = Burnt();
	Digger.ServerCore(false);
	TestTrue(TEXT("put down"), !Digger.IsCarrying() && Work.State == EState::Lies);
	TestTrue(FString::Printf(TEXT("%.2f times the fuel"), Heavy / Burnt()), FMath::IsNearlyEqual(Heavy / Burnt(), double(Tune.CoreFuel), 0.03));

	GoTo(Digger, Pit, 100);
	Digger.ServerCore(true);
	FKraterFuel Dry;
	Dry.Full = 0.0001f;
	Digger.SetFuel(Dry);
	Pit.Run(0.5);
	TestTrue(TEXT("who runs dry leaves it there"), Digger.GetFuel().IsOut() && !Digger.IsCarrying() && Work.State == EState::Lies && Work.Place.Z < -50);
	Pit.Run(Tune.FuelSleep + 0.5);
	Digger.SetFuel({});

	AKraterDigger& Friend = Pit.Join();
	GoTo(Friend, Pit, 100);
	Friend.ServerCore(true);
	TestTrue(TEXT("somebody else takes it"), Friend.IsCarrying());
	GoTo(Digger, Pit, 100);
	Digger.ServerCore(true);
	TestTrue(TEXT("not out of their hands"), Friend.IsCarrying() && !Digger.IsCarrying());
	Friend.SetActorLocation(FVector(1500, 1500, 400));
	Pit.Run(0.3);
	Friend.Destroy();
	Pit.Run(0.3);
	TestTrue(TEXT("who leaves lets it fall"), Work.State == EState::Lies && FMath::Abs(Work.Place.X - 15) < 1 && FMath::Abs(Pit.Ground().GetField().Sample(Work.Place)) < 0.2);

	GoTo(Digger, Pit, 100);
	Digger.ServerCore(true);
	Digger.SetActorLocation(AKraterCore::GetSeat() + FVector(0, 130, 0));
	Pit.Run(0.2);
	TestTrue(TEXT("the stand is seen"), Digger.GetCoreInSight() != nullptr);
	Digger.Use();
	TestTrue(TEXT("it stands"), Work.State == EState::Stands && !Digger.IsCarrying());
	Digger.ServerCore(true);
	TestFalse(TEXT("for good"), Digger.IsCarrying());
	TestTrue(TEXT("nothing else is offered to who looks into it"), !Digger.GetPlaceInSight());
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterCoreGateTest, "Krater.Core.TheGateLetsNoCoreThrough", KraterTest::Kind)
bool FKraterCoreGateTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	const FVector Hall(0, 14, -56);
	Pit.Ground().Dig({ Hall, 6, EKraterLayer::VoidGlass });
	AKraterGate* Gate = Pit.Build(Pit.Crew().Gates, FKraterStand::On(Pit.Ground().GetField(), Hall, FKraterGateWork::Bulk()));
	AKraterDigger& Digger = Pit.Join();
	const auto Walk = [&]
	{
		Gate->Open();
		for (const double Along : { 80, 30, -30 })
		{
			Digger.SetActorLocation(Gate->GetEnd(AKraterGate::InPit).TransformPosition(FVector(0, Along, 105)));
			Pit.Run(0.1);
		}
	};
	Pit.Crew().Core.Take(&Digger);
	Walk();
	TestTrue(TEXT("with the core one stays here"), Digger.IsCarrying() && Digger.GetDepth() > 40);
	Digger.LetCoreGo();
	Digger.SetActorLocation(Gate->GetEnd(AKraterGate::InPit).TransformPosition(FVector(0, 300, 105)));
	Pit.Run(0.1);
	Walk();
	TestTrue(TEXT("without it one is in the camp"), Digger.GetDepth() < 1);
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterCoreOldTest, "Krater.Core.AnOldDigHasItToo", KraterTest::Kind)
bool FKraterCoreOldTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	for (double Z = -50; Z > -61; Z -= 2) // the ground there has long gone, and a shaker stands in the middle
	{
		Pit.Ground().Dig({ FVector(0, 0, Z), 7, EKraterLayer::VoidGlass });
	}
	Pit.Build(Pit.Crew().Shakers, FKraterStand::On(Pit.Ground().GetField(), FVector(0, 0, -52), {}));
	JoinAtCore(Pit);
	const FKraterCoreWork& Work = Pit.Crew().Core;
	TestEqual(TEXT("it is there"), int32(Work.State), int32(EState::Waits));
	TestTrue(TEXT("beside the machine"), Work.Place.Size2D() >= GetDefault<UKraterTuning>()->CoreClear);
	TestTrue(TEXT("over the floor"), Pit.Ground().GetField().Sample(Work.Place + FVector(0, 0, 1.3)) < 0 && Work.Place.Z >= -FKraterField::BedDepth);
	Pit.Run(0.5); // the golden seal makes its floor flat a moment later
	const TArray<float> Before = Pit.Ground().GetField().GetDensity();
	Pit.Run(1);
	TestTrue(TEXT("one room, once"), Pit.Ground().GetField().GetDensity() == Before);
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterCoreSaveTest, "Krater.Core.ASaveHasItWhereItWas", KraterTest::Kind)
bool FKraterCoreSaveTest::RunTest(const FString& Parameters)
{
	const KraterTest::FTrial Trial;
	FVector Place;
	{
		FPit Pit;
		AKraterDigger& Digger = JoinAtCore(Pit);
		Pit.Crew().Maze.Break();
		Pit.Crew().Maze.Seen[2] = 5;
		GoTo(Digger, Pit, 150);
		Digger.ServerCore(true);
		Pit.Run(0.2);
		TestTrue(TEXT("in a hand when the game ends"), Digger.IsCarrying());
		Place = Pit.Crew().Core.Place;
		Pit.ForwardErrorMessages(this);
	}
	FPit Pit;
	Pit.Run(0.3);
	const FKraterCoreWork& Work = Pit.Crew().Core;
	TestTrue(TEXT("it lies there"), Work.State == EState::Lies && FVector::Dist2D(Work.Place, Place) < 0.1 && Work.Place.Z < -50);
	TestTrue(TEXT("the seal stays broken"), Pit.Crew().Maze.IsSealBroken() && Pit.Crew().Maze.Seen[2] == 5);
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterTinySaveTest, "Krater.Core.TheSmallRobotMovesWhenASaveOpensWithIt", KraterTest::Kind)
bool FKraterTinySaveTest::RunTest(const FString& Parameters)
{
	const KraterTest::FTrial Trial;
	{
		FPit Pit;
		Pit.Join();
		Pit.Crew().Maze.Break();
		Pit.Crew().Core.State = EState::Stands;
		Pit.Run(6);
		Pit.ForwardErrorMessages(this);
	}
	FPit Pit;
	Pit.Join(); // before the first frame, in which the core opens at once
	Pit.Run(1);
	const AKraterCore& Core = CoreOf(Pit);
	TestTrue(TEXT("open from the start"), Pit.Crew().Core.State == EState::Stands && Core.GetOpen() == 1 && Core.CountTinyRobots() == 1);
	TArray<UKraterRobot*> Robots;
	Core.GetComponents(Robots);
	if (TestEqual(TEXT("one robot"), Robots.Num(), 1))
	{
		TestTrue(TEXT("it moves"), Robots[0]->IsVisible() && Robots[0]->IsComponentTickEnabled());
		TestTrue(TEXT("its shovel is in its hands"), Robots[0]->Holder->GetRelativeLocation().Z > 50);
	}
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterTinyPitTest, "Krater.Core.TheSmallWorldIsThePlayersPit", KraterTest::Kind)
bool FKraterTinyPitTest::RunTest(const FString& Parameters)
{
	FKraterField Field = KraterTest::MakeGround();
	FKraterTinyPit Tiny;
	const auto ReadAll = [&]
	{
		Tiny.Begin();
		int32 Turns = 1;
		for (; !Tiny.Read(Field, 10); Turns++) {}
		return Turns;
	};
	TestFalse(TEXT("nothing at first"), Tiny.IsThere() || Tiny.IsReading());
	TestEqual(TEXT("read bit by bit"), ReadAll(), FMath::DivideAndRoundUp(FKraterTinyPit::Side, 10));
	const FVector2D Hole = FKraterTinyPit::ToTiny(FVector(10, -8, 0));
	TestTrue(TEXT("flat before anybody digs"), FMath::Abs(Tiny.HeightAt(Hole.X, Hole.Y) - FKraterTinyPit::Level) < 0.5);

	for (double Z = 0; Z > -30; Z -= 2)
	{
		Field.Dig({ FVector(10, -8, Z), 4, EKraterLayer::VoidGlass });
	}
	Field.Dig({ FVector(-12, 0, -20), 4, EKraterLayer::VoidGlass });
	Tiny.Begin();
	Tiny.Read(Field, 10);
	TestTrue(TEXT("the old one stays until the new one is read"), FMath::Abs(Tiny.HeightAt(Hole.X, Hole.Y) - FKraterTinyPit::Level) < 0.5);
	ReadAll();
	TestTrue(TEXT("the shaft is there"), Tiny.RealAt(Hole.X, Hole.Y) < -28 && Tiny.HeightAt(Hole.X, Hole.Y) < FKraterTinyPit::Level - 10);
	const FVector2D Cave = FKraterTinyPit::ToTiny(FVector(-12, 0, 0)), Other = FKraterTinyPit::ToTiny(FVector(-10, 8, 0));
	TestTrue(TEXT("a cave is not seen from above"), Tiny.RealAt(Cave.X, Cave.Y) > -1.5);
	TestTrue(TEXT("nor is there anything where nobody dug"), Tiny.RealAt(Other.X, Other.Y) > -1.5);

	for (double Z = 0; Z > -62; Z -= 2) // as deep as it goes, all along one side
	{
		for (double Y = -21; Y <= 21; Y += 3)
		{
			Field.Dig({ FVector(21, Y, Z), 3, EKraterLayer::VoidGlass });
		}
	}
	ReadAll();
	const FKraterChunkMesh Mesh = Tiny.Draw();
	bool bInside = true, bUp = true;
	for (const FVector& P : Mesh.Vertices)
	{
		bInside &= P.Size() < FKraterTinyPit::Inside + 0.1 && P.Z < -2.8;
	}
	for (int32 T = 0; T < Mesh.Triangles.Num(); T += 3)
	{
		const FVector& A = Mesh.Vertices[Mesh.Triangles[T]];
		bUp &= FVector::CrossProduct(Mesh.Vertices[Mesh.Triangles[T + 2]] - A, Mesh.Vertices[Mesh.Triangles[T + 1]] - A).Z > -1e-6;
	}
	TestTrue(TEXT("all of it fits in the shell"), bInside);
	TestTrue(TEXT("and is seen from above"), bUp && Mesh.Triangles.Num() > 10000);
	TestTrue(TEXT("every vertex has its textures"), Mesh.UVs.Num() == Mesh.Vertices.Num() && Mesh.Grain.Num() == Mesh.Vertices.Num());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterTinyDiggerTest, "Krater.Core.ASmallRobotDigsAllOverThePit", KraterTest::Kind)
bool FKraterTinyDiggerTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FKraterField Field = KraterTest::MakeGround();
	for (const FVector& Where : { FVector(10, -8, 0), FVector(-9, 6, 0) })
	{
		for (double Z = 0; Z > -30; Z -= 2)
		{
			Field.Dig({ Where + FVector(0, 0, Z), 5, EKraterLayer::VoidGlass });
		}
	}
	FKraterTinyPit Tiny;
	Tiny.Begin();
	Tiny.Read(Field, FKraterTinyPit::Side);
	FKraterTinyDigger Robot;
	FRandomStream Random(7);
	bool bOver = true, bIn = true, bSmooth = true;
	int32 Deep = 0, Flies = 0, Digs = 0, Stints = 0;
	for (int32 N = 0; N < 60 * 60; N++)
	{
		const FVector Was = Robot.Place;
		const bool bDug = Robot.bDigs;
		Robot.Step(Tiny, Tune, Random, 1 / 60.f);
		bOver &= Robot.Place.Z >= Tiny.HeightAt(Robot.Place.X, Robot.Place.Y) - 0.01;
		bIn &= Robot.Place.Size2D() < FKraterTinyPit::Wide * 0.75;
		bSmooth &= N == 0 || FVector::Dist(Was, Robot.Place) < 2; // centimetres in a frame
		Deep += Robot.bDigs && Tiny.RealAt(Robot.Place.X, Robot.Place.Y) < -1.5;
		Digs += Robot.bDigs;
		Flies += Robot.bFlies;
		Stints += Robot.bDigs && !bDug;
	}
	TestTrue(TEXT("never under the ground"), bOver);
	TestTrue(TEXT("nor out of the pit"), bIn);
	TestTrue(TEXT("it does not jump"), bSmooth);
	TestTrue(FString::Printf(TEXT("it digs where the players did: %d of %d"), Deep, Digs), Digs > 600 && Deep > Digs * 0.7);
	TestTrue(FString::Printf(TEXT("in many places: %d"), Stints), Stints > 10);
	TestTrue(TEXT("and flies out of its shafts"), Flies > 60);

	// Somebody drops a crystal into its world: it comes down, stands still and turns to them, and digs on
	while (!Robot.bFlies)
	{
		Robot.Step(Tiny, Tune, Random, 1 / 60.f);
	}
	const FVector Giver(0, 400, 100), Under = Robot.Place;
	bool bFalls = false;
	for (int32 N = 0; N < 5 * 60; N++)
	{
		const FVector Was = Robot.Place;
		Robot.Watch(Tiny, Tune, Giver, 1 / 60.f);
		bFalls |= FVector::Dist(Was, Robot.Place) > 2;
	}
	TestFalse(TEXT("it comes down slowly"), bFalls);
	TestTrue(TEXT("onto the ground right under it"), !Robot.bFlies && FMath::IsNearlyEqual(Robot.Place.Z, Tiny.HeightAt(Under.X, Under.Y), 0.01) && FVector::Dist2D(Robot.Place, Under) < 0.01);
	TestTrue(TEXT("and looks at them"), !Robot.bDigs && FMath::Abs(FRotator::NormalizeAxis(Robot.Yaw - (Giver - Robot.Place).Rotation().Yaw)) < 1);
	Digs = 0;
	for (int32 N = 0; N < 60 * 60; N++)
	{
		Robot.Step(Tiny, Tune, Random, 1 / 60.f);
		Digs += Robot.bDigs;
	}
	TestTrue(TEXT("then it digs on"), Digs > 600);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterTinyCampTest, "Krater.Core.TheSmallWorldFollowsThePitEveryMorning", KraterTest::Kind)
bool FKraterTinyCampTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FPit Pit;
	AKraterGameState& Crew = Pit.Crew();
	const auto SetHour = [&](float Hour) { Crew.DayStart = FKraterDay::Until(Hour, Tune) - Crew.GetServerWorldTimeSeconds(); };
	SetHour(12);
	Pit.Join();
	const AKraterCore& Core = CoreOf(Pit);
	Pit.Run(0.3);
	TestFalse(TEXT("not before the core is found"), Core.GetTiny().IsThere());
	Crew.Maze.Break();
	Crew.Core.State = EState::Stands;
	Pit.Run(6);
	TestTrue(TEXT("there it is"), Core.GetTiny().IsThere() && Core.GetOpen() == 1);
	TestEqual(TEXT("one robot for one player"), Core.CountTinyRobots(), 1);
	AKraterDigger& Friend = Pit.Join();
	Pit.Run(0.2);
	TestEqual(TEXT("two for two"), Core.CountTinyRobots(), 2);
	Friend.Destroy();
	Pit.Run(0.2);
	TestEqual(TEXT("one again"), Core.CountTinyRobots(), 1);

	Pit.Ground().Dig({ FVector(5, 5, -2), 5, EKraterLayer::VoidGlass });
	const FVector2D Hole = FKraterTinyPit::ToTiny(FVector(5, 5, 0));
	Pit.Run(4);
	TestTrue(TEXT("not at once"), Core.GetTiny().RealAt(Hole.X, Hole.Y) > -2);
	Crew.DayStart += (Tune.DayMinutes + Tune.NightMinutes) * 60 - FKraterDay::Until(12, Tune) - 1; // just before the next dawn
	Pit.Run(8);
	TestTrue(TEXT("in the morning"), Core.GetTiny().RealAt(Hole.X, Hole.Y) < -4);
	Pit.ForwardErrorMessages(this);
	return true;
}

#endif
