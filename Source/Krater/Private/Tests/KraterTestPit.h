#pragma once

#include "KraterTestGround.h"
#include "KraterBore.h"
#include "KraterBridge.h"
#include "KraterDigger.h"
#include "KraterGameState.h"
#include "KraterGate.h"
#include "KraterGround.h"
#include "KraterHoist.h"
#include "KraterMole.h"
#include "KraterCatcher.h"
#include "KraterLaser.h"
#include "KraterNest.h"
#include "KraterSave.h"
#include "KraterShaker.h"
#include "KraterSite.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Tests/AutomationCommon.h"

namespace KraterTest
{
	/** While this lives, the games that are made keep their dig, in files of their own that it clears away. */
	struct FTrial
	{
		const FString Line = FCommandLine::Get(), Folder = FPaths::ProjectSavedDir() / TEXT("SaveGames");

		FTrial()
		{
			Forget();
			FCommandLine::Append(TEXT(" -KraterSave=KraterTest"));
		}
		~FTrial()
		{
			Forget();
			FCommandLine::Set(*Line);
		}
		/** The path of one of the files: KraterTest and this. */
		FString Name(const TCHAR* End) const { return Folder / TEXT("KraterTest") + End; }
		/** The files that fit, by their names alone. */
		TArray<FString> Find(const TCHAR* End) const
		{
			TArray<FString> Names;
			IFileManager::Get().FindFiles(Names, *Name(End), true, false);
			return Names;
		}
		void Forget() const
		{
			for (const FString& Old : Find(TEXT(".*")))
			{
				IFileManager::Get().Delete(*(Folder / Old));
			}
		}
	};

	inline AKraterGameState& CrewOf(const UWorld& World) { return *World.GetGameStateChecked<AKraterGameState>(); }
	inline AKraterGround& GroundOf(const UWorld& World) { return *CastChecked<AKraterGround>(UGameplayStatics::GetActorOfClass(&World, AKraterGround::StaticClass())); }

	template <typename T, typename P>
	T* Build(TArray<TObjectPtr<T>>& Among, UWorld& World, const P& Place)
	{
		Among.Add(World.SpawnActor<T>());
		Among.Last()->Start(Place);
		return Among.Last();
	}

	/** Puts up a bridge crane across the pit where the others leave room for it, five metres from its middle. */
	inline AKraterBridge* BuildBridge(UWorld& World)
	{
		AKraterBridge* Bridge = World.SpawnActor<AKraterBridge>();
		Bridge->Start(FKraterBridgeWork::Plan(FVector2D(27, -5), *GetDefault<UKraterTuning>(), [](const FVector2D&) { return false; }));
		CrewOf(World).Hoists.Add(Bridge);
		return Bridge;
	}

	/** The crew's first bridge crane, or null. */
	inline AKraterBridge* BridgeOf(const AKraterGameState& Crew)
	{
		const TObjectPtr<AKraterHoist>* Found = Crew.Hoists.FindByPredicate([](const AKraterHoist* Hoist) { return Hoist->IsA<AKraterBridge>(); });
		return Found ? Cast<AKraterBridge>(Found->Get()) : nullptr;
	}

