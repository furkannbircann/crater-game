#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "KraterTestGround.h"
#include "KraterTool.h"
#include "Sound/SoundWave.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterSoundFilesTest, "Krater.Sound.EverySoundIsThere", KraterTest::Kind)
bool FKraterSoundFilesTest::RunTest(const FString& Parameters)
{
	for (int32 N = 0; N < int32(EKraterSound::Count); N++)
	{
		int32 Takes = 0;
		while (const USoundWave* Wave = UKraterSpeaker::Find(EKraterSound(N), Takes))
		{
			Takes++;
			TestTrue(TEXT("it lasts a while"), Wave->GetDuration() > 0.05f);
			TestEqual(TEXT("only the running ones start over"), bool(Wave->bLooping), EKraterSound(N) >= EKraterSound::Drill);
		}
		TestTrue(FString::Printf(TEXT("sound %d has a take"), N), Takes > 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterToolHumTest, "Krater.Sound.EveryToolHasItsOwn", KraterTest::Kind)
bool FKraterToolHumTest::RunTest(const FString& Parameters)
{
	TSet<TPair<int32, int32>> Heard;
	for (int32 Level = 1; Level <= 10; Level++)
	{
		const FKraterHum Still = UKraterTool::Hum(Level, 0, 0), Slow = UKraterTool::Hum(Level, 0.4f, 0), Full = UKraterTool::Hum(Level, 1, 0), Hard = UKraterTool::Hum(Level, 1, 1);
		TestTrue(TEXT("nothing is heard of a tool that rests"), Still.Volume == 0 && Still.Grind == 0);
		if (UKraterTool::IsShovel(Level))
		{
			TestEqual(TEXT("a shovel has no motor"), Full.Volume, 0.f);
			continue;
		}
		TestTrue(TEXT("it gets louder and higher as it picks up speed"), Full.Volume > Slow.Volume && Full.Pitch > Slow.Pitch);
		if (Full.Sound == EKraterSound::Drill)
		{
			TestTrue(TEXT("hard rock slows a drill and makes it grind"), Hard.Pitch < Full.Pitch && Hard.Grind > Full.Grind);
		}
		Heard.Add({ int32(Full.Sound), FMath::RoundToInt32(Full.Pitch * 100) });
	}
	TestEqual(TEXT("no two sound alike"), Heard.Num(), 8);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterAirTest, "Krater.Sound.TheDeepTakesOverFromTheWind", KraterTest::Kind)
bool FKraterAirTest::RunTest(const FString& Parameters)
{
	const FKraterAir Top = FKraterAir::At(0);
	TestTrue(TEXT("on the surface there is only wind"), Top.Wind == 1 && Top.Deep == 0 && Top.Echo == 0);
	TestEqual(TEXT("in the air it is as on the ground"), FKraterAir::At(-4).Wind, 1.f);
	FKraterAir Last = Top;
	for (int32 Metres = 1; Metres <= 62; Metres++)
	{
		const FKraterAir Air = FKraterAir::At(Metres);
		TestTrue(TEXT("each metre down has less wind, and more hum and echo"), Air.Wind <= Last.Wind && Air.Deep >= Last.Deep && Air.Echo >= Last.Echo);
		Last = Air;
	}
	TestTrue(TEXT("at the bottom the wind is almost gone"), Last.Wind > 0 && Last.Wind < 0.1f && Last.Deep == 1 && Last.Echo == 1);
	return true;
}

#endif
