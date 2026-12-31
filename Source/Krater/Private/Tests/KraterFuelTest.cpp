#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "KraterTestPit.h"
#include "KraterCheats.h"
#include "KraterFurnace.h"
#include "Kismet/GameplayStatics.h"
#include "KraterFuel.h"
#include "KraterStation.h"
#include "KraterTuning.h"
#include "KraterUpgrades.h"

using KraterTest::FPit;

// The fuel tank: docs/superpowers/specs/2026-12-26-fuel-design.md
namespace
{
	constexpr float FuelFrame = 1.f / 60;

	/** Seconds until a full tank is empty at a depth. */
	float CountSeconds(float Depth, bool bJets, double Tank, const UKraterTuning& Tune)
	{
		FKraterFuel Fuel;
		float Seconds = 0;
		while (!Fuel.IsOut() && Seconds < 10000)
		{
			Fuel.Step(Depth, bJets, Tank, Tune, FuelFrame);
			Seconds += FuelFrame;
		}
		return Seconds;
	}

	/** What is left in a tank after a flight straight up, or nothing when it ran dry on the way. */
	TOptional<float> FlyHome(float Full, float Depth, double Tank, double Rise, const UKraterTuning& Tune)
	{
		FKraterFuel Fuel;
		Fuel.Full = Full;
		for (; Depth > Tune.FuelBelow; Depth -= Rise * FuelFrame)
		{
			Fuel.Step(Depth, true, Tank, Tune, FuelFrame);
			if (Fuel.IsOut())
			{
				return {};
			}
		}
		return Fuel.Full;
	}

	/** Metres under the crater floor where the player of these tests hangs, in a hollow in the clay. */
	constexpr double HollowDepth = 12;

	/** Lets a player into such a hollow, with this much in the tank and 40 kilos in the bag. */
	AKraterDigger& JoinBelow(FPit& Pit, float Full)
	{
		AKraterDigger& Digger = Pit.Join();
		const FVector Hollow(0, 0, -HollowDepth);
		Pit.Ground().Dig({ Hollow, 3, EKraterLayer::VoidGlass });
		Digger.SetActorLocation(Hollow * 100);
		FKraterFuel Fuel;
		Fuel.Full = Full;
		Digger.SetFuel(Fuel);
		FKraterLoad Bag;
		Bag.Kg = 40;
		Bag.Value = 90;
		Digger.SetBag(Bag);
		return Digger;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterFuelBurnTest, "Krater.Fuel.TheDeeperTheSoonerItIsEmpty", KraterTest::Kind)
bool FKraterFuelBurnTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const double Tank = FKraterUpgrades::Give(EKraterUpgrade::Tank, 1, Tune);
	const float Near = CountSeconds(6, false, Tank, Tune), Far = CountSeconds(30, false, Tank, Tune);
	AddInfo(FString::Printf(TEXT("%.0f s at 6 m, %.0f s at 30 m"), Near, Far));
	TestTrue(TEXT("it lasts for some digging near the top"), Near > 60 && Near < 600);
	TestTrue(TEXT("deeper it lasts less"), Far > 10 && Far < Near / 2);
	TestTrue(TEXT("with the jetpack less still"), CountSeconds(30, true, Tank, Tune) < Far / 2);
	TestEqual(TEXT("twice the tank lasts twice as long"), CountSeconds(30, false, Tank * 2, Tune), Far * 2, 0.1f);

	FKraterFuel Fuel;
	Fuel.Full = 0.5f;
	Fuel.Step(0, true, Tank, Tune, 60);
	TestEqual(TEXT("above ground nothing burns, even with the jetpack on, and nothing fills up"), Fuel.Full, 0.5f);
	Fuel.Full = 0;
	Fuel.Step(0, true, Tank, Tune, 60);
	TestFalse(TEXT("and an empty tank is no reason to sleep there"), Fuel.IsOut());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterFuelWarnTest, "Krater.Fuel.TheWarningComesInTimeToFlyHome", KraterTest::Kind)
bool FKraterFuelWarnTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	for (int32 TankLevel = 1; TankLevel <= FKraterUpgrades::Top(EKraterUpgrade::Tank, Tune); TankLevel++)
	{
		const double Tank = FKraterUpgrades::Give(EKraterUpgrade::Tank, TankLevel, Tune);
		for (int32 JetLevel = 1; JetLevel <= FKraterUpgrades::Top(EKraterUpgrade::Jet, Tune); JetLevel++)
		{
			const double Rise = FKraterUpgrades::Give(EKraterUpgrade::Jet, JetLevel, Tune);
			float Last = 0;
			for (float Depth = 2; Depth <= 62; Depth += 4)
			{
				const FString Where = FString::Printf(TEXT("tank %d, jetpack %d, %.0f m"), TankLevel, JetLevel, Depth);
				const float Home = FKraterFuel::WayHome(Depth, Tank, Rise, Tune);
				TestTrue(Where + TEXT(": the deeper the more it takes"), Home >= Last && Home <= 1);
				Last = Home;
				if (Home == 1)
				{
					continue; // too deep for this tank: it warns all the time there
				}
				const TOptional<float> Left = FlyHome(Home, Depth, Tank, Rise, Tune);
				TestTrue(Where + TEXT(": enough to get out"), Left.IsSet());
				TestTrue(Where + TEXT(": and not much too early"), Left.Get(0) < 0.05f + Home * 0.3f);
			}
		}
	}
	TestEqual(TEXT("above ground there is no way home"), FKraterFuel::WayHome(0, 100, 4, Tune), 0.f);
	TestEqual(TEXT("just enough: the long pause"), FKraterFuel::Pause(0.4f, 0.4f, Tune), Tune.FuelPause);
	TestEqual(TEXT("nothing left: the short one"), FKraterFuel::Pause(0, 0.4f, Tune), Tune.FuelPauseLast);
	TestTrue(TEXT("sooner and sooner in between"), FKraterFuel::Pause(0.1f, 0.4f, Tune) < FKraterFuel::Pause(0.3f, 0.4f, Tune));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterFuelSleepTest, "Krater.Fuel.WhoRunsDryIsTakenHomeOnce", KraterTest::Kind)
