#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "KraterTestPit.h"
#include "KraterCatcherWork.h"
#include "KraterSite.h"
#include "KraterStock.h"
#include "KraterUpgrades.h"

using KraterTest::FPit;

// The asteroid catcher: docs/superpowers/specs/2026-12-27-sky-machines-design.md
namespace
{
	/** A catcher without a game around it. */
	struct FCatch
	{
		const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
		FKraterCatcherPower Power;
		FKraterCatcherWork Work;
		double Now = 500;

		explicit FCatch(int32 Level) : Power(FKraterCatcherPower::At(Level, Tune)) { Work.Start(Now); }
		void Run(double Seconds, double Step = 0.1)
		{
			for (const double End = Now + Seconds; Now < End - Step / 2;)
			{
				Now += Step;
				Work.Run(Now, Power, Tune);
			}
		}
		/** Runs until it does this, and gives the seconds that took. */
		double RunUntil(uint8 State)
		{
			const double Since = Now;
			for (int32 N = 0; N < 3000 && Work.State != State; N++)
			{
				Run(0.1);
			}
			return Now - Since;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterCatcherLevelTest, "Krater.Catcher.EachLevelBringsMoreAndThePricesAreThePlan", KraterTest::Kind)
bool FKraterCatcherLevelTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const double Values[] = { 8000, 12800, 20480, 32768, 52429, 83886 }, Times[] = { 60, 57, 54.15, 51.44, 48.87, 46.43 }, Prices[] = { 150000, 375000, 937500, 2343750, 5859375 };
	TestEqual(TEXT("levels"), FKraterUpgrades::Top(EKraterUpgrade::Catcher, Tune), int32(UE_ARRAY_COUNT(Values)));
	for (int32 Level = 1; Level <= UE_ARRAY_COUNT(Values); Level++)
	{
		const FKraterCatcherPower Power = FKraterCatcherPower::At(Level, Tune);
		TestTrue(FString::Printf(TEXT("level %d: a stone for %.0f"), Level, Power.Value), FMath::IsNearlyEqual(Power.Value, Values[Level - 1], 1));
		TestTrue(FString::Printf(TEXT("level %d: one in %.2f s"), Level, Power.Time), FMath::IsNearlyEqual(Power.Time, Times[Level - 1], 0.01));
		TestEqual(TEXT("three stones"), Power.Cap, 3 * Power.Kg);
	}
	for (int32 Level = 1; Level <= UE_ARRAY_COUNT(Prices); Level++)
	{
		TestEqual(TEXT("its price"), FKraterUpgrades::Price(EKraterUpgrade::Catcher, Level, Tune).Get(0), Prices[Level - 1]);
	}
	TestTrue(TEXT("sold with the machines"), FKraterUpgrades::IsForMachine(EKraterUpgrade::Catcher));

