#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "KraterTestPit.h"
#include "KraterGear.h"
#include "KraterGearShop.h"
#include "KraterLamps.h"
#include "KraterScanner.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"

/** Checks docs/superpowers/specs/2026-12-26-gear-design.md, "Kurallar". */

namespace
{
	/** The middle of a hollow that is dug far down, a little larger than a room. */
	const FVector Hollow(2, -14, -12);

	FKraterField MakeHollow()
	{
		FKraterField Field = KraterTest::MakeGround();
		Field.Dig({ Hollow, 3, EKraterLayer::VoidGlass });
		return Field;
	}

	/** Hangs a lamp where this look goes, and checks that it can be there. */
	FKraterLamp HangOne(FAutomationTestBase& Test, FKraterGear& Gear, const FKraterField& Field, const FVector& Way)
	{
		FKraterLamp Lamp;
		Test.TestEqual(TEXT("it can hang there"), FString(Gear.PlanLamp(Field, Hollow, Way, *GetDefault<UKraterTuning>(), Lamp)), FString());
		Gear.Hang(Lamp);
		return Lamp;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGearPriceTest, "Krater.Gear.LampsCostTheSameUntilTheCrewHasAll", KraterTest::Kind)
bool FKraterGearPriceTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const double Each = Tune.GearPrice[EKraterGear::Lamp].Each;
	const int32 Top = Tune.GearPrice[EKraterGear::Lamp].Top;
	FKraterGear Gear;
	double Money = Each - 0.5;
	TestFalse(TEXT("half a coin short"), Gear.Buy(EKraterGear::Lamp, Money, Tune));
	TestEqual(TEXT("a refusal costs nothing"), Money, Each - 0.5);
	TestEqual(TEXT("and gives nothing"), Gear.GetOwned(EKraterGear::Lamp), 0);

	Money = Each * Top + 7;
	for (int32 N = 0; N < Top; N++)
	{
		TestTrue(TEXT("one more"), Gear.Buy(EKraterGear::Lamp, Money, Tune));
		if (N % 2)
		{
			Gear.Hang({ FVector(N, 0, 0), FVector::UpVector });
		}
	}
	TestEqual(TEXT("each cost the same"), Money, 7.0, 1e-6);
	TestTrue(TEXT("half of them hang"), Gear.Lamps.Num() == Top / 2 && Gear.Held[EKraterGear::Lamp] == Top - Top / 2);
	TestEqual(TEXT("the ones that hang count too"), Gear.GetOwned(EKraterGear::Lamp), Top);
	Money = 1e6;
	TestFalse(TEXT("there is no price for another"), Gear.Price(EKraterGear::Lamp, Tune).IsSet());
	TestFalse(TEXT("nor can it be bought"), Gear.Buy(EKraterGear::Lamp, Money, Tune));
	TestEqual(TEXT("nothing is paid for that"), Money, 1e6);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGearHangTest, "Krater.Gear.ALampHangsOnFloorWallAndCeiling", KraterTest::Kind)
bool FKraterGearHangTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const FKraterField Field = MakeHollow();
	FKraterGear Gear;
	Gear.Held[EKraterGear::Lamp] = 6;
	for (const FVector& Way : { FVector::DownVector, FVector::UpVector, FVector::ForwardVector, FVector::BackwardVector, FVector::RightVector, FVector::LeftVector })
	{
		const FKraterLamp Lamp = HangOne(*this, Gear, Field, Way);
		TestTrue(TEXT("on the surface"), FMath::Abs(Field.Sample(Lamp.Place)) < 0.05);
		TestTrue(TEXT("it stands out of the ground, toward the eye"), (Lamp.Out | Way) < -0.8 && Lamp.Out.IsNormalized());
		TestTrue(TEXT("the ground holds it"), Lamp.Holds(Field, Tune));
	}
	TestEqual(TEXT("all of them hang"), Gear.Lamps.Num(), 6);
	TestEqual(TEXT("none is left"), Gear.Held[EKraterGear::Lamp], 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGearRefusedTest, "Krater.Gear.ALampThatCannotHangSaysWhy", KraterTest::Kind)
