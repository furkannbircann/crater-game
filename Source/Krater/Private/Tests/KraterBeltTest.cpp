#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "KraterBeltWork.h"
#include "KraterHoistWork.h"
#include "KraterTestGround.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterBeltReachTest, "Krater.Belt.OneServesEveryHoistOverIt", KraterTest::Kind)
bool FKraterBeltReachTest::RunTest(const FString& Parameters)
{
	FKraterBelts Belt;
	const double Far = KraterRing::Furnace + 45, Near = KraterRing::Furnace + 15, Farther = KraterRing::Furnace + 60, Other = KraterRing::Furnace - 12;
	TestFalse(TEXT("without a belt no hoist is served"), Belt.Serves(Far) || Belt.Serves(Near) || Belt.Serves(Other));

	FKraterBeltLine& Line = Belt.Lines[FKraterBelts::SideOf(Far)];
	Line.Lay(FKraterBelts::WayOf(Far));
	TestTrue(TEXT("the hoist it was laid to is served"), Belt.Serves(Far));
	TestTrue(TEXT("and so is one built over it later, without a belt of its own"), Belt.Serves(Near));
	TestFalse(TEXT("one beyond its end is not"), Belt.Serves(Farther));
	TestFalse(TEXT("nor one on the other side of the furnace"), Belt.Serves(Other));

	Belt.Lines[FKraterBelts::SideOf(Other)].Lay(FKraterBelts::WayOf(Other));
	TestTrue(TEXT("that one has to get its own"), Belt.Serves(Other) && FKraterBelts::SideOf(Other) != FKraterBelts::SideOf(Far));
	Line.Lay(FKraterBelts::WayOf(Farther));
	TestTrue(TEXT("a second length goes on from the end of the first"), Belt.Serves(Farther) && Line.Ends.Num() == 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterBeltTakeUpTest, "Krater.Belt.ComesBackWhenNoHoistIsLeft", KraterTest::Kind)
bool FKraterBeltTakeUpTest::RunTest(const FString& Parameters)
{
	FKraterBeltLine Line;
	Line.Lay(20);
	Line.Lay(50);
	FKraterLoad Hopper = { 100, 40 }, Left;
	Line.Move(8, 10, { { 50, &Hopper } });
	const double On = 100 - Hopper.Kg;
	TestTrue(TEXT("there is ground on it"), On > 50);

	TestEqual(TEXT("a hoist over the far length keeps both, also when the one it was laid to is gone"), Line.TakeUp({ 35 }, Left), 0);
	TestEqual(TEXT("only the far length comes up when the hoist on the first one stays"), Line.TakeUp({ 20 }, Left), 1);
	TestEqual(TEXT("the first one still reaches its hoist"), Line.GetReach(), 20.0);
	TestEqual(TEXT("what lay on the far length is handed over"), Left.Kg, On, 0.001);
	TestEqual(TEXT("with its worth"), Left.Value, On * 0.4, 0.001);
	TestEqual(TEXT("and is on the belt no more"), Line.Piles.Num(), 0);
	TestEqual(TEXT("the last one comes up with its last hoist"), Line.TakeUp({}, Left), 1);
	TestFalse(TEXT("and nothing is served any more"), Line.Serves(8));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterBeltLoadTest, "Krater.Belt.BringsEverythingAndLosesNothing", KraterTest::Kind)
bool FKraterBeltLoadTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	for (const int32 Level : { 1, int32(Tune.UpgradePrice[5].Top) })
	{
		const FKraterBeltPower Power = FKraterBeltPower::At(Level, Tune);
		double Times[2];
		for (int32 Rate = 0; Rate < 2; Rate++)
		{
			const double Seconds = Rate ? 1.0 / 144 : 1.0 / 20;
			FKraterBeltLine Line;
			Line.Lay(45);
			// The near hoist finds room between, or on top of, what comes from the far one
			FKraterLoad Far = { Power.Pile * 12, 90 }, Near = { Power.Pile * 9, 30 }, Got;
			Far.Ground[0] = Far.Kg;
			Near.Crystals[1] = 3;
			const double Kg = Far.Kg + Near.Kg;
			double Time = 0;
			while (Time < 300 && Got.Kg < Kg - 0.02)
			{
				Got.Add(Line.Move(Power.Speed * Seconds, Power.Pile, { { 45, &Far }, { 15, &Near } }));
				Time += Seconds;
				double On = 0;
				for (const FKraterPile& Pile : Line.Piles)
				{
					On += Pile.Load.Kg;
					if (Pile.Load.Kg > Power.Pile + 0.001 || Line.GetWay(Pile) > 45.001 || Line.GetWay(Pile) < FKraterBeltLine::Mouth)
					{
						AddError(FString::Printf(TEXT("%.1f kg in a pile at %.2f m"), Pile.Load.Kg, Line.GetWay(Pile)));
						return false;
					}
				}
				if (!FMath::IsNearlyEqual(On + Far.Kg + Near.Kg + Got.Kg, Kg, Kg * 1e-6))
				{
					AddError(FString::Printf(TEXT("%.3f kg are lost after %.2f s"), Kg - On - Far.Kg - Near.Kg - Got.Kg, Time));
					return false;
				}
			}
			TestEqual(TEXT("the whole price arrives"), Got.Value, 120.0, 0.1);
			TestEqual(TEXT("so does what it is made of"), Got.Ground[0] + Got.Crystals[1], float(Power.Pile * 12 + 3), float(Power.Pile * 0.01));
			Times[Rate] = Time;
		}
		AddInfo(FString::Printf(TEXT("level %d: %.0f kg/s, all there after %.1f s"), Level, Power.Rate(), Times[0]));
		TestEqual(TEXT("no sooner on a fast computer"), Times[0], Times[1], 0.3);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterBeltLineTest, "Krater.Belt.RunsRoundTheRingWithoutAStep", KraterTest::Kind)
bool FKraterBeltLineTest::RunTest(const FString& Parameters)
{
	for (int32 Side = 0; Side < 2; Side++)
	{
		FVector Out, WasOut, Was = FKraterBelts::At(Side, 2.5, WasOut);
		for (double Way = 2.55; Way <= 108; Way += 0.05)
		{
			const FVector Place = FKraterBelts::At(Side, Way, Out), Step = Place - Was;
			if (Step.Size() > 0.056 || Step.Size() < 0.035 || (Out | WasOut) < 0.99 || (Step.GetSafeNormal() | Out) < 0.99)
			{
				AddError(FString::Printf(TEXT("side %d, %.2f m: a step of %.3f m"), Side, Way, Step.Size()));
				return false;
			}
			Was = Place;
			WasOut = Out;
		}
		FVector2D Inward;
		const FVector2D Hopper = KraterRing::At(KraterRing::Furnace + (Side ? -40 : 40), Inward);
		TestTrue(TEXT("it passes right under a hopper"), FVector2D::Distance(FVector2D(FKraterBelts::At(Side, 40, Out)), Hopper) < 0.001);
	}
	return true;
}

#endif
