#include "KraterMoonGate.h"
#include "KraterMoonGround.h"
#include "KraterMoonPlace.h"
#include "KraterScanner.h"
#include "KraterTestPit.h"
#include "KraterVeins.h"

#if WITH_DEV_AUTOMATION_TESTS

using KraterTest::FPit;

namespace
{
	using FVeins = FKraterVeinWork;

	/** Opens the ring's moon and puts the player on it, over a vein's tip or wherever Metres from the middle in that direction is. */
	AKraterMoonGround& OpenMoon(FPit& Pit)
	{
		Pit.Crew().Ring.Rise(Pit.Crew().GetServerWorldTimeSeconds());
		Pit.Run(0.2);
		return *AKraterMoonGround::Of(*Pit.GetTestWorld());
	}

	void StandOver(AKraterDigger& Digger, const FVector& Way, double Metres)
	{
		const FVector Place = FKraterMoonPlace::GetMiddle() + Way * Metres * 100;
		Digger.PutAt(Place, FKraterMoonPlace::Stand(Place).Rotator());
	}

	/** Digs straight down over a vein until its tip is free. */
	void Free(AKraterMoonGround& Moon, int32 Vein)
	{
		const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
		const FVector Middle(0, 0, FKraterField::BallMiddle), Way = FVeins::GetWay(Vein);
		for (double Far = FKraterField::Ball + 0.5; Far > FKraterField::Ball - Tune.VeinDeep; Far -= 0.5)
		{
			Moon.Dig({ Middle + Way * Far, 1.2f, EKraterLayer::VoidGlass });
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterVeinShapeTest, "Krater.Veins.TheyLieAllRoundTheMoonAndMeetAtTheHeart", KraterTest::Kind)
bool FKraterVeinShapeTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	for (int32 A = 0; A < FVeins::Count; A++)
	{
		const FVector Way = FVeins::GetWay(A);
		TestTrue(TEXT("far from the ring's foot"), FMath::RadiansToDegrees(FMath::Acos(Way.Z)) > 45);
		for (int32 B = 0; B < A; B++)
		{
			TestTrue(FString::Printf(TEXT("%d and %d are far apart"), A, B), FMath::RadiansToDegrees(FMath::Acos(Way | FVeins::GetWay(B))) > 45);
		}
		TestTrue(TEXT("the tip lies under the ground"), FVeins::GetPlace(A, 0, Tune).Equals(Way * (FKraterField::Ball - Tune.VeinDeep), 0.01));
		TestTrue(TEXT("the other end at the heart"), FVeins::GetPlace(A, 1, Tune).Equals(Way * FKraterField::Heart, 0.01));
		for (double Share = 0; Share < 1; Share += 0.05)
		{
			const double Far = FVeins::GetPlace(A, Share, Tune).Size();
			TestTrue(TEXT("and all of it between them"), Far > FKraterField::Heart - 0.1 && Far < FKraterField::Ball - Tune.VeinDeep + 0.6);
		}
	}
	FVeins Work;
	TestEqual(TEXT("the nearest that sleeps"), Work.FindAsleep(FVeins::GetWay(3) * 21, Tune), 3);
	Work.Wake(3, 0);
	TestNotEqual(TEXT("and not one that is awake"), Work.FindAsleep(FVeins::GetWay(3) * 21, Tune), 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterVeinOrderTest, "Krater.Veins.TheHeartOpensAfterAllFive", KraterTest::Kind)
bool FKraterVeinOrderTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FVeins Work;
	for (int32 N = 0; N < FVeins::Count; N++)
	{
		TestFalse(TEXT("the heart is shut"), Work.LightHeart(1000, Tune));
		TestTrue(TEXT("a vein wakes once"), Work.Wake(N, 100) && !Work.Wake(N, 200));
	}
	TestEqual(TEXT("all are awake"), Work.GetAwake(), int32(FVeins::Count));
	TestEqual(TEXT("the light needs its time"), Work.GetFlow(0, 100 + Tune.VeinFlows / 2, Tune), 0.5f, 0.01f);
	TestEqual(TEXT("the shell waits for it"), Work.GetCrack(100 + Tune.VeinFlows, Tune), 0.f, 0.01f);
	const double Open = 100 + Tune.VeinFlows + Tune.HeartCracks;
	TestFalse(TEXT("and nobody lights it before it is open"), Work.LightHeart(Open - 0.5, Tune));
	TestTrue(TEXT("then once"), Work.LightHeart(Open + 0.01, Tune) && !Work.LightHeart(Open + 1, Tune));
	TestEqual(TEXT("it burns after a while"), Work.GetGlow(Open + Tune.HeartWakes + 1, Tune), 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterVeinDugTest, "Krater.Veins.WhoDigsATipFreeWakesItAndTheHeartIsKept", KraterTest::Kind)
bool FKraterVeinDugTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const KraterTest::FTrial Trial;
	{
		FPit Pit;
		AKraterDigger& Digger = Pit.Join();
		Pit.Run(0.2);
		const float InCamp = Digger.GetStrokeTime();
		AKraterMoonGround& Moon = OpenMoon(Pit);
		FVeins& Work = Pit.Crew().Veins;
		TestEqual(TEXT("untouched they all sleep"), int32(Work.Awake), 0);
		StandOver(Digger, FVeins::GetWay(1), 21.1);
		TestEqual(TEXT("the moon is harder to dig"), Digger.GetStrokeTime(), InCamp * Tune.MoonToil, 0.001f);
		Digger.Scan();
		TestTrue(TEXT("the scanner tells how far the nearest one is"), Digger.GetNotice().Contains(TEXT("en yakın uyuyan damar")));
		TestTrue(TEXT("and has to wait then"), Digger.GetScanner().GetWait() > 1);
		Free(Moon, 1);
		Pit.Run(0.2);
		TestEqual(TEXT("the one that was dug free is awake"), int32(Work.Awake), 1 << 1);
		TestTrue(TEXT("and the player is told"), Digger.GetNotice().Contains(TEXT("1/5")));
		for (const int32 N : { 0, 2, 3, 4 })
		{
			Free(Moon, N);
		}
		Pit.Run(0.2);
		TestEqual(TEXT("all are awake"), Work.GetAwake(), int32(FVeins::Count));
		StandOver(Digger, FVeins::GetWay(1), FKraterField::Heart + 1.2);
		TestFalse(TEXT("the heart is still shut"), Digger.IsAtMoonHeart());
		Work.Since[0] -= 100; // as if a while had gone by
		for (double& When : Work.Since)
		{
			When = Work.Since[0];
		}
		TestTrue(TEXT("now it can be lit"), Digger.IsAtMoonHeart());
		Digger.Use();
		TestTrue(TEXT("and is"), Work.bHeart && !Digger.IsAtMoonHeart());
		Work.Awake = 63; // as a save had it when there were six
		Pit.EndPlayInTestWorld();
		Pit.ForwardErrorMessages(this);
	}
	FPit Again;
	Again.Join();
	Again.Run(0.3);
	const FVeins& Kept = Again.Crew().Veins;
	TestTrue(TEXT("the next game finds all of it lit"), Kept.bHeart && Kept.GetAwake() == FVeins::Count && Kept.GetGlow(Again.Crew().GetServerWorldTimeSeconds(), Tune) == 1);
	Again.EndPlayInTestWorld();
	Again.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterQuakeTest, "Krater.Veins.TheLitHeartSendsEverybodyHome", KraterTest::Kind)
bool FKraterQuakeTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FKraterStarWork Star;
	TestFalse(TEXT("nothing ends before it began"), Star.Finish(false, 0, Tune));
	TestTrue(TEXT("it begins once"), Star.Begin(100) && !Star.Begin(110));
	TestTrue(TEXT("and grows"), Star.GetStrength(105, Tune) > 0 && Star.GetStrength(105, Tune) < Star.GetStrength(100 + Tune.QuakeLasts - 1, Tune));
	TestFalse(TEXT("it waits for who is up there"), Star.Finish(true, 100 + Tune.QuakeLasts - 1, Tune));
	TestTrue(TEXT("but not for ever"), Star.Finish(true, 100 + Tune.QuakeLasts, Tune) && Star.State == FKraterStarWork::Empty);