	FKraterStock Stock;
	double Money = 200000 + 250000 + 600000 + 1440000;
	for (int32 N = 0; N < 4; N++)
	{
		TestTrue(TEXT("its lock, and three of it"), Stock.Buy(EKraterMachine::Catcher, Money, Tune));
	}
	TestEqual(TEXT("paid to the last coin"), Money, 0.0);
	TestFalse(TEXT("there are no more"), Stock.Price(EKraterMachine::Catcher, Tune).IsSet());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterCatcherRoundTest, "Krater.Catcher.AStoneComesOnceInItsTimeAndThreeFillTheHopper", KraterTest::Kind)
bool FKraterCatcherRoundTest::RunTest(const FString& Parameters)
{
	FCatch Catch(1);
	Catch.Run(Catch.Power.Time - 0.2);
	TestEqual(TEXT("nothing before its time"), Catch.Work.Hopper.Kg, 0.0);
	TestEqual(TEXT("the stone is in the crusher"), int32(Catch.Work.State), int32(FKraterCatcherWork::Grinds));
	Catch.Run(0.4);
	TestEqual(TEXT("one stone"), Catch.Work.Hopper.Kg, Catch.Power.Kg);
	TestEqual(TEXT("its worth"), Catch.Work.Hopper.Value, Catch.Power.Value);
	Catch.Run(Catch.Power.Time);
	TestEqual(TEXT("one more in the same time"), Catch.Work.Hopper.Kg, 2 * Catch.Power.Kg);
	Catch.Run(Catch.Power.Time);
	TestEqual(TEXT("and the third"), Catch.Work.Hopper.Kg, 3 * Catch.Power.Kg);
	TestEqual(TEXT("full"), int32(Catch.Work.State), int32(FKraterCatcherWork::Full));
	Catch.Run(5 * Catch.Power.Time);
	TestEqual(TEXT("nothing is spilled"), Catch.Work.Hopper.Kg, 3 * Catch.Power.Kg);
	TestEqual(TEXT("three have come"), Catch.Work.Stones, 3);

	Catch.Work.Hopper.Take(30);
	Catch.Run(1);
	TestEqual(TEXT("half a stone's room is not enough"), int32(Catch.Work.State), int32(FKraterCatcherWork::Full));
	Catch.Work.Hopper.Take(30);
	const double Wait = Catch.RunUntil(FKraterCatcherWork::Falls);
	TestTrue(FString::Printf(TEXT("the next one takes its whole time: %.1f s"), Wait), FMath::IsNearlyEqual(Wait, Catch.Power.Time - Catch.Tune.CatchFall - Catch.Tune.CatchGrind, 0.3));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterCatcherLeapTest, "Krater.Catcher.AMomentThatLastsLongLosesNoStone", KraterTest::Kind)
bool FKraterCatcherLeapTest::RunTest(const FString& Parameters)
{
	FCatch Catch(6);
	Catch.Now += 2.5 * Catch.Power.Time;
	Catch.Work.Run(Catch.Now, Catch.Power, Catch.Tune);
	TestEqual(TEXT("both that have come by then"), Catch.Work.Hopper.Kg, 2 * Catch.Power.Kg);
	Catch.Run(0.5 * Catch.Power.Time + 0.2);
	TestEqual(TEXT("and the third is not late"), Catch.Work.Hopper.Kg, 3 * Catch.Power.Kg);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterCatcherStoneTest, "Krater.Catcher.TheStoneIsBrakedAllTheWayIntoTheClaws", KraterTest::Kind)
bool FKraterCatcherStoneTest::RunTest(const FString& Parameters)
{
	TSet<int32> Sides;
	for (int32 Nth = 1; Nth <= 12; Nth++)
	{
		FKraterCatcherWork Work;
		Work.Stones = Nth;
		const FVector First = Work.GetStone(0);
		TestTrue(TEXT("from far off"), FMath::IsNearlyEqual(First.Size(), FKraterCatcherWork::Sight, 0.01));
		TestTrue(TEXT("out of the sky"), First.Z > 0.6 * FKraterCatcherWork::Sight);
		TestTrue(TEXT("into the claws"), Work.GetStone(1).IsNearlyZero(0.001) && Work.GetStone(2).IsNearlyZero(0.001));
		Sides.Add(FMath::FloorToInt32((FMath::RadiansToDegrees(FMath::Atan2(First.Y, First.X)) + 180) / 60));
		double Quick = UE_BIG_NUMBER;
		FVector Was = First;
		for (double Share = 0.01; Share < 1.005; Share += 0.01)
		{
			const FVector Is = Work.GetStone(Share);
			const double Went = FVector::Dist(Is, Was);
			TestTrue(TEXT("slower and slower"), Went < Quick + 0.001);
			TestTrue(TEXT("on a straight line"), (Is.GetSafeNormal() | First.GetSafeNormal()) > 0.9999 || Is.IsNearlyZero(0.01));
			Quick = Went;
			Was = Is;
		}
		TestTrue(FString::Printf(TEXT("it comes in softly: %.2f m in the last hundredth"), Quick), Quick < 0.2);
	}
	TestTrue(TEXT("not always from the same side"), Sides.Num() >= 4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterCatcherPlaceTest, "Krater.Catcher.ItStandsBehindTheBeltsAndApartFromTheNests", KraterTest::Kind)
bool FKraterCatcherPlaceTest::RunTest(const FString& Parameters)
{
	FKraterSite Site;
	const FVector Player(-38, 0, 0);
	TestNull(TEXT("behind the belt"), Site.PlaceCatcher(FVector(-38, 8, 0), Player).Problem);
	TestTrue(TEXT("it looks at the pit"), FMath::IsNearlyZero(FRotator::NormalizeAxis(Site.PlaceCatcher(FVector(-38, 8, 0), Player).Stand.Face), 0.1));
	TestNotNull(TEXT("not in the pit"), Site.PlaceCatcher(FVector(-10, 8, 0), Player).Problem);
	TestNotNull(TEXT("not on the belt"), Site.PlaceCatcher(FVector(-31, 8, 0), Player).Problem);
	TestNotNull(TEXT("not in the camp"), Site.PlaceCatcher(FVector(4, -37, 0), Player).Problem);
	TestNotNull(TEXT("not on the slope"), Site.PlaceCatcher(FVector(-38, 38, 0), Player).Problem);
	TestNotNull(TEXT("not on the player"), Site.PlaceCatcher(FVector(-38, 1, 0), Player).Problem);
	Site.Nests.Add(FVector(-38, 12, 0));
	TestNotNull(TEXT("not into a nest"), Site.PlaceCatcher(FVector(-38, 8, 0), Player).Problem);
	TestNull(TEXT("beside it"), Site.PlaceCatcher(FVector(-38, 6, 0), FVector(-38, -2, 0)).Problem);
	Site.Catchers.Add(FVector(-38, -10, 0));
	TestNotNull(TEXT("not into another catcher"), Site.PlaceCatcher(FVector(-38, -6, 0), Player).Problem);
	TestNotNull(TEXT("nor a nest into a catcher"), Site.PlaceNest(FVector(-38, -6, 0), Player).Problem);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterCatcherStandsTest, "Krater.Catcher.AStoneComesDownBetweenItsClawsAndIntoItsBin", KraterTest::Kind)
bool FKraterCatcherStandsTest::RunTest(const FString& Parameters)
{
	KraterTest::FPit Pit;
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	AKraterDigger& Digger = Pit.Join();
	Pit.BuildOne(EKraterMachine::Catcher);
	AKraterCatcher& Catcher = *Pit.Crew().Catchers[0];
	const uint64 Ground = Pit.Ground().GetField().Hash();
	Pit.Run(Tune.CatchTime - Tune.CatchFall - Tune.CatchGrind + 0.5);
	TestEqual(TEXT("it falls"), Catcher.GetWork().State, uint8(FKraterCatcherWork::Falls));
	const double Far = FVector::Dist(Catcher.GetStonePlace(), Catcher.GetActorLocation()) / 100;
	Pit.Run(Tune.CatchFall - 0.6);
	const double Near = FVector::Dist(Catcher.GetStonePlace(), Catcher.GetActorLocation()) / 100;
	TestTrue(FString::Printf(TEXT("it comes from %.0f m to %.1f m over the ground"), Far, Near), Far > 100 && Near > 2.5 && Near < 6);
	Pit.Run(Tune.CatchGrind + 0.6);
	TestEqual(TEXT("a stone is in the bin"), Catcher.GetWork().Hopper.Kg, double(Tune.CatchKg), 0.01);
	TestTrue(TEXT("and the ground is as it was"), Pit.Ground().GetField().Hash() == Ground);
	Digger.SetActorLocation(Catcher.GetActorLocation() + Catcher.GetActorTransform().TransformVector(FVector(0, 330, 110)));
	TestTrue(TEXT("its bin is in reach"), Digger.GetCatcherInReach() == &Catcher);
	Digger.Use();
	Pit.Run(0.2);
	TestEqual(TEXT("and goes into the bag"), Catcher.GetWork().Hopper.Kg + Digger.GetBag().Kg, double(Tune.CatchKg), 0.01);
	TestTrue(TEXT("as far as it holds"), Digger.GetBag().Kg > 0);
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterCatcherDronesTest, "Krater.Catcher.TheDronesEmptyItsBin", KraterTest::Kind)
bool FKraterCatcherDronesTest::RunTest(const FString& Parameters)
{
	KraterTest::FPit Pit;
	Pit.BuildOne(EKraterMachine::Nest);
	Pit.BuildOne(EKraterMachine::Catcher);
	AKraterCatcher& Catcher = *Pit.Crew().Catchers[0];
	Catcher.GetStore()->Kg = 150;
	Catcher.GetStore()->Value = 9000;
	const double Before = Pit.Crew().Money;
	Pit.Run(45);
	TestTrue(FString::Printf(TEXT("%.0f kg are left in it"), Catcher.GetWork().Hopper.Kg), Catcher.GetWork().Hopper.Kg < 60);
	TestTrue(FString::Printf(TEXT("%.0f came in"), Pit.Crew().Money - Before), Pit.Crew().Money - Before > 5000);
	Pit.ForwardErrorMessages(this);
	return true;
}

#endif
