#include "KraterTestPit.h"
#include "KraterMachine.h"
#include "KraterStarWork.h"

using KraterTest::FPit;
using KraterTest::FTrial;

namespace
{
	/** All that a machine would keep, and what it does for the crew: when it works, some of this changes. */
	TArray<TArray<uint8>> StateOf(const AKraterMachine& Machine, const AKraterGameState& Crew)
	{
		TArray<TArray<uint8>> State;
		for (const auto& [Name, Bytes] : FKraterCopy(Machine).Write().Fields)
		{
			if (!Name.StartsWith(TEXT("Damage")))
			{
				State.Add(Bytes);
			}
		}
		if (Machine.GetKind() == EKraterMachine::Gate)
		{
			State.Add(TArray<uint8>(reinterpret_cast<const uint8*>(&Crew.Gate.Stored), sizeof(Crew.Gate.Stored)));
		}
		return State;
	}

	/** The moon has burst this many seconds before the wave of air shows. */
	void BurstMoon(AKraterGameState& Crew, float Before)
	{
		const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
		Crew.Star = FKraterStarWork();
		Crew.Star.State = FKraterStarWork::Empty;
		Crew.Star.Since = Crew.GetServerWorldTimeSeconds() - Tune.BurstWaits - FKraterStarWork::Still - Tune.BlastWaits + Before;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterBlastStillTest, "Krater.Blast.EachOfTheTenMachinesStandsStillWhileItIsBroken", KraterTest::Kind)
bool FKraterBlastStillTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	AKraterGameState& Crew = Pit.Crew();
	Crew.Gate.Stored = 0;
	for (int32 Kind = 0; Kind < EKraterMachine::Count; Kind++)
	{
		TestTrue(TEXT("built"), Pit.BuildOne(Kind));
	}
	AKraterDigger& Digger = Pit.Join();
	FKraterLoad Bag;
	Bag.Ground[EKraterLayer::Dust] = Bag.Kg = 1e6;
	const TArray<AKraterMachine*> All = Crew.GetMachines();
	TestEqual(TEXT("nine machines, and the belt"), All.Num() + 1, int32(EKraterMachine::Count));
	const auto Look = [&](const TCHAR* When, float Seconds, bool bWorks) // whether each of them changes, or none does
	{
		TArray<TArray<TArray<uint8>>> Were;
		TArray<bool> Changed;
		Changed.Init(false, All.Num());
		for (const AKraterMachine* Machine : All)
		{
			Were.Add(StateOf(*Machine, Crew));
		}
		const double Money = Crew.Money;
		const auto Runs = [&Crew] { return Crew.Belt.Lines[0].Run + Crew.Belt.Lines[1].Run; };
		const double Run = Runs();
		for (float Time = 0; Time < Seconds; Time += 0.5f)
		{
			Digger.SetBag(Bag); // for the bridge, whose bucket has nothing else to fetch
			Digger.SetActorLocation(KraterTest::BridgeOf(Crew)->GetBucketPlace() + FVector(60, 0, 100));
			Pit.Run(0.5);
			for (int32 N = 0; N < All.Num(); N++)
			{
				Changed[N] = Changed[N] || StateOf(*All[N], Crew) != Were[N];
			}
		}
		for (int32 N = 0; N < All.Num(); N++)
		{
			TestEqual(FString::Printf(TEXT("%s: %s works"), When, KraterMachineNames[All[N]->GetKind()]), bool(Changed[N]), bWorks);
		}
		TestEqual(FString::Printf(TEXT("%s: the belt runs"), When), Runs() > Run, bWorks);
		if (!bWorks)
		{
			TestEqual(FString::Printf(TEXT("%s: nothing is sold"), When), Crew.Money, Money);
		}
	};
	Look(TEXT("whole"), 60, true);
	Digger.SetBag({});
	TestTrue(TEXT("the shaker has nothing left to loosen"), Crew.Shakers[0]->GetWork().bWaits);
	Crew.Upgrades.Level[EKraterUpgrade::Shaker] = 3; // which gives it work again: else it would stand still broken or not
	for (AKraterMachine* Machine : All)
	{
		Machine->GetDamage().Break();
	}
	Crew.Belt.Damage.Break();
	TestEqual(TEXT("all ten are broken"), Crew.CountBroken(), int32(EKraterMachine::Count));
	Pit.Run(3); // what hung in the air has come down, and the ground is at rest
	Look(TEXT("broken"), 30, false);
	for (AKraterMachine* Machine : All)
	{
		Machine->GetDamage().Mend(1);
	}
	Crew.Belt.Damage.Mend(1);
	TestEqual(TEXT("none is broken"), Crew.CountBroken(), 0);
	Look(TEXT("mended"), 60, true);
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterBlastWaveTest, "Krater.Blast.TheWaveBreaksWhatStandsThereOnce", KraterTest::Kind)
bool FKraterBlastWaveTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FPit Pit;
	AKraterGameState& Crew = Pit.Crew();
	for (const int32 Kind : { EKraterMachine::Hoist, EKraterMachine::Belt, EKraterMachine::Shaker, EKraterMachine::Mole, EKraterMachine::Laser })
	{
		Pit.BuildOne(Kind);
	}
	Pit.Run(0.2);
	BurstMoon(Crew, 0.2f);
	Pit.Run(1);
	TestEqual(TEXT("the wave is still on its way"), Crew.CountBroken(), 0);
	TSet<int32> Counts;
	for (int32 N = 0; N < 100 && !Crew.Star.bBlown; N++)
	{
		Pit.Run(0.1);
		Counts.Add(Crew.CountBroken());
	}
	TestTrue(TEXT("they break one after another"), Counts.Num() >= 4);
	TestTrue(TEXT("then it is over"), Crew.Star.bBlown);
	TestEqual(TEXT("and all are broken"), Crew.CountBroken(), 5);
	TestEqual(TEXT("which is remembered"), Crew.Star.Struck, 5);
	Crew.Hoists[0]->GetDamage().Mend(1);
	Pit.BuildOne(EKraterMachine::Catcher);
	Pit.Run(5);
	TestEqual(TEXT("it never comes again, and spares what was built later"), Crew.CountBroken(), 4);
	TestEqual(TEXT("as many were struck as before"), Crew.Star.Struck, 5);
	TestTrue(TEXT("the front goes with the clock"), FMath::IsNearlyEqual(Crew.Star.GetFront(Crew.Star.Since + Tune.BurstWaits + FKraterStarWork::Still + Tune.BlastWaits, Tune), -Tune.BlastFar, 0.1f));
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterBlastMendTest, "Krater.Blast.HandsMendAMachineAndTwoAreTwiceAsFast", KraterTest::Kind)
bool FKraterBlastMendTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FPit Pit;
	AKraterGameState& Crew = Pit.Crew();
	Pit.BuildOne(EKraterMachine::Hoist);
	Pit.BuildOne(EKraterMachine::Belt);
	AKraterHoist& Hoist = *Crew.Hoists[0];
	Hoist.GetHopper().Kg = 40;
	AKraterDigger& One = Pit.Join();
	AKraterDigger& Two = Pit.Join();
	const FVector Beside = FVector(Hoist.GetSpot().Hopper, 0) * 100 + FVector(0, 150, 100), Far = Beside + FVector(0, 0, 1500);
	One.SetActorLocation(Beside);
	Two.SetActorLocation(Far);
	Pit.Run(0.2);
	TestFalse(TEXT("nothing to mend"), bool(One.GetBrokenInReach()));
	TestFalse(TEXT("a whole machine cannot be mended"), Hoist.GetDamage().Mend(1));
	Hoist.GetDamage().Break();
	Crew.Belt.Damage.Break();
	TestFalse(TEXT("a broken one does not break again"), Hoist.GetDamage().Break());
	TestTrue(TEXT("the machine comes before the belt"), One.GetBrokenInReach().Machine == &Hoist);
	TestFalse(TEXT("not from far away"), bool(Two.GetBrokenInReach()));
	const auto Time = [&](TConstArrayView<AKraterDigger*> Hands)
	{
		for (AKraterDigger* Each : Hands)
		{
			Each->Use();
		}
		float Seconds = 0;
		for (; Hoist.IsBroken() && Seconds < 20; Seconds += 0.1f)
		{
			Pit.Run(0.1);
		}
		return Seconds;
	};
	One.ServerTakeDown(&Hoist);
	TestTrue(TEXT("it cannot be taken down"), Crew.Hoists.Num() == 1 && IsValid(&Hoist));
	const float Alone = Time({ &One });
	TestTrue(FString::Printf(TEXT("one needs %.1f s"), Alone), FMath::IsNearlyEqual(Alone, Tune.MendSeconds, 0.25f));
	Hoist.GetDamage().Break();
	Two.SetActorLocation(Beside - FVector(0, 300, 0));
	const float Both = Time({ &One, &Two });
	TestTrue(FString::Printf(TEXT("two need %.1f s"), Both), FMath::IsNearlyEqual(Both, Tune.MendSeconds / 2, 0.25f));

	Hoist.GetDamage().Break();
	One.Use();
	Pit.Run(Tune.MendSeconds / 2);
	One.ServerMend(nullptr, false);
	Pit.Run(3);
	const float Half = Hoist.GetDamage().Mended;
	TestTrue(TEXT("what was done stays when they let go"), Hoist.IsBroken() && FMath::IsNearlyEqual(Half, 0.5f, 0.1f));
	One.Use();
	One.SetActorLocation(Far);
	Pit.Run(1);
	TestTrue(TEXT("and who walks away has let go"), FMath::IsNearlyEqual(Hoist.GetDamage().Mended, Half, 0.05f));
	One.SetActorLocation(Beside);
	Time({ &One });
	TestTrue(TEXT("then comes the belt"), One.GetBrokenInReach().bBelt);
	One.Use();
	Pit.Run(Tune.MendSeconds + 0.3);
	TestEqual(TEXT("all runs again"), Crew.CountBroken(), 0);
	TestTrue(TEXT("its load is still there, or on its way to the furnace"), Crew.Money > 0 || Hoist.GetHopper().Kg > 0 || Crew.Belt.Lines[0].Piles.Num() + Crew.Belt.Lines[1].Piles.Num() > 0);
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterBlastSaveTest, "Krater.Blast.ASaveKeepsWhatIsBrokenAndCannotEscapeTheWave", KraterTest::Kind)
bool FKraterBlastSaveTest::RunTest(const FString& Parameters)
{
	const TGuardValue<bool> WithMole(GetMutableDefault<UKraterTuning>()->bMole, true);
	const FTrial Trial;
	{
		FPit Pit;
		for (const int32 Kind : { EKraterMachine::Shaker, EKraterMachine::Mole, EKraterMachine::Laser })
		{
			Pit.BuildOne(Kind);
		}
		Pit.Run(1);
		BurstMoon(Pit.Crew(), 2);
		Pit.Run(0.5);
		TestEqual(TEXT("saved before the wave is there"), Pit.Crew().CountBroken(), 0);
	}
	{
		FPit Pit;
		Pit.Run(0.5);
		TestEqual(TEXT("it has struck when the dig is opened again"), Pit.Crew().CountBroken(), 3);
		Pit.Crew().Lasers[0]->GetDamage().Mend(1);
		Pit.Run(1);
	}
	{
		FPit Pit;
		Pit.Run(1);
		const AKraterGameState& Crew = Pit.Crew();
		TestTrue(TEXT("what is broken stays so, and what was mended runs"), Crew.CountBroken() == 2 && !Crew.Lasers[0]->IsBroken());
		TestEqual(TEXT("and as many were struck"), Crew.Star.Struck, 3);
		Crew.Shakers[0]->GetDamage().Mend(1);
		const auto Was = StateOf(*Crew.Shakers[0], Crew);
		Pit.Run(20);
		TestTrue(TEXT("a mended one works in a later game too"), StateOf(*Crew.Shakers[0], Crew) != Was);
	}
	return true;
}