	for (const bool bWalks : { true, false })
	{
		FPit Pit;
		AKraterDigger& Digger = Pit.Join();
		Pit.Run(0.2);
		OpenMoon(Pit);
		AKraterGameState& Crew = Pit.Crew();
		Crew.Ring.State = FKraterMoonGateWork::Lit;
		Crew.Ring.Since -= 100; // the light filled it long ago
		StandOver(Digger, FVeins::GetWay(1), 21.1);
		Pit.Run(0.5);
		TestTrue(TEXT("calm as long as the heart sleeps"), Crew.Star.State == FKraterStarWork::Calm);
		Crew.Veins.bHeart = true;
		Pit.Run(0.3);
		TestTrue(TEXT("then it quakes, and the player is told"), Crew.Star.State == FKraterStarWork::Quakes && Digger.GetNotice().Contains(TEXT("Hemen kampa dön")));
		if (bWalks)
		{
			const FTransform Ring = AKraterMoonGate::GetFoot(AKraterMoonGate::OnMoon);
			Digger.PutAt(Ring.TransformPosition(FVector(0, 30, 95)), FRotator::ZeroRotator);
			Pit.Run(0.1);
			Digger.SetActorLocation(Ring.TransformPosition(FVector(0, -30, 95)));
		}
		else
		{
			Crew.Star.Since -= Tune.QuakeLasts;
		}
		Pit.Run(0.3);
		TestTrue(TEXT("everybody is home, and the moon is empty"), !Digger.IsOnMoon() && Crew.Star.State == FKraterStarWork::Empty);
		const FTransform Camp = AKraterMoonGate::GetFoot(AKraterMoonGate::InCamp);
		Digger.PutAt(Camp.TransformPosition(FVector(0, 30, 95)), FRotator::ZeroRotator);
		Pit.Run(0.1);
		Digger.SetActorLocation(Camp.TransformPosition(FVector(0, -30, 95)));
		Pit.Run(0.3);
		TestFalse(TEXT("the ring leads there no more"), Digger.IsOnMoon());
		Pit.EndPlayInTestWorld();
		Pit.ForwardErrorMessages(this);
	}
	return true;
}

#endif
