#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "KraterTestPit.h"
#include "KraterGear.h"
#include "KraterKeeper.h"
#include "KraterOptions.h"
#include "KraterStage.h"
#include "KraterStock.h"
#include "KraterTool.h"
#include "KraterUpgrades.h"
#include "SKraterFigure.h"
#include "SKraterGauges.h"
#include "SKraterMenu.h"
#include "SKraterShop.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "Misc/ScopeExit.h"

using KraterTest::FPit;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMenuOptionsTest, "Krater.Menu.WhatAPlayerSetsComesBack", KraterTest::Kind)
bool FKraterMenuOptionsTest::RunTest(const FString& Parameters)
{
	// Arrange: a settings file that nobody has written to
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const FString File = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("KraterMenuTest.ini"));
	GConfig->Add(File, FConfigFile());
	ON_SCOPE_EXIT
	{
		GConfig->Remove(File);
		IFileManager::Get().Delete(*File);
	};
	const FKraterOptions First = FKraterOptions::Load(Tune, File);
	TestEqual(TEXT("the first time it is as loud as the tuning says"), First.Volume, Tune.Volume);
	TestEqual(TEXT("and turns as that says"), First.Look, 1.f);
	TestEqual(TEXT("and sees as far around"), First.View, Tune.ViewAngle);
	TestEqual(TEXT("with the gauges as they were made"), First.Gauges, 1.f);

	// Act
	FKraterOptions Mine;
	Mine.Volume = 0.25f;
	Mine.Look = 1.75f;
	Mine.View = 104;
	Mine.Gauges = 0.85f;
	Mine.Keep(File);
	const FKraterOptions Back = FKraterOptions::Load(Tune, File);

	// Assert
	TestEqual(TEXT("the sound"), Back.Volume, 0.25f);
	TestEqual(TEXT("the mouse"), Back.Look, 1.75f);
	TestEqual(TEXT("the view"), Back.View, 104.f);
	TestEqual(TEXT("the gauges"), Back.Gauges, 0.85f);
	TestTrue(TEXT("it is on the disk"), FPaths::FileExists(File));

	GConfig->SetFloat(TEXT("Krater"), TEXT("Volume"), 7, File);
	GConfig->SetFloat(TEXT("Krater"), TEXT("Look"), 0, File);
	GConfig->SetFloat(TEXT("Krater"), TEXT("View"), 179, File);
	GConfig->SetFloat(TEXT("Krater"), TEXT("Gauges"), 0, File);
	const FKraterOptions Odd = FKraterOptions::Load(Tune, File);
	TestEqual(TEXT("no louder than all of it"), Odd.Volume, 1.f);
	TestEqual(TEXT("the view can always be turned"), Odd.Look, float(Tune.LookShares.X));
	TestEqual(TEXT("and is never all around"), Odd.View, float(Tune.ViewAngles.Y));
	TestEqual(TEXT("the gauges never go away"), Odd.Gauges, float(Tune.GaugeScales.X));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMenuTurnTest, "Krater.Menu.TheStartMenuComesOnce", KraterTest::Kind)
bool FKraterMenuTurnTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	UGameInstance* Game = Pit.GetTestWorld()->GetGameInstance(); // its own has had its turn already, and nobody was there
	TestFalse(TEXT("not in a test"), Game->GetSubsystem<UKraterWelcome>()->TakeTurn(false));

	UKraterWelcome& Welcome = *NewObject<UKraterWelcome>(Game);
	TestTrue(TEXT("when the game starts"), Welcome.TakeTurn(false));
	TestFalse(TEXT("not when a dig begins anew"), Welcome.TakeTurn(false));

	UKraterWelcome& Alone = *NewObject<UKraterWelcome>(Game);
	TestFalse(TEXT("not for a game that plays itself"), Alone.TakeTurn(true));
	TestFalse(TEXT("nor later in it"), Alone.TakeTurn(false));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterLobbySaveTest, "Krater.Menu.LobbyKeepsTheExistingDig", KraterTest::Kind)
