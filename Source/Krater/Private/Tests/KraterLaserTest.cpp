#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "KraterTestPit.h"
#include "KraterLaserWork.h"
#include "KraterSite.h"
#include "KraterStock.h"
#include "KraterUpgrades.h"

using KraterTest::FPit;

// The orbital laser: docs/superpowers/specs/2026-12-27-sky-machines-design.md
namespace
{
	/** A laser over a field, without a game around it. */
	struct FShaft
	{
		const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
		FKraterLaserPower Power;
		FKraterField Field = KraterTest::MakeGround();
		FKraterLaserWork Work;
		FVector Foot;
		double Now = 300, Kg = 0;
		int32 Bites = 0;

		explicit FShaft(int32 Level, const FVector2D& At = FVector2D(3, -4)) : Power(FKraterLaserPower::At(Level, Tune))
		{
			Foot = FKraterStand::On(Field, FVector(At, 0.5), FKraterLaserWork::Bulk()).Foot;
			Work.Start(Now);
		}
		void Run(double Seconds, bool bClear = true, double Step = 0.05)
		{
			for (const double End = Now + Seconds; Now < End - Step / 2;)
			{
				Now += Step;
				FKraterBite Bite;
				if (Work.Run(Now, Field, Foot, Power, bClear, Tune, Bite))
				{
					const FKraterBiteResult Result = Field.Dig(Bite);
					Work.Take(Result, Power);
					Kg += Result.Load.Kg;
					Bites++;
					Foot.Z = FMath::Min(Foot.Z, FKraterStand::On(Field, Foot, FKraterLaserWork::Bulk()).Foot.Z);
				}
			}
		}
		bool RunUntil(uint8 State, double Most)
		{
			for (double Time = 0; Time < Most && Work.State != State; Time += 0.05)
			{
				Run(0.05);
			}
			return Work.State == State;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterLaserLevelTest, "Krater.Laser.EachLevelCutsMoreAndThePricesAreThePlan", KraterTest::Kind)
bool FKraterLaserLevelTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const double Rates[] = { 25, 30, 36, 43.2, 51.84, 62.21 }, Prices[] = { 400000, 800000, 1600000, 3200000, 6400000 };
	TestEqual(TEXT("levels"), FKraterUpgrades::Top(EKraterUpgrade::Laser, Tune), int32(UE_ARRAY_COUNT(Rates)));
	for (int32 Level = 1; Level <= UE_ARRAY_COUNT(Rates); Level++)
	{
		const FKraterLaserPower Power = FKraterLaserPower::At(Level, Tune);
		TestTrue(FString::Printf(TEXT("level %d: %.2f kg a second"), Level, Power.Rate), FMath::IsNearlyEqual(Power.Rate, Rates[Level - 1], 0.01));
		TestEqual(TEXT("the void glass from the third level on"), Power.MaxLayer, Level < 3 ? int32(EKraterLayer::MeteorIron) : int32(EKraterLayer::VoidGlass));
	}
	for (int32 Level = 1; Level <= UE_ARRAY_COUNT(Prices); Level++)
	{
		TestEqual(TEXT("its price"), FKraterUpgrades::Price(EKraterUpgrade::Laser, Level, Tune).Get(0), Prices[Level - 1]);
	}
	TestTrue(TEXT("sold with the machines"), FKraterUpgrades::IsForMachine(EKraterUpgrade::Laser));

