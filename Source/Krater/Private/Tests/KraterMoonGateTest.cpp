#include "KraterCore.h"
#include "KraterMoon.h"
#include "KraterMoonGate.h"
#include "KraterMoonGateWork.h"
#include "KraterMoonPlace.h"
#include "KraterTestPit.h"
#include "Components/CapsuleComponent.h"

#if WITH_DEV_AUTOMATION_TESTS

using KraterTest::FPit;

namespace
{
	/** Puts the core on its stand at this hour, with the seed in the moon already, as in a dig that is opened again. */
	void Kindle(FPit& Pit, float Hour)
	{
		const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
		Pit.Crew().Core.State = FKraterCoreWork::Stands;
		Pit.Crew().DayStart = FKraterDay::Until(Hour, Tune) - Pit.Crew().GetServerWorldTimeSeconds();
	}
	AKraterMoonGate& GateOf(const FPit& Pit) { return *CastChecked<AKraterMoonGate>(UGameplayStatics::GetActorOfClass(Pit.GetTestWorld(), AKraterMoonGate::StaticClass())); }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterRingRulesTest, "Krater.MoonGate.ItComesOnceAndIsLitOnce", KraterTest::Kind)
bool FKraterRingRulesTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FKraterMoonGateWork Work;
	TestFalse(TEXT("no light before the ring is there"), Work.Light(100, Tune));
	Work.Rise(100);
	TestTrue(TEXT("it begins with nothing"), Work.GetRise(100, Tune) == 0 && Work.GetSink(100, Tune) == 0);
	TestFalse(TEXT("no light while it comes"), Work.Light(100 + Tune.RingRises / 2, Tune));
	Work.Rise(150);
	TestEqual(TEXT("it comes once"), Work.Since, 100.0);
	const double There = 101 + Tune.RingRises;
	TestTrue(TEXT("then it is there, and dull"), Work.IsDull(There, Tune) && !Work.IsOpen(There, Tune) && Work.GetSink(There, Tune) == 1);
	for (int32 N = 0; N < FKraterMoonGateWork::Stones; N++)
	{
		TestEqual(TEXT("with all stones"), Work.GetStone(N, There, Tune), 1.f);
	}
	TestTrue(TEXT("somebody lights it"), Work.Light(There, Tune));
	TestFalse(TEXT("nobody walks through while it fills"), Work.IsOpen(There + Tune.RingFills / 2, Tune));
	TestFalse(TEXT("nor lights it again"), Work.Light(There + 1, Tune));
	TestTrue(TEXT("then it is open, and stays so"), Work.IsOpen(There + Tune.RingFills, Tune) && Work.IsOpen(There + 1e5, Tune));

	FKraterMoonGateWork Kept;
	Kept.State = FKraterMoonGateWork::Risen;
	TestTrue(TEXT("out of a save it is there at once"), Kept.IsDull(0, Tune));
	Kept.State = FKraterMoonGateWork::Lit;
	TestTrue(TEXT("or open at once"), Kept.IsOpen(0, Tune));

	TestTrue(TEXT("through its middle"), FKraterMoonGateWork::Crosses(FVector(0, 0.2, 0.9), FVector(0, -0.2, 0.9)));
	TestTrue(TEXT("and from behind"), FKraterMoonGateWork::Crosses(FVector(0.4, -0.2, 0.9), FVector(0.4, 0.2, 0.9)));
	TestFalse(TEXT("not past it"), FKraterMoonGateWork::Crosses(FVector(2.6, 0.2, 0.9), FVector(2.6, -0.2, 0.9)));
	TestFalse(TEXT("nor before it"), FKraterMoonGateWork::Crosses(FVector(0, 0.8, 0.9), FVector(0, 0.2, 0.9)));
	TestTrue(TEXT("the place that is kept free is the one where it stands"), (FKraterMoonGateWork::Foot * 100).Equals(FVector2D(AKraterMoonGate::GetFoot(AKraterMoonGate::InCamp).GetLocation()), 1));
	const FVector Left = FKraterMoonGateWork::GetPlace(4), Right = FKraterMoonGateWork::GetPlace(5);
	TestTrue(TEXT("the way goes between the two lowest stones"), FMath::IsNearlyEqual(Left.Z, Right.Z) && Left.X < -0.8 && Right.X > 0.8);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterRingNightTest, "Krater.MoonGate.ItComesInTheFirstNightThatTheMoonBurns", KraterTest::Kind)
