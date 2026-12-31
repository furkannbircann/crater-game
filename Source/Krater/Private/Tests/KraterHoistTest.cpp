#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "KraterHoistWork.h"
#include "KraterHoist.h"
#include "KraterGround.h"
#include "KraterStock.h"
#include "KraterTestGround.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterBucketColourTest, "Krater.Hoist.BucketFollowsTheLoad", KraterTest::Kind)
bool FKraterBucketColourTest::RunTest(const FString& Parameters)
{
	FKraterLoad Load;
	const auto Clay = AKraterGround::GetPaint(EKraterLayer::Clay);
	const auto Rock = AKraterGround::GetPaint(EKraterLayer::BlueRock);
	Load.Ground[EKraterLayer::Clay] = 3;
	Load.Kg = 3;
	TestTrue(TEXT("pure clay"), FKraterHoistModel::LoadColour(Load).Equals(Clay));
	Load.Ground[EKraterLayer::BlueRock] = 1;
	Load.Kg = 4;
	TestTrue(TEXT("three parts clay, one part blue rock"), FKraterHoistModel::LoadColour(Load).Equals(Clay * 0.75f + Rock * 0.25f));
	Load.Take(4);
	Load.Kg = Load.Ground[EKraterLayer::BlueRock] = 1;
	TestTrue(TEXT("new contents replace old colour"), FKraterHoistModel::LoadColour(Load).Equals(Rock));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterStockBuyTest, "Krater.Stock.TheLockComesBeforeTheMachine", KraterTest::Kind)
bool FKraterStockBuyTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	constexpr int32 Hoist = EKraterMachine::Hoist;
	FKraterStock Stock;
	const double Lock = *Stock.Price(Hoist, Tune), First = *FKraterStock::BuildPrice(Hoist, 0, Tune);
	double Money = Lock - 1;
	TestFalse(TEXT("the lock holds when the money is short"), Stock.Buy(Hoist, Money, Tune) || Stock.bOpen[Hoist]);
	Money = Lock + First;
	TestTrue(TEXT("the lock opens"), Stock.Buy(Hoist, Money, Tune) && Stock.bOpen[Hoist]);
	TestEqual(TEXT("opening gives no machine"), Stock.Owned[Hoist], 0);
	TestTrue(TEXT("then one can be bought"), Stock.Buy(Hoist, Money, Tune));
	TestEqual(TEXT("both prices are paid, no more"), Money, 0.0);
	TestEqual(TEXT("it waits to be built"), Stock.Held[Hoist], 1);

	Money = 1e12;
	double Last = First;
	while (const TOptional<double> Price = Stock.Price(Hoist, Tune))
	{
		TestTrue(TEXT("each costs more than the one before"), *Price > Last);
		Last = *Price;
		if (!Stock.Buy(Hoist, Money, Tune))
		{
			break;
		}
	}
	TestEqual(TEXT("it ends at the most there may be"), Stock.Owned[Hoist], Tune.MachinePrice[Hoist].Top);
	TestFalse(TEXT("and sells no more"), Stock.Buy(Hoist, Money, Tune));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterStockStepsTest, "Krater.Stock.EveryPurchaseIsAStepOfItsOwn", KraterTest::Kind)
bool FKraterStockStepsTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	constexpr int32 Hoist = EKraterMachine::Hoist;
	FKraterStock Stock;
	double Money = 1e12;
	for (int32 Step = 0; Step <= Tune.MachinePrice[Hoist].Top; Step++) // the lock, and then every machine
	{
		const double Price = Stock.Price(Hoist, Tune).Get(0);
		TestEqual(TEXT("so many are paid for"), Stock.GetSteps(Hoist), Step);
		TestFalse(TEXT("a coin short"), Stock.CanBuy(Hoist, Price - 1, Tune));
		TestTrue(TEXT("the exact price is enough"), Stock.CanBuy(Hoist, Price, Tune));
		Stock.Buy(Hoist, Money, Tune);
	}
	TestFalse(TEXT("then there is nothing left to buy"), Stock.CanBuy(Hoist, Money, Tune));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterStockBeltTest, "Krater.Stock.TheCrewMayOwnAsManyBeltsAsItLikes", KraterTest::Kind)
bool FKraterStockBeltTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	constexpr int32 Belt = EKraterMachine::Belt, Many = 20;
	FKraterStock Stock;
	double Money = 1e12, Last = 0;
	TestTrue(TEXT("the lock opens"), Stock.Buy(Belt, Money, Tune));
	for (int32 N = 0; N < Many; N++)
	{
		const double Price = Stock.Price(Belt, Tune).Get(0);
		TestTrue(TEXT("each still costs more than the one before"), Price > Last);
		TestTrue(TEXT("one more"), Stock.Buy(Belt, Money, Tune));
		Last = Price;
	}
	TestEqual(TEXT("far more than there once were"), Stock.Owned[Belt], Many);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterHoistSpotTest, "Krater.Hoist.StandsOnTheRimAndReachesThePit", KraterTest::Kind)
