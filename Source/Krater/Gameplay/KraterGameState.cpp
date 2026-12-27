#include "KraterGameState.h"
#include "KraterBore.h"
#include "KraterCatcher.h"
#include "KraterGate.h"
#include "KraterHoist.h"
#include "KraterLaser.h"
#include "KraterMole.h"
#include "KraterNest.h"
#include "KraterPitGameMode.h"
#include "KraterShaker.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"

void AKraterGameState::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	if (!HasAuthority())
	{
		return; // the host's game tells only what differs from an empty one
	}
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	Money = Tune.StartMoney;
	Gate.Stored = Tune.GateStore;
	DayStart = FKraterDay::Until(Tune.StartHour, Tune);
	Upgrades.Level[EKraterUpgrade::Tool] = FMath::Clamp(Tune.ToolLevel, 1, FKraterUpgrades::Top(EKraterUpgrade::Tool, Tune));
}

void AKraterGameState::OnRep_ReplicatedHasBegunPlay()
{
	AKraterPitGameMode::BuildCamp(*GetWorld());
	Super::OnRep_ReplicatedHasBegunPlay();
}

void AKraterGameState::SeamlessTravelTransitionCheckpoint(bool bToTransitionMap)
{
	Super::SeamlessTravelTransitionCheckpoint(bToTransitionMap);
	if (HasAuthority())
	{
		return;
	}
	// The engine takes along all that belongs to the host's game, but not the ground it stands on. What belongs to this one ends here
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->IsA<AKraterMachine>() || It->IsA<APawn>())
		{
			It->SetRole(ROLE_Authority);
		}
	}
}

void AKraterGameState::Sell(const FKraterLoad& Load)
{
	Money += Load.Value * Give(EKraterUpgrade::Furnace);
	Moon.Add(Load, *GetDefault<UKraterTuning>());
}

TArray<FKraterRimHopper> AKraterGameState::GetHoppers() const
{
	TArray<FKraterRimHopper> All;
	for (AKraterHoist* Hoist : Hoists)
	{
		All.Add({ Hoist->GetSpot().Along, Hoist->GetSpot().Hopper, &Hoist->GetHopper() });
	}
	for (AKraterMole* Mole : Moles)
	{
		All.Add({ Mole->GetSpot().Along, Mole->GetSpot().Hopper, &Mole->GetHopper() });
	}
	return All;
}

int32 AKraterGameState::GetHoppersWithoutBelt() const
{
	int32 Count = 0;
	for (const FKraterRimHopper& Hopper : GetHoppers())
	{
		Count += Belt.Serves(Hopper.Along) ? 0 : 1;
	}
	return Count;
}

void AKraterGameState::Enlist(AKraterMachine& Machine, bool bStands)
{
	const auto Put = [&Machine, bStands]<typename T>(TArray<TObjectPtr<T>>& Among)
	{
		if (T* Found = Cast<T>(&Machine))
		{
			Among.Remove(Found);
			if (bStands)
			{
				Among.Add(Found);
			}
		}
	};
	Put(Hoists);
	Put(Shakers);
	Put(Bores);
	Put(Moles);
	Put(Gates);
	Put(Nests);
	Put(Catchers);
	Put(Lasers);
}

TArray<FVector> AKraterGameState::GetFeet() const
{
	TArray<FVector> Feet;
	for (const AKraterShaker* Shaker : Shakers)
	{
		Feet.Add(Shaker->GetStand().Foot);
	}
	for (const AKraterBore* Bore : Bores)
	{
		Feet.Add(Bore->GetStand().Foot);
	}
	for (const AKraterGate* Each : Gates)
	{
		Feet.Add(Each->GetStand().Foot);
	}
	for (const AKraterLaser* Laser : Lasers)
	{
		Feet.Add(Laser->GetStand().Foot);
	}
	return Feet;
}
