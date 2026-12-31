#include "KraterKeeper.h"
#include "KraterBore.h"
#include "KraterCatcher.h"
#include "KraterCheats.h"
#include "KraterDigger.h"
#include "KraterGameState.h"
#include "KraterGate.h"
#include "KraterGround.h"
#include "KraterGuest.h"
#include "KraterHoist.h"
#include "KraterLaser.h"
#include "KraterMole.h"
#include "KraterMoonGround.h"
#include "KraterNest.h"
#include "KraterScene.h"
#include "KraterShaker.h"
#include "KraterOpening.h"
#include "KraterStage.h"
#include "KraterText.h"
#include "KraterTuning.h"
#include "KraterWarmUp.h"
#include "Krater.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Engine/Player.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "TimerManager.h"

namespace
{
	/** Takes the moles out of a dig from when they were sold. The crew gets back all that it paid for them, and what they carried is sold. */
	double BuyBackMoles(AKraterGameState& Crew, const UKraterTuning& Tune)
	{
		constexpr int32 Machine = EKraterMachine::Mole, Kind = EKraterUpgrade::Mole;
		FKraterStock& Stock = Crew.Stock;
		// The prices themselves: what is not for sale has none in the shop
		const FKraterMachinePrice& Cost = Tune.MachinePrice[Machine];
		const FKraterPrice& Better = Tune.UpgradePrice[Kind];
		double Paid = Stock.bOpen[Machine] ? Cost.Open : 0;
		for (int32 N = 0; N < Stock.Owned[Machine]; N++)
		{
			Paid += FMath::RoundToDouble(Cost.First * FMath::Pow(double(Cost.Growth), N));
		}
		for (int32 Level = 1; Level < Crew.Upgrades.Level[Kind]; Level++)
		{
			Paid += FMath::RoundToDouble(Better.First * FMath::Pow(double(Better.Growth), Level - 1));
		}
		Crew.Money += Paid;
		Stock.bOpen[Machine] = Stock.Owned[Machine] = Stock.Held[Machine] = 0;
		Crew.Upgrades.Level[Kind] = 1;

		if (!Crew.Moles.IsEmpty())
		{
			FKraterLoad Left;
			for (AKraterMole* Mole : Crew.Moles)
			{
				Left.Add(Mole->TakeAll());
				Mole->Destroy();
			}
			Crew.Moles.Empty();
			TArray<double> Ways[2];
			for (const FKraterRimHopper& Other : Crew.GetHoppers())
			{
				Ways[FKraterBelts::SideOf(Other.Along)].Add(FKraterBelts::WayOf(Other.Along));
			}
			Stock.Held[EKraterMachine::Belt] += Crew.Belt.Lines[0].TakeUp(Ways[0], Left) + Crew.Belt.Lines[1].TakeUp(Ways[1], Left); // the lengths that led to them alone
			Crew.Sell(Left);
		}
		return Paid;
	}

	/** Where something is now that was here before the pit grew: what was outside it has gone outwards with its edge. In metres. */
	FVector MoveOut(const FVector& Place)
	{
		constexpr double Edge = 24, By = 4;
		const auto Out = [](double At) { return FMath::Abs(At) > Edge ? At + FMath::Sign(At) * By : At; };
		return FVector(Out(Place.X), Out(Place.Y), Place.Z);
	}

	/** The same for a machine. */
	FKraterStand MoveOut(FKraterStand Stand)
	{
		Stand.Foot = MoveOut(Stand.Foot);
		return Stand;
	}
}

bool AKraterKeeper::PlaysItself()
{
#if UE_BUILD_SHIPPING
	return false;
#else
	return FParse::Param(FCommandLine::Get(), TEXT("KraterDemo")) || FApp::IsUnattended() || GIsAutomationTesting;
#endif
}

AKraterKeeper* AKraterKeeper::In(const UObject& Context)
{
	return Cast<AKraterKeeper>(UGameplayStatics::GetActorOfClass(&Context, StaticClass()));
}

void AKraterKeeper::Remember(const AKraterPitController& Friend)
{
	const AKraterDigger* Digger = Friend.GetPawn<AKraterDigger>();
	if (Digger && !Friend.Who.IsEmpty())
	{
		ReturningPaint.Add(Friend.Who, Digger->GetDesign());
		Friends.Add(Friend.Who, { Digger->GetBag(), Digger->GetActorLocation(), Friend.GetControlRotation(), Digger->GetFuel(), Digger->GetBattery(), Digger->GetMazeRing() });
	}
}

