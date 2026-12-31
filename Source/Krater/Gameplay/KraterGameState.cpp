#include "KraterGameState.h"
#include "KraterGallery.h"
#include "KraterBore.h"
#include "KraterBridge.h"
#include "KraterCatcher.h"
#include "KraterGate.h"
#include "KraterHoist.h"
#include "KraterLaser.h"
#include "KraterMole.h"
#include "KraterNest.h"
#include "KraterPitGameMode.h"
#include "KraterShaker.h"
#include "KraterSite.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"

void AKraterGameState::SetLobbyHost(APlayerState* Host)
{
	if (!HasAuthority()) { return; }
	bInLobby = Host != nullptr;
	LobbySeats.Reset();
	if (Host)
	{
		LobbySeats.SetNum(4);
		LobbySeats[0] = Host;
		for (APlayerState* Member : PlayerArray) { SeatGuest(Member); }
	}
	ForceNetUpdate();
}

void AKraterGameState::SeatGuest(APlayerState* Member)
{
	if (!Member || LobbySeats.Contains(Member)) { return; }
	for (int32 I = 1; I < LobbySeats.Num(); ++I)
	{
		if (!LobbySeats[I])
		{
			LobbySeats[I] = Member;
			ForceNetUpdate();
			return;
		}
	}
}

void AKraterGameState::AddPlayerState(APlayerState* Member)
{
	Super::AddPlayerState(Member);
	if (HasAuthority() && bInLobby && PlayerArray.Contains(Member)) { SeatGuest(Member); }
}

void AKraterGameState::RemovePlayerState(APlayerState* Member)
{
	if (HasAuthority() && bInLobby)
	{
		const int32 Index = LobbySeats.IndexOfByKey(Member);
		if (Index == 0) { SetLobbyHost(nullptr); }
		else if (Index > 0)
		{
			LobbySeats[Index] = nullptr;
			ForceNetUpdate();
		}
	}
	Super::RemovePlayerState(Member);
}

void AKraterGameState::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	if (!HasAuthority())
	{
		return; // the host's game tells only what differs from an empty one
	}
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	Money = Tune.StartMoney;
	Relics.Scatter(FMath::Rand());
	Gate.Stored = Tune.GateStore;
	DayStart = FKraterDay::Until(Tune.StartHour, Tune);
	Upgrades.Level[EKraterUpgrade::Tool] = FMath::Clamp(Tune.ToolLevel, 1, FKraterUpgrades::Top(EKraterUpgrade::Tool, Tune));
}

void AKraterGameState::OnRep_ReplicatedHasBegunPlay()
{
	AKraterPitGameMode::BuildCamp(*GetWorld());
	Super::OnRep_ReplicatedHasBegunPlay();
}