bool FKraterFuelSleepTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	for (const float Slice : { FuelFrame, Tune.FuelSleep * 2 }) // the second as if the computer had stopped for a moment
	{
		FKraterFuel Fuel;
		Fuel.Full = 0.0001f;
		TestFalse(TEXT("it falls asleep where it is"), Fuel.Step(30, false, 100, Tune, 0.1f));
		TestTrue(TEXT("it is out"), Fuel.IsOut() && Fuel.GetDark(Tune) < 0.1f);
		int32 Taken = 0;
		float Seconds = 0, Dark = 0;
		while (Fuel.IsOut() && Seconds < 100)
		{
			Seconds += Slice;
			if (Fuel.Step(Taken ? 0 : 30, true, 100, Tune, Slice))
			{
				Taken++;
				Dark = Slice == FuelFrame ? Fuel.GetDark(Tune) : 1;
				TestEqual(TEXT("with an empty tank"), Fuel.Full, 0.f);
			}
		}
		TestEqual(TEXT("once"), Taken, 1);
		TestEqual(TEXT("when nothing can be seen"), Dark, 1.f);
		TestTrue(TEXT("and soon it works again"), Seconds <= FMath::Max(Slice, Tune.FuelSleep) + FuelFrame * 2 && Fuel.GetDark(Tune) == 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterFuelFloorTest, "Krater.Fuel.NothingBurnsOnTheUntouchedCraterFloor", KraterTest::Kind)
bool FKraterFuelFloorTest::RunTest(const FString& Parameters)
{
	const FKraterField Field = KraterTest::MakeGround();
	double Lowest = 0;
	for (double X = -FKraterField::Edge; X <= FKraterField::Edge; X += 1)
	{
		for (double Y = -FKraterField::Edge; Y <= FKraterField::Edge; Y += 1)
		{
			Lowest = FMath::Min(Lowest, Field.TopAt(X, Y, 6));
		}
	}
	TestTrue(FString::Printf(TEXT("the lowest place is at %.2f m"), Lowest), Lowest > -GetDefault<UKraterTuning>()->FuelBelow);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterFuelHomeTest, "Krater.Fuel.WhoRunsDryWakesAtThePumpWithHalfTheBag", KraterTest::Kind)
bool FKraterFuelHomeTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FPit Pit;
	AKraterDigger& Digger = JoinBelow(Pit, 0.02f);
	Pit.Crew().Money = 700;
	Pit.Crew().Upgrades.Level[EKraterUpgrade::Tool] = 2; // the hollow has a clay floor
	Pit.Crew().Upgrades.Level[EKraterUpgrade::Bag] = 3;
	TestTrue(TEXT("less than the way home takes"), Digger.GetWayHome() > Digger.GetFuel().Full);
	Digger.GetController()->SetControlRotation(FRotator(-80, 0, 0));
	Digger.SetDigging(true);
	Pit.Run(0.5);
	TestTrue(TEXT("the last drops are good for some digging"), Digger.GetBag().Kg > 40);
	for (int32 N = 0; N < 100 && !Digger.GetFuel().IsOut(); N++)
	{
		Pit.Run(0.1);
	}
	TestTrue(TEXT("it is out"), Digger.GetFuel().IsOut());
	TestTrue(TEXT("still in the hollow"), Digger.GetDepth() > HollowDepth - 3);
	const uint64 Ground = Pit.Ground().GetField().Hash();
	const double Kg = Digger.GetBag().Kg, Value = Digger.GetBag().Value;
	Digger.SetDigging(true); // whoever holds the button down
	Pit.Run(Tune.FuelSleep / 2 - 0.3);
	TestEqual(TEXT("a robot that sleeps does not dig"), Pit.Ground().GetField().Hash(), Ground);
	Pit.Run(Tune.FuelSleep / 2 + 0.6);
	TestFalse(TEXT("it works again"), Digger.GetFuel().IsOut());
	TestEqual(TEXT("on the crater floor"), Digger.GetDepth(), 0.f);
	const AActor* Pump = UGameplayStatics::GetActorOfClass(Pit.GetTestWorld(), AKraterPump::StaticClass());
	TestTrue(TEXT("in front of the pump, and the furnace is near too"), Digger.GetStationInReach(EKraterStation::Fuel) == Pump && Digger.GetFurnaceInReach());
	TestTrue(TEXT("and looks at it"), (Pump->GetActorLocation() - Digger.GetActorLocation()).GetSafeNormal2D().Dot(Digger.GetControlRotation().Vector().GetSafeNormal2D()) > 0.9);
	TestEqual(TEXT("with an empty tank"), Digger.GetFuel().Full, 0.f);
	TestEqual(TEXT("half of the bag is gone"), Digger.GetBag().Kg, Kg * (1 - Tune.FuelLost), 0.01);
	TestEqual(TEXT("and half of its worth"), Digger.GetBag().Value, Value * (1 - Tune.FuelLost), 0.01);
	TestTrue(TEXT("the crew has lost nothing"), Pit.Crew().Money == 700 && Pit.Crew().Upgrades.Level[EKraterUpgrade::Bag] == 3);
	TestEqual(TEXT("nor the pit"), Pit.Ground().GetField().Hash(), Ground);
	Digger.Use();
	Pit.Run(1);
	TestTrue(TEXT("one key fills the tank there"), Digger.GetFuel().Full > 0);
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterFuelKeepTest, "Krater.Fuel.TheTankIsKeptWithTheDig", KraterTest::Kind)
bool FKraterFuelKeepTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	AKraterDigger& Digger = JoinBelow(Pit, 0.3f);
	FKraterRecord Kept = FKraterCopy(Digger).Write();
	AKraterDigger& Later = Pit.Join();
	FKraterSave().Give(Kept, Later);
	TestEqual(TEXT("it goes on with what was left"), Later.GetFuel().Full, 0.3f);
	TestEqual(TEXT("and with the bag"), Later.GetBag().Kg, 40.0);

	int32 Tanks = 0;
	for (auto It = Kept.Fields.CreateIterator(); It; ++It) // a save from before there were tanks
	{
		if (It->Key.StartsWith(TEXT("Fuel ")))
		{
			It.RemoveCurrent();
			Tanks++;
		}
	}
	TestEqual(TEXT("the tank is in it"), Tanks, 1);
	AKraterDigger& Old = Pit.Join();
	FKraterSave().Give(Kept, Old);
	TestEqual(TEXT("an older save has a full one"), Old.GetFuel().Full, 1.f);
	TestEqual(TEXT("and still its bag"), Old.GetBag().Kg, 40.0);
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterFuelShopTest, "Krater.Fuel.ABiggerTankIsSoldAtTheBench", KraterTest::Kind)
bool FKraterFuelShopTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FPit Pit;
	AKraterDigger& Digger = Pit.Join();
	Pit.Crew().Money = 1000;
	Digger.SetActorLocation(FVector(1260, -3640, 110));
	Digger.GetController()->SetControlRotation(FRotator(-12, -90, 0));
	Digger.Use();
	TestTrue(TEXT("at the seller"), Digger.GetShop() == EKraterShop::Machines);
	TestFalse(TEXT("who has none"), Digger.Buy(EKraterUpgrade::Tank));
	Digger.LeaveShop();
	Digger.SetActorLocation(FVector(600, -3300, 90));
	Digger.GetController()->SetControlRotation(FRotator(-12, -90, 0));
	Digger.Use();
	TestTrue(TEXT("at the bench"), Digger.GetShop() == EKraterShop::Bench);
	TestTrue(TEXT("there is one"), Digger.Buy(EKraterUpgrade::Tank));
	TestEqual(TEXT("one level up"), Pit.Crew().Upgrades.Level[EKraterUpgrade::Tank], 2);
	TestEqual(TEXT("for its price"), Pit.Crew().Money, 1000 - *FKraterUpgrades::Price(EKraterUpgrade::Tank, 1, Tune));
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterFuelCheatTest, "Krater.Cheat.TheTankStaysFull", KraterTest::Kind)
bool FKraterFuelCheatTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	AKraterDigger& Digger = JoinBelow(Pit, 0.5f);
	UKraterCheats& Cheats = *CastChecked<UKraterCheats>(Digger.GetController<APlayerController>()->CheatManager);
	TestTrue(TEXT("turned on"), Cheats.Use(EKraterCheat::Fuel));
	Digger.SetBattery({ 0.5f, false });
	Pit.Run(2);
	TestEqual(TEXT("full, however deep"), Digger.GetFuel().Full, 1.f);
	TestTrue(TEXT("the head lamp's battery too, and it stays off"), Digger.GetBattery().Full == 1 && !Digger.GetBattery().bOn);
	Digger.SwitchLamp();
	TestTrue(TEXT("turned off"), Cheats.Use(EKraterCheat::Fuel));
	Pit.Run(2);
	TestTrue(TEXT("both run down again"), Digger.GetFuel().Full < 1 && Digger.GetBattery().Full < 1);
	Pit.ForwardErrorMessages(this);
	return true;
}

#endif