FString AKraterKeeper::ChooseFile()
{
	FString Name = TEXT("Krater");
#if !UE_BUILD_SHIPPING
	if (!FParse::Value(FCommandLine::Get(), TEXT("KraterSave="), Name) && PlaysItself()) // that keeps nothing, unless it is given a file of its own
	{
		return FString();
	}
#endif
	return FPaths::ProjectSavedDir() / TEXT("SaveGames") / Name + TEXT(".sav");
}

void AKraterKeeper::Open(AKraterGround& NewGround)
{
	Ground = &NewGround;
	File = ChooseFile();
	if (File.IsEmpty())
	{
		return;
	}
	const double Start = FPlatformTime::Seconds();
	const EKraterOpening Opening = Save.Open(File, [this] { return Ground->Restore(Save.Ground) && (Save.Moon.IsEmpty() || AKraterMoonGround::Of(*this)->Restore(Save.Moon)); });
	UE_LOG(LogKrater, Display, TEXT("Save %s: opening %d, %.0f ms"), *File, int32(Opening), (FPlatformTime::Seconds() - Start) * 1000);
	bLoadedDig = Opening == EKraterOpening::Last || Opening == EKraterOpening::Before;
	switch (Opening)
	{
	case EKraterOpening::Before: News = TEXT("Son kayıt açılamadı: bir öncekinden sürüyor"); break;
	case EKraterOpening::Failed: News = TEXT("Kayıt açılamadı ve kenara alındı: bu yeni bir kazı"); break;
	case EKraterOpening::Stuck:
		News = TEXT("Kayıt dosyasına ulaşılamıyor: bu oyun kaydedilmeyecek");
		File.Reset();
		break;
	default: break;
	}
}

void AKraterKeeper::BeginPlay()
{
	Super::BeginPlay();
	Resume();
	if (const FString Left = GetGameInstance()->GetSubsystem<UKraterGuest>()->TakeNews(); !Left.IsEmpty()) // back from the game of somebody else
	{
		News = News.IsEmpty() ? Left : Left + TEXT(". ") + News;
	}
	const bool bWelcome = GetGameInstance()->GetSubsystem<UKraterWelcome>()->TakeTurn(PlaysItself());
	if (APlayerCameraManager* Eyes = bWelcome ? UGameplayStatics::GetPlayerCameraManager(this, 0) : nullptr) // the first pictures are far too bright
	{
		Eyes->SetManualCameraFade(1, FLinearColor::Black, false);
		Eyes->StartCameraFade(1, 0, 1, FLinearColor::Black);
	}
	if (const TSharedPtr<SWidget> Opening = FKraterOpening::GetScreen()) // the game has just been started: it comes when all is ready
	{
		GetWorld()->SpawnActor<AKraterWarmUp>()->Begin(Opening, [this, bWelcome] { Greet(bWelcome); });
	}
	else
	{
		GetWorldTimerManager().SetTimerForNextTick([this, bWelcome] { Greet(bWelcome); }); // the player begins after this
	}
	if (!File.IsEmpty())
	{
		GetWorldTimerManager().SetTimer(Timer, this, &AKraterKeeper::Keep, GetDefault<UKraterTuning>()->SaveSeconds, true);
		TearDown = FWorldDelegates::OnWorldBeginTearDown.AddUObject(this, &AKraterKeeper::OnTearDown);
	}
}

void AKraterKeeper::EndPlay(const EEndPlayReason::Type Reason)
{
	FWorldDelegates::OnWorldBeginTearDown.Remove(TearDown);
	Super::EndPlay(Reason);
}

AKraterDigger* AKraterKeeper::GetDigger() const
{
	return Cast<AKraterDigger>(UGameplayStatics::GetPlayerPawn(this, 0));
}

void AKraterKeeper::Tell(const FString& Line) const
{
	UE_LOG(LogKrater, Warning, TEXT("%s"), *Line);
	if (AKraterDigger* Digger = GetDigger())
	{
		Digger->Say(Line, true, 8);
	}
}

void AKraterKeeper::Greet(bool bWelcome)
{
	if (AKraterDigger* Digger = bWelcome ? GetDigger() : nullptr)
	{
		Digger->StepUp(EKraterShop::Front);
	}
	if (!News.IsEmpty())
	{
		Tell(News);
	}
}

