#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "KraterMoonGround.h"
#include "KraterTestPit.h"
#include "KraterCheats.h"
#include "KraterCore.h"
#include "KraterDay.h"
#include "HAL/PlatformFileManager.h"

using KraterTest::FPit;
using KraterTest::FTrial;

namespace
{
	UKraterCheats& CheatsOf(const AKraterDigger& Digger)
	{
		return *CastChecked<UKraterCheats>(Digger.GetController<APlayerController>()->CheatManager);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterCheatWordTest, "Krater.Cheat.TheWordIsHeardOnEveryKeyboard", KraterTest::Kind)
bool FKraterCheatWordTest::RunTest(const FString& Parameters)
{
	// How often it is heard in these keys. A space stands for a key without a letter, like Shift.
	const auto Count = [](const FString& Keys)
	{
		FKraterWord Word;
		int32 Times = 0;
		for (const TCHAR Key : Keys)
		{
			Times += Word.Hear(Key == TEXT(' ') ? 0 : Key);
		}
		return Times;
	};
	TestEqual(TEXT("with the key of an I"), Count(TEXT("HILE")), 1);
	TestEqual(TEXT("in small letters"), Count(TEXT("hile")), 1);
	TestEqual(TEXT("with the dotted key of a Turkish keyboard"), Count(TEXT("HİLE")), 1);
	TestEqual(TEXT("with the other one"), Count(TEXT("HıLE")), 1);
	TestEqual(TEXT("while walking"), Count(TEXT("WAWHHILE")), 1);
	TestEqual(TEXT("with Shift in between"), Count(TEXT(" H ILE")), 1);
	TestEqual(TEXT("with another letter in between"), Count(TEXT("HIWLE")), 0);
	TestEqual(TEXT("twice"), Count(TEXT("HILEHILE")), 2);
	TestEqual(TEXT("its last letter once more"), Count(TEXT("HILEE")), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterCheatMoneyTest, "Krater.Cheat.BuyingCostsNothingWhileMoneyHasNoEnd", KraterTest::Kind)
bool FKraterCheatMoneyTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	AKraterGameState& Crew = Pit.Crew();
	AKraterDigger& Digger = Pit.Join();
	Crew.Money = 5;
	Digger.SetActorLocation(FVector(600, -3300, 90));
	Digger.GetController()->SetControlRotation(FRotator(-12, -90, 0));
	Digger.Use();
	TestTrue(TEXT("at the bench"), Digger.GetShop() == EKraterShop::Bench);
	TestFalse(TEXT("too dear"), Digger.Buy(EKraterUpgrade::Bag));
	TestTrue(TEXT("turned on"), CheatsOf(Digger).Use(EKraterCheat::Money));
	TestTrue(TEXT("a better bag"), Digger.Buy(EKraterUpgrade::Bag));
	Digger.LeaveShop();
	Digger.SetActorLocation(FVector(1260, -3640, 110));
	Digger.GetController()->SetControlRotation(FRotator(-12, -90, 0));
	Digger.Use();
	TestTrue(TEXT("at the seller"), Digger.GetShop() == EKraterShop::Machines);
	TestTrue(TEXT("a lock"), Digger.BuyMachine(EKraterMachine::Hoist));
	TestTrue(TEXT("a hoist"), Digger.BuyMachine(EKraterMachine::Hoist));
	TestEqual(TEXT("the bag's level"), Crew.Upgrades.Level[EKraterUpgrade::Bag], 2);
	TestEqual(TEXT("the hoists"), Crew.Stock.Owned[EKraterMachine::Hoist], 1);
	TestEqual(TEXT("the crew's own money is still there"), Crew.Money, 5.0);
	TestTrue(TEXT("turned off"), CheatsOf(Digger).Use(EKraterCheat::Money));
	TestFalse(TEXT("too dear again"), Digger.BuyMachine(EKraterMachine::Hoist));
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterCheatBagTest, "Krater.Cheat.TheBagTakesAllWhileItHasNoEnd", KraterTest::Kind)
bool FKraterCheatBagTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	AKraterDigger& Digger = Pit.Join();
	Pit.BuildOne(EKraterMachine::Hoist);
	AKraterHoist& Hoist = *Pit.Crew().Hoists[0];
	Digger.SetActorLocation(FVector(Hoist.GetSpot().Hopper * 100, 100));
	Hoist.GetHopper().Kg = 5000;
	Digger.Use();
	TestEqual(TEXT("a bag as it is"), Digger.GetBag().Kg, double(GetDefault<UKraterTuning>()->BagCap));
	TestTrue(TEXT("turned on"), CheatsOf(Digger).Use(EKraterCheat::Bag));
	Digger.Use();
	TestEqual(TEXT("everything went in"), Digger.GetBag().Kg, 5000.0);
	TestTrue(TEXT("turned off"), CheatsOf(Digger).Use(EKraterCheat::Bag));
	Hoist.GetHopper().Kg = 50;
	Digger.Use();
	TestEqual(TEXT("now it is full, and loses nothing"), Digger.GetBag().Kg, 5000.0);
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterCheatToolTest, "Krater.Cheat.TheSuperToolBreaksTheHardestLayer", KraterTest::Kind)
bool FKraterCheatToolTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	AKraterDigger& Digger = Pit.Join();
	const FVector Hollow(0, 0, Pit.Ground().GetField().LayerTop(EKraterLayer::VoidGlass, 0, 0) - 4);
	Pit.Ground().Dig({ Hollow, 4, EKraterLayer::VoidGlass });
	Digger.SetActorLocation(Hollow * 100);
	Digger.GetController()->SetControlRotation(FRotator(-80, 0, 0));
	Digger.SetDigging(true);
	Pit.Run(1);
	TestEqual(TEXT("the small shovel gets nothing"), Digger.GetBag().Kg, 0.0);
	TestTrue(TEXT("turned on"), CheatsOf(Digger).Use(EKraterCheat::Tool));
	Pit.Run(1);
	// More than two cubic metres in a second. The bench's smallest tool would take out half of that here, if it could break it at all
	const float Kilos = Digger.GetBag().Ground[EKraterLayer::VoidGlass];
	TestTrue(FString::Printf(TEXT("void glass, %.1f kg"), Kilos), Kilos > 2 * GetDefault<UKraterTuning>()->KgPerCubicMetre);
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterCheatSpeedTest, "Krater.Cheat.EveryMachineHurries", KraterTest::Kind)
bool FKraterCheatSpeedTest::RunTest(const FString& Parameters)
{
	/** How far every machine has come, in the order of EKraterMachine. */
	using FWay = TStaticArray<double, EKraterMachine::Count>;
	const auto Measure = [this](const FPit& Pit)
	{
		const AKraterGameState& Crew = Pit.Crew();
		FWay Way;
		for (int32 Machine = 0; Machine < EKraterMachine::Count; Machine++)
		{
			switch (Machine)
			{
			case EKraterMachine::Hoist: Way[Machine] = FKraterHoistWork::Top - Crew.Hoists[0]->GetBucketPlace().Z / 100; break;
			case EKraterMachine::Belt: Way[Machine] = Crew.Belt.Lines[0].Run + Crew.Belt.Lines[1].Run; break;
			case EKraterMachine::Shaker: Way[Machine] = Crew.Shakers[0]->GetWork().Weight; break;
			case EKraterMachine::Bore: Way[Machine] = Crew.Bores[0]->GetWork().Load.Kg; break;
			case EKraterMachine::Mole: Way[Machine] = FMath::Abs(Crew.Moles[0]->GetWork().Driven); break;
			case EKraterMachine::Gate: Way[Machine] = Crew.Gate.Stored; break;
			case EKraterMachine::Nest: Way[Machine] = FVector::Dist(Crew.Nests[0]->GetDronePlace(0), Crew.Nests[0]->GetActorLocation()) / 100; break;
			case EKraterMachine::Catcher: Way[Machine] = GetDefault<UKraterTuning>()->CatchTime - Crew.Catchers[0]->GetWait(); break;
			case EKraterMachine::Laser: Way[Machine] = 500 - FVector::Dist2D(Crew.Lasers[0]->GetSatellitePlace(), Crew.Lasers[0]->GetActorLocation()) / 100; break;
			case EKraterMachine::Bridge: Way[Machine] = FMath::Abs(KraterTest::BridgeOf(Crew)->GetBucketPlace().X) / 100; break;
			default: AddError(TEXT("There is a machine that this test does not know: does it hurry?"));
			}
		}
		return Way;
	};
	/** How far they come in some tenths of a second. Early is after a tenth of that time. */
	const auto Work = [&](int32 Frames, bool bFast, FWay& Early)
	{
		FPit Pit;
		AKraterDigger& Digger = Pit.Join();
		for (int32 Machine = 0; Machine < EKraterMachine::Count; Machine++)
		{
			if (Machine == EKraterMachine::Bore) // not where the bucket comes down
			{
				Pit.Build(Pit.Crew().Bores, FKraterStand::On(Pit.Ground().GetField(), FVector(4, 8, 1), {}));
			}
			else
			{
				Pit.BuildOne(Machine);
			}
		}
		for (int32 Press = 0; Press < 10; Press++)
		{
			KraterTest::BridgeOf(Pit.Crew())->Advance(); // from the middle to the far end
		}
		Pit.Crew().Hoists[0]->GetHopper().Kg = 1000; // for the belt
		Pit.Crew().Moles[0]->GetHopper().Kg = 1000; // for the drones: it has no belt
		Pit.Crew().Gate.Stored = 0;
		if (bFast)
		{
			TestTrue(TEXT("turned on"), CheatsOf(Digger).Use(EKraterCheat::Speed));
		}
		for (int32 Frame = 1; Frame <= Frames; Frame++)
		{
			Pit.TickTestWorld(0.1f);
			if (Frame == FMath::Max(1, Frames / 10))
			{
				Early = Measure(Pit);
			}
		}
		Pit.ForwardErrorMessages(this);
		return Measure(Pit);
	};
	const int32 Times = GetDefault<UKraterTuning>()->CheatSpeed;
	FWay Early, Unused;
	const FWay Late = Work(3 * Times, false, Early), Fast = Work(3, true, Unused);
	for (int32 Machine = 0; Machine < EKraterMachine::Count; Machine++)
	{
		const FString Name = FString::Printf(TEXT("machine %d"), Machine);
		AddInfo(FString::Printf(TEXT("%s: %.3f early, %.3f late, %.3f fast"), *Name, Early[Machine], Late[Machine], Fast[Machine]));
		TestTrue(Name + TEXT(" has a way to go"), Late[Machine] > 1.3 * Early[Machine]);
		TestTrue(Name + TEXT(" comes as far in a tenth of the time"), FMath::IsNearlyEqual(Fast[Machine], Late[Machine], 0.05 * Late[Machine]));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterCheatGiftsTest, "Krater.Cheat.APressGivesWhatTheButtonSays", KraterTest::Kind)
bool FKraterCheatGiftsTest::RunTest(const FString& Parameters)
{
	const TGuardValue<bool> WithMole(GetMutableDefault<UKraterTuning>()->bMole, true);
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FPit Pit;
	AKraterGameState& Crew = Pit.Crew();
	UKraterCheats& Cheats = CheatsOf(Pit.Join());
	Crew.Money = 5;
	Cheats.Use(EKraterCheat::GiveMoney);
	Cheats.Use(EKraterCheat::GiveMoney);
	TestEqual(TEXT("money, twice"), Crew.Money, 5 + 2.0 * Tune.CheatMoney);

	Crew.Stock.Owned[EKraterMachine::Hoist] = Tune.MachinePrice[EKraterMachine::Hoist].Top;
	Cheats.Use(EKraterCheat::GiveMachines);
	for (int32 Machine = 0; Machine < EKraterMachine::Count; Machine++)
	{
		const int32 Given = Machine == EKraterMachine::Hoist ? 0 : 1; // there may be no more of those
		TestEqual(TEXT("one of each in the hand"), Crew.Stock.Held[Machine], Given);
		TestEqual(TEXT("which is the crew's own"), Crew.Stock.Owned[Machine], Given ? 1 : Tune.MachinePrice[EKraterMachine::Hoist].Top);
		TestEqual(TEXT("and its lock is open"), int32(Crew.Stock.bOpen[Machine]), Given);
	}
	Cheats.Use(EKraterCheat::OpenLocks);
	TestTrue(TEXT("now all of them are"), !MakeArrayView(Crew.Stock.bOpen).Contains(0));

	Cheats.Use(EKraterCheat::RaiseLevels);
	for (int32 Kind = 0; Kind < EKraterUpgrade::Count; Kind++)
	{
		TestEqual(TEXT("the last level"), Crew.Upgrades.Level[Kind], FKraterUpgrades::Top(Kind, Tune));
	}

	for (const float Hour : { 9.f, 16.5f, 22.f, 3.f }) // by day, over the dusk, over the dawn, in the night
	{
		Crew.DayStart = FKraterDay::Until(Hour, Tune) - Crew.GetServerWorldTimeSeconds();
		const double Was = Crew.DayStart;
		Cheats.Use(EKraterCheat::SkipHours);
		TestTrue(TEXT("the time goes forward"), Crew.DayStart > Was);
		TestTrue(FString::Printf(TEXT("some hours after %.1f"), Hour), FMath::IsNearlyEqual(Crew.GetDay().Hour, FMath::Fmod(Hour + Tune.CheatHours, 24.f), 0.01f));
	}
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterCheatNoMoleTest, "Krater.Cheat.NothingGivesAMoleWhileThereAreNone", KraterTest::Kind)
bool FKraterCheatNoMoleTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const TGuardValue<bool> WithoutMole(GetMutableDefault<UKraterTuning>()->bMole, false);
	constexpr int32 Mole = EKraterMachine::Mole;
	FPit Pit;
	AKraterGameState& Crew = Pit.Crew();
	double Money = 1e12;
	TestFalse(TEXT("its lock is not for sale"), Crew.Stock.Buy(Mole, Money, Tune));
	TestFalse(TEXT("nor its levels"), Crew.Upgrades.Buy(EKraterUpgrade::Mole, Money, Tune));
	TestEqual(TEXT("and nothing is paid"), Money, 1e12);
	TestTrue(TEXT("the others are for sale"), Crew.Stock.Buy(EKraterMachine::Bore, Money, Tune));

	UKraterCheats& Cheats = CheatsOf(Pit.Join());
	Cheats.Use(EKraterCheat::OpenLocks);
	Cheats.Use(EKraterCheat::GiveMachines);
	Cheats.Use(EKraterCheat::RaiseLevels);
	TestTrue(TEXT("no cheat gives one"), !Crew.Stock.bOpen[Mole] && Crew.Stock.Owned[Mole] == 0 && Crew.Stock.Held[Mole] == 0 && Crew.Upgrades.Level[EKraterUpgrade::Mole] == 1);
	TestTrue(TEXT("they give the others"), Crew.Stock.bOpen[EKraterMachine::Gate] && Crew.Stock.Held[EKraterMachine::Gate] == 1);
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterCheatJumpTest, "Krater.Cheat.AJumpEndsOnGroundOfItsLayer", KraterTest::Kind)
bool FKraterCheatJumpTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	AKraterDigger& Digger = Pit.Join();
	UKraterCheats& Cheats = CheatsOf(Digger);
	const FKraterField& Field = Pit.Ground().GetField();
	for (const bool bPit : { false, true })
	{
		if (bPit) // open down into the blue rock, so that the clay is gone from under the player
		{
			Pit.Ground().Dig({ FVector(0, 0, -4), 12, EKraterLayer::VoidGlass });
			Pit.Ground().Dig({ FVector(0, 0, -14), 12, EKraterLayer::VoidGlass });
		}
		for (int32 Layer = EKraterLayer::Clay; Layer <= EKraterLayer::VoidGlass; Layer++)
		{
			const FString Name = FString(KraterLayerNames[Layer]) + (bPit ? TEXT(", beside a pit") : TEXT(""));
			Digger.SetActorLocation(FVector(0, 0, 100));
			TestTrue(Name, Cheats.Use(EKraterCheat::Camp + Layer));
			const FVector At = Pit.Ground().ToField(Digger.GetActorLocation());
			const double Floor = Field.TopAt(At.X, At.Y, At.Z);
			TestEqual(Name + TEXT(": the player is in it"), Digger.GetLayer(), Layer);
			TestEqual(Name + TEXT(": so is the ground below"), Field.LayerAt(FVector(At.X, At.Y, Floor - 0.3)), Layer);
			TestTrue(Name + TEXT(": there is room for the body"), Field.Sample(At) < -1);
			TestTrue(Name + TEXT(": it is no deep fall"), At.Z - Floor < 4);
			TestTrue(Name + TEXT(": inside the claim"), FMath::Max(FMath::Abs(At.X), FMath::Abs(At.Y)) < FKraterField::Edge);
			FHitResult Hit;
			const FVector Body = Digger.GetActorLocation();
			Pit.GetTestWorld()->LineTraceSingleByChannel(Hit, Body, Body - FVector(0, 0, 1000), ECC_Pawn, FCollisionQueryParams(NAME_None, false, &Digger));
			TestTrue(FString::Printf(TEXT("%s: it carries the body at once, at %.1f m of %.1f"), *Name, Hit.Distance / 100, At.Z - Floor), Hit.bBlockingHit && FMath::IsNearlyEqual(Hit.Distance / 100, At.Z - Floor, 0.3));
		}
		TestTrue(TEXT("home"), Cheats.Use(EKraterCheat::Camp));
		TestTrue(TEXT("beside the furnace"), Digger.GetFurnaceInReach() && Digger.GetDepth() < 0.1f);
	}
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterCheatCoreTest, "Krater.Cheat.TheFreedCoreWaitsInItsRoomAsOftenAsOneLikes", KraterTest::Kind)
bool FKraterCheatCoreTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	AKraterGameState& Crew = Pit.Crew();
	AKraterDigger& Digger = Pit.Join();
	Pit.Build(Crew.Shakers, FKraterStand::On(Pit.Ground().GetField(), FVector(0, 0, 1), {})); // the room keeps away from it
	const auto Check = [&](const TCHAR* When)
	{
		TestTrue(When, CheatsOf(Digger).Use(EKraterCheat::Core));
		Pit.Run(0.2);
		TestTrue(TEXT("the core hangs there, and its seal is broken"), Crew.Core.State == FKraterCoreWork::Waits && Crew.Maze.IsSealBroken());
		TestTrue(TEXT("beside the machine"), Crew.Core.Place.Size2D() >= GetDefault<UKraterTuning>()->CoreClear);
		TestTrue(TEXT("the player looks at it from near"), Digger.GetCoreInSight() != nullptr && !Digger.IsInMaze());
		TestTrue(TEXT("there is room for the body"), Pit.Ground().GetField().Sample(Pit.Ground().ToField(Digger.GetActorLocation())) < -0.4);
		Digger.Use();
		TestTrue(TEXT("and takes it"), Digger.IsCarrying());
	};
	Check(TEXT("from the camp"));
	Check(TEXT("with the core in the hands"));
	Crew.Core.State = FKraterCoreWork::Stands;
	Crew.Core.Carrier = nullptr;
	Digger.EnterMaze();
	Check(TEXT("out of the labyrinth, with the core on its stand"));
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterCheatMoonTest, "Krater.Cheat.TheMoonGrowsAndTheSeedFliesAsOftenAsOneLikes", KraterTest::Kind)
bool FKraterCheatMoonTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FPit Pit;
	AKraterGameState& Crew = Pit.Crew();
	AKraterDigger& Digger = Pit.Join();
	const AKraterCore& Core = *CastChecked<AKraterCore>(UGameplayStatics::GetActorOfClass(Pit.GetTestWorld(), AKraterCore::StaticClass()));
	const double Money = Crew.Money;
	for (int32 Time = 1; Time <= 2; Time++)
	{
		if (Time == 2)
		{
			Digger.EnterMaze();
		}
		TestTrue(TEXT("pressed"), CheatsOf(Digger).Use(EKraterCheat::Moon));
		Pit.Run(0.2);
		TestTrue(TEXT("the moon has grown"), FMath::IsNearlyEqual(Crew.Moon.GetKg(), double(Time) * Tune.CheatMoon, 1.0) && Crew.Moon.Bands.Num() >= EKraterLayer::VoidGlass);
		TestEqual(TEXT("for no money"), Crew.Money, Money);
		TestTrue(TEXT("the core is in the hands, before its stand"), Digger.IsCarrying() && Digger.GetCoreInSight() && !Digger.IsInMaze() && Core.GetFlight() == 0);
		Digger.Use();
		TestTrue(TEXT("it stands"), Crew.Core.State == FKraterCoreWork::Stands);
		Pit.Run(13);
		TestEqual(TEXT("and the seed has flown"), Core.GetFlight(), 1.f);
	}
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterCheatRingTest, "Krater.Cheat.OneIsOnTheMoonAsOftenAsOneLikes", KraterTest::Kind)
bool FKraterCheatRingTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	AKraterDigger& Digger = Pit.Join();
	const AKraterMoonGround& Moon = *AKraterMoonGround::Of(*Pit.GetTestWorld());
	uint64 Made = 0;
	for (int32 Time = 1; Time <= 2; Time++)
	{
		TestTrue(TEXT("pressed"), CheatsOf(Digger).Use(EKraterCheat::Ring));
		Pit.Run(1.5);
		TestTrue(FString::Printf(TEXT("the player stands on the moon: %d, %.2f m deep, at %s"), Digger.IsOnMoon(), Digger.GetDepth(), *Digger.GetActorLocation().ToCompactString()), Digger.IsOnMoon() && Moon.GetField().IsMade() && FMath::IsNearlyEqual(Digger.GetDepth(), 0, 0.5));
		TestTrue(TEXT("whose veins all sleep"), Pit.Crew().Veins.GetAwake() == 0 && Pit.Crew().Ring.State == FKraterMoonGateWork::Lit);
		Made = Time == 1 ? Moon.GetField().Hash() : Made;
		TestTrue(TEXT("it stays the same one"), Moon.GetField().Hash() == Made);
	}
	Pit.Crew().Veins.bHeart = true;
	Pit.Crew().Star.State = FKraterStarWork::Empty;
	TestTrue(TEXT("pressed after the end"), CheatsOf(Digger).Use(EKraterCheat::Ring));
	Pit.Run(1.5);
	TestTrue(TEXT("there is a moon again that sleeps"), Digger.IsOnMoon() && !Pit.Crew().Veins.bHeart && Pit.Crew().Star.State == FKraterStarWork::Calm);
	TestTrue(TEXT("pressed up there"), CheatsOf(Digger).Use(EKraterCheat::Burst));
	Pit.Run(0.3);
	TestTrue(TEXT("everybody is home, and all of it burns"), !Digger.IsOnMoon() && Pit.Crew().Veins.GetAwake() == FKraterVeinWork::Count && Pit.Crew().Veins.bHeart);
	Pit.Run(GetDefault<UKraterTuning>()->BurstWaits + FKraterStarWork::Still);
	TestTrue(TEXT("and the moon bursts"), Pit.Crew().Star.IsBroken(Pit.Crew().GetServerWorldTimeSeconds(), *GetDefault<UKraterTuning>()));
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterCheatBackTest, "Krater.Cheat.TheDigBeforeTheFirstCheatComesBack", KraterTest::Kind)
bool FKraterCheatBackTest::RunTest(const FString& Parameters)
{
	const FTrial Trial;
	AddExpectedMessagePlain(TEXT("Nobody takes what was kept of /Script/Krater.KraterDigger"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 0); // who joins later here
	TArray<uint8> Dug;
	{
		FPit Pit;
		UKraterCheats& Cheats = CheatsOf(Pit.Join());
		TestFalse(TEXT("there is nothing to go back to yet"), Cheats.GetAside().IsSet() || Cheats.Use(EKraterCheat::GoBack));
		Pit.Crew().Money = 300;
		Pit.Ground().Dig({ FVector(3, 3, 0), 2, EKraterLayer::Clay });
		Dug = Pit.Ground().GetField().Pack();
		TestTrue(TEXT("the first cheat"), Cheats.Use(EKraterCheat::GiveMoney));
		TestTrue(TEXT("it left a copy behind"), Cheats.GetAside().IsSet());
		Pit.Ground().Dig({ FVector(-3, -3, 0), 2, EKraterLayer::Clay });
		TestTrue(TEXT("another cheat"), Cheats.Use(EKraterCheat::GiveMoney));
		TestTrue(TEXT("back"), Cheats.Use(EKraterCheat::GoBack));
		Pit.Run(0.5); // the level goes on for a moment
		Pit.EndPlayInTestWorld();
		Pit.ForwardErrorMessages(this);
	}
	FPit Pit;
	TestEqual(TEXT("the money from before"), Pit.Crew().Money, 300.0);
	TestTrue(TEXT("the ground from before"), Pit.Ground().GetField().Pack() == Dug);
	UKraterCheats& Cheats = CheatsOf(Pit.Join());
	TestFalse(TEXT("this is the dig itself, not a copy"), Cheats.GetAside().IsSet());
	TestEqual(TEXT("the other dig is put away"), Trial.Find(TEXT(".sav.*.left")).Num(), 1);
	TestTrue(TEXT("a first cheat again"), Cheats.Use(EKraterCheat::GiveMoney) && Cheats.GetAside().IsSet());
	Pit.EndPlayInTestWorld();
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterCheatOverTest, "Krater.Cheat.StartingOverLosesNoDig", KraterTest::Kind)
bool FKraterCheatOverTest::RunTest(const FString& Parameters)
{
	const FTrial Trial;
	AddExpectedMessagePlain(TEXT("Nobody takes what was kept of /Script/Krater.KraterDigger"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 0); // who joins later here
	/** Plays until a cheat ends the dig, and says how much money there was at first. */
	const auto Play = [&](TFunctionRef<void(AKraterGameState&, UKraterCheats&)> How)
	{
		FPit Pit;
		const double Money = Pit.Crew().Money;
		How(Pit.Crew(), CheatsOf(Pit.Join()));
		Pit.EndPlayInTestWorld();
		Pit.ForwardErrorMessages(this);
		return Money;
	};
	Play([this](AKraterGameState& Crew, UKraterCheats& Cheats)
	{
		Crew.Money = 300;
		TestTrue(TEXT("start over"), Cheats.Use(EKraterCheat::StartOver));
	});
	const double Second = Play([this](AKraterGameState&, UKraterCheats& Cheats)
	{
		TestTrue(TEXT("the first dig waits"), Cheats.GetAside().IsSet());
		TestTrue(TEXT("a cheat in the new one"), Cheats.Use(EKraterCheat::GiveMoney));
		TestTrue(TEXT("start over once more"), Cheats.Use(EKraterCheat::StartOver));
	});
	TestEqual(TEXT("the second dig is new"), Second, 0.0);
	const double Third = Play([this](AKraterGameState&, UKraterCheats& Cheats) { TestTrue(TEXT("go back"), Cheats.Use(EKraterCheat::GoBack)); });
	TestEqual(TEXT("so is the third"), Third, 0.0);
	const double Last = Play([](AKraterGameState&, UKraterCheats&) {});
	TestEqual(TEXT("the first one, not the one with the cheat"), Last, 300.0);
	TestEqual(TEXT("the two in between are put away"), Trial.Find(TEXT(".sav.*.left")).Num(), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterCheatDiskTest, "Krater.Cheat.WithoutACopyNothingIsDone", KraterTest::Kind)
bool FKraterCheatDiskTest::RunTest(const FString& Parameters)
{
	const FTrial Trial;
	{
		FPit Pit;
		AKraterDigger& Digger = Pit.Join();
		UKraterCheats& Cheats = CheatsOf(Digger);
		Pit.Crew().Money = 300;
		// As if the disk were full: neither the copy nor the save can be written
		IPlatformFile& Disk = FPlatformFileManager::Get().GetPlatformFile();
		Disk.CreateDirectoryTree(*Trial.Folder);
		const TUniquePtr<IFileHandle> Copy(Disk.OpenWrite(*Trial.Name(TEXT(".clean.new.sav")))), Save(Disk.OpenWrite(*Trial.Name(TEXT(".new.sav"))));
		TestFalse(TEXT("no money"), Cheats.Use(EKraterCheat::GiveMoney));
		TestTrue(TEXT("the player hears why"), Digger.IsNoticeBad() && !Digger.GetNotice().IsEmpty());
		TestFalse(TEXT("no other cheat"), Cheats.Use(EKraterCheat::Bag) || Pit.Crew().bCheat[EKraterCheat::Bag]);
		TestFalse(TEXT("no new dig"), Cheats.Use(EKraterCheat::StartOver));
		TestEqual(TEXT("nothing has changed"), Pit.Crew().Money, 300.0);
	} // the disk has room again, and the game ends
	AddExpectedMessagePlain(TEXT("Nobody takes what was kept of /Script/Krater.KraterDigger"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 0);
	FPit Pit;
	TestEqual(TEXT("and the dig was kept"), Pit.Crew().Money, 300.0);
	Pit.EndPlayInTestWorld();
	Pit.ForwardErrorMessages(this);
	return true;
}

#endif
