#include "KraterWire.h"
#include "KraterCheats.h"
#include "KraterGameState.h"
#include "KraterGround.h"
#include "KraterGuest.h"
#include "KraterMoonGround.h"
#include "KraterParty.h"
#include "KraterPitGameMode.h"
#include "KraterTuning.h"
#include "Krater.h"
#include "Engine/ActorChannel.h"
#include "Engine/GameInstance.h"
#include "Engine/NetConnection.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

namespace
{
	/** Bytes of the ground in one message: with these it still goes in one packet. */
	constexpr int32 PieceBytes = 900;
	/** The engine ends a connection with 512 messages that the other side has not confirmed yet. Everything else needs some of them too. */
	constexpr int32 MostOnTheWay = 64;
	constexpr int32 MostChanges = 256;
}

UKraterWire::UKraterWire()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false; // the host's own has nothing to do
	SetIsReplicatedByDefault(true);
}

void UKraterWire::BeginPlay()
{
	Super::BeginPlay();
	Ground = AKraterGround::InCamp(*this);
	Moon = AKraterMoonGround::Of(*this);
	if (IsNetMode(NM_Client))
	{
		SetComponentTickEnabled(true);
		Ask();
	}
}

bool UKraterWire::IsReady() const
{
	return bReady || (!IsNetMode(NM_Client) && CastChecked<APlayerController>(GetOwner())->IsLocalController());
}

void UKraterWire::TickComponent(float DeltaSeconds, ELevelTick Kind, FActorComponentTickFunction* Function)
{
	Super::TickComponent(DeltaSeconds, Kind, Function);
	if (!Ground)
	{
		return;
	}
	if (IsNetMode(NM_Client))
	{
		Follow();
	}
	else
	{
		Send(DeltaSeconds);
	}
}

void UKraterWire::ServerAsk_Implementation()
{
	if (!Ground || Packing.IsValid() || !Packed.IsEmpty())
	{
		return; // it is on its way
	}
	if (!Ground->OnChanged.IsBoundToObject(this))
	{
		for (AKraterGround* Each : TArray<AKraterGround*>({ Ground, Moon }))
		{
			Each->OnChanged.AddWeakLambda(this, [this](const FKraterChange& Change) { Queue.Add(Change); });
		}
	}
	Queue.Reset();
	Packing = UE::Tasks::Launch(UE_SOURCE_LOCATION, [Field = Ground->GetField(), Above = Moon->GetField()]
	{
		TArray<uint8> Pit = Field.Pack(), Ball = Above.IsMade() ? Above.Pack() : TArray<uint8>(), Both;
		FMemoryWriter Out(Both);
		Out << Pit << Ball;
		return Both;
	});
	SetComponentTickEnabled(true);
}

void UKraterWire::Send(float DeltaSeconds)
{
	APlayerController* Player = CastChecked<APlayerController>(GetOwner());
	UNetConnection* Line = Player->GetNetConnection();
	const UActorChannel* Channel = Line ? Line->FindActorChannelRef(Player) : nullptr;
	if (!Channel)
	{
		return;
	}
	if (Packing.IsValid())
	{
		if (!Packing.IsCompleted())
		{
			return;
		}
		Packed = MoveTemp(Packing.GetResult());
		Packing = {};
		Sent = 0;
		UE_LOG(LogKrater, Verbose, TEXT("The ground is packed for %s: %d bytes, %d changes since then"), *Player->GetName(), Packed.Num(), Queue.Num());
	}
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const auto IsFree = [Channel] { return Channel->NumOutRec < MostOnTheWay; };
	Room = FMath::Min(Room, 0.0) + DeltaSeconds * Line->CurrentNetSpeed * Tune.GroundShare;
	while (Sent < Packed.Num() && Room > 0 && IsFree() && Line->IsNetReady())
	{
		const int32 Bytes = FMath::Min(PieceBytes, Packed.Num() - Sent);
		ClientPiece(Packed.Num(), TArray<uint8>(Packed.GetData() + Sent, Bytes));
		Sent += Bytes;
		Room -= Bytes;
	}
	if (Sent == 0 && !Packed.IsEmpty())
	{
		return; // the friend's game tells by the first piece which changes that ground does not have yet
	}
	if (Sent == Packed.Num())
	{
		Packed.Empty();
		Sent = 0;
	}
	while (!Queue.IsEmpty() && IsFree())
	{
		const int32 Count = FMath::Min(MostChanges, Queue.Num());
		ClientChange(TArray<FKraterChange>(Queue.GetData(), Count));
		Queue.RemoveAt(0, Count);
	}
	CheckIn -= DeltaSeconds;
	if (bReady && CheckIn <= 0 && Packed.IsEmpty() && Queue.IsEmpty() && IsFree())
	{
		CheckIn = Tune.GroundCheckSeconds;
		const bool bOpen = GetWorld()->GetGameStateChecked<AKraterGameState>()->Ring.State == FKraterMoonGateWork::Lit;
		ClientCheck(Ground->GetField().Hash(), bOpen ? Moon->GetField().Hash() : 0);
	}
}