void AKraterKeeper::Resume()
{
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	AKraterDigger* Digger = GetDigger();
	const auto AddNews = [this](const FString& More) { News = News.IsEmpty() ? More : News + TEXT(". ") + More; };
	const bool bNew = Save.Records.IsEmpty();
	FKraterLoad Left; // in the machines that cannot stay where they were
	Crew.Deepest = -1; // a new dig has none yet, and one that was kept before this was counted says nothing of it
	for (const FKraterRecord& Record : Save.Records)
	{
		UClass* Class = LoadClass<AActor>(nullptr, *Record.Class);
		AActor* Object = nullptr;
		if (Class && Class->IsChildOf<AKraterGameState>())
		{
			Object = &Crew;
		}
		else if (Class && Class->IsChildOf<AKraterKeeper>())
		{
			Object = this;
		}
		else if (Class && Class->IsChildOf<AKraterDigger>())
		{
			Object = Digger;
		}
		else if (Class)
		{
			Object = GetWorld()->SpawnActor(Class);
		}
		if (!Object)
		{
			UE_LOG(LogKrater, Warning, TEXT("Nobody takes what was kept of %s"), *Record.Class);
			continue;
		}
		Save.Give(Record, *Object);
		AKraterMachine* const Machine = Cast<AKraterMachine>(Object);
		if (!bWide && Machine && (Machine->IsA<AKraterHoist>() || Machine->IsA<AKraterMole>())) // its place on the ring is no more. The record of the crew and of this came before the machines
		{
			Left.Add(Machine->TakeAll());
			Crew.Stock.Held[Machine->GetKind()]++;
			Machine->Destroy();
		}
		else if (AKraterHoist* Hoist = Cast<AKraterHoist>(Object))
		{
			Hoist->Start(Hoist->GetSpot());
			Crew.Hoists.Add(Hoist);
		}
		else if (AKraterShaker* Shaker = Cast<AKraterShaker>(Object))
		{
			Shaker->Start(Shaker->GetStand());
			Crew.Shakers.Add(Shaker);
		}
		else if (AKraterBore* Bore = Cast<AKraterBore>(Object))
		{
			Bore->Start(Bore->GetStand());
			Crew.Bores.Add(Bore);
		}
		else if (AKraterMole* Mole = Cast<AKraterMole>(Object))
		{
			Mole->Resume();
			Crew.Moles.Add(Mole);
		}
		else if (AKraterGate* Gate = Cast<AKraterGate>(Object))
		{
			if (!bWide && Gate->GetCamp() != GetDefault<AKraterGate>()->GetCamp()) // a very old save says nothing of it, and gets the place of today
			{
				Gate->SetCamp(MoveOut(Gate->GetCamp()));
			}
			Gate->Start(Gate->GetStand());
			Crew.Gates.Add(Gate);
		}
		else if (AKraterNest* Nest = Cast<AKraterNest>(Object))
		{
			Nest->Start(bWide ? Nest->GetStand() : MoveOut(Nest->GetStand()));
			Crew.Nests.Add(Nest);
		}
		else if (AKraterCatcher* Catcher = Cast<AKraterCatcher>(Object))
		{
			Catcher->Start(bWide ? Catcher->GetStand() : MoveOut(Catcher->GetStand()));
			Crew.Catchers.Add(Catcher);
		}
		else if (AKraterLaser* Laser = Cast<AKraterLaser>(Object))
		{
			Laser->Start(Laser->GetStand());
			Crew.Lasers.Add(Laser);
		}
	}
	Save = FKraterSave();
	if (!bWide && !bNew)
	{
		KeepSmall();
		const int32 Belts = Crew.Belt.Lines[0].TakeUp({}, Left) + Crew.Belt.Lines[1].TakeUp({}, Left);
		Crew.Stock.Held[EKraterMachine::Belt] += Belts;
		Crew.Belt = FKraterBelts();
		Crew.Sell(Left);
		Crew.Core.Place = MoveOut(Crew.Core.Place);
		for (FKraterLamp& Lamp : Crew.Gear.Lamps) // the mirrors stay: light may run over them
		{
			Lamp.Place = MoveOut(Lamp.Place);
		}
		Place = Place ? MoveOut(*Place / 100) * 100 : Place;
		for (TPair<FString, FKraterFriend>& Friend : Friends)
		{
			Friend.Value.Place = MoveOut(Friend.Value.Place / 100) * 100;
		}
		AddNews(TEXT("Kazı alanı büyüdü: vinçlerin ve bantların stokta, 4 ile yeniden kur"));
	}
	bWide = true;
	if (Crew.Deepest < 0)
	{
		Crew.Deepest = Ground ? Ground->GetField().GetDeepest() : 0;
	}
	if (!Crew.Moon.bCounted) // a dig from before there was a moon: what is gone from the pit was sold, but for the little that is still on its way
	{
		if (Ground)
		{
			Crew.Moon.Add(Ground->GetField().GetGone(), *GetDefault<UKraterTuning>());
		}
		Crew.Moon.bCounted = true;
	}
	if (!Crew.Maze.bForAll) // a dig in which one walked the labyrinth for all of them: nobody has to go back
	{
		Crew.Maze.bSealBroken = Crew.Maze.Done >= FKraterMaze::Rings;
		if (Digger)
		{
			Digger->ReachRing(Crew.Maze.Done);
		}
		for (TPair<FString, FKraterFriend>& Friend : Friends)
		{
			Friend.Value.MazeRing = Crew.Maze.Done;
		}
		Crew.Maze.bForAll = true;
	}

	if (const UKraterTuning& Tune = *GetDefault<UKraterTuning>(); !Tune.bMole)
	{
		if (const double Paid = BuyBackMoles(Crew, Tune); Paid > 0)
		{
			AddNews(FString::Printf(TEXT("Köstebek şimdilik oyunda yok: %s para geri verildi"), *KraterText::Amount(Paid)));
		}
	}

	// The levels that can be bought may have become fewer
	for (int32 Kind = 0; Kind < EKraterUpgrade::Count; Kind++)
	{
		Crew.Upgrades.Level[Kind] = FMath::Clamp(Crew.Upgrades.Level[Kind], 1, FKraterUpgrades::Top(Kind, *GetDefault<UKraterTuning>()));
	}
	Crew.Swarm.Started = Crew.GetServerWorldTimeSeconds() - SwarmAge;
	if (Day)
	{
		Crew.DayStart = *Day - Crew.GetServerWorldTimeSeconds();
	}
	if (Place && Digger && AKraterScene::IsInside(*Place)) // or they begin in the camp
	{
		Digger->SetActorLocation(*Place, false, nullptr, ETeleportType::ResetPhysics);
		if (AController* Player = Digger->GetController())
		{
			Player->SetControlRotation(View);
		}
	}
}

