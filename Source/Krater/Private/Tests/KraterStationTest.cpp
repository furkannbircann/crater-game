#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "KraterTestPit.h"
#include "KraterRobot.h"
#include "KraterStation.h"
#include "KraterTuning.h"
#include "KraterUpgrades.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "Materials/MaterialInterface.h"

using KraterTest::FPit;

// The fuel pump, the charging station and the head lamp's battery: docs/superpowers/specs/2026-12-26-stations-design.md
namespace
{
	/** In front of the furnace, where it and both stations are in reach. */
	const FVector ByFurnace(0, -2820, 90);
	/** On the crater floor, away from the camp. */
	const FVector OnCraterFloor(0, -1500, 90);

	const AKraterStation& StationOf(const FPit& Pit, int32 Kind)
	{
		for (TActorIterator<AKraterStation> It(Pit.GetTestWorld()); It; ++It)
		{
			if (It->GetKind() == Kind)
			{
				return **It;
			}
		}
		checkf(false, TEXT("The camp has no such station"));
		return *GetDefault<AKraterPump>();
	}

	/** A place in front of a station from which the other one is too far. */
	FVector Beside(const FPit& Pit, int32 Kind)
	{
		return StationOf(Pit, Kind).GetActorLocation() * FVector(1.7, 1, 0) + FVector(0, 130, 90);
	}

	void LookAt(FPit& Pit, AKraterDigger& Digger, const FVector& Place)
	{
		Digger.GetController()->SetControlRotation(FRotator(0, (Place - Digger.GetActorLocation()).Rotation().Yaw, 0));
		Pit.Run(0.1);
	}

	void Drain(AKraterDigger& Digger, float Full)
	{
		FKraterFuel Fuel;
		Fuel.Full = Full;
		Digger.SetFuel(Fuel);
		FKraterBattery Battery;
		Battery.Full = Full;
		Digger.SetBattery(Battery);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterStationLevelTest, "Krater.Station.EachLevelFillsFasterAndTheBatteryLastsLonger", KraterTest::Kind)
bool FKraterStationLevelTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const auto Seconds = [&](int32 Kind, const FKraterUpgrades& Upgrades) { const FKraterStationPower Power = FKraterStationPower::At(Kind, Upgrades, Tune); return Power.Cap / Power.Rate; };
	FKraterUpgrades Upgrades;
	TestTrue(FString::Printf(TEXT("the first tank at the first pump: %.1f s"), Seconds(EKraterStation::Fuel, Upgrades)), FMath::IsWithin(Seconds(EKraterStation::Fuel, Upgrades), 4.0, 8.0));
	Upgrades.Level[EKraterUpgrade::Tank] = FKraterUpgrades::Top(EKraterUpgrade::Tank, Tune);
	TestTrue(FString::Printf(TEXT("the last tank at the first pump: %.1f s"), Seconds(EKraterStation::Fuel, Upgrades)), Seconds(EKraterStation::Fuel, Upgrades) > 30);
	for (const auto& [Kind, Upgrade] : { TPair<int32, int32>(EKraterStation::Fuel, EKraterUpgrade::Pump), TPair<int32, int32>(EKraterStation::Charge, EKraterUpgrade::Charger) })
	{
		double Last = Seconds(Kind, Upgrades), LastCap = FKraterStationPower::At(Kind, Upgrades, Tune).Cap;
		for (int32 Level = 2; Level <= FKraterUpgrades::Top(Upgrade, Tune); Level++)
		{
			Upgrades.Level[Upgrade] = Level;
			const double Now = Seconds(Kind, Upgrades), Cap = FKraterStationPower::At(Kind, Upgrades, Tune).Cap;
			TestTrue(FString::Printf(TEXT("%d, level %d: %.1f s"), Kind, Level, Now), Now < Last);
			TestTrue(TEXT("only the charging station changes what there is to fill"), Kind == EKraterStation::Charge ? Cap > LastCap : Cap == LastCap);
			Last = Now;
			LastCap = Cap;
		}
		TestTrue(TEXT("the last level takes a few seconds"), Last < 5);
	}
	const FKraterStationPower Power{ 5, 100 };
	TestEqual(TEXT("a share for each second"), Power.Fill(0.25f, 5), 0.5f, 0.0001f);
	TestEqual(TEXT("and never more than full"), Power.Fill(0.9f, 60), 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterBatteryTest, "Krater.Station.TheHeadLampRunsDownOnlyInThePitAndOnlyWhileItIsOn", KraterTest::Kind)
bool FKraterBatteryTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const double Cap = FKraterUpgrades::Give(EKraterUpgrade::Charger, 1, Tune);
	FKraterBattery Battery;
	Battery.Step(0, Cap, Tune, 60);
	TestEqual(TEXT("not on the crater floor"), Battery.Full, 1.f);
	Battery.bOn = false;
	Battery.Step(20, Cap, Tune, 60);
	TestEqual(TEXT("not while it is off"), Battery.Full, 1.f);
	TestEqual(TEXT("and then it is dark"), Battery.GetLight(Tune), 0.f);
	Battery.bOn = true;
	Battery.Step(20, Cap, Tune, Cap / 2);
	TestEqual(TEXT("half of its time"), Battery.Full, 0.5f, 0.001f);
	TestEqual(TEXT("as bright as before"), Battery.GetLight(Tune), 1.f);
	Battery.Step(60, Cap, Tune, Cap * (0.5 - Tune.ChargeFade / 2));
	TestTrue(TEXT("near the end it fades"), Battery.GetLight(Tune) < 0.9f && Battery.GetLight(Tune) > Tune.ChargeLast);
	Battery.Step(20, Cap, Tune, Cap);
	TestEqual(TEXT("empty"), Battery.Full, 0.f);
	TestEqual(TEXT("a little light stays"), Battery.GetLight(Tune), Tune.ChargeLast);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterStationStopTest, "Krater.Station.TheKeyIsForWhatThePlayerLooksAt", KraterTest::Kind)
