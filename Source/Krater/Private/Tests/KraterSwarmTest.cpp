#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "KraterTestPit.h"
#include "KraterSwarmWork.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterSwarmTest, "Krater.Ground.SwarmSpreadsAndScores", KraterTest::Kind)
bool FKraterSwarmTest::RunTest(const FString& Parameters)
{
	const FKraterField Field = KraterTest::MakeGround();
	for (int32 Seed = 0; Seed < 64; ++Seed)
	{
		FKraterSwarmWork Team;
		TestTrue(TEXT("Open floor"), Team.Place(Field, FVector(0,-17,0), Seed, 100));
		TestEqual(TEXT("Full team"), Team.Feet.Num(), 12);
		for (int32 I = 0; I < Team.Feet.Num(); ++I)
		{
			const FVector P = Team.Feet[I];
			for (int32 J = 0; J < I; ++J)
			{
				TestTrue(TEXT("Separate"), FVector::Dist2D(P,Team.Feet[J]) >= .84);
			}
			const FVector Start = P*100 + FVector(0,0,28);
			TestTrue(TEXT("In hand"), Team.Fly(Start, 0).Equals(Start));
			TestTrue(TEXT("Above rim"), Team.Fly(Start, .75).Z > Team.Goal.Z);
			TestTrue(TEXT("In chimney"), Team.Fly(Start, 1).Equals(Team.Goal));
		}
		TestTrue(TEXT("Cooldown"), Team.Wait(101) > 0 && Team.Wait(160) == 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterSwarmSaleTest, "Krater.Ground.SwarmPaysOnlyOnArrival", KraterTest::Kind)
bool FKraterSwarmSaleTest::RunTest(const FString& Parameters)
{
	KraterTest::FPit Pit;
	Pit.Join();
	AKraterGameState& Crew = Pit.Crew();
	const double Before = Crew.Money;
	TestTrue(TEXT("Called"), Crew.Swarm.Place(Pit.Ground().GetField(), FVector(0,-16,0), 15, Crew.GetServerWorldTimeSeconds()));
	Pit.Run(4);
	TestTrue(TEXT("Scooped"), Crew.Swarm.Filled != 0);
	TestEqual(TEXT("Not in the furnace yet"), Crew.Money, Before);
	Pit.Run(9);
	TestEqual(TEXT("All scored"), FMath::CountBits(uint32(Crew.Swarm.Scored)), 12);
	const double Paid = Crew.Money;
	TestTrue(TEXT("Sold"), Paid > Before);
	Pit.Run(2);
	TestEqual(TEXT("Once"), Crew.Money, Paid);
	return true;
}
#endif