void AKraterKeeper::KeepSmall() const
{
	IFileManager& Files = IFileManager::Get();
	const FString Before = FPaths::ChangeExtension(File, TEXT("before.sav")), From = Files.FileExists(*File) ? File : Before; // the one that was opened
	const FString To = FString::Printf(TEXT("%s.%s.small"), *File, *FDateTime::Now().ToString(TEXT("%Y.%m.%d-%H.%M.%S.%s")));
	if (Files.Copy(*To, *From) != COPY_OK)
	{
		UE_LOG(LogKrater, Warning, TEXT("No copy of %s from before the pit grew"), *From);
	}
}

TUniqueFunction<bool()> AKraterKeeper::Take(const FString& To)
{
	const AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	Day = Crew.DayStart + Crew.GetServerWorldTimeSeconds();
	SwarmAge = Crew.GetServerWorldTimeSeconds() - Crew.Swarm.Started;
	TArray<const UObject*> All = { &Crew, this };
	if (const AKraterDigger* Digger = GetDigger())
	{
		const FTransform Spot = Digger->GetSpotToKeep();
		Place = Spot.GetLocation();
		View = Spot.Rotator();
		All.Add(Digger);
	}
	for (TActorIterator<AKraterPitController> Friend(GetWorld()); Friend; ++Friend)
	{
		Remember(**Friend);
	}
	All.Append(Crew.Hoists);
	All.Append(Crew.Shakers);
	All.Append(Crew.Bores);
	All.Append(Crew.Moles);
	All.Append(Crew.Gates);
	All.Append(Crew.Nests);
	All.Append(Crew.Catchers);
	All.Append(Crew.Lasers);
	TArray<FKraterCopy> Copies;
	for (const UObject* Object : All)
	{
		Copies.Emplace(*Object);
	}
	return [To, Field = Ground->GetField(), Moon = AKraterMoonGround::Of(*this)->GetField(), Copies = MoveTemp(Copies)]
	{
		FKraterSave New;
		New.Ground = Field.Pack();
		New.Moon = Moon.IsMade() ? Moon.Pack() : TArray<uint8>();
		for (const FKraterCopy& Copy : Copies)
		{
			New.Records.Add(Copy.Write());
		}
		return New.Write(To);
	};
}

