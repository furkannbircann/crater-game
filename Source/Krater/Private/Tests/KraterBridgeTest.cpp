#include "KraterBridgeWork.h"
#include "KraterField.h"
#include "KraterSite.h"
#include "KraterTestPit.h"
#include "KraterTuning.h"

using KraterTest::FPit;

namespace
{
	bool NothingBlocks(const FVector2D&) { return false; }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterBridgeSpotTest, "Krater.Bridge.StandsOnBothRimsAndStopsAlongThePit", KraterTest::Kind)
bool FKraterBridgeSpotTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const FVector Away(0, 0, 0);
	int32 Good = 0;
	for (int32 Along = 0; Along < KraterRing::Length; Along++)
	{
		FVector2D Inward;
		const FKraterHoistSpot Spot = FKraterBridgeWork::Plan(KraterRing::At(Along, Inward), Tune, NothingBlocks);
		if (FKraterBridgeWork::Problem(Spot, Away, {}))
		{
			continue;
		}
		Good++;
		TestTrue(TEXT("the other foot stands off the claim too"), FKraterBridgeWork::GetFarFoot(Spot).GetAbsMax() - 1.2 > FKraterField::Rim);
		TestTrue(TEXT("on the opposite rim"), FVector2D::Distance(FKraterBridgeWork::GetFarFoot(Spot), Spot.Stand) > 50);
		TestTrue(TEXT("the bucket begins near the middle"), FMath::Min(FMath::Abs(Spot.Bucket.X), FMath::Abs(Spot.Bucket.Y)) <= Tune.BridgeStep);
	}
	TestTrue(FString::Printf(TEXT("%d places are free"), Good), Good > 100);

	const FKraterHoistSpot Spot = FKraterBridgeWork::Plan(FVector2D(27, -5), Tune, NothingBlocks);
	TestNull(TEXT("a free place"), FKraterBridgeWork::Problem(Spot, FVector(31, -5, 0), {}));
	TestNotNull(TEXT("its other foot in front of the furnace"), FKraterBridgeWork::Problem(FKraterBridgeWork::Plan(FVector2D(2, 27), Tune, NothingBlocks), Away, {}));
	TestNotNull(TEXT("its other foot beside a machine"), FKraterBridgeWork::Problem(Spot, Away, { FKraterBridgeWork::GetFarAlong(Spot) + 3 }));
	TestNotNull(TEXT("its post on top of the player"), FKraterBridgeWork::Problem(Spot, FVector(FKraterBridgeWork::GetPost(Spot), 0), {}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterBridgeStopTest, "Krater.Bridge.EveryPressMovesItOneFreeStopAndItWaitsAtTheEnds", KraterTest::Kind)
bool FKraterBridgeStopTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FKraterHoistSpot Spot = FKraterBridgeWork::Plan(FVector2D(27, -5), Tune, NothingBlocks);
	FKraterHoistWork Work;
	bool bBack = false;
	const double First = Spot.Bucket.X;
	TestTrue(TEXT("a press"), FKraterBridgeWork::Advance(Spot, Work, bBack, Tune, NothingBlocks));
	TestEqual(TEXT("moves it one step away from the post"), First - Spot.Bucket.X, double(Tune.BridgeStep), 0.001);
	TSet<int32> Seen;
	int32 Turns = 0;
	for (int32 N = 0; N < 100; N++)
	{
		if (!FKraterBridgeWork::Advance(Spot, Work, bBack, Tune, NothingBlocks))
		{
			bBack = !bBack;
			Turns++;
		}
		Seen.Add(FMath::RoundToInt32(Spot.Bucket.X * 10));
		TestTrue(TEXT("on the claim"), Spot.Bucket.GetAbsMax() + 1 <= FKraterField::Edge + 0.001 && FMath::IsNearlyEqual(Spot.Bucket.Y, -5, 0.001));
	}
	TestEqual(TEXT("it comes to every stop"), Seen.Num(), FKraterBridgeWork::GetStops(Tune).Num());
	TestTrue(TEXT("and waits at both ends until it is turned"), Turns >= 4);

	// A shaker in the middle of the line, and a drill right under a stop
	FKraterSite Site;
	Site.Shakers = { FVector(0, -5, -3) };
	const auto Blocked = [&Site](const FVector2D& Place) { return Site.BucketProblem(Place) != nullptr; };
	Spot = FKraterBridgeWork::Plan(FVector2D(27, -5), Tune, Blocked);
	TestFalse(TEXT("it does not begin on a shaker"), Blocked(Spot.Bucket));
	Site.Bores = { FVector(Spot.Bucket, -4) };
	const FVector2D Bore = Spot.Bucket;
	bool bCameBack = false;
	for (int32 N = 0; N < 100; N++)
	{
		bBack = FKraterBridgeWork::Advance(Spot, Work, bBack, Tune, Blocked) ? bBack : !bBack;
		TestFalse(TEXT("nothing is under it that it would hit"), Blocked(Spot.Bucket));
		bCameBack |= Spot.Bucket.Equals(Bore, 0.01);
	}
	TestTrue(TEXT("right over a drill is a stop"), bCameBack);
	TestFalse(TEXT("with no free stop it stays"), FKraterBridgeWork::Advance(Spot, Work, bBack, Tune, [](const FVector2D&) { return true; }));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterBridgeWorkTest, "Krater.Bridge.AMoveNeverJumpsAndLosesNothing", KraterTest::Kind)
