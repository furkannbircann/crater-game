#include "Gameplay/KraterDay.h"
#include "Gameplay/KraterDust.h"
#include "Gameplay/KraterField.h"
#include "Gameplay/KraterFurnace.h"
#include "Gameplay/KraterTool.h"
#include "Gameplay/KraterTuning.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterDayTest, "Krater.Day.GoesRoundWithoutAJump", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FKraterDayTest::RunTest(const FString& Parameters)
{
	UKraterTuning* Tune = NewObject<UKraterTuning>();
	Tune->DayMinutes = 10;
	Tune->NightMinutes = 4;
	for (const float Hour : { 0.f, 5.9f, 6.f, 9.f, 13.f, 19.9f, 20.f, 23.f })
	{
		TestEqual(FString::Printf(TEXT("the clock shows %.1f"), Hour), FKraterDay::At(FKraterDay::Until(Hour, *Tune), *Tune).Hour, Hour, 0.01f);
	}
	TestEqual("from noon to dusk", FKraterDay::Left(20, 840 * 3 + 300, *Tune), 300.0, 0.1);
	TestEqual("from the night to the next dusk", FKraterDay::Left(20, 840 * 3 + 720, *Tune), 720.0, 0.1);
	TestTrue("light at noon", FKraterDay::At(300, *Tune).Light > 0.99f && FKraterDay::At(300, *Tune).Height > 45);
	TestTrue("dark in the middle of the night", FKraterDay::At(720, *Tune).Light < 0.01f && FKraterDay::At(720, *Tune).Height < -20);
	TestEqual("the next day is the same", FKraterDay::At(840 + 123, *Tune).Height, FKraterDay::At(123, *Tune).Height, 0.01f);
	for (int32 Second = 0; Second < 1700; Second++)
	{
		const FKraterDay Now = FKraterDay::At(Second, *Tune), Next = FKraterDay::At(Second + 1, *Tune);
		if (FMath::Abs(Next.Height - Now.Height) > 0.5f || FMath::Abs(FMath::FindDeltaAngleDegrees(Now.Heading, Next.Heading)) > 1 || FMath::Abs(Next.Light - Now.Light) > 0.05f)
		{
			AddError(FString::Printf(TEXT("the sun jumps at second %d"), Second));
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterAuroraTest, "Krater.Day.SomeNightsHaveNorthernLights", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FKraterAuroraTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const double Round = (Tune.DayMinutes + Tune.NightMinutes) * 60;
	int32 Colourful = 0, Dark = 0;
	for (int32 Night = 0; Night < 60; Night++)
	{
		const bool bHas = FKraterDay::IsColourful(Night);
		Colourful += bHas;
		Dark = bHas ? 0 : Dark + 1;
		TestTrue(TEXT("nobody waits longer than four nights"), Dark <= 4);
		TestEqual(FString::Printf(TEXT("night %d after midnight"), Night), FKraterDay::At(Night * Round + FKraterDay::Until(1, Tune), Tune).Aurora > 0.9f, bHas);
		TestEqual(TEXT("never by day"), FKraterDay::At(Night * Round + FKraterDay::Until(13, Tune), Tune).Aurora, 0.f);
	}
	TestEqual(TEXT("one night of three"), Colourful, 20);
	TestFalse(TEXT("not the first"), FKraterDay::IsColourful(0));
	float Was = 0;
	for (double Second = 0; Second < 3 * Round; Second++)
	{
		const float Now = FKraterDay::At(Second, Tune).Aurora;
		if (FMath::Abs(Now - Was) > 0.06f) { AddError(FString::Printf(TEXT("they jump at second %.0f"), Second)); }
		Was = Now;
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterFireTest, "Krater.Furnace.BurnsLongerOnMore", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FKraterFireTest::RunTest(const FString& Parameters)
{
	const auto Burns = [](double Kg)
	{
		FKraterFire Fire;
		Fire.Feed(Kg);
		float Time = 0, Hottest = 0;
		for (; Time < 60 && (Time < 1 || Fire.Heat > 0.05f); Time += 0.02f)
		{
			Fire.Step(0.02f);
			Hottest = FMath::Max(Hottest, Fire.Heat);
		}
		return FVector2f(Time, Hottest);
	};
	const FVector2f Little = Burns(20), Much = Burns(200), Endless = Burns(1e6);
	TestTrue("more burns longer", Much.X > Little.X + 5);
	TestTrue("a full load burns hot", Much.Y > 0.95f);
	TestTrue("and goes out in the end", Endless.X < 25);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterChipsTest, "Krater.Dust.LayerChips", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FKraterChipsTest::RunTest(const FString& Parameters)
{
	for (int32 Layer = 0; Layer < EKraterLayer::Bedrock; ++Layer)
	{
		FKraterSpray Spray;
		Spray.Burst(FVector::ZeroVector, FVector::UpVector, FLinearColor::White, 1, FVector(0,0,-1100), Layer);
		if (!TestTrue(TEXT("chips spawned"), Spray.Bits.Num() > 0)) { return false; }
		const auto& Bit = Spray.Bits[0];
		TestTrue(TEXT("valid shape"), Bit.Scale.GetMin() > 0);
		if (Layer == EKraterLayer::Clay) { TestTrue(TEXT("clay flakes"), Bit.Scale.Z < Bit.Scale.X / 2); }
		if (Layer == EKraterLayer::VoidGlass) { TestTrue(TEXT("short lived glass"), Bit.Left < .55f); }
		Spray.Step(2, {});
		TestTrue(TEXT("no debris left"), Spray.Bits.IsEmpty() && Spray.Puffs.IsEmpty());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterSprayTest, "Krater.Dust.LeavesNothingBehind", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FKraterSprayTest::RunTest(const FString& Parameters)
{
	FKraterSpray Spray;
	const auto IsSolid = [](const FVector& Place) { return Place.Z < 0; };
	for (int32 N = 0; N < 200; N++)
	{
		Spray.Burst(FVector::ZeroVector, FVector::UpVector, FLinearColor::White, 1);
	}
	TestEqual("no more bits than there is room for", Spray.Bits.Num(), FKraterSpray::MostBits);
	TestEqual("no more puffs than there is room for", Spray.Puffs.Num(), FKraterSpray::MostPuffs);
	double Lowest = 0;
	for (float Time = 0; Time < 2; Time += 0.02f)
	{
		Spray.Step(0.02f, IsSolid);
		for (const FKraterSpray::FBit& Bit : Spray.Bits)
		{
			Lowest = FMath::Min(Lowest, Bit.Place.Z);
		}
	}
	TestTrue("the bits stay out of the ground", Lowest > -40); // some start in it
	TestTrue("nothing is left", Spray.Bits.IsEmpty() && Spray.Puffs.IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterSwingTest, "Krater.Tool.SwingsInOneRound", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FKraterSwingTest::RunTest(const FString& Parameters)
{
	for (const bool bBounce : { false, true })
	{
		const FKraterPose First = FKraterPose::Swing(0, bBounce), Last = FKraterPose::Swing(1, bBounce);
		TestEqual("ends where it began", Last.Place, First.Place, 0.01f);
		TestEqual("and turned the same way", Last.Turn, First.Turn, 0.01f);
		for (int32 N = 0; N < 100; N++)
		{
			const FKraterPose Now = FKraterPose::Swing(N * 0.01f, bBounce), Next = FKraterPose::Swing((N + 1) * 0.01f, bBounce);
			if (FVector::Dist(Now.Place, Next.Place) > 6 || FVector::Dist(Now.Turn, Next.Turn) > 13)
			{
				AddError(FString::Printf(TEXT("jumps at %.2f"), N * 0.01f));
			}
		}
	}
	return true;
}

#endif