bool FKraterHoistSpotTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const FVector Away(0, 0, 0);
	int32 Good = 0;
	for (int32 Along = 0; Along < KraterRing::Length; Along++)
	{
		FVector2D Inward;
		const FVector2D Place = KraterRing::At(Along, Inward);
		TestTrue(TEXT("the ring leads back to itself"), FMath::Abs(KraterRing::Between(KraterRing::Nearest(Place), Along)) < 0.001 || FMath::Abs(FMath::Abs(Place.X) - FMath::Abs(Place.Y)) < 0.001);
		for (int32 Turn = -1; Turn <= 1; Turn++)
		{
			const FKraterHoistSpot Spot = FKraterHoistSpot::Plan(Place, Turn, Tune);
			if (Spot.Problem(Away, {}))
			{
				continue;
			}
			Good++;
			TestTrue(TEXT("the tower stands off the claim"), FMath::Max(FMath::Abs(Spot.Stand.X), FMath::Abs(Spot.Stand.Y)) - 1.2 > FKraterField::Rim);
			TestTrue(TEXT("the bucket comes down on the claim"), FMath::Max(FMath::Abs(Spot.Bucket.X), FMath::Abs(Spot.Bucket.Y)) + 1 < FKraterField::Edge);
			TestEqual(TEXT("at the end of the boom"), FVector2D::Distance(Spot.Stand, Spot.Bucket), double(Tune.HoistBoom), 0.001);
		}
	}
	AddInfo(FString::Printf(TEXT("%d of %d places are free"), Good, int32(KraterRing::Length) * 3));
	TestTrue(TEXT("most of the rim is free"), Good > 400);

	const FKraterHoistSpot Spot = FKraterHoistSpot::Plan(FVector2D(12, -34), 0, Tune);
	TestNull(TEXT("a free place"), Spot.Problem(FVector(12, -35, 0), {}));
	TestNotNull(TEXT("beside the furnace"), FKraterHoistSpot::Plan(FVector2D(3, -34), 0, Tune).Problem(Away, {}));
	TestNotNull(TEXT("in the corner"), FKraterHoistSpot::Plan(FVector2D(30, -31), 0, Tune).Problem(Away, {}));
	TestNotNull(TEXT("bucket beside the claim"), FKraterHoistSpot::Plan(FVector2D(21, -31), -1, Tune).Problem(Away, {}));
	TestNull(TEXT("the boom turned the other way"), FKraterHoistSpot::Plan(FVector2D(21, -31), 1, Tune).Problem(Away, {}));
	TestNotNull(TEXT("beside another hoist"), Spot.Problem(Away, { Spot.Along + 3 }));
	TestNotNull(TEXT("from inside the pit"), Spot.Problem(FVector(12, -10, -5), {}));
	TestNotNull(TEXT("on top of the player"), Spot.Problem(FVector(Spot.Stand, 0), {}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterHoistWorkTest, "Krater.Hoist.BringsEverythingUpAndLosesNothing", KraterTest::Kind)
bool FKraterHoistWorkTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const FKraterHoistPower Power = FKraterHoistPower::At(1, Tune);
	double Times[2];
	for (int32 Rate = 0; Rate < 2; Rate++)
	{
		const double Seconds = Rate ? 1.0 / 144 : 1.0 / 30;
		FKraterHoistWork Work;
		FKraterLoad Bag = { 200, 90 };
		double Time = 0;
		while (Time < 120 && Work.Hopper.Kg < 199)
		{
			TArray<FKraterLoad*> Bags;
			if (Bag.Kg > 0.5)
			{
				Bags.Add(&Bag);
			}
			Work.Run(Seconds, -10, Power, Bags, Tune);
			Time += Seconds;
			if (!FMath::IsNearlyEqual(Bag.Kg + Work.Load.Kg + Work.Hopper.Kg, 200, 0.1) || Work.Load.Kg > Power.Cap + 0.001 || Work.Height < -10.001 || Work.Height > FKraterHoistWork::Top)
			{
				AddError(FString::Printf(TEXT("after %.2f s: %.2f kg in the bag, %.2f in the bucket, %.2f in the hopper, bucket at %.2f m"), Time, Bag.Kg, Work.Load.Kg, Work.Hopper.Kg, Work.Height));
				return false;
			}
		}
		TestEqual(TEXT("the hopper has the whole price"), Work.Hopper.Value, 90.0, 0.5);
		Times[Rate] = Time;
	}
	AddInfo(FString::Printf(TEXT("200 kg from 10 m down in %.1f s"), Times[0]));
	TestEqual(TEXT("just as fast at any frame rate"), Times[0], Times[1], 1.0);

	FKraterHoistWork Full;
	FKraterLoad Endless = { 1e6, 1e6 };
	for (int32 N = 0; N < 30 * 300; N++)
	{
		FKraterLoad* Bags[] = { &Endless };
		Full.Run(1.0 / 30, -2, Power, Bags, Tune);
	}
	TestTrue(TEXT("a full hopper stops it"), Full.State == FKraterHoistWork::In && Full.Hopper.Kg >= Power.Cap * Tune.HopperTrips && Full.Hopper.Kg < Power.Cap * (Tune.HopperTrips + 1));
	Full.Hopper.Take(1e6);
	Full.Run(1.0 / 30, -2, Power, {}, Tune);
	TestTrue(TEXT("and room lets it go on"), Full.State == FKraterHoistWork::Out);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGroundTopTest, "Krater.Ground.TheOpenFloorIsFound", KraterTest::Kind)
bool FKraterGroundTopTest::RunTest(const FString& Parameters)
{
	FKraterField Field = KraterTest::MakeGround();
	TestEqual(TEXT("untouched ground"), Field.TopAt(5, 5), 0.0, 0.15);
	for (double Z = 0; Z > -20; Z -= 0.5)
	{
		Field.Dig({ FVector(5, 5, Z), 1.4f, EKraterLayer::VoidGlass });
	}
	const double Floor = Field.TopAt(5, 5);
	TestTrue(TEXT("the bottom of a shaft"), Floor < -20 && Floor > -22);
	TestEqual(TEXT("lies where the ground begins"), Field.Sample(FVector(5, 5, Floor)), 0.0, 0.1);
	TestEqual(TEXT("the ground beside it stays"), Field.TopAt(10, 5), 0.0, 0.15);
	return true;
}

#endif
