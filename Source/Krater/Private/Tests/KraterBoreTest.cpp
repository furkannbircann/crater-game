#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "KraterBoreWork.h"
#include "KraterShakerWork.h"
#include "KraterSite.h"
#include "KraterTestGround.h"
#include "KraterUpgrades.h"

namespace
{
	/** A drill without its looks: it digs, and comes down with its floor at once. */
	struct FDrill
	{
		FKraterField Field;
		FVector Foot = FVector::ZeroVector;
		FKraterBoreWork Work;
		FKraterBorePower Power;

		FDrill(const FVector2D& Place, int32 Level) : Field(KraterTest::MakeGround()), Power(FKraterBorePower::At(Level, *GetDefault<UKraterTuning>()))
		{
			Foot = FKraterStand::On(Field, FVector(Place, 0), FKraterBoreWork::Bulk()).Foot;
		}

		/** Kilos it cut in this time. */
		double Run(double Seconds, TFunctionRef<bool(const FVector&)> IsFree = [](const FVector&) { return true; })
		{
			constexpr double Frame = 1.0 / 30;
			const double Had = Work.Load.Kg;
			for (double Time = 0; Time < Seconds; Time += Frame)
			{
				FKraterBite Bite;
				if (Work.Run(Frame, Field, Foot, Power, IsFree, Bite))
				{
					Work.Take(Field.Dig(Bite), Power);
				}
				Foot.Z = FMath::Min(Foot.Z, FKraterStand::On(Field, Foot, FKraterBoreWork::Bulk()).Foot.Z);
			}
			return Work.Load.Kg - Had;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterBoreSinksTest, "Krater.Bore.SinksAShaftUntilItIsFull", KraterTest::Kind)
bool FKraterBoreSinksTest::RunTest(const FString& Parameters)
{
	FDrill Drill(FVector2D(3, -8), 1);
	const double Start = Drill.Foot.Z, Kilos = Drill.Run(40);
	AddInfo(FString::Printf(TEXT("%.1f kg a second in firm ground, %.1f m deep after 40 s"), Kilos / 40, Start - Drill.Foot.Z));
	TestTrue(TEXT("it digs"), Kilos > 20);
	TestTrue(TEXT("and sinks"), Start - Drill.Foot.Z > 0.4);
	Drill.Run(400);
	TestEqual(TEXT("then it is full"), int32(Drill.Work.State), int32(FKraterBoreWork::Full));
	const double Full = Drill.Work.Load.Kg;
	TestTrue(TEXT("with little more than it holds"), Full >= Drill.Power.Cap && Full < Drill.Power.Cap + 40);
	TestEqual(TEXT("and waits"), Drill.Run(20), 0.0);
	Drill.Work.Load = FKraterLoad();
	TestTrue(TEXT("until it is emptied"), Drill.Run(20) > 5);

	// A digger with a body 0.6 m wide has to fit between the machine and the shaft's wall
	Drill.Power.Cap = MAX_dbl;
	Drill.Run(150);
	double Narrowest = MAX_dbl;
	for (int32 N = 0; N < 16; N++)
	{
		const FVector Way = FVector(1, 0, 0).RotateAngleAxis(N * 22.5, FVector::UpVector);
		double Room = 0;
		while (Room < 4 && Drill.Field.Sample(Drill.Foot + Way * Room + FVector(0, 0, 1.2)) < 0)
		{
			Room += 0.05;
		}
		Narrowest = FMath::Min(Narrowest, Room);
	}
	AddInfo(FString::Printf(TEXT("the shaft is %.2f m wide at its narrowest, beside a machine of %.2f m"), Narrowest, FKraterBoreWork::Bulk().Half));
	TestTrue(TEXT("nobody gets stuck beside it"), Narrowest > 0.75 + 0.75);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterBoreLooseTest, "Krater.Bore.DigsFasterAndDeeperInLooseGround", KraterTest::Kind)
bool FKraterBoreLooseTest::RunTest(const FString& Parameters)
{
	const FVector2D Place(3, -8);
	FDrill Firm(Place, 1), Loose(Place, 1);
	const double Reach = FKraterShakerPower::At(1, *GetDefault<UKraterTuning>()).Radius;
	Loose.Field.Loosen(Loose.Foot, Reach, EKraterLayer::BlueRock);
	const double Slow = Firm.Run(20), Fast = Loose.Run(20);
	AddInfo(FString::Printf(TEXT("%.1f kg a second in firm ground, %.1f in loose ground"), Slow / 20, Fast / 20));
	TestTrue(TEXT("more than twice as fast"), Fast > Slow * 2);

	// Down to the rock, which stops it, and through that with a shaker on its deck
	FDrill Drill(Place, 1);
	Drill.Power.Cap = MAX_dbl;
	Drill.Run(900);
	const double Rock = -GetDefault<UKraterTuning>()->LayerDepth[1], Next = -GetDefault<UKraterTuning>()->LayerDepth[2];
	AddInfo(FString::Printf(TEXT("firm rock stops it at %.1f m"), Drill.Foot.Z));
	TestTrue(TEXT("the blue rock stops it"), Drill.Work.State == FKraterBoreWork::Hard && Drill.Work.HardLayer == EKraterLayer::BlueRock && FMath::Abs(Drill.Foot.Z - Rock) < 1.6);
	for (int32 N = 0; N < 60; N++)
	{
		Drill.Field.Loosen(Drill.Foot, Reach, EKraterLayer::BlueRock);
		Drill.Run(15);
	}
	AddInfo(FString::Printf(TEXT("with a shaker it is stopped at %.1f m by %s, state %d"), Drill.Foot.Z, Drill.Work.HardLayer == INDEX_NONE ? TEXT("nothing") : KraterLayerNames[Drill.Work.HardLayer], int32(Drill.Work.State)));
	TestTrue(TEXT("a shaker gets it through that and no further"), Drill.Work.State == FKraterBoreWork::Hard && Drill.Work.HardLayer == EKraterLayer::Basalt && FMath::Abs(Drill.Foot.Z - Next) < 1.6);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterBoreBottomTest, "Krater.Bore.StopsAtTheBedrockAndWorksAroundPeople", KraterTest::Kind)
bool FKraterBoreBottomTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const int32 Top = Tune.UpgradePrice[EKraterUpgrade::Bore].Top;
	FDrill Drill(FVector2D(-4, 5), Top);
	Drill.Power.Cap = MAX_dbl;
	Drill.Run(3000);
	AddInfo(FString::Printf(TEXT("the best one is at %.1f m"), Drill.Foot.Z));
	TestTrue(TEXT("the best one gets to the bedrock and says so"), Drill.Work.State == FKraterBoreWork::Bottom && Drill.Foot.Z < -FKraterField::BedDepth + 1.6 && Drill.Foot.Z > -FKraterField::BedDepth - 1);

