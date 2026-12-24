#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "KraterShakerWork.h"
#include "KraterSite.h"
#include "KraterTestGround.h"
#include "KraterUpgrades.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterLooseGroundTest, "Krater.Shaker.LooseGroundStaysAndIsDugFaster", KraterTest::Kind)
bool FKraterLooseGroundTest::RunTest(const FString& Parameters)
{
	const FKraterField Firm = KraterTest::MakeGround();
	FKraterField Loose = Firm;
	const FVector Place(3, -8, 0);
	constexpr double Radius = 3;
	const int32 Voxels = Loose.CountFirm(Place, Radius, EKraterLayer::BlueRock);
	Loose.Loosen(Place, Radius, EKraterLayer::BlueRock);
	TestTrue(TEXT("there was something to break"), Voxels > 200);
	TestEqual(TEXT("nothing is left to break"), Loose.CountFirm(Place, Radius, EKraterLayer::BlueRock), 0);
	TestTrue(TEXT("it is loose inside and firm outside"), Loose.IsLoose(Place - FVector(0, 0, 1)) && !Loose.IsLoose(Place - FVector(0, 0, Radius + 1)) && !Loose.IsLoose(Place + FVector(Radius + 1, 0, -1)));

	const TArray<int32> Dirty = Loose.TakeDirty();
	int32 Cracked = 0;
	for (int32 N = 0; N < FKraterField::NumChunks; N++)
	{
		FKraterChunkMesh Before, After;
		Firm.BuildChunk(N, Before);
		Loose.BuildChunk(N, After);
		TestTrue(TEXT("the surface stays where it was"), Before.Vertices == After.Vertices && Before.Triangles == After.Triangles);
		if (Before.Loose != After.Loose)
		{
			Cracked++;
			TestTrue(TEXT("a chunk that looks different is redrawn"), Dirty.Contains(N));
		}
	}
	TestTrue(TEXT("the cracks can be seen"), Cracked > 0);

	FKraterField FirmDug = Firm;
	const FKraterBite Bite = { Place - FVector(0, 0, 0.2), 0.72f, EKraterLayer::Clay };
	const double Slow = FirmDug.Dig(Bite).Load.Kg, Fast = Loose.Dig(Bite).Load.Kg;
	AddInfo(FString::Printf(TEXT("a bite takes %.0f kg of firm ground and %.0f kg of loose ground"), Slow, Fast));
	TestTrue(TEXT("a bite takes much more loose ground"), Slow > 0 && Fast > Slow * 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterLooseLayerTest, "Krater.Shaker.LooseGroundLetsAToolOneLayerFurther", KraterTest::Kind)
bool FKraterLooseLayerTest::RunTest(const FString& Parameters)
{
	const auto DigDown = [](FKraterField& Field, const FVector2D& Place)
	{
		FVector Hit(Place, 1);
		for (int32 N = 0; N < 300 && Field.Ray(FVector(Place, Hit.Z + 1), FVector::DownVector, 5, Hit); N++)
		{
			Field.Dig({ Hit - FVector(0, 0, 0.2), 0.72f, EKraterLayer::Clay });
		}
		return Hit.Z;
	};
	const FVector2D Place(2, 2);
	FKraterField Firm = KraterTest::MakeGround(), Weak = Firm, Strong = Firm;
	const double Rock = -GetDefault<UKraterTuning>()->LayerDepth[1], Next = -GetDefault<UKraterTuning>()->LayerDepth[2];
	for (double Z = 0; Z > Next - 4; Z -= 1.5)
	{
		Weak.Loosen(FVector(Place, Z), 3, EKraterLayer::Clay);
		Strong.Loosen(FVector(Place, Z), 3, EKraterLayer::Bedrock);
	}
	const double FirmEnd = DigDown(Firm, Place), WeakEnd = DigDown(Weak, Place), StrongEnd = DigDown(Strong, Place);
	AddInfo(FString::Printf(TEXT("the shovel ends at %.1f m, %.1f m with a weak shaker, %.1f m with a strong one"), FirmEnd, WeakEnd, StrongEnd));
	TestTrue(TEXT("the rock stops it"), FMath::Abs(FirmEnd - Rock) < 1.6);
	TestTrue(TEXT("a shaker that does not break the rock is no help"), FMath::Abs(WeakEnd - Rock) < 1.6);
	TestTrue(TEXT("through the loose rock, not into the layer after it"), FMath::Abs(StrongEnd - Next) < 1.6);

	FKraterField Deep = Firm;
	TestEqual(TEXT("the bedrock never breaks"), Deep.CountFirm(FVector(0, 0, -FKraterField::BedDepth - 2), 1, EKraterLayer::Bedrock), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterShakerStandTest, "Krater.Shaker.StandsOnTheGroundAndComesDownWithIt", KraterTest::Kind)
bool FKraterShakerStandTest::RunTest(const FString& Parameters)
{
	FKraterField Field = KraterTest::MakeGround();
	const FVector Away(0, 20, 0), Top(3, -8, Field.TopAt(3, -8));
	const FKraterBulk Bulk = FKraterShakerWork::Bulk();
	const FKraterPlan Plan = FKraterSite().PlaceShaker(Field, Top, Away);
	const FKraterStand Flat = Plan.Stand;
	TestNull(TEXT("it stands on flat ground"), Plan.Problem);
	TestTrue(TEXT("on it, not in it"), FMath::Abs(Flat.Foot.Z - Top.Z) < 0.25);
	TestNotNull(TEXT("not on the one who builds it"), FKraterSite().PlaceShaker(Field, Top, Flat.Foot + FVector(0.5, 0, 0.9)).Problem);
	TestNotNull(TEXT("not on another"), FKraterSite({ { Flat.Foot + FVector(1.5, 0, 0) } }).PlaceShaker(Field, Top, Away).Problem);
	TestNotNull(TEXT("not under a bucket"), FKraterSite({ {}, {}, { FVector2D(Flat.Foot) + FVector2D(1, 0) } }).PlaceShaker(Field, Top, Away).Problem);
	TestNotNull(TEXT("not past the claim"), FKraterSite().PlaceShaker(Field, FVector(FKraterField::Edge - 0.2, 0, 0), Away).Problem);

	for (int32 N = 0; N < 25; N++) // a pit with steep sides, two metres deep
	{
		Field.Dig({ Top + FVector((N % 5 - 2) * 0.8, (N / 5 - 2) * 0.8, -1), 1.2f, EKraterLayer::Clay });
	}
	const FKraterStand Low = FKraterStand::On(Field, Flat.Foot, Bulk);
	AddInfo(FString::Printf(TEXT("it comes down from %.2f m to %.2f m"), Flat.Foot.Z, Low.Foot.Z));
	TestTrue(TEXT("it comes down with the ground"), Low.Foot.Z < Flat.Foot.Z - 1);
	TestNotNull(TEXT("not into the side of the pit"), FKraterSite().PlaceShaker(Field, Low.Foot + FVector(2.8, 0, 0), Away).Problem);
	FKraterStand Again = Low;
	for (int32 N = 0; N < 20; N++)
	{
		Again = FKraterStand::On(Field, Again.Foot, Bulk);
	}
	TestTrue(TEXT("it stays where it came to rest"), FVector::Distance(Again.Foot, Low.Foot) < 0.02);

	FKraterField Cave = KraterTest::MakeGround();
	for (double X = -2; X <= 2; X += 0.8)
	{
		Cave.Dig({ FVector(3 + X, -8, -4), 1.2f, EKraterLayer::VoidGlass });
	}
	const FKraterPlan Inside = FKraterSite().PlaceShaker(Cave, FVector(3, -8, -4), Away);
	TestTrue(TEXT("it finds the floor of a cave"), Inside.Stand.Foot.Z < -4);
	TestNotNull(TEXT("and has no room there"), Inside.Problem);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterShakerWorkTest, "Krater.Shaker.WindsUpWaitsAndStrikesOnce", KraterTest::Kind)
bool FKraterShakerWorkTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const FKraterShakerPower Power = FKraterShakerPower::At(1, Tune);
	constexpr double Frame = 1.0 / 60;
	FKraterShakerWork Work;
	bool bGround = false;
	const auto Run = [&](double Seconds)
	{
		int32 Strikes = 0;
		for (double Time = 0; Time < Seconds; Time += Frame)
		{
			Strikes += Work.Run(Frame, Power, [&] { return bGround; });
		}
		return Strikes;
	};
	TestEqual(TEXT("it does not strike while it winds up"), Run(Power.Wind * 0.9), 0);
	TestTrue(TEXT("nor wait"), !Work.bWaits && Work.Weight > 0.85 && Work.Weight < 0.95);
	TestEqual(TEXT("nor strike where all is loose"), Run(Power.Wind), 0);
	TestTrue(TEXT("it waits at the top"), Work.bWaits && Work.Weight == 1);
	bGround = true;
	TestEqual(TEXT("then it strikes once"), Run(1.5), 1);
	TestTrue(TEXT("and winds up again"), !Work.bWaits && !Work.bFalls && Work.Weight > 0 && Work.Weight < 0.2);
	TestEqual(TEXT("once each round"), Run((Power.Wind + FKraterShakerWork::Drop) * 3), 3);

	const int32 Top = Tune.UpgradePrice[EKraterUpgrade::Shaker].Top;
	for (int32 Level = 2; Level <= Top; Level++)
	{
		const FKraterShakerPower Was = FKraterShakerPower::At(Level - 1, Tune), Is = FKraterShakerPower::At(Level, Tune);
		TestTrue(TEXT("each level is better"), Is.Radius > Was.Radius && Is.Wind < Was.Wind && Is.MaxLayer >= Was.MaxLayer);
	}
	TestEqual(TEXT("the last breaks the hardest layer there is"), FKraterShakerPower::At(Top, Tune).MaxLayer, int32(EKraterLayer::VoidGlass));
	return true;
}

#endif