bool FKraterBridgeWorkTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const FKraterHoistPower Power = FKraterHoistPower::Bridge(1, Tune);
	FKraterHoistSpot Spot = FKraterBridgeWork::Plan(FVector2D(27, -5), Tune, NothingBlocks);
	FKraterHoistWork Work;
	FKraterLoad Bag = { 4000, 900 };
	bool bBack = false, bTook = false;
	const double Seconds = 1.0 / 60;
	double Boom = FVector2D::Distance(Spot.Stand, Spot.Bucket), Was = Work.GetOut(Boom);
	for (int32 N = 0; N < 60 * 240; N++)
	{
		if (N % 397 == 0) // in whatever it is doing
		{
			bBack = FKraterBridgeWork::Advance(Spot, Work, bBack, Tune, NothingBlocks) ? bBack : !bBack;
			Boom = FVector2D::Distance(Spot.Stand, Spot.Bucket);
		}
		FKraterLoad* Bags[] = { &Bag };
		const double Low = Work.Height;
		bTook |= !Work.Run(Seconds, -20, Power, Bags, Tune, Boom).Took.IsEmpty();
		const double Out = Work.GetOut(Boom);
		if (FMath::Abs(Out - Was) > Power.Speed * Seconds * 1.3 || (FMath::Abs(Out - Was) > 0.001 && Low < FKraterHoistWork::Top - 0.001) || !FMath::IsNearlyEqual(Bag.Kg + Work.Load.Kg + Work.Hopper.Kg, 4000, 0.1))
		{
			AddError(FString::Printf(TEXT("after %.2f s in state %d: from %.2f to %.2f m, %.2f m high, %.2f kg in all"), N * Seconds, Work.State, Was, Out, Low, Bag.Kg + Work.Load.Kg + Work.Hopper.Kg));
			return false;
		}
		Was = Out;
	}
	TestTrue(TEXT("it took from the bag between the moves"), bTook);
	TestTrue(FString::Printf(TEXT("%.0f kg came to the rim"), Work.Hopper.Kg), Work.Hopper.Kg > 1000);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterBridgeSiteTest, "Krater.Bridge.NothingCrossesItAndNoLaserBurnsIt", KraterTest::Kind)