	FKraterStock Stock;
	double Money = 1000000 + 1300000 + 2470000;
	for (int32 N = 0; N < 3; N++)
	{
		TestTrue(TEXT("its lock, and two of it"), Stock.Buy(EKraterMachine::Laser, Money, Tune));
	}
	TestEqual(TEXT("paid to the last coin"), Money, 0.0);
	TestFalse(TEXT("there are no more"), Stock.Price(EKraterMachine::Laser, Tune).IsSet());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterLaserRateTest, "Krater.Laser.ItCutsTheKilosOfItsLevelEverySecond", KraterTest::Kind)
bool FKraterLaserRateTest::RunTest(const FString& Parameters)
{
	for (const int32 Level : { 1, 6 })
	{
		FShaft Shaft(Level);
		Shaft.Run(Shaft.Tune.LaserCome + Shaft.Tune.LaserAim - 0.1);
		TestEqual(TEXT("nothing before it has aimed"), Shaft.Kg, 0.0);
		Shaft.Run(60);
		const double Rate = Shaft.Kg / 60;
		AddInfo(FString::Printf(TEXT("level %d: %.1f kg a second in %d bites, down to %.1f m"), Level, Rate, Shaft.Bites, Shaft.Foot.Z));
		TestTrue(FString::Printf(TEXT("level %d: %.1f of %.1f kg a second"), Level, Rate, Shaft.Power.Rate), FMath::IsNearlyEqual(Rate, Shaft.Power.Rate, 0.1 * Shaft.Power.Rate));
		TestTrue(TEXT("no more than five bites a second"), Shaft.Bites <= 300);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterLaserShaftTest, "Krater.Laser.TheShaftIsAsWideAsTheCircleAndThePostComesDownInIt", KraterTest::Kind)
bool FKraterLaserShaftTest::RunTest(const FString& Parameters)
{
	FShaft Shaft(4);
	Shaft.Run(80);
	const FVector2D Middle(Shaft.Foot);
	double Lowest = 0, Highest = -100, Narrow = 100, Wide = 0;
	for (int32 Turn = 0; Turn < 360; Turn += 15)
	{
		for (const double Out : { 0.0, 1.0, 2.0 })
		{
			const FVector2D At = Middle + FVector2D(Out, 0).GetRotated(Turn);
			const double Top = Shaft.Field.TopAt(At.X, At.Y);
			Lowest = FMath::Min(Lowest, Top);
			Highest = FMath::Max(Highest, Top);
		}
		double Wall = 0;
		while (Wall < 5 && Shaft.Field.Sample(FVector(Middle + FVector2D(Wall, 0).GetRotated(Turn), Shaft.Foot.Z / 2)) <= 0)
		{
			Wall += 0.05;
		}
		Narrow = FMath::Min(Narrow, Wall);
		Wide = FMath::Max(Wide, Wall);
	}
	AddInfo(FString::Printf(TEXT("the post is %.1f m down, the floor from %.1f to %.1f, the wall %.2f to %.2f m out"), -Shaft.Foot.Z, -Highest, -Lowest, Narrow, Wide));
	TestTrue(TEXT("deep"), Shaft.Foot.Z < -10);
	TestTrue(TEXT("a floor to stand on"), Highest - Lowest < 2.4);
	TestTrue(TEXT("the post stands on it"), Shaft.Foot.Z < Highest + 0.3 && Shaft.Foot.Z > Lowest - 0.3);
	TestTrue(TEXT("as wide as it says"), Narrow > 2.5 && Wide < 3.5);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterLaserClearTest, "Krater.Laser.ItWaitsWhileSomebodyIsInTheCircle", KraterTest::Kind)
bool FKraterLaserClearTest::RunTest(const FString& Parameters)
{
	FShaft Shaft(1);
	Shaft.Run(15);
	TestEqual(TEXT("it cuts"), int32(Shaft.Work.State), int32(FKraterLaserWork::Cuts));
	const double Was = Shaft.Kg;
	Shaft.Run(20, false);
	TestEqual(TEXT("it waits"), int32(Shaft.Work.State), int32(FKraterLaserWork::Waits));
	TestEqual(TEXT("and cuts nothing"), Shaft.Kg, Was);
	Shaft.Run(Shaft.Tune.LaserAim - 0.1);
	TestEqual(TEXT("it aims anew"), int32(Shaft.Work.State), int32(FKraterLaserWork::Aims));
	TestEqual(TEXT("still nothing"), Shaft.Kg, Was);
	Shaft.Run(3);
	TestTrue(TEXT("and goes on"), Shaft.Work.State == FKraterLaserWork::Cuts && Shaft.Kg > Was);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterLaserHardTest, "Krater.Laser.ItStopsAtHardGroundUntilItsLevelBreaksIt", KraterTest::Kind)
bool FKraterLaserHardTest::RunTest(const FString& Parameters)
{
	FShaft Shaft(1);
	Shaft.Power.Rate = 250; // or this would take minutes
	Shaft.Power.MaxLayer = EKraterLayer::Clay;
	TestTrue(TEXT("it stops"), Shaft.RunUntil(FKraterLaserWork::Hard, 200));
	TestEqual(TEXT("at the blue rock"), Shaft.Work.HardLayer, int32(EKraterLayer::BlueRock));
	TestTrue(FString::Printf(TEXT("where that begins: %.1f m"), Shaft.Foot.Z), Shaft.Foot.Z < -12 && Shaft.Foot.Z > -16);
	const double Was = Shaft.Kg;
	Shaft.Run(30);
	TestTrue(TEXT("it does not try again by itself"), Shaft.Work.State == FKraterLaserWork::Hard && Shaft.Kg == Was);
	Shaft.Power.MaxLayer = EKraterLayer::VoidGlass;
	Shaft.Run(4);
	TestTrue(TEXT("a better laser goes on"), Shaft.Work.State == FKraterLaserWork::Cuts && Shaft.Kg > Was);
	TestTrue(TEXT("down to the bedrock"), Shaft.RunUntil(FKraterLaserWork::Bottom, 400));
	TestTrue(FString::Printf(TEXT("which is at %.1f m"), Shaft.Foot.Z), Shaft.Foot.Z < -59);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterLaserSweepTest, "Krater.Laser.TheHeartOfTheBeamGoesRoundSlowlyAndNeverOverThePost", KraterTest::Kind)
bool FKraterLaserSweepTest::RunTest(const FString& Parameters)
{
	double Near = 100, Far = 0, Quick = 0;
	FVector2D Was = FKraterLaserWork::GetSweep(1000);
	for (double Now = 1000.05; Now < 1200; Now += 0.05)
	{
		const FVector2D Is = FKraterLaserWork::GetSweep(Now);
		Near = FMath::Min(Near, Is.Size());
		Far = FMath::Max(Far, Is.Size());
		Quick = FMath::Max(Quick, FVector2D::Distance(Is, Was) / 0.05);
		Was = Is;
	}
	AddInfo(FString::Printf(TEXT("%.2f to %.2f m from the post, at most %.2f m a second"), Near, Far, Quick));
	TestTrue(TEXT("beside the post"), Near > 0.6);
	TestTrue(TEXT("within the shaft"), Far > 1.8 && Far < FKraterLaserWork::Shaft - 0.7);
	TestTrue(TEXT("a lazy round"), Quick > 0.5 && Quick < 2.5);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterLaserSaleTest, "Krater.Laser.WhatComesUpIsSoldNowAndThen", KraterTest::Kind)
bool FKraterLaserSaleTest::RunTest(const FString& Parameters)
{
	FShaft Shaft(1);
	Shaft.Run(5);
	int32 Sales = 0;
	double Sold = 0;
	for (int32 N = 0; N < 600; N++)
	{
		Shaft.Run(0.05);
		if (const FKraterLoad Load = Shaft.Work.Sell(Shaft.Now, Shaft.Tune); Load.Kg > 0)
		{
			Sales++;
			Sold += Load.Kg;
		}
	}
	TestTrue(FString::Printf(TEXT("%d sales in half a minute"), Sales), FMath::Abs(Sales - 30 / Shaft.Tune.LaserSell) <= 1);
	TestTrue(TEXT("nothing is lost on the way"), FMath::IsNearlyEqual(Sold + Shaft.Work.Load.Kg, Shaft.Kg, 0.001));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterLaserPlaceTest, "Krater.Laser.NoMachineStandsInItsCircleAndItStandsInNoOnesWay", KraterTest::Kind)
bool FKraterLaserPlaceTest::RunTest(const FString& Parameters)
{
	const FKraterField Field = KraterTest::MakeGround();
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const FVector Player(0, 12, 0);
	const auto At = [&](const FKraterSite& Site, double X, double Y) { return Site.PlaceLaser(Field, FVector(X, Y, 0), Player).Problem; };
	FKraterSite Site;
	TestNull(TEXT("in the open"), At(Site, 0, 0));
	TestNotNull(TEXT("not where its shaft would run under the belt"), At(Site, 21, 0));
	TestNull(TEXT("as far out as its shaft goes"), At(Site, 19.8, 0));
	TestNotNull(TEXT("not on the player"), At(Site, 0, 11.6));
	Site.Shakers.Add(FVector(0, 0, -30)); // deep down: the beam comes from the sky
	TestNotNull(TEXT("not over a shaker"), At(Site, 3, 0));
	TestNull(TEXT("beside its circle"), At(Site, 5, 0));
	Site = {};
	Site.Bores.Add(FVector(0, 0, -30));
	TestNotNull(TEXT("not where the arm of a drill reaches in"), At(Site, 4.5, 0));
	TestNull(TEXT("clear of it"), At(Site, 6, 0));
	Site = {};
	Site.Gates.Add(FVector(0, 0, -30));
	TestNotNull(TEXT("not over a gate"), At(Site, 3.5, 0));
	Site = {};
	Site.Buckets.Add(FVector2D(0, 0));
	TestNotNull(TEXT("not where a bucket comes down"), At(Site, 3.5, 0));
	Site = {};
	Site.Lasers.Add(FVector(0, 0, -30));
	TestNotNull(TEXT("not into another shaft"), At(Site, 5, 0));
	TestNotNull(TEXT("no shaker in the circle"), Site.PlaceShaker(Field, FVector(3, 0, 0), Player).Problem);
	TestNotNull(TEXT("no drill"), Site.PlaceBore(Field, FVector(4.5, 0, 0), Player).Problem);
	TestNotNull(TEXT("no bucket"), Site.BucketProblem(FVector2D(3, 0)));
	FKraterField Pit = Field;
	for (int32 N = 0; N < 49; N++)
	{
		Pit.Dig({ FVector(3 - 3 + N % 7, -3 + N / 7, -2.5), 2.f, EKraterLayer::VoidGlass });
	}
	const FKraterPlan Gate = Site.PlaceGate(Pit, FVector(3, 0, -4), FVector(3, 2.5, -4), Tune);
	TestNotNull(TEXT("no gate"), Gate.Problem);
	Site = {};
	TestNull(TEXT("which could stand there otherwise"), Site.PlaceGate(Pit, FVector(3, 0, -4), FVector(3, 2.5, -4), Tune).Problem);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterLaserStandsTest, "Krater.Laser.ItsPostComesDownWithTheShaftAndTheGroundIsSold", KraterTest::Kind)
bool FKraterLaserStandsTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	Pit.BuildOne(EKraterMachine::Laser);
	const AKraterLaser& Laser = *Pit.Crew().Lasers[0];
	const double Before = Pit.Crew().Money, High = Laser.GetStand().Foot.Z;
	Pit.Run(0.1);
	TestTrue(TEXT("its satellite comes from far away"), FVector::Dist2D(Laser.GetSatellitePlace(), Laser.GetActorLocation()) > 20000);
	Pit.Run(Tune.LaserCome + 0.5);
	TestTrue(TEXT("and hangs over it"), FVector::Dist2D(Laser.GetSatellitePlace(), Laser.GetActorLocation()) < 10 && Laser.GetSatellitePlace().Z > 10000);
	Pit.Run(Tune.LaserAim + 20);
	TestEqual(TEXT("it cuts"), Laser.GetWork().State, uint8(FKraterLaserWork::Cuts));
	TestTrue(FString::Printf(TEXT("its post is %.1f m further down"), High - Laser.GetStand().Foot.Z), High - Laser.GetStand().Foot.Z > 1.5);
	TestTrue(FString::Printf(TEXT("%.0f came in"), Pit.Crew().Money - Before), Pit.Crew().Money > Before);
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterLaserWaitsTest, "Krater.Laser.ItWaitsForAPlayerWhoFliesThroughItsBeam", KraterTest::Kind)
bool FKraterLaserWaitsTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	AKraterDigger& Digger = Pit.Join();
	Pit.BuildOne(EKraterMachine::Laser);
	const AKraterLaser& Laser = *Pit.Crew().Lasers[0];
	const FVector Foot = Laser.GetActorLocation();
	Digger.SetActorLocation(Foot + FVector(200, 0, 3000));
	const uint64 Ground = Pit.Ground().GetField().Hash();
	Pit.Run(Tune.LaserCome + Tune.LaserAim + 3);
	TestEqual(TEXT("it waits"), Laser.GetWork().State, uint8(FKraterLaserWork::Waits));
	TestTrue(TEXT("and has cut nothing"), Pit.Ground().GetField().Hash() == Ground);
	Digger.SetActorLocation(Foot + FVector(450, 0, 200));
	Pit.Run(Tune.LaserAim + 1.5);
	TestEqual(TEXT("it goes on beside them"), Laser.GetWork().State, uint8(FKraterLaserWork::Cuts));
	TestTrue(TEXT("and can be taken down from there"), Digger.GetLaserInReach() == &Laser);
	Digger.TakeDown();
	TestTrue(TEXT("for nothing"), Pit.Crew().Lasers.IsEmpty() && Pit.Crew().Stock.Held[EKraterMachine::Laser] == 1);
	Pit.ForwardErrorMessages(this);
	return true;
}

#endif
