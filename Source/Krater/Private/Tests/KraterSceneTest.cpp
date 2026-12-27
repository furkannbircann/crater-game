#include "KraterTestPit.h"
#include "KraterCore.h"
#include "KraterMovement.h"
#include "KraterScene.h"

#if WITH_DEV_AUTOMATION_TESTS

using KraterTest::FPit;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterSceneBorderTest, "Krater.Scene.NobodyLeavesTheCrater", KraterTest::Kind)
bool FKraterSceneBorderTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FPit Pit;
	AKraterDigger& Digger = Pit.Join();
	for (int32 Turn = 0; Turn < 360; Turn += 5)
	{
		const FVector Way = FRotator(0, Turn, 0).Vector();
		for (const double High : { 1.5, 6.0, double(Tune.JetCeiling) })
		{
			Digger.SetActorLocation((Way * 40.5 + FVector(0, 0, High)) * 100);
			Digger.SetActorLocation((Way * 70 + FVector(0, 0, High)) * 100, true);
			const double Far = Digger.GetActorLocation().Size2D() / 100;
			TestTrue(TEXT("a save may put them back there, and not beyond"), AKraterScene::IsInside(Digger.GetActorLocation()) && !AKraterScene::IsInside((Way * 46 + FVector(0, 0, High)) * 100));
			TestTrue(FString::Printf(TEXT("%d degrees, %.0f m high: held at %.1f m"), Turn, High, Far), Far <= Tune.BorderRadius && Far > Tune.BorderRadius - 1.5);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterSceneCeilingTest, "Krater.Scene.TheJetpackHangsUnderItsCeiling", KraterTest::Kind)
bool FKraterSceneCeilingTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FPit Pit;
	AKraterDigger& Digger = Pit.Join();
	Pit.Crew().Upgrades.Level[EKraterUpgrade::Jet] = FKraterUpgrades::Top(EKraterUpgrade::Jet, Tune);
	const auto Fly = [&](const FVector& From, double Seconds)
	{
		Digger.SetFuel({});
		Digger.SetActorLocation(From);
		Digger.GetLegs().Velocity = FVector::ZeroVector;
		Digger.GetLegs().SetMovementMode(MOVE_Falling);
		Digger.GetLegs().Set(EKraterDoing::Jets, true);
		Pit.Run(Seconds);
		return Digger.GetActorLocation().Z / 100;
	};
	const double High = Fly(FVector(0, 0, 300), 8);
	TestTrue(FString::Printf(TEXT("it hangs at %.2f m"), High), High < Tune.JetCeiling + 0.1 && High > Tune.JetCeiling - 1);
	TestTrue(TEXT("and stays there"), FMath::Abs(Fly(Digger.GetActorLocation(), 2) - High) < 0.6);
	Pit.Ground().Dig({ FVector(0, 0, -30), 8, EKraterLayer::VoidGlass });
	const double Under = Fly(FVector(0, 0, -3400), 1);
	const TGuardValue<float> NoCeiling(GetMutableDefault<UKraterTuning>()->JetCeiling, 1000.f);
	const double Free = Fly(FVector(0, 0, -3400), 1);
	TestTrue(FString::Printf(TEXT("in the pit it is as fast as without a ceiling: from -34 m to %.2f m, and to %.2f m"), Under, Free), Under > -32 && FMath::IsNearlyEqual(Under, Free, 0.01));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterScenePlacesTest, "Krater.Scene.NothingStandsInTheWay", KraterTest::Kind)
bool FKraterScenePlacesTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const TArray<FTransform> Rocks = AKraterScene::PlaceRocks(false), Spires = AKraterScene::PlaceRocks(true), Flags = AKraterScene::PlaceFlags();
	TestTrue(TEXT("there are rocks"), Rocks.Num() > 20 && Spires.Num() > 4);
	for (const FTransform& Rock : Rocks)
	{
		const double Far = Rock.GetLocation().Size2D() / 100 - 2.1 * Rock.GetScale3D().X;
		TestTrue(FString::Printf(TEXT("a rock begins at %.1f m"), Far), Far > Tune.BorderRadius);
	}
	for (const FTransform& Spire : Spires)
	{
		const double Far = Spire.GetLocation().Size2D() / 100 - 3.3 * Spire.GetScale3D().X;
		TestTrue(FString::Printf(TEXT("a spire begins at %.1f m"), Far), Far > Tune.BorderRadius);
	}
	for (const FTransform& Flag : Flags)
	{
		const double Out = FVector2D(Flag.GetLocation()).GetAbsMax() / 100;
		TestTrue(FString::Printf(TEXT("a flag stands %.2f m out"), Out), Out > FKraterField::Edge && Out < FKraterField::Rim);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterSceneAltarTest, "Krater.Scene.ThePlayerWalksUpToTheCoresAltar", KraterTest::Kind)
bool FKraterSceneAltarTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	AKraterDigger& Digger = Pit.Join();
	const FVector Seat = AKraterCore::GetSeat();
	Digger.SetActorLocation(FVector(Seat.X, Seat.Y + 450, 95));
	Digger.GetLegs().SetMovementMode(MOVE_Walking);
	for (double Time = 0; Time < 3; Time += 0.05)
	{
		Digger.AddMovementInput(FVector(0, -1, 0));
		Pit.Run(0.1);
	}
	const FVector Off = Digger.GetActorLocation() - Seat;
	TestTrue(FString::Printf(TEXT("stands before it, at %s"), *Off.ToString()), Off.Size2D() < 110 && Off.Y > 20 && Off.Z > -40);
	return true;
}

#endif