bool FKraterStationStopTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	AKraterDigger& Digger = Pit.Join();
	Digger.SetActorLocation(ByFurnace);
	Drain(Digger, 0.5f);
	FKraterLoad Bag;
	Bag.Kg = 40;
	Bag.Value = 90;
	Digger.SetBag(Bag);
	Pit.Run(3);
	TestTrue(TEXT("nothing fills by itself"), Digger.GetFuel().Full == 0.5f && Digger.GetBattery().Full == 0.5f);
	const FVector Furnace(0, -3140, 0), Pump = StationOf(Pit, EKraterStation::Fuel).GetActorLocation(), Charger = StationOf(Pit, EKraterStation::Charge).GetActorLocation();
	Digger.GetController()->SetControlRotation(FRotator(-85, -155, 0));
	Pit.Run(0.1);
	TestNull(TEXT("looking at the ground offers no station"), Digger.GetPlaceInSight());
	Digger.Use();
	TestFalse(TEXT("E on the ground does not fill"), Digger.IsFilling(EKraterStation::Fuel));
	LookAt(Pit, Digger, Furnace);
	Digger.Use();
	Pit.Run(3);
	TestTrue(TEXT("at the furnace the bag is sold"), Digger.GetBag().Kg == 0 && Pit.Crew().Money > 0);
	TestTrue(TEXT("and nothing else happens"), Digger.GetFuel().Full == 0.5f && Digger.GetBattery().Full == 0.5f);
	LookAt(Pit, Digger, Charger);
	Digger.Use();
	Pit.Run(0.5);
	TestTrue(TEXT("at the charger only the lamp is plugged in"), Digger.IsFilling(EKraterStation::Charge) && !Digger.IsFilling(EKraterStation::Fuel));
	LookAt(Pit, Digger, Pump);
	Digger.Use();
	Pit.Run(0.5);
	TestTrue(TEXT("at the pump the hose comes to the cable"), Digger.IsFilling(EKraterStation::Fuel) && Digger.IsFilling(EKraterStation::Charge));
	Pit.Run(8);
	TestTrue(TEXT("both are full"), Digger.GetFuel().Full == 1 && Digger.GetBattery().Full == 1);
	TestFalse(TEXT("and unplugged by themselves"), Digger.IsFilling(EKraterStation::Fuel) || Digger.IsFilling(EKraterStation::Charge));
	Digger.Use();
	TestFalse(TEXT("nothing is plugged into a full robot"), Digger.IsFilling(EKraterStation::Fuel));

	Drain(Digger, 0.5f);
	Digger.SetBag(Bag);
	LookAt(Pit, Digger, OnCraterFloor);
	Digger.Use();
	Pit.Run(3);
	TestTrue(TEXT("facing away does not sell or fill"), Digger.GetBag().Kg == Bag.Kg && Digger.GetFuel().Full == 0.5f && Digger.GetBattery().Full == 0.5f);

	Digger.SetActorLocation(FVector(480, -3200, 90)); // the charger and the workbench are both in reach
	LookAt(Pit, Digger, FVector(600, -3460, 0));
	Digger.Use();
	TestTrue(TEXT("at the workbench its list opens"), Digger.GetShop() == EKraterShop::Bench && !Digger.IsFilling(EKraterStation::Charge));
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterCloseBenchTest, "Krater.Station.CloseBenchUnderRoof", KraterTest::Kind)
bool FKraterCloseBenchTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	AKraterDigger& Digger = Pit.Join();
	Digger.SetActorLocation(FVector(600, -3345, 90));
	Digger.GetController()->SetControlRotation(FRotator(-25, 90, 0));
	Pit.Run(0.1);
	Digger.Use();
	TestTrue(TEXT("looking away under the roof does not open the bench"), Digger.GetShop() != EKraterShop::Bench);
	Digger.GetController()->SetControlRotation(FRotator(-25, -90, 0));
	Pit.Run(0.1);
	Digger.Use();
	TestTrue(TEXT("looking at the nearby tabletop opens the bench"), Digger.GetShop() == EKraterShop::Bench);
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterStationLeaveTest, "Krater.Station.WhoWalksAwayIsUnplugged", KraterTest::Kind)
bool FKraterStationLeaveTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	Pit.Crew().Upgrades.Level[EKraterUpgrade::Tank] = 6;
	AKraterDigger& Digger = Pit.Join();
	Digger.SetActorLocation(Beside(Pit, EKraterStation::Fuel));
	Drain(Digger, 0.1f);
	LookAt(Pit, Digger, StationOf(Pit, EKraterStation::Fuel).GetActorLocation());
	Digger.Use();
	Pit.Run(1);
	const float Had = Digger.GetFuel().Full;
	TestTrue(TEXT("the tank fills"), Digger.IsFilling(EKraterStation::Fuel) && Had > 0.1f && Had < 1);
	TestTrue(TEXT("the other station is too far"), !Digger.IsFilling(EKraterStation::Charge) && Digger.GetBattery().Full == 0.1f);
	Digger.SetActorLocation(OnCraterFloor);
	Pit.Run(1);
	TestTrue(TEXT("away from it no more"), !Digger.IsFilling(EKraterStation::Fuel) && Digger.GetFuel().Full <= Had + 0.02f);
	Digger.SetActorLocation(Beside(Pit, EKraterStation::Fuel));
	const float Left = Digger.GetFuel().Full;
	Pit.Run(1);
	TestEqual(TEXT("nor back there, before it is asked for again"), Digger.GetFuel().Full, Left);
	Digger.Use();
	Pit.Run(1);
	TestTrue(TEXT("then it goes on"), Digger.GetFuel().Full > Left);
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterStationHoseTest, "Krater.Station.AHoseGoesToEveryRobotThatFillsUp", KraterTest::Kind)
bool FKraterStationHoseTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	const AKraterStation& Pump = StationOf(Pit, EKraterStation::Fuel);
	Pit.Crew().Upgrades.Level[EKraterUpgrade::Tank] = 8;
	AKraterDigger& One = Pit.Join();
	AKraterDigger& Two = Pit.Join();
	const auto IsAt = [&](const FVector& Place) { return Pump.GetHoses().ContainsByPredicate([&](const FKraterHose& Hose) { return Hose.Plug->IsVisible() && Hose.Plug->GetComponentLocation().Equals(Place, 1); }); };
	const auto Count = [&]
	{
		int32 Shown = 0;
		for (const FKraterHose& Hose : Pump.GetHoses())
		{
			Shown += Hose.Plug->IsVisible();
		}
		return Shown;
	};
	One.SetActorLocation(Beside(Pit, EKraterStation::Fuel));
	Two.SetActorLocation(ByFurnace);
	Drain(One, 0);
	Drain(Two, 0);
	Pit.Run(0.5);
	TestTrue(TEXT("it hangs at its hook"), Count() == 1 && IsAt(Pump.GetHook().GetLocation()));
	LookAt(Pit, One, Pump.GetActorLocation());
	One.Use();
	Pit.Run(1);
	TestTrue(TEXT("it is in the robot"), Count() == 1 && IsAt(One.GetPort(EKraterStation::Fuel).GetLocation()));
	LookAt(Pit, Two, Pump.GetActorLocation());
	Two.Use();
	Pit.Run(1);
	TestTrue(TEXT("each has one"), Count() == 2 && IsAt(One.GetPort(EKraterStation::Fuel).GetLocation()) && IsAt(Two.GetPort(EKraterStation::Fuel).GetLocation()));
	One.SetActorLocation(OnCraterFloor);
	Pit.Run(1);
	TestTrue(TEXT("the first is back, and the other one still in use"), IsAt(Pump.GetHook().GetLocation()) && IsAt(Two.GetPort(EKraterStation::Fuel).GetLocation()));
	Two.GetController()->Destroy();
	Two.Destroy(); // somebody leaves the game with the hose in them
	Pit.Run(1);
	TestTrue(TEXT("one hangs there again"), Count() == 1 && IsAt(Pump.GetHook().GetLocation()));
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterStationGlassTest, "Krater.Station.TheGlassOfARobotsLampIsAsBrightAsItsLight", KraterTest::Kind)
bool FKraterStationGlassTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	AKraterDigger& Digger = *Pit.GetTestWorld()->SpawnActor<AKraterDigger>(OnCraterFloor, FRotator::ZeroRotator); // nobody's own, so it is seen as a robot
	Pit.Run(0.2);
	const UKraterRobot* Robot = Digger.FindComponentByClass<UKraterRobot>();
	const int32 Slot = Robot->GetMaterialSlotNames().Find(TEXT("M_RobotMinerLamp"));
	if (!TestTrue(TEXT("it has a lamp"), Slot != INDEX_NONE))
	{
		return false;
	}
	const UMaterialInterface* Own = Robot->GetMaterial(Slot);
	const auto Shines = [Robot, Slot]
	{
		float Glow = -1;
		return Robot->GetMaterial(Slot)->GetScalarParameterValue(FName(TEXT("Glow")), Glow) ? Glow : -1;
	};
	TestTrue(TEXT("it shines as its design does"), Shines() == -1);
	Digger.SwitchLamp();
	Pit.Run(0.2);
	TestEqual(TEXT("dark when it is off"), Shines(), 0.f);
	Digger.SwitchLamp();
	Drain(Digger, 0);
	Pit.Run(0.2);
	TestEqual(TEXT("weak when it is empty"), Shines(), GetDefault<UKraterTuning>()->ChargeLast, 0.001f);
	Drain(Digger, 1);
	Pit.Run(0.2);
	TestTrue(TEXT("and as before when it is full"), Robot->GetMaterial(Slot) == Own);
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterStationPlaceTest, "Krater.Station.NobodyStartsInsideOne", KraterTest::Kind)
bool FKraterStationPlaceTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	AKraterDigger& Digger = Pit.Join();
	Digger.GoHome();
	TArray<FVector> Places = { Digger.GetActorLocation(), ByFurnace };
	for (TActorIterator<APlayerStart> It(Pit.GetTestWorld()); It; ++It)
	{
		Places.Add(It->GetActorLocation());
	}
	TestTrue(TEXT("there are starts"), Places.Num() > 4);
	Digger.SetActorLocation(OnCraterFloor);
	const FCollisionShape Shape = FCollisionShape::MakeCapsule(GetDefault<UKraterTuning>()->BodyRadius * 100, 88);
	for (const FVector& Place : Places)
	{
		TestFalse(Place.ToString() + TEXT(" is free"), Pit.GetTestWorld()->OverlapAnyTestByProfile(Place + FVector(0, 0, 20), FQuat::Identity, TEXT("Pawn"), Shape));
	}
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterStationShopTest, "Krater.Station.BothAreImprovedAtTheBench", KraterTest::Kind)
bool FKraterStationShopTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FPit Pit;
	AKraterDigger& Digger = Pit.Join();
	Pit.Crew().Money = 1000;
	Digger.SetActorLocation(FVector(600, -3300, 90));
	LookAt(Pit, Digger, FVector(600,-3460,0));
	Digger.Use();
	TestTrue(TEXT("at the bench"), Digger.GetShop() == EKraterShop::Bench);
	for (const int32 Kind : { EKraterUpgrade::Pump, EKraterUpgrade::Charger })
	{
		const double Money = Pit.Crew().Money;
		TestTrue(TEXT("there is one"), Digger.Buy(Kind));
		TestEqual(TEXT("one level up"), Pit.Crew().Upgrades.Level[Kind], 2);
		TestEqual(TEXT("for its price"), Pit.Crew().Money, Money - *FKraterUpgrades::Price(Kind, 1, Tune));
	}
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterStationKeepTest, "Krater.Station.TheBatteryIsKeptWithTheDig", KraterTest::Kind)
bool FKraterStationKeepTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	AKraterDigger& Digger = Pit.Join();
	Drain(Digger, 0.3f);
	Digger.SwitchLamp();
	FKraterRecord Kept = FKraterCopy(Digger).Write();
	AKraterDigger& Later = Pit.Join();
	FKraterSave().Give(Kept, Later);
	TestTrue(TEXT("what was left, and switched off"), Later.GetBattery().Full == 0.3f && !Later.GetBattery().bOn);
	int32 Batteries = 0;
	for (auto It = Kept.Fields.CreateIterator(); It; ++It) // a save from before there were batteries
	{
		if (It->Key.StartsWith(TEXT("Battery ")))
		{
			It.RemoveCurrent();
			Batteries++;
		}
	}
	TestEqual(TEXT("the battery is in it"), Batteries, 1);
	AKraterDigger& Old = Pit.Join();
	FKraterSave().Give(Kept, Old);
	TestTrue(TEXT("an older save has a full one, and light"), Old.GetBattery().Full == 1 && Old.GetBattery().bOn);
	Pit.ForwardErrorMessages(this);
	return true;
}

#endif
