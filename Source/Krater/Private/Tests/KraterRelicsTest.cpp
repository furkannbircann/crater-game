#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "KraterTestPit.h"
#include "KraterScanner.h"
#include "KraterRelics.h"
#include "KraterGameState.h"
#include "KraterSave.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterScatterTest, "Krater.Ground.RelicsAreFarApart", KraterTest::Kind)
bool FKraterScatterTest::RunTest(const FString& Parameters)
{
	for (int32 Seed = 1; Seed <= 1024; ++Seed)
	{
		FKraterRelics Finds;
		Finds.Scatter(Seed);
		if (!TestEqual(TEXT("Every slot has one buried relic"), Finds.Places.Num(), FKraterRelics::Count))
		{
			return false;
		}
		bool bEarly = false, bDeep = false;
		for (int32 I = 0; I < Finds.Count; ++I)
		{
			const FVector P = Finds.Places[I];
			bEarly |= P.Z >= -3 && P.Y < -16;
			bDeep |= P.Z < -50;
			TestTrue(TEXT("Inside the pit"), P.Z < -1 && P.Z > -66 && FVector2D(P).GetAbsMax() < FKraterField::Half - 2);
			for (int32 J = 0; J < I; ++J)
			{
				TestTrue(TEXT("Separate even from overhead"), FVector::Dist2D(P, Finds.Places[J]) >= 12);
			}
		}
		TestTrue(TEXT("One near the start and one deep"), bEarly && bDeep);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterRelicDigTest, "Krater.Ground.RelicsLeaveTheSoilOnce", KraterTest::Kind)
bool FKraterRelicDigTest::RunTest(const FString& Parameters)
{
	FKraterRelics Finds;
	Finds.Scatter(42);
	FKraterField Field = KraterTest::MakeGround();
	TestFalse(TEXT("Still buried"), Finds.Recover(Field));
	for (int32 I = 0; I < Finds.Count; ++I)
	{
		Field.Dig({ Finds.Places[I], 1.1f, EKraterLayer::VoidGlass });
		TestTrue(TEXT("Recovered"), Finds.Recover(Field));
		TestFalse(TEXT("Never paid twice"), Finds.Recover(Field));
		TestEqual(TEXT("One more plinth filled"), Finds.Total(), I + 1);
	}
	TestTrue(TEXT("Bag bonus"), Finds.BagCapacity(100) == 115);
	TestTrue(TEXT("Furnace bonus"), FMath::IsNearlyEqual(Finds.SaleFactor(), 1.06));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterShelfSaveTest, "Krater.Save.TheCollectionAndBuriedSitesSurvive", KraterTest::Kind)
bool FKraterShelfSaveTest::RunTest(const FString& Parameters)
{
	AKraterGameState* Was = NewObject<AKraterGameState>();
	Was->Relics.Scatter(73);
	Was->Relics.Found = 13;
	AKraterGameState* Now = NewObject<AKraterGameState>();
	Now->Relics.Scatter(85);
	const FKraterRecord Kept = FKraterCopy(*Was).Write();
	FKraterSave().Give(Kept, *Now);
	TestTrue(TEXT("The same six places"), Now->Relics.Places == Was->Relics.Places);
	TestEqual(TEXT("The same three pieces"), Now->Relics.Found, 13);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterScanRelicTest, "Krater.Scan.OnlyBuriedRelicsShine", KraterTest::Kind)
bool FKraterScanRelicTest::RunTest(const FString& Parameters)
{
	KraterTest::FPit Pit;
	AKraterDigger& Player = Pit.Join();
	UKraterScanner& Scanner = *Player.FindComponentByClass<UKraterScanner>();
	const FVector Here = Pit.Crew().Relics.Places[0];
	TestTrue(TEXT("Scan"), Scanner.Scan(Pit.Ground(), Here));
	TestEqual(TEXT("One nearby relic"), Scanner.RelicsSeen, 1);
	Pit.Ground().Dig({ Here, 1.2f, EKraterLayer::VoidGlass });
	Pit.Run(GetDefault<UKraterTuning>()->ScanWait + .1f);
	TestTrue(TEXT("Scan after excavation"), Scanner.Scan(Pit.Ground(), Here));
	TestEqual(TEXT("The shelf is not a buried site"), Scanner.RelicsSeen, 0);
	return true;
}
#endif