bool FKraterRingNightTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const KraterTest::FTrial Trial;
	{
		FPit Pit;
		AKraterDigger& Digger = Pit.Join();
		FKraterLoad Bag;
		Bag.Kg = Bag.Ground[EKraterLayer::Dust] = 100;
		Pit.Crew().Sell(Bag);
		Pit.Crew().DayStart = FKraterDay::Until(23, Tune) - Pit.Crew().GetServerWorldTimeSeconds();
		Pit.Run(Tune.RingWaits + 1);
		TestTrue(TEXT("not while the moon is cold"), Pit.Crew().Ring.State == FKraterMoonGateWork::Away);
		Kindle(Pit, 12);
		Pit.Run(Tune.RingWaits + 26); // the seed has to stay and fly first
		TestTrue(TEXT("nor by day"), Pit.Crew().Ring.State == FKraterMoonGateWork::Away);
		Kindle(Pit, 23);
		FKraterStand Old;
		Old.Foot = FVector(-19, -33, 0);
		AKraterNest* Nest = KraterTest::Build(Pit.Crew().Nests, *Pit.GetTestWorld(), Old);
		Pit.Run(Tune.RingWaits + 1);
		TestTrue(TEXT("nor while an old nest stands in its place"), GateOf(Pit).IsBlocked() && Pit.Crew().Ring.State == FKraterMoonGateWork::Away);
		Pit.Crew().Nests.Reset();
		Nest->Destroy();
		Pit.Run(Tune.RingWaits + 1);
		TestTrue(TEXT("but in the night after the seed came"), Pit.Crew().Ring.State == FKraterMoonGateWork::Risen);
		Pit.Run(Tune.RingRises + 1);
		AKraterMoonGate& Gate = GateOf(Pit);
		const FTransform Ring = AKraterMoonGate::GetFoot(AKraterMoonGate::InCamp);
		const AKraterMoon& Moon = *CastChecked<AKraterMoon>(UGameplayStatics::GetActorOfClass(Pit.GetTestWorld(), AKraterMoon::StaticClass()));
		TestTrue(TEXT("the moon came down"), Moon.GetActorLocation().Equals(AKraterMoon::GetMiddle(1), 1) && AKraterMoon::GetMiddle(1).Z < AKraterMoon::GetMiddle().Z);
		TestFalse(TEXT("not from afar"), Gate.IsInReach(FVector(0, -2390, 90)));
		TestTrue(TEXT("no gate of the shop fits in there"), Digger.GetCampProblem(FVector(Ring.GetLocation().X / 100 + 2, Ring.GetLocation().Y / 100, 0)) != nullptr);
		Digger.PutAt(Ring.TransformPosition(FVector(0, 300, 92)), FRotator(0, -80, 0));
		Pit.Run(0.3);
		TestTrue(TEXT("but beside it"), Digger.GetRingInReach() == &Gate);
		Digger.Use();
		TestTrue(TEXT("E lights it"), Pit.Crew().Ring.State == FKraterMoonGateWork::Lit);
		Digger.PutAt(Ring.TransformPosition(FVector(0, 30, 92)), FRotator(0, -80, 0));
		Pit.Run(0.2);
		Digger.SetActorLocation(Ring.TransformPosition(FVector(0, -30, 92)));
		Pit.Run(0.2);
		TestFalse(TEXT("nobody goes while it fills"), FKraterMoonPlace::Holds(Digger.GetActorLocation()));
		Pit.Run(Tune.RingFills);

		FKraterFuel Little;
		Little.Full = 0.3f;
		Digger.SetFuel(Little);
		Digger.SetActorLocation(Ring.TransformPosition(FVector(0, 30, 92)));
		Pit.Run(0.2);
		const double Half = Digger.GetCapsuleComponent()->GetScaledCapsuleHalfHeight(), High = FVector::Dist(Digger.GetActorLocation(), FKraterMoonPlace::GetMiddle()) / 100 - FKraterMoonPlace::Radius;
		TestTrue(TEXT("then it leads to the moon"), FKraterMoonPlace::Holds(Digger.GetActorLocation()) && High > Half / 100 - 0.05 && High < Half / 100 + 0.3);
		TestTrue(TEXT("with a full tank"), Digger.GetFuel().Full > 0.99f);
		TestTrue(TEXT("a save keeps a place in the camp"), FVector::Dist2D(Digger.GetSpotToKeep().GetLocation(), Ring.GetLocation()) < 250);

		const FTransform Upper = AKraterMoonGate::GetFoot(AKraterMoonGate::OnMoon);
		Digger.SetActorLocation(Upper.TransformPosition(FVector(0, 30, 95)));
		Pit.Run(0.1);
		Digger.SetActorLocation(Upper.TransformPosition(FVector(0, -30, 95)));
		Pit.Run(1);
		TestTrue(TEXT("and back into the camp"), FVector::Dist2D(Digger.GetActorLocation(), Ring.GetLocation()) < 260 && FMath::Abs(Digger.GetActorLocation().Z - Half) < 8 && Digger.GetActorUpVector().Z > 0.999);
		Pit.EndPlayInTestWorld();
		Pit.ForwardErrorMessages(this);
	}
	FPit Again;
	Again.Join();
	Again.Run(0.3);
	TestTrue(TEXT("the next game finds it open"), Again.Crew().Ring.IsOpen(Again.Crew().GetServerWorldTimeSeconds(), Tune));
	Again.EndPlayInTestWorld();
	Again.ForwardErrorMessages(this);
	return true;
}

#endif
