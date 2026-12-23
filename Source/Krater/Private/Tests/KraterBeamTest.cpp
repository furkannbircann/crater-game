#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "KraterBeam.h"
#include "KraterTestGround.h"
#include "KraterUpgrades.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterBeamLookTest, "Krater.Beam.EveryCutterHasItsOwn", KraterTest::Kind)
bool FKraterBeamLookTest::RunTest(const FString& Parameters)
{
	const FVector From(20, -30, 160), To(190, 140, 5);
	const TConstArrayView<FKraterBeamLook> Looks = FKraterBeamLook::All();
	TestEqual(TEXT("one for each cutter"), Looks.Num(), 4);
	TSet<int32> Counts;
	for (const FKraterBeamLook& Look : Looks)
	{
		int32 Most = 0;
		float Farthest = 0;
		bool bSound = true;
		TArray<FKraterStroke> Strokes, Again;
		for (int32 N = 0; N < 400; N++)
		{
			Look.Trace(From, To, N * 0.0171, Strokes);
			Most = FMath::Max(Most, Strokes.Num());
			for (const FKraterStroke& Stroke : Strokes)
			{
				bSound &= !Stroke.A.ContainsNaN() && !Stroke.B.ContainsNaN() && Stroke.Radius > 0 && Stroke.Radius < 3;
				Farthest = FMath::Max3(Farthest, FMath::PointDistToSegment(Stroke.A, From, To), FMath::PointDistToSegment(Stroke.B, From, To));
			}
		}
		Look.Trace(From, To, 399 * 0.0171, Again);
		TestTrue(TEXT("every stroke can be drawn"), bSound && Most > 0 && Most <= FKraterBeamLook::MostStrokes);
		TestTrue(TEXT("none flies off across the view"), Farthest < 90);
		TestTrue(TEXT("a moment always looks the same"), Again.Num() == Strokes.Num() && Again[0].B == Strokes[0].B);
		Look.Trace(From, From, 1, Again);
		TestEqual(TEXT("no strokes without a way to go"), Again.Num(), 0);
		Counts.Add(Most);
		AddInfo(FString::Printf(TEXT("%d strokes, up to %.0f cm from the beam"), Most, Farthest));
	}
	TestEqual(TEXT("no two are alike"), Counts.Num(), Looks.Num());
	return true;
}

#endif