bool FKraterGearRefusedTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const FKraterField Field = MakeHollow();
	FKraterGear Gear;
	FKraterLamp Lamp;
	TestEqual(TEXT("without one"), FString(Gear.PlanLamp(Field, Hollow, FVector::DownVector, Tune, Lamp)), FString(TEXT("Fener kalmadı: gereç dükkânından al")));
	Gear.Held[EKraterGear::Lamp] = 3;
	const FVector Sky(0, 0, 3);
	TestEqual(TEXT("into the sky"), FString(Gear.PlanLamp(Field, Sky, FVector::UpVector, Tune, Lamp)), FString(TEXT("Duvara ya da zemine yaklaş")));
	TestTrue(TEXT("it floats where one looks, in reach"), (Lamp.Place - Sky).GetSafeNormal().Equals(FVector::UpVector, 1e-3) && FVector::Dist(Lamp.Place, Sky) < Tune.LampReach);

	const FKraterLamp First = HangOne(*this, Gear, Field, FVector::DownVector);
	TestEqual(TEXT("on top of the other"), FString(Gear.PlanLamp(Field, Hollow, FVector::DownVector, Tune, Lamp)), FString(TEXT("Başka bir fenere çok yakın")));
	const FVector Beside = (First.Place + FVector(Tune.LampApart * 1.5, 0, 0) - Hollow).GetSafeNormal();
	TestEqual(TEXT("a step beside it"), FString(Gear.PlanLamp(Field, Hollow, Beside, Tune, Lamp)), FString());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGearShedTest, "Krater.Gear.ALampWhoseGroundIsDugComesBack", KraterTest::Kind)
bool FKraterGearShedTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FKraterField Field = MakeHollow();
	FKraterGear Gear;
	Gear.Held[EKraterGear::Lamp] = 2;
	const FKraterLamp Wall = HangOne(*this, Gear, Field, FVector::ForwardVector), Floor = HangOne(*this, Gear, Field, FVector::DownVector);
	TestEqual(TEXT("none falls by itself"), Gear.Shed(Field, Tune), 0);

	Field.Dig({ Wall.Place + FVector(0, 2.5, 0), 0.8f, EKraterLayer::VoidGlass });
	TestEqual(TEXT("nor when somebody digs beside it"), Gear.Shed(Field, Tune), 0);
	Field.Dig({ Floor.Place, 0.8f, EKraterLayer::VoidGlass });
	TestEqual(TEXT("the one whose ground is gone"), Gear.Shed(Field, Tune), 1);
	TestTrue(TEXT("the other still hangs"), Gear.Lamps.Num() == 1 && Gear.Lamps[0].Place == Wall.Place);
	TestEqual(TEXT("it can be hung again"), Gear.Held[EKraterGear::Lamp], 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGearFindTest, "Krater.Gear.TheLampThatIsLookedAtIsTheOneTakenOff", KraterTest::Kind)
bool FKraterGearFindTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const FKraterField Field = MakeHollow();
	FKraterGear Gear;
	Gear.Held[EKraterGear::Lamp] = 2;
	HangOne(*this, Gear, Field, FVector::ForwardVector);
	const FKraterLamp Floor = HangOne(*this, Gear, Field, FVector::DownVector);
	const auto Find = [&](const FVector& Eye, const FVector& Way) { return Gear.FindLamp(Field, Eye, Way, Tune); };
	TestEqual(TEXT("ahead"), Find(Hollow, FVector::ForwardVector), 0);
	TestEqual(TEXT("under the feet, a little beside it"), Find(Hollow, FVector(0.08, 0, -1).GetSafeNormal()), 1);
	TestEqual(TEXT("not one behind the back"), Find(Hollow, FVector::BackwardVector), int32(INDEX_NONE));
	TestEqual(TEXT("not one out of reach"), Find(Floor.Place + FVector(0, 0, Tune.LampReach + 0.5), FVector::DownVector), int32(INDEX_NONE));
	TestEqual(TEXT("not one behind the ground"), Find(Floor.Place - FVector(0, 0, 2), FVector::UpVector), int32(INDEX_NONE));

	Gear.TakeOff(1);
	TestTrue(TEXT("it is held again"), Gear.Lamps.Num() == 1 && Gear.Held[EKraterGear::Lamp] == 1);
	TestEqual(TEXT("and not there any more"), Find(Hollow, FVector::DownVector), int32(INDEX_NONE));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterScanPowerTest, "Krater.Scan.EachLevelSeesFurtherAndSooner", KraterTest::Kind)
