#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "KraterTestGround.h"
#include "KraterGuide.h"
#include "KraterText.h"
#include "KraterUpgrades.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterUpgradePriceTest, "Krater.Upgrade.EachLevelCostsMoreAndGivesMore", KraterTest::Kind)
bool FKraterUpgradePriceTest::RunTest(const FString& Parameters)
{
	const TGuardValue<bool> WithMole(GetMutableDefault<UKraterTuning>()->bMole, true);
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	for (int32 Kind = 0; Kind < EKraterUpgrade::Count; Kind++)
	{
		const int32 Top = FKraterUpgrades::Top(Kind, Tune);
		TestTrue(TEXT("there is something to buy"), Top > 1);
		double Last = 0;
		FString Line;
		for (int32 Level = 1; Level < Top; Level++)
		{
			const TOptional<double> Price = FKraterUpgrades::Price(Kind, Level, Tune);
			TestTrue(TEXT("dearer than the level before"), Price && *Price > Last);
			TestTrue(TEXT("gives more than the level before"), FKraterUpgrades::Give(Kind, Level + 1, Tune) > FKraterUpgrades::Give(Kind, Level, Tune));
			Last = Price.Get(Last);
			Line += KraterText::Amount(Last) + TEXT(" | ");
		}
		AddInfo(Line);
		TestFalse(TEXT("nothing after the top"), FKraterUpgrades::Price(Kind, Top, Tune).IsSet());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterShakerLeapTest, "Krater.Upgrade.AShakerForAHarderLayerIsMuchDearer", KraterTest::Kind)
bool FKraterShakerLeapTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	for (int32 Level = 2; Level < FKraterUpgrades::Top(EKraterUpgrade::Shaker, Tune); Level++)
	{
		const double Times = *FKraterUpgrades::Price(EKraterUpgrade::Shaker, Level, Tune) / *FKraterUpgrades::Price(EKraterUpgrade::Shaker, Level - 1, Tune);
		const bool bHarder = Tune.ShakerMaxLayer[Level] > Tune.ShakerMaxLayer[Level - 1];
		TestTrue(TEXT("only a harder layer costs more than the usual step"), bHarder == (Times > Tune.UpgradePrice[EKraterUpgrade::Shaker].Growth * 1.01));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterUpgradeBuyTest, "Krater.Upgrade.BuyingTakesExactlyThePrice", KraterTest::Kind)
bool FKraterUpgradeBuyTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FKraterUpgrades Upgrades;
	const double Price = *FKraterUpgrades::Price(EKraterUpgrade::Bag, 1, Tune);
	double Money = Price - 0.5;
	TestFalse(TEXT("half a coin short"), Upgrades.Buy(EKraterUpgrade::Bag, Money, Tune));
	TestEqual(TEXT("a refusal costs nothing"), Money, Price - 0.5);
	TestEqual(TEXT("and gives nothing"), Upgrades.Level[EKraterUpgrade::Bag], 1);
	Money = Price;
	TestTrue(TEXT("the exact price is enough"), Upgrades.Buy(EKraterUpgrade::Bag, Money, Tune));
	TestEqual(TEXT("all of it is spent"), Money, 0.0);
	TestEqual(TEXT("one level up"), Upgrades.Level[EKraterUpgrade::Bag], 2);
	TestEqual(TEXT("the others stay"), Upgrades.Level[EKraterUpgrade::Tool], 1);

	Money = 1e15;
	int32 Bought = 0;
	while (Bought < 100 && Upgrades.Buy(EKraterUpgrade::Tool, Money, Tune))
	{
		Bought++;
	}
	const double Left = Money;
	TestEqual(TEXT("stops at the last tool"), Upgrades.Level[EKraterUpgrade::Tool], KraterToolCount);
	TestFalse(TEXT("nothing more to buy"), Upgrades.Buy(EKraterUpgrade::Tool, Money, Tune));
	TestEqual(TEXT("nothing more to pay"), Money, Left);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterUpgradeToolsTest, "Krater.Upgrade.BetterToolsReachEveryLayer", KraterTest::Kind)
bool FKraterUpgradeToolsTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	for (int32 Tool = 2; Tool <= KraterToolCount; Tool++)
	{
		TestTrue(TEXT("never weaker"), FKraterUpgrades::Breaks(Tool, Tune) >= FKraterUpgrades::Breaks(Tool - 1, Tune));
		TestTrue(TEXT("never slower"), Tune.ToolTime[Tool - 1] <= Tune.ToolTime[Tool - 2]);
	}
	FKraterField Field = KraterTest::MakeGround();
	const double Depths[] = { -3, -10, -19, -30, -42, -55 };
	TestEqual(TEXT("the small shovel only digs dust"), FKraterUpgrades::Breaks(1, Tune), int32(EKraterLayer::Dust));
	TestEqual(TEXT("clay needs the steel shovel"), FKraterUpgrades::ToolFor(EKraterLayer::Clay, Tune), 2);
	const FVector Clay(5, 5, -10);
	Field.Loosen(Clay, 2, EKraterLayer::Clay);
	TestTrue(TEXT("even loosened clay resists the small shovel"), Field.Try({Clay, 0.7f, EKraterLayer::Dust}).Volume == 0);
	for (int32 Layer = 0; Layer < EKraterLayer::Bedrock; Layer++)
	{
		const int32 Tool = FKraterUpgrades::ToolFor(Layer, Tune);
		TestTrue(TEXT("some tool breaks it"), Tool > 0);
		const float Radius = FKraterUpgrades::Give(EKraterUpgrade::Tool, Tool, Tune);
		const FVector Place(5, 5, Depths[Layer]);
		if (Tool > 1)
		{
			TestEqual(TEXT("the tool before it does not"), Field.Dig({ Place, Radius, FKraterUpgrades::Breaks(Tool - 1, Tune) }).Volume, 0.0);
		}
		TestTrue(TEXT("the named tool does"), Field.Dig({ Place, Radius, FKraterUpgrades::Breaks(Tool, Tune) }).Volume > 0.03);
	}
	TestEqual(TEXT("bedrock holds against all"), FKraterUpgrades::ToolFor(EKraterLayer::Bedrock, Tune), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGuideTest, "Krater.Text.TheGuideLeadsFromTheFirstBiteToTheBelt", KraterTest::Kind)
bool FKraterGuideTest::RunTest(const FString& Parameters)
{
	FKraterGuide Has;
	Has.HoistCost = 300;
	Has.BeltCost = 900;
	const auto Is = [&](const TCHAR* What, FKraterGuide::EStep Step) { TestEqual(What, int32(Has.GetStep()), int32(Step)); };
	Is(TEXT("a new dig"), FKraterGuide::Dig);
	Has.bFull = true;
	Is(TEXT("the bag is full"), FKraterGuide::Sell);
	Has.bFull = false;
	Has.bSold = true;
	Has.Money = 299;
	Is(TEXT("the first load is sold"), FKraterGuide::SaveForHoist);
	Has.Money = 300;
	Is(TEXT("there is enough"), FKraterGuide::BuyHoist);
	Has.Money = 0;
	Has.bHoistWaits = true;
	Is(TEXT("it is bought"), FKraterGuide::BuildHoist);
	Has.bHoistWaits = false;
	Has.bHoist = true;
	Is(TEXT("it stands"), FKraterGuide::BetterTool);
	Has.bBetterTool = true;
	Is(TEXT("the shovel is a better one"), FKraterGuide::SaveForBelt);
	Has.Money = 900;
	Is(TEXT("there is enough for the belt"), FKraterGuide::BuyBelt);
	Has.bBeltWaits = true;
	Is(TEXT("that is bought"), FKraterGuide::BuildBelt);
	Has.bBelt = true;
	Is(TEXT("it runs"), FKraterGuide::None);
	Has = FKraterGuide();
	Has.bFurther = true;
	Is(TEXT("a crew with other machines is left alone"), FKraterGuide::None);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterCrewShareTest, "Krater.Upgrade.ABiggerCrewIsPaidLessForEachLoadButMoreInAll", KraterTest::Kind)
bool FKraterCrewShareTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	TestEqual(TEXT("alone it is all of it"), FKraterUpgrades::CrewShare(1, Tune), 1.0);
	TestEqual(TEXT("before anybody is in, too"), FKraterUpgrades::CrewShare(0, Tune), 1.0);
	for (int32 Players = 2; Players <= 4; Players++)
	{
		const double Share = FKraterUpgrades::CrewShare(Players, Tune), Before = FKraterUpgrades::CrewShare(Players - 1, Tune);
		TestTrue(TEXT("less for each load"), Share < Before);
		TestTrue(TEXT("but a friend who digs is never a loss"), Share * Players > Before * (Players - 1));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterTextTest, "Krater.Text.AmountsNeverPromiseMore", KraterTest::Kind)
bool FKraterTextTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("minutes"), KraterText::Wait(601), FString(TEXT("11 dk")));
	TestEqual(TEXT("the last minute"), KraterText::Wait(59.2), FString(TEXT("60 sn")));
	TestEqual(TEXT("small"), KraterText::Amount(940.9), FString(TEXT("940")));
	TestEqual(TEXT("thousands"), KraterText::Amount(9400), FString(TEXT("9.400")));
	TestEqual(TEXT("one zero kept"), KraterText::Amount(1012), FString(TEXT("1.012")));
	TestEqual(TEXT("rounded down"), KraterText::Amount(12399), FString(TEXT("12,3 bin")));
	TestEqual(TEXT("millions"), KraterText::Amount(4.56e6), FString(TEXT("4,5 mn")));
	TestEqual(TEXT("no end"), KraterText::Amount(UE_BIG_NUMBER), FString(TEXT("∞")));
	return true;
}

#endif