bool FKraterBridgeSiteTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const FKraterField Field = KraterTest::MakeGround();
	const auto BeamOf = [](const FKraterHoistSpot& Spot) { return FKraterBeam{ Spot.Stand, FKraterBridgeWork::GetFarFoot(Spot) }; };
	const FKraterBeam Bridge = BeamOf(FKraterBridgeWork::Plan(FVector2D(27, -5), Tune, NothingBlocks));
	const FKraterHoistSpot Hoist = FKraterHoistSpot::Plan(FVector2D(12, -27), 0, Tune), Side = FKraterHoistSpot::Plan(FVector2D(-10, 27), 0, Tune);
	FKraterSite Site;
	TestNull(TEXT("an empty pit"), Site.BridgeProblem(Bridge));
	Site.Booms = { { Hoist.Stand, Hoist.Bucket } };
	TestNull(TEXT("a boom that ends before it"), Site.BridgeProblem(Bridge));
	TestNotNull(TEXT("a boom across it"), Site.BridgeProblem(BeamOf(FKraterBridgeWork::Plan(FVector2D(27, -18), Tune, NothingBlocks))));
	Site.Booms.Empty();
	Site.Bridges = { Bridge };
	TestNotNull(TEXT("another bridge across it"), Site.BridgeProblem(BeamOf(FKraterBridgeWork::Plan(FVector2D(12, -27), Tune, NothingBlocks))));
	TestNull(TEXT("another one beside it"), Site.BridgeProblem(BeamOf(FKraterBridgeWork::Plan(FVector2D(27, 10), Tune, NothingBlocks))));
	TestNull(TEXT("a hoist whose boom ends before it"), Site.BoomProblem({ Side.Stand, Side.Bucket }));
	TestNotNull(TEXT("a hoist whose boom goes through it"), Site.BoomProblem({ FVector2D(12, -12), FVector2D(12, 0) }));
	TestNotNull(TEXT("no laser under it"), Site.PlaceLaser(Field, FVector(4, -6, 1), FVector(20, 20, 0)).Problem);
	TestNull(TEXT("a laser beside it"), Site.PlaceLaser(Field, FVector(4, 6, 1), FVector(20, 20, 0)).Problem);
	Site.Bridges.Empty();
	Site.Lasers = { FVector(4, -6, 0) };
	TestNotNull(TEXT("no bridge through a laser"), Site.BridgeProblem(Bridge));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterHoistSwingTest, "Krater.Hoist.ItsBoomSwingsWhileItStandsAndLosesNothing", KraterTest::Kind)