	FDrill Careful(FVector2D(3, -8), 1);
	const FVector Someone = Careful.Foot + FVector(1.6, 0, 0);
	const double Before = Careful.Field.TopAt(Someone.X, Someone.Y);
	bool bNear = false;
	Careful.Run(20, [&](const FVector& At) { const bool bFree = FVector::Dist2D(At, Someone) > 1.1; bNear |= !bFree; return bFree; });
	TestTrue(TEXT("somebody was in its way"), bNear);
	TestTrue(TEXT("and stands as before"), FMath::Abs(Careful.Field.TopAt(Someone.X, Someone.Y) - Before) < 0.25);
	TestTrue(TEXT("while it went on elsewhere"), Careful.Work.Load.Kg > 5);

	for (int32 Level = 2; Level <= Top; Level++)
	{
		const FKraterBorePower Was = FKraterBorePower::At(Level - 1, Tune), Is = FKraterBorePower::At(Level, Tune);
		TestTrue(TEXT("each level is better"), Is.Radius > Was.Radius && Is.Time < Was.Time && Is.Cap > Was.Cap && Is.MaxLayer >= Was.MaxLayer);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterBoreSiteTest, "Krater.Bore.StandsUnderShakersAndBuckets", KraterTest::Kind)
bool FKraterBoreSiteTest::RunTest(const FString& Parameters)
{
	const FKraterField Field = KraterTest::MakeGround();
	const FVector Away(0, 20, 0), Aim(3, -8, Field.TopAt(3, -8));
	const FKraterPlan Alone = FKraterSite().PlaceBore(Field, Aim, Away);
	const FVector Foot = Alone.Stand.Foot;
	TestNull(TEXT("it stands on flat ground"), Alone.Problem);
	TestNotNull(TEXT("not beside another"), FKraterSite({ {}, { Foot + FVector(3, 0, 0) } }).PlaceBore(Field, Aim, Away).Problem);
	TestNotNull(TEXT("not where its arm hits a shaker"), FKraterSite({ { Foot + FVector(2.2, 0, 0) } }).PlaceBore(Field, Aim, Away).Problem);

	const FKraterPlan UnderShaker = FKraterSite({ { Foot + FVector(0.8, 0, 0) } }).PlaceBore(Field, Aim, Away);
	TestTrue(TEXT("right under the shaker that is meant"), !UnderShaker.Problem && FVector2D::Distance(FVector2D(UnderShaker.Stand.Foot), FVector2D(Foot) + FVector2D(0.8, 0)) < 0.01);
	const FVector2D Bucket = FVector2D(Foot) + FVector2D(0, 1.5);
	const FKraterPlan UnderBucket = FKraterSite({ {}, {}, { Bucket } }).PlaceBore(Field, Aim, Away);
	TestTrue(TEXT("right under the bucket that is near"), !UnderBucket.Problem && FKraterSite::IsOver(UnderBucket.Stand.Foot, Bucket));

	const FKraterSite Taken({ {}, { Foot } });
	const FKraterPlan OnTop = Taken.PlaceShaker(Field, Aim, Away);
	TestTrue(TEXT("a shaker goes onto its deck"), !OnTop.Problem && FMath::IsNearlyEqual(OnTop.Stand.Foot.Z, Foot.Z + FKraterBoreWork::Bulk().Tall, 0.01));
	TestNotNull(TEXT("but not into its arm"), Taken.PlaceShaker(Field, Aim + FVector(2.4, 0, 0), Away).Problem);
	TestNotNull(TEXT("and only one"), FKraterSite({ { OnTop.Stand.Foot }, { Foot } }).PlaceShaker(Field, Aim, Away).Problem);
	TestNull(TEXT("a bucket may come down onto its deck"), Taken.BucketProblem(FVector2D(Foot) + FVector2D(0.2, 0)));
	TestNotNull(TEXT("but not onto its edge"), Taken.BucketProblem(FVector2D(Foot) + FVector2D(1, 0)));
	TestNull(TEXT("nor is it in the way far off"), Taken.BucketProblem(FVector2D(Foot) + FVector2D(4, 0)));
	return true;
}

#endif
