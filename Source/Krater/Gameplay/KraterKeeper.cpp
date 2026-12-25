#include "KraterKeeper.h"
#include "KraterBore.h"
#include "KraterDigger.h"
#include "KraterGameState.h"
#include "KraterGround.h"
#include "KraterHoist.h"
#include "KraterMole.h"
#include "KraterShaker.h"
#include "KraterTuning.h"
#include "Krater.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "TimerManager.h"

FString AKraterKeeper::ChooseFile()
{
	FString Name = TEXT("Krater");
#if !UE_BUILD_SHIPPING
	// A game that plays itself keeps nothing, unless it is given a file of its own
	if (!FParse::Value(FCommandLine::Get(), TEXT("KraterSave="), Name) && (FParse::Param(FCommandLine::Get(), TEXT("KraterDemo")) || FApp::IsUnattended() || GIsAutomationTesting))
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
	const EKraterOpening Opening = Save.Open(File, [this] { return Ground->Restore(Save.Ground); });
	UE_LOG(LogKrater, Display, TEXT("Save %s: opening %d, %.0f ms"), *File, int32(Opening), (FPlatformTime::Seconds() - Start) * 1000);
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
	if (!News.IsEmpty())
	{
		GetWorldTimerManager().SetTimerForNextTick([this] { Tell(News); }); // the player begins after this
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

void AKraterKeeper::Resume()
{
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	AKraterDigger* Digger = GetDigger();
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
		if (AKraterHoist* Hoist = Cast<AKraterHoist>(Object))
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
	}
	Save = FKraterSave();

	// The levels that can be bought may have become fewer
	for (int32 Kind = 0; Kind < EKraterUpgrade::Count; Kind++)
	{
		Crew.Upgrades.Level[Kind] = FMath::Clamp(Crew.Upgrades.Level[Kind], 1, FKraterUpgrades::Top(Kind, *GetDefault<UKraterTuning>()));
	}
	if (Day)
	{
		Crew.DayStart = *Day - Crew.GetServerWorldTimeSeconds();
	}
	if (Place && Digger)
	{
		Digger->SetActorLocation(*Place, false, nullptr, ETeleportType::ResetPhysics);
		if (AController* Player = Digger->GetController())
		{
			Player->SetControlRotation(View);
		}
	}
}

TUniqueFunction<bool()> AKraterKeeper::Take()
{
	const AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	Day = Crew.DayStart + Crew.GetServerWorldTimeSeconds();
	TArray<const UObject*> All = { &Crew, this };
	if (const AKraterDigger* Digger = GetDigger())
	{
		Place = Digger->GetActorLocation();
		View = Digger->GetControlRotation();
		All.Add(Digger);
	}
	All.Append(Crew.Hoists);
	All.Append(Crew.Shakers);
	All.Append(Crew.Bores);
	All.Append(Crew.Moles);
	TArray<FKraterCopy> Copies;
	for (const UObject* Object : All)
	{
		Copies.Emplace(*Object);
	}
	return [File = File, Field = Ground->GetField(), Copies = MoveTemp(Copies)]
	{
		FKraterSave New;
		New.Ground = Field.Pack();
		for (const FKraterCopy& Copy : Copies)
		{
			New.Records.Add(Copy.Write());
		}
		return New.Write(File);
	};
}

void AKraterKeeper::Keep()
{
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
	Writing = UE::Tasks::Launch(UE_SOURCE_LOCATION, Take());
	UE_LOG(LogKrater, Verbose, TEXT("Copied for the save in %.2f ms"), (FPlatformTime::Seconds() - Start) * 1000);
}

void AKraterKeeper::OnTearDown(UWorld* World)
{
	if (World != GetWorld())
	{
		return;
	}
	if (Writing.IsValid())
	{
		Writing.Wait();
	}
	const bool bKept = Take()();
	UE_LOG(LogKrater, Display, TEXT("Save %s: %s"), *File, bKept ? TEXT("written") : TEXT("could not be written"));
}