bool FKraterHoistSwingTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FPit Pit;
	AKraterGameState& Crew = Pit.Crew();
	Pit.BuildOne(EKraterMachine::Hoist);
	AKraterHoist& Hoist = *Crew.Hoists[0];
	AKraterDigger& Digger = Pit.Join();
	const FKraterHoistSpot Was = Hoist.GetSpot();
	Digger.SetActorLocation(FVector(Was.Bucket * 100, 110));
	const_cast<FKraterLoad&>(Digger.GetBag()) = { 60, 60 };
	Pit.Run(4);
	const double Taken = 60 - Digger.GetBag().Kg;
	TestTrue(TEXT("the bucket has something in it"), Taken > 5);
	Hoist.GetHopper() = { 100, 100 };
	Digger.SetActorLocation(FVector(Was.Hopper * 100, 110) + FVector(0, -190, 0));
	TestTrue(TEXT("one stands at its hopper"), Digger.GetHopperInReach() == &Hoist);

	Digger.Swing();
	TestEqual(TEXT("the boom is to go to the next side"), Hoist.GetSpot().BoomTurn, double(Tune.HoistTurn), 0.01);
	FVector Before = Hoist.GetBucketPlace();
	for (int32 N = 0; N < 200; N++)
	{
		Pit.Run(0.1);
		const FVector Now = Hoist.GetBucketPlace();
		TestTrue(TEXT("the bucket never jumps"), FVector::Dist(Now, Before) < 90);
		TestTrue(TEXT("and does not go aside before it is up"), FVector::Dist2D(Now, Before) < 1 || Now.Z > 300);
		Before = Now;
	}
	TestEqual(TEXT("it stands where it stood"), Hoist.GetSpot().Along, Was.Along);
	TestEqual(TEXT("nothing is lost"), Hoist.GetHopper().Kg, 100 + Taken, 0.5);
	TestTrue(TEXT("nothing came back into the stock"), Crew.Stock.Held[EKraterMachine::Hoist] == 0 && Crew.Hoists.Num() == 1);

	const_cast<FKraterLoad&>(Digger.GetBag()) = { 30, 30 };
	Digger.SetActorLocation(FVector(Hoist.GetSpot().Bucket * 100, 110));
	Pit.Run(15);
	TestEqual(TEXT("it works at its new place"), Digger.GetBag().Kg, 0.0, 0.5);

	// The next side is the other one, and there a shaker stands under the bucket: it goes on to the middle
	const FKraterHoistSpot Left = FKraterHoistSpot::Plan(Was.Hopper, -1, Tune);
	Pit.Build(Crew.Shakers, FKraterStand::On(Pit.Ground().GetField(), FVector(Left.Bucket, 1), {}));
	Digger.SetActorLocation(FVector(Was.Hopper * 100, 110) + FVector(0, -190, 0));
	Digger.Swing();
	TestEqual(TEXT("past the side that is taken"), Hoist.GetSpot().BoomTurn, 0.0, 0.01);
	Pit.Build(Crew.Shakers, FKraterStand::On(Pit.Ground().GetField(), FVector(FKraterHoistSpot::Plan(Was.Hopper, 1, Tune).Bucket, 1), {}));
	Digger.Swing();
	TestEqual(TEXT("with both sides taken it stays"), Hoist.GetSpot().BoomTurn, 0.0, 0.01);
	TestTrue(TEXT("and says why"), Digger.GetNotice().Contains(TEXT("sarsıcı")));

	Digger.SetActorLocation(FVector(0, 0, 110));
	Digger.ServerSwing(&Hoist);
	TestEqual(TEXT("from far away it does not listen"), Hoist.GetSpot().BoomTurn, 0.0, 0.01);
	TestFalse(TEXT("a bridge crane has no boom"), KraterTest::BuildBridge(*Pit.GetTestWorld())->CanSwing());
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterBridgeRimTest, "Krater.Bridge.BringsTheGroundToTheRimAndTheBeltTakesIt", KraterTest::Kind)
bool FKraterBridgeRimTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	AKraterGameState& Crew = Pit.Crew();
	AKraterBridge& Bridge = *KraterTest::BuildBridge(*Pit.GetTestWorld());
	AKraterDigger& Digger = Pit.Join();
	Digger.SetActorLocation(FVector(Bridge.GetSpot().Bucket * 100, 110));
	const_cast<FKraterLoad&>(Digger.GetBag()) = { 90, 90 };
	Pit.Run(20);
	TestEqual(TEXT("out of the bag"), Digger.GetBag().Kg, 0.0, 0.5);
	TestEqual(TEXT("into the hopper at the rim"), Bridge.GetHopper().Kg, 90.0, 0.5);
	TestEqual(TEXT("which has no belt yet"), Crew.GetHoppersWithoutBelt(), 1);
	TestTrue(TEXT("so one more is of use"), Crew.HasUseForBelt());
	const double Money = Crew.Money, Along = Bridge.GetSpot().Along;
	Crew.Belt.Lines[FKraterBelts::SideOf(Along)].Lay(FKraterBelts::WayOf(Along));
	Pit.Run(90);
	TestEqual(TEXT("the belt empties it"), Bridge.GetHopper().Kg, 0.0, 0.5);
	TestTrue(TEXT("and the furnace pays"), Crew.Money > Money + 80);

	const FVector2D Post = FKraterBridgeWork::GetPost(Bridge.GetSpot());
	Digger.SetActorLocation(FVector(Post * 100, 110) + FVector(100, 0, 0));
	TestTrue(TEXT("the post is in reach"), Digger.GetPostInReach() == &Bridge);
	const double Was = Bridge.GetStop();
	// Both are on its panel, a hand apart, and it looks away from the pit: the switch is on the left
	const FVector Middle = FVector(Post * 100, 112), Eye = Digger.GetPawnViewLocation(), Left = Bridge.GetActorRotation().RotateVector(FVector(15, 0, 0));
	TestTrue(TEXT("one looks at the panel"), Bridge.IsPanelAimed(Eye, (Middle - Eye).GetSafeNormal()));
	TestFalse(TEXT("or past it"), Bridge.IsPanelAimed(Eye, Bridge.GetActorRotation().RotateVector(FVector(0, 1, 0))));
	TestTrue(TEXT("one looks at the switch"), Bridge.IsSwitchAimed(Eye, (Middle + Left - Eye).GetSafeNormal()));
	TestFalse(TEXT("or at the button"), Bridge.IsSwitchAimed(Eye, (Middle - Left - Eye).GetSafeNormal()));
	const auto PressAt = [&](const FVector& Place)
	{
		Digger.GetController()->SetControlRotation((Place - Eye).Rotation());
		Pit.Run(0.2);
		Digger.Use();
	};
	PressAt(Middle - Left);
	TestEqual(TEXT("a press sends it on"), Bridge.GetStop(), Was + GetDefault<UKraterTuning>()->BridgeStep, 0.01);
	PressAt(Middle + Left);
	TestTrue(TEXT("the switch turns"), Bridge.IsTurned());
	TestEqual(TEXT("and moves nothing"), Bridge.GetStop(), Was + GetDefault<UKraterTuning>()->BridgeStep, 0.01);
	PressAt(Middle - Left);
	TestEqual(TEXT("then a press brings it back"), Bridge.GetStop(), Was, 0.01);
	Digger.TakeDown();
	TestTrue(TEXT("it can be taken down at the post"), Crew.Hoists.IsEmpty() && Crew.Stock.Held[EKraterMachine::Bridge] == 1);
	Pit.ForwardErrorMessages(this);
	return true;
}