void UKraterWire::ServerReady_Implementation(FGuid Who)
{
	if (!Ground)
	{
		return;
	}
	AKraterPitController* Player = CastChecked<AKraterPitController>(GetOwner());
	bReady = true;
	CheckIn = GetDefault<UKraterTuning>()->GroundCheckSeconds;
	const FKraterBelts& Belt = GetWorld()->GetGameStateChecked<AKraterGameState>()->Belt;
	for (int32 Side = 0; Side < UE_ARRAY_COUNT(Belt.Lines); Side++)
	{
		ClientBelt(Side, Belt.Lines[Side].Run, Belt.Lines[Side].Piles);
	}
	if (!Player->GetPawn())
	{
		// Over Steam the line itself says whose it is. By address, which only we use, the friend says a number of their own
		UNetConnection* Line = Player->GetNetConnection();
		const FString Account = Line ? UKraterParty::AccountOf(Line->LowLevelGetRemoteAddress(false)) : FString();
		GetWorld()->GetAuthGameMode<AKraterPitGameMode>()->Welcome(*Player, !Account.IsEmpty() ? Account : Who.IsValid() ? Who.ToString() : FString());
	}
}

void UKraterWire::ClientBelt_Implementation(int32 Side, double Run, const TArray<FKraterPile>& Piles)
{
	if (!Ground)
	{
		return;
	}
	FKraterBeltLine& Line = GetWorld()->GetGameStateChecked<AKraterGameState>()->Belt.Lines[Side];
	Line.Run = Run;
	Line.Piles = Piles;
}

void UKraterWire::Ask()
{
	bAsked = true;
	AskedAt = FPlatformTime::Seconds();
	ServerAsk();
}

void UKraterWire::ClientPiece_Implementation(int32 InTotal, const TArray<uint8>& Piece)
{
	if (!Ground)
	{
		return;
	}
	if (Coming.IsEmpty())
	{
		Since.Reset();
		UE_LOG(LogKrater, Verbose, TEXT("The first piece is here after %.1f s"), FPlatformTime::Seconds() - AskedAt);
	}
	Total = InTotal;
	Coming.Append(Piece);
	if (Coming.Num() < Total)
	{
		return;
	}
	TArray<uint8> Pit, Ball;
	FMemoryReader In(Coming);
	In << Pit << Ball;
	const bool bWhole = !In.IsError() && Ground->Restore(Pit, Since) && (Ball.IsEmpty() || Moon->Restore(Ball, Since));
	UE_LOG(LogKrater, Display, TEXT("The host's ground: %d bytes in %.1f s, %d changes since then, number %016llx"), Total, FPlatformTime::Seconds() - AskedAt, Since.Num(), Ground->GetField().Hash());
	Coming.Empty();
	Since.Empty();
	Told.Reset(); // all of it is in there
	bAsked = false;
	UKraterGuest& Guest = *GetWorld()->GetGameInstance()->GetSubsystem<UKraterGuest>();
	if (!bWhole)
	{
		UE_LOG(LogKrater, Error, TEXT("The host's ground cannot be used: is that game another version?"));
		Guest.Leave(UKraterGuest::Explain(ENetworkFailure::OutdatedClient, true, FString()));
		GetWorld()->GetGameInstance()->ReturnToMainMenu();
		return;
	}
	bReady = true;
	ServerReady(Guest.GetWho());
}

void UKraterWire::ClientChange_Implementation(const TArray<FKraterChange>& Changes)
{
	if (!Coming.IsEmpty())
	{
		Since.Append(Changes);
	}
	if (bReady) // while a better ground comes, the old one still shows what is done
	{
		Told.Append(Changes);
	}
}

void UKraterWire::Follow()
{
	if (!Told.IsEmpty())
	{
		Ground->Follow(Told);
		Moon->Follow(Told);
		Told.Reset();
	}
}

void UKraterWire::ClientCheck_Implementation(uint64 Hash, uint64 MoonHash)
{
	if (!Ground)
	{
		return;
	}
	Follow();
	const uint64 Own = Ground->GetField().Hash(), OwnMoon = MoonHash ? Moon->GetField().Hash() : 0;
	UE_LOG(LogKrater, Verbose, TEXT("The host's numbers are %016llx and %016llx, and this ground has %016llx and %016llx"), Hash, MoonHash, Own, OwnMoon);
	if ((Own != Hash || OwnMoon != MoonHash) && !bAsked)
	{
		UE_LOG(LogKrater, Warning, TEXT("This ground is not the host's: numbers %016llx %016llx and not %016llx %016llx. Asking for it again"), Own, OwnMoon, Hash, MoonHash);
		Ask();
	}
}
