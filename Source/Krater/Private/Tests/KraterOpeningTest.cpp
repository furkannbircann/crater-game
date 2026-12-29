#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "KraterTestPit.h"
#include "KraterOpening.h"
#include "KraterWarmUp.h"
#include "Engine/Engine.h"
#include "Misc/Paths.h"
#include "UObject/UObjectGlobals.h"

using KraterTest::FPit;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterOpeningScreenTest, "Krater.Opening.TheScreenHasAllItShows", KraterTest::Kind)
bool FKraterOpeningScreenTest::RunTest(const FString& Parameters)
{
	TSet<FString> Lines;
	for (const TCHAR* Line : FKraterOpening::GetLines())
	{
		Lines.Add(Line);
	}
	TestTrue(TEXT("something is said"), Lines.Num() > 0 && !Lines.Contains(FString()));
	TestEqual(TEXT("and never the same twice"), Lines.Num(), FKraterOpening::GetLines().Num());
	for (const TCHAR* File : { TEXT("Opening/Back.jpg"), TEXT("Opening/Mould.png"), TEXT("Opening/Sand.png"), TEXT("Opening/Shine.png"), TEXT("Opening/Metal.png"), TEXT("Opening/Stream.png"), TEXT("Opening/Pot.png"), TEXT("Opening/Glow.png"), TEXT("Geologica-Bold.ttf") })
	{
		TestTrue(File, FPaths::FileExists(FPaths::ProjectContentDir() / TEXT("Krater/Interface") / File));
	}

	float Last = -1;
	for (int32 Seconds = 0; Seconds < 60; Seconds++)
	{
		const float Now = FKraterOpening::EngineAt(Seconds);
		TestTrue(TEXT("the mould fills while the engine starts, but leaves room for the game's part"), Now > Last && Now < FKraterOpening::EngineShare);
		Last = Now;
	}
	TestFalse(TEXT("nobody waits for it in a test"), FKraterOpening::GetScreen().IsValid());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterWarmUpTest, "Krater.Opening.TheGameComesWhenAllHasBeenDrawnOnce", KraterTest::Kind)
bool FKraterWarmUpTest::RunTest(const FString& Parameters)
{
	// Arrange
	FPit Pit;
	AKraterDigger& Digger = Pit.Join();
	const APlayerController* Player = Digger.GetController<APlayerController>();
	const bool bWords = GAreScreenMessagesEnabled;
	int32 Calls = 0;
	bool bUnderTheScreen = false, bOwnView = false;

	// Act
	AKraterWarmUp* Work = Pit.GetTestWorld()->SpawnActor<AKraterWarmUp>();
	Work->Begin(nullptr, [&]
	{
		Calls++;
		bUnderTheScreen = AKraterWarmUp::IsOn(Digger);
		bOwnView = Player->GetViewTarget() == &Digger;
	});
	Pit.Run(0.1);
	TestTrue(TEXT("the player sees none of it"), Player->GetViewTarget() == Work);
	FlushAsyncLoading();
	int32 Pieces = 0;
	for (int32 N = 0; N < 200 && AKraterWarmUp::IsOn(Digger); N++)
	{
		Pieces = FMath::Max(Pieces, Work->CountPieces());
		Pit.Run(1);
	}

	// Assert
	TestTrue(FString::Printf(TEXT("the game's things have been drawn: %d"), Pieces), Pieces > 300);
	TestEqual(TEXT("the game is let in once"), Calls, 1);
	TestTrue(TEXT("before the screen goes"), bUnderTheScreen);
	TestTrue(TEXT("with the player's own view"), bOwnView);
	TestFalse(TEXT("then nothing of it is left"), AKraterWarmUp::IsOn(Digger));
	TestEqual(TEXT("and the engine may speak again"), GAreScreenMessagesEnabled, bWords);
	Pit.ForwardErrorMessages(this);
	return true;
}

#endif