	/** Puts up one of an EKraterMachine and sets it to work, each where the others leave room for it. False when this does not know the machine. */
	inline bool BuildOne(UWorld& World, int32 Machine)
	{
		AKraterGameState& Crew = CrewOf(World);
		const FKraterField& Field = GroundOf(World).GetField();
		const FKraterHoistSpot Spot = FKraterHoistSpot::Plan(FVector2D(12, -27), 0, *GetDefault<UKraterTuning>());
		switch (Machine)
		{
		case EKraterMachine::Hoist: Build(Crew.Hoists, World, Spot); return true;
		case EKraterMachine::Belt: Crew.Belt.Lines[FKraterBelts::SideOf(Spot.Along)].Lay(FKraterBelts::WayOf(Spot.Along)); return true;
		case EKraterMachine::Shaker: Build(Crew.Shakers, World, FKraterStand::On(Field, FVector(-8, 0, 1), {})); return true;
		case EKraterMachine::Bore: Build(Crew.Bores, World, FKraterStand::On(Field, FVector(Spot.Bucket, 1), {})); return true;
		case EKraterMachine::Mole:
		{
			AKraterMole* Mole = Build(Crew.Moles, World, FKraterMoleSpot::Plan(FVector2D(27, 5)));
			Mole->Send(Mole->Plan(FVector(12, 5, -7)));
			return true;
		}
		case EKraterMachine::Gate: Build(Crew.Gates, World, FKraterStand::On(Field, FVector(0, 14, 1), FKraterGateWork::Bulk())); return true;
		case EKraterMachine::Nest: Build(Crew.Nests, World, FKraterSite().PlaceNest(FVector(-34, 8, 0), FVector(-34, 0, 0)).Stand); return true;
		case EKraterMachine::Catcher: Build(Crew.Catchers, World, FKraterSite().PlaceCatcher(FVector(-34, -7, 0), FVector(-34, 0, 0)).Stand); return true;
		case EKraterMachine::Laser: Build(Crew.Lasers, World, FKraterStand::On(Field, FVector(-12, -12, 1), FKraterLaserWork::Bulk())); return true;
		case EKraterMachine::Bridge: BuildBridge(World); return true;
		default: return false;
		}
	}

	/** Digs a shaft that is wide enough for a drill and open to the sky, in metres. */
	inline void Sink(AKraterGround& Ground, double X, double Y, double Deep)
	{
		for (double Z = 0; Z > 3 - Deep; Z -= 1.5)
		{
			Ground.Dig({ FVector(X, Y, Z), 4, EKraterLayer::VoidGlass });
		}
	}

	/** The game itself, without a player until one joins. */
	struct FPit : FTestWorldWrapper
	{
		FPit()
		{
			CreateTestWorld(EWorldType::Game);
			BeginPlayInTestWorld();
		}
		AKraterGameState& Crew() const { return CrewOf(*GetTestWorld()); }
		AKraterGround& Ground() const { return GroundOf(*GetTestWorld()); }
		/** Lets a player in, who hangs in the air: the ground they stand on is made solid in real time, and a test runs faster than that. */
		AKraterDigger& Join() const
		{
			AGameModeBase* Mode = GetTestWorld()->GetAuthGameMode();
			APlayerController* Player = Mode->SpawnPlayerController(ROLE_SimulatedProxy, FString());
			Mode->RestartPlayer(Player);
			AKraterDigger* Digger = CastChecked<AKraterDigger>(Player->GetPawn());
			Digger->GetCharacterMovement()->DisableMovement();
			return *Digger;
		}
		template <typename T, typename P>
		T* Build(TArray<TObjectPtr<T>>& Among, const P& Place)
		{
			return KraterTest::Build(Among, *GetTestWorld(), Place);
		}
		bool BuildOne(int32 Machine) { return KraterTest::BuildOne(*GetTestWorld(), Machine); }
		void Run(double Seconds)
		{
			for (double Time = 0; Time < Seconds - 0.05; Time += 0.1)
			{
				TickTestWorld(0.1f);
			}
		}
		/** What has to come back: the crew, and every machine. */
		TArray<FKraterRecord> ReadAll() const
		{
			TArray<const UObject*> All = { &Crew() };
			All.Append(Crew().Hoists);
			All.Append(Crew().Shakers);
			All.Append(Crew().Bores);
			All.Append(Crew().Moles);
			All.Append(Crew().Gates);
			All.Append(Crew().Nests);
			All.Append(Crew().Catchers);
			All.Append(Crew().Lasers);
			TArray<FKraterRecord> Records;
			for (const UObject* Object : All)
			{
				Records.Add(FKraterCopy(*Object).Write());
			}
			return Records;
		}
	};
}