bool FKraterScanPowerTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	TestEqual(TEXT("the first level's range"), FKraterScanPower::At(1, Tune).Range, double(Tune.ScanRange), 1e-6);
	TestEqual(TEXT("and wait"), FKraterScanPower::At(1, Tune).Wait, double(Tune.ScanWait), 1e-6);
	for (int32 Level = 1; Level <= FKraterUpgrades::Top(EKraterUpgrade::Scanner, Tune); Level++)
	{
		const FKraterScanPower Power = FKraterScanPower::At(Level, Tune), Next = FKraterScanPower::At(Level + 1, Tune);
		TestTrue(TEXT("further"), Next.Range > Power.Range);
		TestTrue(TEXT("sooner"), Next.Wait < Power.Wait);
		TestTrue(TEXT("the last look is over before the next"), Power.Wait > Tune.ScanShow);
		TestEqual(TEXT("the bench sells the range"), FKraterUpgrades::Give(EKraterUpgrade::Scanner, Level, Tune), Power.Range);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterScanLookTest, "Krater.Scan.ItFindsTheNearestOreThatIsStillThere", KraterTest::Kind)
bool FKraterScanLookTest::RunTest(const FString& Parameters)
{
	UKraterTuning* Tune = DuplicateObject(GetDefault<UKraterTuning>(), GetTransientPackage());
	Tune->ScanMost = 3;
	const FVector Eye(1, 2, -5);
	const auto Ore = [&](double Far, int32 Kind, bool bDug = false) { return FKraterCrystal{ Eye + FVector(0, Far, 0), Kind, bDug }; };
	const TArray<FKraterCrystal> Crystals = { Ore(6, EKraterCrystal::Gold), Ore(2, EKraterCrystal::Turquoise, true), Ore(3, EKraterCrystal::Turquoise), Ore(9.5, EKraterCrystal::Nebula), Ore(8, EKraterCrystal::Iridium), Ore(4, EKraterCrystal::Turquoise) };
	FKraterScan Scan;
	Scan.Look(Crystals, Eye, 9, *Tune);
	if (!TestEqual(TEXT("no more than can be shown"), Scan.Found.Num(), 3))
	{
		return false;
	}
	TestTrue(TEXT("the nearest first, without the one that was dug"), Scan.Found[0].Crystal == 2 && Scan.Found[1].Crystal == 5 && Scan.Found[2].Crystal == 0);
	TestEqual(TEXT("how far away"), Scan.Found[2].Far, 6.0, 1e-6);
	TestEqual(TEXT("the player is told of the dearest"), Scan.Tell(Crystals), FString(TEXT("Tarayıcı: 3 cevher, en değerlisi Altın")));
	TestEqual(TEXT("it has just begun"), Scan.Age, 0.0);
	Scan.Look(Crystals, Eye + FVector(100, 0, 0), 9, *Tune);
	TestEqual(TEXT("nothing around"), Scan.Tell(Crystals), FString(TEXT("Tarayıcı: yakında cevher yok")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterScanShineTest, "Krater.Scan.TheLightRunsOutAndFades", KraterTest::Kind)
bool FKraterScanShineTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FKraterScan Scan;
	TestTrue(TEXT("before the first look there is nothing"), Scan.Shine(1, Tune) == 0 && Scan.IsOver(Tune));
	Scan.Age = 0;
	TestEqual(TEXT("dark at first"), Scan.Shine(8, Tune), 0.0);
	Scan.Age = 4.0 / Tune.ScanSpeed + 0.01;
	TestTrue(TEXT("the near one before the far one"), Scan.Shine(1, Tune) > 0 && Scan.Shine(8, Tune) == 0);
	Scan.Age = Tune.ScanShow / 2;
	TestEqual(TEXT("then all of them, as bright as can be"), FMath::Min(Scan.Shine(1, Tune), Scan.Shine(20, Tune)), 1.0);
	Scan.Age = Tune.ScanShow - Tune.ScanFade / 2;
	TestEqual(TEXT("half gone"), Scan.Shine(1, Tune), 0.5, 0.05);
	TestFalse(TEXT("but not over"), Scan.IsOver(Tune));
	Scan.Age = Tune.ScanShow;
	TestTrue(TEXT("over"), Scan.Shine(1, Tune) == 0 && Scan.IsOver(Tune));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGearPitTest, "Krater.Gear.TheLampsThatHangAreLitUntilTheirGroundIsDug", KraterTest::Kind)
bool FKraterGearPitTest::RunTest(const FString& Parameters)
{
	KraterTest::FPit Pit;
	FKraterGear& Gear = Pit.Crew().Gear;
	const FKraterField& Field = Pit.Ground().GetField();
	const AKraterDigger& Digger = Pit.Join();
	const AActor* Lamps = UGameplayStatics::GetActorOfClass(Pit.GetTestWorld(), AKraterLamps::StaticClass());
	if (!TestNotNull(TEXT("the lamps"), Lamps))
	{
		return false;
	}
	const auto Lit = [Lamps]
	{
		TArray<FVector> Places;
		Lamps->ForEachComponent<UPointLightComponent>(false, [&Places](const UPointLightComponent* Light)
		{
			if (Light->IsVisible())
			{
				Places.Add(Light->GetComponentLocation() / 100);
			}
		});
		return Places;
	};
	Gear.Held[EKraterGear::Lamp] = 2;
	for (const double X : { 4.0, -4.0 })
	{
		Gear.Hang({ FVector(X, -15, Field.TopAt(X, -15, 1)), FVector::UpVector });
	}
	Pit.Run(0.2);
	TestEqual(TEXT("each is lit"), Lit().Num(), 2);
	Pit.Ground().Dig({ Gear.Lamps[0].Place, 1, EKraterLayer::VoidGlass });
	Pit.Run(0.2);
	TestTrue(TEXT("one is back, the other still hangs"), Gear.Held[EKraterGear::Lamp] == 1 && Gear.Lamps.Num() == 1);
	TestTrue(TEXT("and is the one that is lit"), Lit().Num() == 1 && FMath::Abs(Lit()[0].X + 4) < 0.1);
	TestEqual(TEXT("the player is told"), Digger.GetNotice(), FString(TEXT("Bir fenerin zemini kazıldı: stoğa döndü")));
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterScannerTest, "Krater.Scan.TheScannerShowsTheOreAndThenWaits", KraterTest::Kind)
bool FKraterScannerTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	KraterTest::FPit Pit;
	AKraterDigger& Digger = Pit.Join();
	UKraterScanner& Scanner = *Digger.FindComponentByClass<UKraterScanner>();
	const FKraterField& Field = Pit.Ground().GetField();
	const FVector Place = Field.GetCrystals()[0].Place;
	const auto Shown = [&Digger]
	{
		int32 Count = 0;
		Digger.ForEachComponent<UInstancedStaticMeshComponent>(false, [&Count](const UInstancedStaticMeshComponent* Shapes)
		{
			for (int32 N = 0; N < Shapes->GetInstanceCount(); N++)
			{
				FTransform Pose;
				Shapes->GetInstanceTransform(N, Pose, true);
				Count += Pose.GetScale3D().X > 0.1;
			}
		});
		return Count;
	};
	TestEqual(TEXT("ready at first"), Scanner.GetWait(), 0.f);
	TestTrue(TEXT("the first look"), Scanner.Scan(Pit.Ground(), Place));
	const int32 Found = Scanner.GetLook().Found.Num();
	TestTrue(TEXT("it finds the ore that is there"), Found > 0);
	Pit.Run(Tune.ScanShow / 2);
	TestEqual(TEXT("all of it shines"), Shown(), Found);
	TestFalse(TEXT("not again at once"), Scanner.Scan(Pit.Ground(), Place));
	TestEqual(TEXT("the seconds to wait"), Scanner.GetWait(), Tune.ScanWait - Tune.ScanShow / 2, 0.15f);
	Pit.Ground().Dig({ Place, 0.5f, EKraterLayer::VoidGlass });
	Pit.Run(0.1);
	TestTrue(TEXT("what is dug shines no more"), Shown() < Found);
	Pit.Run(Tune.ScanShow / 2);
	TestEqual(TEXT("then it is dark"), Shown(), 0);
	Pit.Run(Tune.ScanWait - Tune.ScanShow);
	TestTrue(TEXT("and ready again"), Scanner.Scan(Pit.Ground(), Place));
	Pit.ForwardErrorMessages(this);
	return true;
}

#endif
