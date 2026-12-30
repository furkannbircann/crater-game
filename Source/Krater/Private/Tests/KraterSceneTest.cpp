#include "KraterTestPit.h"
#include "KraterCore.h"
#include "KraterMovement.h"
#include "KraterScene.h"
#include "KraterSign.h"
#include "KraterVendor.h"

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
			Digger.SetActorLocation((Way * (Tune.BorderRadius - 3.5) + FVector(0, 0, High)) * 100);
			Digger.SetActorLocation((Way * (Tune.BorderRadius + 26) + FVector(0, 0, High)) * 100, true);
			const double Far = Digger.GetActorLocation().Size2D() / 100;
			TestTrue(TEXT("a save may put them back there, and not beyond"), AKraterScene::IsInside(Digger.GetActorLocation()) && !AKraterScene::IsInside((Way * (Tune.BorderRadius + 2) + FVector(0, 0, High)) * 100));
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterSceneMirrorTest, "Krater.Scene.TheAltarMirrorsTheSeller", KraterTest::Kind)
bool FKraterSceneMirrorTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	const FVector Seat = AKraterCore::GetSeat(), Seller = UGameplayStatics::GetActorOfClass(Pit.GetTestWorld(), AKraterVendor::StaticClass())->GetActorLocation();
	TestTrue(TEXT("as far on the other side of the furnace, and as far back"), FMath::IsNearlyEqual(Seat.X, -Seller.X, 1) && FMath::IsNearlyEqual(Seat.Y, Seller.Y, 1));
	const FVector Player(0, 30, 1);
	for (const double Off : { -4.8, -2.4, 0.0, 2.4 })
	{
		TestNotNull(FString::Printf(TEXT("no nest %.1f m beside it"), Off), FKraterSite().PlaceNest(FVector(Seat.X / 100 + Off, -33, 0), Player).Problem);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterSceneStonesTest, "Krater.Scene.StonesLieOnTheMountains", KraterTest::Kind)
bool FKraterSceneStonesTest::RunTest(const FString& Parameters)
{
	const double Border = GetDefault<UKraterTuning>()->BorderRadius;
	int32 All = 0;
	for (int32 Kind = 0; Kind < AKraterScene::StoneKinds; Kind++)
	{
		const TArray<FTransform> Stones = AKraterScene::PlaceStones(Kind);
		All += Stones.Num();
		for (const FTransform& Stone : Stones)
		{
			const FVector At = Stone.GetLocation() / 100;
			const double Size = Stone.GetScale3D().X, Over = At.Z - FKraterField::CraterHeight(At.X, At.Y);
			if (At.Size2D() - Size < Border || Over > 0.02 || Over < -0.5 * Size - 0.25)
			{
				AddError(FString::Printf(TEXT("a stone of kind %d, %.2f m big, lies %.1f m out and %.2f m over the ground"), Kind, Size, At.Size2D(), Over));
				return false;
			}
		}
	}
	TestTrue(FString::Printf(TEXT("%d stones"), All), All > 300);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterSceneSignsTest, "Krater.Scene.TheNeonSignsFlickerOnlyNowAndThen", KraterTest::Kind)
bool FKraterSceneSignsTest::RunTest(const FString& Parameters)
{
	int32 Dim = 0, All = 0;
	for (double Seconds = 0; Seconds < 190; Seconds += 0.02, All++)
	{
		Dim += UKraterSign::GetShine(Seconds, 77) < 1;
	}
	TestTrue(FString::Printf(TEXT("dim in %d of %d moments"), Dim, All), Dim > 0 && Dim < All / 20);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterSceneShelvesTest, "Krater.Scene.TheSellersShelvesOpenOneByOne", KraterTest::Kind)
bool FKraterSceneShelvesTest::RunTest(const FString& Parameters)
{
	const TGuardValue<bool> WithMole(GetMutableDefault<UKraterTuning>()->bMole, true);
	FPit Pit;
	const auto Of = [](const FPit& From) { return CastChecked<AKraterVendor>(UGameplayStatics::GetActorOfClass(From.GetTestWorld(), AKraterVendor::StaticClass())); };
	const AKraterVendor& Seller = *Of(Pit);
	for (int32 Machine = 0; Machine < EKraterMachine::Count; Machine++)
	{
		FBox Room;
		const FBox Is = Seller.GetShown(Machine, Room);
		TestTrue(FString::Printf(TEXT("%s fits: %s in %s"), KraterMachineNames[Machine], *Is.ToString(), *Room.ToString()), Is.IsValid && Room.ExpandBy(0.5).IsInside(Is) && Is.GetSize().GetMax() > 25);
	}
	Pit.Run(3);
	Pit.Crew().Stock.bOpen[EKraterMachine::Bore] = true;
	Pit.Run(1);
	TestTrue(TEXT("its shutter goes up"), Seller.GetOpened(EKraterMachine::Bore) > 0.1 && Seller.GetOpened(EKraterMachine::Bore) < 0.9);
	Pit.Run(3);
	for (int32 Machine = 0; Machine < EKraterMachine::Count; Machine++)
	{
		TestEqual(FString(KraterMachineNames[Machine]), Seller.GetOpened(Machine), Machine == EKraterMachine::Bore ? 1.f : 0.f);
	}
	FPit Kept;
	Kept.Crew().Stock.bOpen[EKraterMachine::Mole] = true;
	Kept.Run(0.2);
	TestEqual(TEXT("what a save has opened is open from the start"), Of(Kept)->GetOpened(EKraterMachine::Mole), 1.f);

	const TGuardValue<bool> WithoutMole(GetMutableDefault<UKraterTuning>()->bMole, false);
	FPit Without;
	FBox Room;
	TestFalse(TEXT("without the mole nothing stands in its bay"), Of(Without)->GetShown(EKraterMachine::Mole, Room).IsValid != 0);
	TestTrue(TEXT("the bay beside it is as it was"), Of(Without)->GetShown(EKraterMachine::Bridge, Room).IsValid != 0);
	Without.Crew().Stock.bOpen[EKraterMachine::Mole] = true;
	Without.Run(4);
	TestEqual(TEXT("and it stays shut"), Of(Without)->GetOpened(EKraterMachine::Mole), 0.f);
	return true;
}

#endif