bool FKraterLobbySaveTest::RunTest(const FString& Parameters)
{
	const KraterTest::FTrial Trial;
	{
		FPit Pit;
		TestFalse(TEXT("no initial save"), AKraterKeeper::In(Pit.Crew())->HasSavedDig());
		Pit.Crew().Money = 753;
	}
	FPit Pit;
	auto* Keeper = AKraterKeeper::In(Pit.Crew());
	TestTrue(TEXT("save is available"), Keeper->HasSavedDig());
	auto& Host = Pit.Join();
	Host.SetLobby(true);
	Host.SetLobby(false);
	TestTrue(TEXT("leaving preserves the dig"), Pit.Crew().Money == 753);
	Host.SetLobby(true);
	const auto Menu = SNew(SKraterMenu, &Host, EKraterShop::Front);
	Menu->Open();
	const auto Key = [&Menu](FKey Button)
	{
		const FKeyEvent Event(Button, FModifierKeysState(), 0, false, 0, 0);
		Menu->OnKeyDown(FGeometry(),Event);
		Menu->OnKeyUp(FGeometry(),Event);
	};
	Key(EKeys::Enter); // ready
	Key(EKeys::Enter); // choose a dig
	Key(EKeys::Right);
	Key(EKeys::Enter); // request a new dig
	TestTrue(TEXT("no change before confirmation"), Pit.Crew().bInLobby && !Keeper->GetAside());
	Key(EKeys::Escape);
	TestTrue(TEXT("cancel preserves readiness"), Host.CanLaunch() && !Keeper->GetAside());
	Key(EKeys::Right);
	Key(EKeys::Enter);
	Key(EKeys::Enter); // continue
	TestFalse(TEXT("continue leaves lobby"), Pit.Crew().bInLobby);
	TestTrue(TEXT("same balance without archiving"), Pit.Crew().Money == 753 && !Keeper->GetAside());
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMenuStageTest, "Krater.Menu.TheirRobotStandsInTheirCampUntilTheyStart", KraterTest::Kind)
bool FKraterMenuStageTest::RunTest(const FString& Parameters)
{
	// Arrange: a dig that has gone up to the edge, with its player somewhere in it
	FPit Pit;
	AKraterDigger& Digger = Pit.Join();
	APlayerController* Player = Digger.GetController<APlayerController>();
	Pit.Crew().Upgrades.Level[EKraterUpgrade::Tool] = 5;
	const FVector Was(300, 400, -900);
	Digger.SetActorLocation(Was);
	const auto Bodies = [&Pit] { int32 Count = 0; for (TActorIterator<AKraterDigger> It(Pit.GetTestWorld()); It; ++It) { Count++; } return Count; };

	// Act
	Digger.StepUp(EKraterShop::Front);
	Pit.Run(1);

	// Assert
	const AKraterStage* Stage = Cast<AKraterStage>(Player->GetViewTarget());
	TestTrue(TEXT("the start menu is there"), Digger.GetShop() == EKraterShop::Front);
	if (!TestNotNull(TEXT("the view is the camp's"), Stage) || !TestNotNull(TEXT("with a robot in it"), Stage->GetRobot()))
	{
		return false;
	}
	const FVector Feet = Stage->GetRobot()->GetActorLocation() - FVector(0, 0, 88);
	TestTrue(TEXT("on ground that nobody can dig"), Feet.Y < -100 * FKraterField::Edge);
	TestTrue(TEXT("with its feet on it"), FMath::Abs(Feet.Z) < 40);
	TestTrue(TEXT("and before the camera"), FVector::DotProduct((Feet - Stage->GetActorLocation()).GetSafeNormal(), Stage->GetActorForwardVector()) > 0.85);
	TestEqual(TEXT("the player is where they were"), Digger.GetActorLocation(), Was);
	TArray<USceneComponent*> Parts;
	Digger.GetTool().GetChildrenComponents(true, Parts);
	TestFalse(TEXT("without a tool that hangs in the air"), Parts.IsEmpty() || Parts.ContainsByPredicate([](const USceneComponent* Part) { return Part->IsA<UPrimitiveComponent>() && !Part->bHiddenInGame; }));

	Digger.SetLobby(true);
	Digger.StepUp(EKraterShop::Friends);
	Pit.Run(0.3);
	Digger.LeaveShop();
	TestTrue(TEXT("closing friends returns to the lobby"), Digger.GetShop() == EKraterShop::Front && Pit.Crew().bInLobby);
	TestTrue(TEXT("the same camp stays on screen"), Player->GetViewTarget() == Stage);
	Digger.SetLobby(false);
	Digger.LeaveShop();
	Pit.Run(0.3);
	TestTrue(TEXT("then the view is their own"), Player->GetViewTarget() == &Digger);
	TestEqual(TEXT("and nobody else is there"), Bodies(), 1);
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMenuRestTest, "Krater.Menu.NothingRunsDownBehindTheStartMenu", KraterTest::Kind)
bool FKraterMenuRestTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	AKraterDigger& Digger = Pit.Join();
	Digger.SetActorLocation(FVector(0, 0, -2000));
	Digger.StepUp(EKraterShop::Front);
	Pit.Run(5);
	TestEqual(TEXT("the battery of the head lamp"), Digger.GetBattery().Full, 1.f);
	TestEqual(TEXT("and the tank"), Digger.GetFuel().Full, 1.f);
	Digger.LeaveShop();
	Pit.Run(5);
	TestTrue(TEXT("in the game they do"), Digger.GetBattery().Full < 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMenuPauseTest, "Krater.Menu.EscapeStopsTheGameOfWhoeverPlaysAlone", KraterTest::Kind)