void AKraterKeeper::Keep()
{
	if (File.IsEmpty())
	{
		return;
	}
	if (Writing.IsValid())
	{
		if (!Writing.IsCompleted())
		{
			return; // a slow disk: at the next turn
		}
		if (!Writing.GetResult())
		{
			Tell(TEXT("Oyun kaydedilemedi: diskte yer kalmamış olabilir"));
		}
	}
	const double Start = FPlatformTime::Seconds();
	Writing = UE::Tasks::Launch(UE_SOURCE_LOCATION, Take(File));
	UE_LOG(LogKrater, Verbose, TEXT("Copied for the save in %.2f ms"), (FPlatformTime::Seconds() - Start) * 1000);
}

FString AKraterKeeper::GetClean() const
{
	return FPaths::ChangeExtension(File, TEXT("clean.sav"));
}

bool AKraterKeeper::PutAside()
{
	return File.IsEmpty() || GetAside() || Take(GetClean())();
}

TOptional<FDateTime> AKraterKeeper::GetAside() const
{
	const FString Clean = GetClean();
	return !File.IsEmpty() && IFileManager::Get().FileExists(*Clean) ? FPlatformFileManager::Get().GetPlatformFile().GetTimeStampLocal(*Clean) : TOptional<FDateTime>();
}

bool AKraterKeeper::Leave(bool bForNew)
{
	if (File.IsEmpty())
	{
		return bForNew;
	}
	const bool bAside = GetAside().IsSet();
	if (!bForNew && !bAside)
	{
		return false;
	}
	if (Writing.IsValid())
	{
		Writing.Wait();
	}
	IFileManager& Files = IFileManager::Get();
	const FString Clean = GetClean(), Away = bForNew && !bAside ? Clean : FString::Printf(TEXT("%s.%s.left"), *File, *FDateTime::Now().ToString(TEXT("%Y.%m.%d-%H.%M.%S.%s")));
	// The save before the last one goes too: it would be opened when there is no other
	if (!Take(File)() || !Files.Delete(*FPaths::ChangeExtension(File, TEXT("before.sav"))) || !Files.Move(*Away, *File))
	{
		return false;
	}
	if (!bForNew && !Files.Move(*File, *Clean))
	{
		Files.Move(*File, *Away); // this dig goes on
		return false;
	}
	File.Reset();
	return true;
}

bool AKraterKeeper::LaunchLobby(bool bNewDig)
{
	AKraterDigger* Host = GetDigger();
	if (bTravelling || !Host || !Host->CanLaunch()) { return false; }
	if (!bNewDig)
	{
		Host->SetLobby(false);
		if (Host->GetShop() == EKraterShop::Front) { Host->LeaveShop(); }
		return true;
	}

	// Restart schedules travel. Keep the lobby up until the new world takes over.
	auto& Paint = GetGameInstance()->GetSubsystem<UKraterWelcome>()->TravelPaint;
	Paint.Reset();
	for (TActorIterator<AKraterPitController> It(GetWorld()); It; ++It)
	{
		if (const auto* Pawn = It->GetPawn<AKraterDigger>(); Pawn && It->Player)
		{
			Paint.Add(It->Player.Get(), Pawn->LobbyPaint);
		}
	}
	bTravelling = Restart(true);
	if (!bTravelling) { Paint.Reset(); }
	return bTravelling;
}

bool AKraterKeeper::Restart(bool bForNew)
{
	if (GetWorld()->IsInSeamlessTravel()) // this dig is already left, and only waits for the next one
	{
		return false;
	}
	if (!Leave(bForNew))
	{
		if (AKraterDigger* Digger = GetDigger())
		{
			Digger->Say(TEXT("Bu kazı kaydedilemedi: kaybolmasın diye sürüyor"), true, 8);
		}
		return false;
	}
	if (GetWorld()->IsNetMode(NM_Standalone))
	{
		GetWorld()->GetFirstPlayerController()->RestartLevel();
		return true;
	}
	return GetWorld()->ServerTravel(TEXT("?Restart"));
}

void AKraterKeeper::OnTearDown(UWorld* World)
{
	if (World != GetWorld() || File.IsEmpty())
	{
		return;
	}
	if (Writing.IsValid())
	{
		Writing.Wait();
	}
	const bool bKept = Take(File)();
	UE_LOG(LogKrater, Display, TEXT("Save %s: %s"), *File, bKept ? TEXT("written") : TEXT("could not be written"));
}
