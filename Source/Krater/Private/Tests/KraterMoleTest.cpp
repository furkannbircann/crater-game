#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "KraterHoistWork.h"
#include "KraterMoleWork.h"
#include "KraterTestGround.h"
#include "KraterUpgrades.h"

namespace
{
	/** A mole without its looks, on the side of the crater across from the furnace. */
	struct FMole
	{
		FKraterField Field = KraterTest::MakeGround();
		FKraterMolePower Power;
		FKraterMoleWork Work;
		FKraterLoad Dug;
		int32 Bites = 0;

		explicit FMole(int32 Level) : Power(FKraterMolePower::At(Level, *GetDefault<UKraterTuning>()))
		{
			Work.Start(FKraterMoleSpot::Plan(FVector2D(2, 30)));
		}

		FKraterMoleWay Plan(const FVector& Target) const { return Work.Plan(Field, Target, Power, {}); }

		/** Goes on for this long, or until Stop says so. */
		void Run(double Seconds, TFunctionRef<bool()> Stop = [] { return false; }, double Room = MAX_dbl)
		{
			constexpr double Frame = 1.0 / 30;
			for (double Time = 0; Time < Seconds && !Stop(); Time += Frame)
			{
				FKraterBite Bite;
				if (Work.Run(Frame, Field, Power, Room, {}, Bite))
				{
					const FKraterBiteResult Result = Field.Dig(Bite);
					Dug.Add(Result.Load);
					Bites++;
					Work.Take(Result, Field, Power);
				}
			}
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMoleTunnelTest, "Krater.Mole.DigsToItsMarkAndBringsTheLoadHome", KraterTest::Kind)
bool FKraterMoleTunnelTest::RunTest(const FString& Parameters)
{
	FMole Mole(1);
	Mole.Run(5);
	TestEqual(TEXT("it waits until it is sent somewhere"), int32(Mole.Work.State), int32(FKraterMoleWork::Waits));
	const FVector Target(2, 6, -9);
	const FKraterMoleWay Way = Mole.Plan(Target);
	TestEqual(TEXT("it can get there"), int32(Way.Problem), int32(FKraterMoleWay::None));
	Mole.Work.Send(Way);

	double Seconds = 0;
	bool bBroughtSome = false, bJumped = false, bSteady = true;
	FVector Was = Mole.Work.At();
	Mole.Run(600, [&]
	{
		Seconds += 1.0 / 30;
		const FVector Is = Mole.Work.At();
		bJumped |= FVector::Distance(Is, Was) > Mole.Power.Drive / 30 + 0.01;
		bSteady &= Mole.Field.Sample(Is) < 0.05; // never inside the ground
		Was = Is;
		bBroughtSome |= Mole.Work.Hopper.Kg > 0;
		return FVector::Distance(Is, Target) < 0.1;
	});
	AddInfo(FString::Printf(TEXT("%.0f m of tunnel in %.0f s, %.0f kg dug and %.0f kg brought or carried, %d crystals"), Way.Metres, Seconds, Mole.Dug.Kg, Mole.Work.Hopper.Kg + Mole.Work.Load.Kg, FMath::RoundToInt32(Mole.Dug.Crystals[0] + Mole.Dug.Crystals[1])));
	TestTrue(TEXT("it gets to its mark"), FVector::Distance(Mole.Work.At(), Target) < 0.1);
	TestTrue(TEXT("and came home with a load on the way"), bBroughtSome);
	TestFalse(TEXT("it does not jump"), bJumped);
	TestTrue(TEXT("it stays in its tunnels"), bSteady);

	// Nothing is lost but what is pressed into the walls
	FKraterLoad Has = Mole.Work.Hopper;
	Has.Add(Mole.Work.Load);
	double Soil = 0, KeptSoil = 0;
	for (int32 N = 0; N < EKraterLayer::Bedrock; N++)
	{
		Soil += Mole.Dug.Ground[N];
		KeptSoil += Has.Ground[N];
	}
	TestTrue(TEXT("it keeps its share of the ground"), FMath::Abs(KeptSoil - Soil * Mole.Power.Keep) < 0.5);
	TestTrue(TEXT("and every crystal"), FMath::Abs(Has.Crystals[0] - Mole.Dug.Crystals[0]) < 0.01 && FMath::Abs(Has.Crystals[1] - Mole.Dug.Crystals[1]) < 0.01);

	// A digger, 1.8 m tall and 0.6 m wide, can walk through all of it
	double Narrowest = MAX_dbl;
	for (const FKraterMoleNode& Node : Mole.Work.Nodes)
	{
		if (Node.Way < 6)
		{
			continue; // the mouth is open to the sky
		}
		const FVector Side = FVector::CrossProduct(Node.Place - Mole.Work.Nodes[Node.Parent].Place, FVector::UpVector).GetSafeNormal();
		double Room = 0;
		for (const double Sign : { -1.0, 1.0 })
		{
			double Out = 0;
			while (Out < 3 && Mole.Field.Sample(Node.Place + Side * Sign * Out) < 0)
			{
				Out += 0.05;
			}
			Room += Out;
		}
		Narrowest = FMath::Min(Narrowest, Room);
	}
	AddInfo(FString::Printf(TEXT("the tunnel is %.2f m wide at its narrowest"), Narrowest));
	TestTrue(TEXT("it is wide enough to walk in"), Narrowest > 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMoleLearnTest, "Krater.Mole.WhoIsToldOfItsTunnelsPlansTheSameWays", KraterTest::Kind)
bool FKraterMoleLearnTest::RunTest(const FString& Parameters)
{
	// Arrange: one that has dug, and one in a friend's game that hears of the tunnels in pieces, the last of them twice
	const FKraterMoleSpot Spot = FKraterMoleSpot::Plan(FVector2D(2, 30));
	FMole Mole(1);
	FKraterMoleWork Told;
	const auto Tell = [&](int32 From, int32 Count) { Told.Learn(Spot, From, TArray<FKraterMoleNode>(&Mole.Work.Nodes[From], FMath::Min(Count, Mole.Work.Nodes.Num() - From))); };
	const auto Compare = [&](const TCHAR* When, const FVector& Target)
	{
		const FKraterMoleWay Real = Mole.Plan(Target), Seen = Told.Nodes.IsEmpty() ? FKraterMoleWay() : Told.Plan(Mole.Field, Target, Mole.Power, {});
		TestEqual(FString(When) + TEXT(", from the same step"), Seen.From, Real.From);
		TestEqual(FString(When) + TEXT(", as long"), Seen.Metres, Real.Metres);
		TestTrue(FString(When) + TEXT(", over the same places"), Seen.Places == Real.Places);
	};

	// Act and assert
	Tell(0, 1);
	Compare(TEXT("before it has dug"), FVector(2, 6, -9));
	Mole.Work.Send(Mole.Plan(FVector(2, 6, -9)));
	Mole.Run(600, [&] { return Mole.Work.Nodes.Num() > 45; });
	for (int32 From = 1; From < Mole.Work.Nodes.Num(); From += 20)
	{
		Tell(From, 20);
	}
	Tell(41, 20);
	TestEqual(TEXT("every step is known, once"), Told.Nodes.Num(), Mole.Work.Nodes.Num());
	Compare(TEXT("near the end of it"), FVector(6, 8, -8));
	Compare(TEXT("near its beginning"), FVector(8, 20, -6));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMoleExplainTest, "Krater.Mole.SaysWhyItCannotGoToAPlace", KraterTest::Kind)
bool FKraterMoleExplainTest::RunTest(const FString& Parameters)
{
	FMole Mole(1);
	const FVector Target(2, 6, -9);
	TestEqual(TEXT("where it can go there is nothing to say"), Mole.Plan(Target).Explain(Mole.Power.Reach), FString());
	TestTrue(TEXT("too hard, and which layer"), Mole.Plan(FVector(2, 6, -30)).Explain(Mole.Power.Reach).StartsWith(KraterLayerNames[Mole.Power.MaxLayer + 1]));
	const FVector Foot = Mole.Plan(Target).Places.Last();
	TestTrue(TEXT("a machine is in the way"), Mole.Work.Plan(Mole.Field, Target, Mole.Power, { Foot }).Explain(Mole.Power.Reach).Contains(TEXT("makine")));
	Mole.Power.Reach = 10;
	TestTrue(TEXT("too far, and how far it goes"), Mole.Plan(Target).Explain(Mole.Power.Reach).Contains(TEXT("menzili 10 m")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMoleCrystalTest, "Krater.Mole.HuntsCrystalsUntilNoneIsLeft", KraterTest::Kind)
bool FKraterMoleCrystalTest::RunTest(const FString& Parameters)
{
	FMole Mole(1);
	Mole.Power.Cap = 400;
	const FVector Target(2, 8, -8);
	const auto Around = [&](bool bDug)
	{
		int32 Count = 0;
		for (const FKraterCrystal& Crystal : Mole.Field.GetCrystals())
		{
			Count += Crystal.bDug == bDug && FVector::Distance(Crystal.Place, Target) < Mole.Power.Scent;
		}
		return Count;
	};
	const int32 Before = Around(false);
	Mole.Work.Send(Mole.Plan(Target));
	Mole.Run(300);
	const int32 Soon = Around(true);
	const double Worth = Mole.Dug.Value;
	int32 Still = 0; // it also waits a moment after each load
	Mole.Run(3000, [&] { Still = Mole.Work.State == FKraterMoleWork::Waits ? Still + 1 : 0; return Still > 150; });
	AddInfo(FString::Printf(TEXT("%d crystals around the mark, %d dug after 300 s, %d at the end; %.0f money a minute; %d tunnel steps"), Before, Soon, Around(true), Worth / 5, Mole.Work.Nodes.Num()));
	TestTrue(TEXT("it finds some soon"), Soon >= 8);
	TestTrue(TEXT("and most in the end"), Around(true) > Before * 0.6);
	TestEqual(TEXT("then it waits at home"), int32(Mole.Work.State), int32(FKraterMoleWork::Waits));
	TestTrue(TEXT("with all it had in the hopper"), Mole.Work.Load.Kg == 0 && Mole.Work.Hopper.Kg > 100);

	// A new mark starts from the tunnels there are
	const FVector Next(-6, 6, -8);
	const FKraterMoleWay Way = Mole.Plan(Next);
	TestTrue(TEXT("the next tunnel branches off"), Way.From > 0 && Way.Places.Num() * FKraterMoleWork::Step < FVector::Distance(Next, Target) + 1);
	Mole.Work.Send(Way);
	Mole.Run(200, [&] { return FVector::Distance(Mole.Work.At(), Next) < 0.1; });
	TestTrue(TEXT("and it gets there"), FVector::Distance(Mole.Work.At(), Next) < 0.1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMoleLimitTest, "Krater.Mole.KnowsWhatItCannotReach", KraterTest::Kind)
bool FKraterMoleLimitTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FMole Mole(1);
	const FKraterMoleWay Hard = Mole.Plan(FVector(2, 10, -18));
	TestTrue(TEXT("rock is too hard for the first one"), Hard.Problem == FKraterMoleWay::TooHard && Hard.Layer == EKraterLayer::BlueRock);
	TestEqual(TEXT("the other end is too far"), int32(Mole.Plan(FVector(2, -20, -8)).Problem), int32(FKraterMoleWay::TooFar));
	const FVector Foot(2, 14, -6);
	TestEqual(TEXT("it does not dig under a machine"), int32(Mole.Work.Plan(Mole.Field, FVector(2, 8, -8), Mole.Power, { Foot }).Problem), int32(FKraterMoleWay::InTheWay));

	const int32 Top = Tune.UpgradePrice[EKraterUpgrade::Mole].Top;
	FMole Best(Top);
	const FVector Deep(2, 0, -57);
	const FKraterMoleWay Way = Best.Plan(Deep);
	TestEqual(TEXT("the last one gets to the void glass"), int32(Way.Problem), int32(FKraterMoleWay::None));
	Best.Work.Send(Way);
	Best.Run(600, [&] { return FVector::Distance(Best.Work.At(), Deep) < 0.1; });
	TestTrue(TEXT("and really does"), FVector::Distance(Best.Work.At(), Deep) < 0.1);
	double Narrowest = MAX_dbl;
	for (double Turn = 0; Turn < 360; Turn += 30)
	{
		double Out = 0;
		while (Out < 3 && Best.Field.Sample(Best.Work.At(3) + FVector(1, 0, 0).RotateAngleAxis(Turn, FVector::UpVector) * Out) < 0) { Out += 0.05; }
		Narrowest = FMath::Min(Narrowest, Out);
	}
	AddInfo(FString::Printf(TEXT("%.2f m from the middle to the wall in void glass"), Narrowest));
	TestTrue(TEXT("through a tunnel no narrower than elsewhere"), Narrowest > 0.95);

	for (int32 Level = 2; Level <= Top; Level++)
	{
		const FKraterMolePower Was = FKraterMolePower::At(Level - 1, Tune), Is = FKraterMolePower::At(Level, Tune);
		TestTrue(TEXT("each level is better"), Is.Dig > Was.Dig && Is.Drive > Was.Drive && Is.Cap > Was.Cap && Is.Reach > Was.Reach && Is.Scent > Was.Scent && Is.MaxLayer >= Was.MaxLayer);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMolePeopleTest, "Krater.Mole.MakesWayForPeopleAndCrossesPitsOnTheFloor", KraterTest::Kind)
bool FKraterMolePeopleTest::RunTest(const FString& Parameters)
{
	FMole Mole(1);
	Mole.Work.Send(Mole.Plan(FVector(2, 8, -8)));
	Mole.Run(40);
	const FVector There = Mole.Work.At();
	Mole.Work.bBlocked = true;
	Mole.Run(2);
	TestTrue(TEXT("it stops for somebody"), FVector::Distance(Mole.Work.At(), There) < 0.01);
	Mole.Run(2);
	TestEqual(TEXT("and turns back when they stay"), int32(Mole.Work.State), int32(FKraterMoleWork::Back));
	Mole.Work.bBlocked = false;
	Mole.Run(20, [&] { return Mole.Work.State == FKraterMoleWork::Waits; });
	TestTrue(TEXT("it is home"), FVector::Distance(Mole.Work.At(), Mole.Work.Nodes[0].Place) < 0.01);
	Mole.Run(60);
	TestTrue(TEXT("then it goes on where it was"), Mole.Work.At().Y < There.Y - 1);

	// A pit in the way: it goes down one side, over the floor and on through the other side
	FMole Crossing(1);
	for (double Z = 0; Z >= -9; Z -= 1)
	{
		for (double X = -4; X <= 8; X += 1.2)
		{
			for (double Y = 6; Y <= 12; Y += 1.2)
			{
				Crossing.Field.Dig({ FVector(X, Y, Z), 1.6f, EKraterLayer::Clay });
			}
		}
	}
	const FVector Beyond(2, 1, -5);
	const FKraterMoleWay Way = Crossing.Plan(Beyond);
	TestEqual(TEXT("it finds a way across"), int32(Way.Problem), int32(FKraterMoleWay::None));
	double Highest = 0, Steepest = 0;
	for (int32 N = 0; N < Way.Places.Num(); N++)
	{
		const FVector& P = Way.Places[N];
		Highest = FMath::Max(Highest, P.Z - Crossing.Field.TopAt(P.X, P.Y, P.Z));
		Steepest = FMath::Max(Steepest, N > 0 ? FMath::Abs(P.Z - Way.Places[N - 1].Z) / FMath::Max(0.01, FVector::Dist2D(P, Way.Places[N - 1])) : 0);
	}
	AddInfo(FString::Printf(TEXT("its middle is never more than %.2f m above the ground, and the way no steeper than %.0f degrees"), Highest, FMath::RadiansToDegrees(FMath::Atan(Steepest))));
	TestTrue(TEXT("it never flies"), Highest < FKraterMoleWork::Half + 0.05);
	Crossing.Work.Send(Way);
	Crossing.Run(400, [&] { return Crossing.Work.Nodes.Num() > Way.Places.Num(); });
	TestTrue(TEXT("and gets through"), Crossing.Work.Nodes.Num() > Way.Places.Num());

	// The hopper is full: it keeps its load
	FMole Full(1);
	Full.Work.Send(Full.Plan(FVector(2, 8, -8)));
	Full.Run(400, [&] { return Full.Work.State == FKraterMoleWork::Pours; }, 0);
	Full.Run(30, [] { return false; }, 0);
	TestTrue(TEXT("it waits over a full hopper"), Full.Work.State == FKraterMoleWork::Pours && Full.Work.Load.Kg > 0 && Full.Work.Hopper.Kg == 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMoleSpotTest, "Krater.Mole.StandsOnTheRimLikeAHoist", KraterTest::Kind)
bool FKraterMoleSpotTest::RunTest(const FString& Parameters)
{
	const FVector Away(0, 0, 0);
	const FKraterMoleSpot Spot = FKraterMoleSpot::Plan(FVector2D(10, 30));
	const FKraterHoistSpot Hoist = FKraterHoistSpot::Plan(FVector2D(10, 30), 0, *GetDefault<UKraterTuning>());
	TestTrue(TEXT("its hopper is over the belt where a hoist's would be"), Spot.Hopper.Equals(Hoist.Hopper, 0.001) && Spot.Along == Hoist.Along);
	TestTrue(TEXT("the mole rests at the edge of the claim"), FMath::Abs(FVector2D(Spot.Home).GetAbsMax() - FKraterField::Edge) < 0.3);
	TestNull(TEXT("it can stand"), Spot.Problem(Away, {}));
	TestNotNull(TEXT("not beside a hoist"), Spot.Problem(Away, { Spot.Along + 3 }));
	TestNotNull(TEXT("not beside the furnace"), FKraterMoleSpot::Plan(FVector2D(3, -30)).Problem(Away, {}));
	TestNotNull(TEXT("not from down in the pit"), Spot.Problem(FVector(0, 0, -5), {}));
	return true;
}

#endif