void AKraterGameState::OnRep_ReplicatedWorldTimeSecondsDouble()
{
	/** So many seconds beside the host's clock a game does not get by the network alone: it stood still. */
	constexpr double StoodStill = 1;
	if (FMath::Abs(ReplicatedWorldTimeSecondsDouble - GetWorld()->GetTimeSeconds() - ServerWorldTimeSecondsDelta) > StoodStill)
	{
		SumServerWorldTimeSecondsDelta = ServerWorldTimeSecondsDelta = 0; // or the engine's mean of the last 25 seconds would show everything late for as long
		NumServerWorldTimeSecondsDeltas = 0;
	}
	Super::OnRep_ReplicatedWorldTimeSecondsDouble();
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
	Money += Load.Value * GetSale();
	if (Star.State != FKraterStarWork::Empty) // what is left of the moon grows no more
	{
		Moon.Add(Load, *GetDefault<UKraterTuning>());
	}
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

TArray<double> AKraterGameState::GetRimPlaces() const
{
	TArray<double> Places;
	for (const FKraterRimHopper& Hopper : GetHoppers())
	{
		Places.Add(Hopper.Along);
	}
	for (const AKraterHoist* Hoist : Hoists)
	{
		if (Hoist->IsA<AKraterBridge>())
		{
			Places.Add(FKraterBridgeWork::GetFarAlong(Hoist->GetSpot()));
		}
	}
	return Places;
}

FKraterSite AKraterGameState::GetSite(const AKraterHoist* Without) const
{
	FKraterSite Site;
	for (const AKraterShaker* Shaker : Shakers)
	{
		Site.Shakers.Add(Shaker->GetStand().Foot);
		if (Shaker->IsCalled()) // nobody builds where it will stand
		{
			Site.Shakers.Add(Shaker->GetGoal().Foot);
		}
	}
	for (const AKraterBore* Bore : Bores)
	{
		Site.Bores.Add(Bore->GetStand().Foot);
		if (Bore->IsCalled())
		{
			Site.Bores.Add(Bore->GetGoal().Foot);
		}
	}
	for (const AKraterHoist* Hoist : Hoists)
	{
		if (Hoist == Without)
		{
			continue;
		}
		Site.Buckets.Add(Hoist->GetSpot().Bucket);
		(Hoist->IsA<AKraterBridge>() ? Site.Bridges : Site.Booms).Add({ Hoist->GetSpot().Stand, Hoist->GetBoomEnd() });
	}
	for (const AKraterGate* Each : Gates)
	{
		Site.Gates.Add(Each->GetStand().Foot);
		Site.Yard.Emplace(Each->GetCamp().X, Each->GetCamp().Y, 0);
	}
	for (const AKraterNest* Nest : Nests)
	{
		Site.Nests.Add(Nest->GetStand().Foot);
	}
	for (const AKraterCatcher* Catcher : Catchers)
	{
		Site.Catchers.Add(Catcher->GetStand().Foot);
	}
	for (const AKraterLaser* Laser : Lasers)
	{
		Site.Lasers.Add(Laser->GetStand().Foot);
		if (Laser->IsCalled())
		{
			Site.Lasers.Add(Laser->GetGoal().Foot);
		}
	}
	if (Giant.State == FKraterGiantWork::Comes)
	{
		Site.Crystal = Giant.GetLanding(*GetDefault<UKraterTuning>());
	}
	return Site;
}

AKraterGate* AKraterGameState::GetHalfGate() const
{
	const TObjectPtr<AKraterGate>* Found = Gates.FindByPredicate([](const AKraterGate* Each) { return Each->IsHalf(); });
	return Found ? Found->Get() : nullptr;
}

TArray<AKraterRig*> AKraterGameState::GetMovable() const
{
	TArray<AKraterRig*> Rigs;
	const auto Add = [&Rigs](const auto& All)
	{
		for (AKraterRig* Rig : All)
		{
			Rigs.Add(Rig);
		}
	};
	Add(Bores);
	Add(Shakers);
	Add(Lasers);
	return Rigs;
}

TArray<FVector> AKraterGameState::GetFloorFeet() const
{
	TArray<FVector> Feet;
	const auto Add = [&Feet](const FVector& Foot, double Metres) { Feet.Emplace(Foot.X, Foot.Y, Metres); };
	Add(AKraterGallery::Place / 100, 3.2); // gallery
	for (const AKraterNest* Nest : Nests)
	{
		Add(Nest->GetStand().Foot, FKraterSite::NestRound);
	}
	for (const AKraterCatcher* Catcher : Catchers)
	{
		Add(Catcher->GetStand().Foot, FKraterSite::CatcherRound);
	}
	for (const AKraterGate* Each : Gates)
	{
		Add(FVector(Each->GetCamp().X, Each->GetCamp().Y, 0), FKraterSite::GateRound);
	}
	for (const FKraterLamp& Lamp : Gear.Lamps)
	{
		Add(Lamp.Place, FKraterMirror::Tall);
	}
	for (const FKraterMirror& Mirror : Gear.Mirrors)
	{
		Add(Mirror.Place, FKraterMirror::Tall);
	}
	return Feet;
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

TArray<AKraterMachine*> AKraterGameState::GetMachines() const
{
	TArray<AKraterMachine*> All;
	All.Append(Hoists);
	All.Append(Shakers);
	All.Append(Bores);
	All.Append(Moles);
	All.Append(Gates);
	All.Append(Nests);
	All.Append(Catchers);
	All.Append(Lasers);
	return All;
}

int32 AKraterGameState::CountBroken() const
{
	int32 Count = Belt.Damage.bBroken;
	for (const AKraterMachine* Machine : GetMachines())
	{
		Count += Machine->IsBroken();
	}
	return Count;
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