bool FKraterMenuPauseTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	AKraterDigger& Digger = Pit.Join();
	Digger.StepUp(EKraterShop::Menu);
	TestTrue(TEXT("the menu is there"), Digger.GetShop() == EKraterShop::Menu);
	TestTrue(TEXT("and the game stands still"), Pit.GetTestWorld()->IsPaused());
	Digger.LeaveShop();
	TestFalse(TEXT("and goes on after it"), Pit.GetTestWorld()->IsPaused());

	Digger.StepUp(EKraterShop::Friends);
	TestFalse(TEXT("the other screens stop nothing"), Pit.GetTestWorld()->IsPaused());
	Digger.LeaveShop();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMenuDeepestTest, "Krater.Menu.TheCoreIsAsLongAsTheDigIsDeep", KraterTest::Kind)
bool FKraterMenuDeepestTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	AKraterDigger& Digger = Pit.Join();
	Pit.Run(0.2);
	TestTrue(TEXT("nobody has been down yet"), Pit.Crew().Deepest < 1);
	Digger.SetActorLocation(FVector(0, 0, -3000));
	Pit.Run(0.2);
	const float Down = Digger.GetDepth();
	TestTrue(TEXT("deep"), Down > 30);
	Digger.SetActorLocation(FVector(0, 0, -500));
	Pit.Run(0.2);
	TestEqual(TEXT("it stays that long on the way up"), Pit.Crew().Deepest, Down);

	// What a save from before this was counted is asked for
	TestTrue(TEXT("untouched ground"), Pit.Ground().GetField().GetDeepest() < 1);
	for (double Z = 0; Z > -9.5; Z -= 1)
	{
		Pit.Ground().Dig({ FVector(5, -6, Z), 1.4f, EKraterLayer::VoidGlass });
	}
	TestTrue(TEXT("a shaft is found"), FMath::IsNearlyEqual(Pit.Ground().GetField().GetDeepest(), 10.4, 1.0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMenuPackTest, "Krater.Menu.ThePackShowsWhatIsInTheBag", KraterTest::Kind)
bool FKraterMenuPackTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("nothing in an empty one"), SKraterGauges::Stack(FKraterLoad(), 100).Num(), 0);

	FKraterLoad Bag;
	Bag.Kg = 60;
	Bag.Ground[EKraterLayer::Dust] = 40;
	Bag.Ground[EKraterLayer::BlueRock] = 10; // and 10 kg of crystals
	const TArray<TPair<int32, float>> Parts = SKraterGauges::Stack(Bag, 100);
	if (!TestEqual(TEXT("two layers"), Parts.Num(), 2))
	{
		return false;
	}
	TestTrue(TEXT("what was dug first is at the bottom"), Parts[0].Key == EKraterLayer::Dust && Parts[1].Key == EKraterLayer::BlueRock);
	TestTrue(TEXT("each as much as there is of it"), FMath::IsNearlyEqual(Parts[0].Value, 0.48f, 1e-4f) && FMath::IsNearlyEqual(Parts[1].Value, 0.12f, 1e-4f));

	Bag.Kg = 500;
	float Whole = 0;
	for (const TPair<int32, float>& Part : SKraterGauges::Stack(Bag, 100))
	{
		Whole += Part.Value;
	}
	TestTrue(TEXT("never more than full"), FMath::IsNearlyEqual(Whole, 1.f, 1e-4f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMenuWatchTest, "Krater.Menu.TheRobotLooksWhereTheMouseIs", KraterTest::Kind)
bool FKraterMenuWatchTest::RunTest(const FString& Parameters)
{
	const FVector2D Itself = SKraterMenu::HeadFor(FVector2f(1535, 330)), Start = SKraterMenu::HeadFor(FVector2f(616, 583)), Quit = SKraterMenu::HeadFor(FVector2f(1190, 900));
	TestTrue(TEXT("to the left for what is on its left"), Start.X < Quit.X && Quit.X < Itself.X);
	TestTrue(TEXT("and down for what is below"), Itself.Y < Start.Y && Start.Y < Quit.Y);
	for (const FVector2f& Far : { FVector2f(-9000, -9000), FVector2f(9000, 9000) })
	{
		const FVector2D Head = SKraterMenu::HeadFor(Far);
		TestTrue(TEXT("never further than its neck goes"), Head.X >= -42 && Head.X <= 14 && Head.Y >= -10 && Head.Y <= 26);
	}
	for (const TCHAR* Name : { TEXT("Scene"), TEXT("Front"), TEXT("Board"), TEXT("Name"), TEXT("PlateBig"), TEXT("PlateMiddle"), TEXT("PlateSmall"), TEXT("ChalkBig"), TEXT("ChalkMiddle"), TEXT("ChalkSmall") })
	{
		TestTrue(*FString::Printf(TEXT("%s has its file"), Name), FPaths::FileExists(FKraterLook::Drawing(Name)->GetResourceName().ToString()));
	}
	for (const TCHAR* Name : { TEXT("Head.bin"), TEXT("Head.png"), TEXT("Think.bin"), TEXT("Think.png"), TEXT("Work.bin"), TEXT("Work.png") })
	{
		TestTrue(*FString::Printf(TEXT("%s is there for the robots"), Name), FPaths::FileExists(FPaths::ProjectContentDir() / TEXT("Krater/Interface/Menu/Robots") / Name));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMenuHeldTest, "Krater.Menu.EverythingInTheHandHasAPicture", KraterTest::Kind)
bool FKraterMenuHeldTest::RunTest(const FString& Parameters)
{
	TSet<FName> Seen;
	const auto Check = [&](int32 Figure, int32 Tool)
	{
		const FName Name = SKraterGauges::GetHeld(Figure, Tool);
		TestTrue(*FString::Printf(TEXT("%s has a picture"), *Name.ToString()), !Name.IsNone() && FPaths::FileExists(FPaths::ProjectContentDir() / TEXT("Krater/Interface/Hud") / Name.ToString() + TEXT(".png")) && FKraterLook::Drawing(Name)->GetResourceName() != NAME_None);
		TestFalse(*FString::Printf(TEXT("%s is nothing else's"), *Name.ToString()), Seen.Contains(Name));
		Seen.Add(Name);
	};
	for (int32 Level = 1; Level <= KraterToolCount; Level++)
	{
		Check(SKraterFigure::OfTool(Level), Level);
	}
	for (const int32 Figure : { EKraterFigure::Lamp, EKraterFigure::Mirror, EKraterFigure::Hoist, EKraterFigure::Belt, EKraterFigure::Shaker, EKraterFigure::Bore, EKraterFigure::Mole, EKraterFigure::Gate, EKraterFigure::Nest, EKraterFigure::Catcher, EKraterFigure::Laser, EKraterFigure::Bridge })
	{
		Check(Figure, 1);
	}
	for (const TCHAR* Name : { TEXT("Back"), TEXT("Row"), TEXT("Plate"), TEXT("Chalk"), TEXT("Line"), TEXT("Post"), TEXT("Lock") })
	{
		TestTrue(*FString::Printf(TEXT("%s has its file for the shops"), Name), FPaths::FileExists(FKraterLook::Drawing(*(FString(TEXT("Shop")) + Name))->GetResourceName().ToString()));
	}
	for (const TCHAR* Name : { TEXT("Panel"), TEXT("RowLong"), TEXT("ChalkLong") })
	{
		TestTrue(*FString::Printf(TEXT("%s has its file for the friends' screen"), Name), FPaths::FileExists(FKraterLook::Drawing(Name)->GetResourceName().ToString()));
	}
	for (int32 Figure = 0; Figure < EKraterFigure::Crystal; Figure++) // a crystal is not for sale
	{
		for (int32 Level = 1; Level <= KraterToolCount; Level++)
		{
			const FName Name = SKraterShop::GetPicture(Figure, Level);
			TestTrue(*FString::Printf(TEXT("%s has a picture in the shops"), *Name.ToString()), FPaths::FileExists(FKraterLook::Drawing(Name)->GetResourceName().ToString()));
		}
	}
	TestEqual(TEXT("all tools, all gear and all machines"), Seen.Num(), KraterToolCount + int32(EKraterGear::Count) + int32(EKraterMachine::Count));
	return true;
}

#endif
