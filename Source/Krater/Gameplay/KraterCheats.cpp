#include "KraterCheats.h"
#include "KraterBelt.h"
#include "KraterBore.h"
#include "KraterCatcher.h"
#include "KraterCore.h"
#include "KraterDigger.h"
#include "KraterGameState.h"
#include "KraterGate.h"
#include "KraterGround.h"
#include "KraterHoist.h"
#include "KraterKeeper.h"
#include "KraterLaser.h"
#include "KraterMole.h"
#include "KraterMoonGate.h"
#include "KraterMoonGround.h"
#include "KraterMoonPlace.h"
#include "Components/CapsuleComponent.h"
#include "KraterNest.h"
#include "KraterShaker.h"
#include "KraterTuning.h"
#include "KraterWire.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

AKraterPitController::AKraterPitController()
{
	CheatClass = UKraterCheats::StaticClass();
	Wire = CreateDefaultSubobject<UKraterWire>(TEXT("Wire"));
}

bool AKraterPitController::CanRestartPlayer()
{
	return Super::CanRestartPlayer() && Wire->IsReady();
}

void AKraterPitController::UpdateRotation(float DeltaSeconds)
{
	APawn* Body = GetPawn();
	if (!Body || !FKraterMoonPlace::Holds(Body->GetActorLocation()))
	{
		WasUp.Reset();
		Super::UpdateRotation(DeltaSeconds);
		return;
	}
	const FVector Up = FKraterMoonPlace::Up(Body->GetActorLocation());
	const FQuat Stand = FKraterMoonPlace::Stand(Body->GetActorLocation()), Carried = WasUp ? FQuat::FindBetweenNormals(*WasUp, Up) : FQuat::Identity;
	FRotator Look = (Stand.Inverse() * Carried * GetControlRotation().Quaternion()).Rotator();
	Look.Roll = 0;
	WasUp = Up;
	SetControlRotation((Stand * Look.Quaternion()).Rotator());
	Body->FaceRotation(GetControlRotation(), DeltaSeconds);
}

void AKraterPitController::PawnLeavingGame()
{
	if (AKraterKeeper* Keeper = AKraterKeeper::In(*this))
	{
		Keeper->Remember(*this);
	}
	Super::PawnLeavingGame();
}

#if UE_WITH_CHEAT_MANAGER

bool FKraterWord::Hear(uint32 Letter)
{
	constexpr TCHAR Word[] = TEXT("HILE");
	if (Letter == 0)
	{
		return false; // Shift and the like
	}
	const TCHAR Key = Letter == TEXT('ı') || Letter == TEXT('İ') ? TEXT('I') : FChar::ToUpper(TCHAR(Letter));
	Heard = Key == Word[Heard] ? Heard + 1 : Key == Word[0] ? 1 : 0;
	const bool bAll = Word[Heard] == 0;
	Heard = bAll ? 0 : Heard;
	return bAll;
}

AKraterDigger* UKraterCheats::GetDigger() const
{
	return GetPlayerController()->GetPawn<AKraterDigger>();
}

AKraterKeeper* UKraterCheats::GetKeeper() const
{
	return AKraterKeeper::In(*this);
}

TOptional<FDateTime> UKraterCheats::GetAside() const
{
	const AKraterKeeper* Keeper = GetKeeper();
	return Keeper ? Keeper->GetAside() : TOptional<FDateTime>();
}

bool UKraterCheats::Use(int32 Cheat)
{
	AKraterDigger* Digger = GetDigger();
	AKraterKeeper* Keeper = GetKeeper();
	if (!Digger || !Keeper || GetWorld()->IsInSeamlessTravel()) // or this dig is already left, and only waits for the next one
	{
		return false;
	}
	if (Cheat == EKraterCheat::StartOver || Cheat == EKraterCheat::GoBack)
	{
		if (Cheat == EKraterCheat::GoBack && !Keeper->GetAside())
		{
			Digger->Say(TEXT("Geri dönülecek bir kazı yok"), true);
			return false;
		}
		return Keeper->Restart(Cheat == EKraterCheat::StartOver);
	}
	if (!Keeper->PutAside())
	{
		Digger->Say(TEXT("Kazının kopyası yazılamadı: hile yapılmadı"), true, 8);
		return false;
	}

	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	switch (Cheat)
	{
	case EKraterCheat::GiveMoney:
		Crew.Money += Tune.CheatMoney;
		break;
	case EKraterCheat::OpenLocks:
		for (uint8& bOpen : Crew.Stock.bOpen)
		{
			bOpen = true;
		}
		break;
	case EKraterCheat::GiveMachines:
		for (int32 Machine = 0; Machine < EKraterMachine::Count; Machine++)
		{
			if (FKraterStock::BuildPrice(Machine, Crew.Stock.Owned[Machine], Tune)) // not more than the crew may own
			{
				Crew.Stock.bOpen[Machine] = true;
				Crew.Stock.Owned[Machine]++;
				Crew.Stock.Held[Machine]++;
			}
		}
		break;
	case EKraterCheat::RaiseLevels:
		for (int32 Kind = 0; Kind < EKraterUpgrade::Count; Kind++)
		{
			Crew.Upgrades.Level[Kind] = FKraterUpgrades::Top(Kind, Tune);
		}
		break;
	case EKraterCheat::Moon:
		GrowMoon();
		break;
	case EKraterCheat::SkipHours:
	{
		const float Hour = Crew.GetDay().Hour;
		const double Way = FKraterDay::Until(FMath::Fmod(Hour + Tune.CheatHours, 24.f), Tune) - FKraterDay::Until(Hour, Tune);
		Crew.DayStart += Way < 0 ? Way + (Tune.DayMinutes + Tune.NightMinutes) * 60 : Way; // over the dawn, where the counting begins
		break;
	}
	default:
		if (Cheat == EKraterCheat::Maze)
		{
			if (Digger->GetShop() != EKraterShop::None)
			{
				Digger->LeaveShop();
			}
			Digger->EnterMaze();
			break;
		}
		if (Cheat == EKraterCheat::Core)
		{
			ShowCore();
			break;
		}
		if (Cheat == EKraterCheat::Burst)
		{
			BurstMoon();
			break;
		}
		if (Cheat == EKraterCheat::Ring)
		{
			OpenRing();
			break;
		}
		if (Cheat >= EKraterCheat::Camp)
		{
			Jump(EKraterLayer::Dust + Cheat - EKraterCheat::Camp);
			break;
		}
		Crew.bCheat[Cheat] = !Crew.bCheat[Cheat];
		if (Cheat == EKraterCheat::Speed)
		{
			FWorldDelegates::OnWorldPostActorTick.Remove(Rushing);
			Rushing = Crew.bCheat[Cheat] ? FWorldDelegates::OnWorldPostActorTick.AddUObject(this, &UKraterCheats::Rush) : FDelegateHandle();
		}
	}
	return true;
}

void UKraterCheats::Jump(int32 Layer) const
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	AKraterDigger& Digger = *GetDigger();
	AKraterGround& Ground = *Digger.GetGround();
	if (Digger.GetShop() != EKraterShop::None)
	{
		Digger.LeaveShop();
	}
	if (Layer <= EKraterLayer::Dust)
	{
		Digger.GoHome();
		return;
	}
	FVector To;
	const FKraterField& Field = Ground.GetField();
	const FVector From = Ground.ToField(Digger.GetActorLocation());
	const double Most = FKraterField::Edge - 2 * Tune.CheatHollow;
	for (int32 N = 0; N < 500; N++) // from here round and round outwards, until there is a floor: a pit may have taken this layer away
	{
		const FVector Side = FVector(0.9 * FMath::Sqrt(double(N)), 0, 0).RotateAngleAxis(N * 137.5, FVector::UpVector);
		To.X = FMath::Clamp(From.X + Side.X, -Most, Most);
		To.Y = FMath::Clamp(From.Y + Side.Y, -Most, Most);
		To.Z = Field.LayerTop(Layer, To.X, To.Y) - Tune.CheatDepth;
		if (Field.Sample(To - FVector(0, 0, Tune.CheatHollow + 1)) > 0.5) // a metre of it to stand on
		{
			break;
		}
	}
	const float Hard = Tune.LayerHardness.IsValidIndex(Layer) ? Tune.LayerHardness[Layer] : 1.f; // or the hollow would be smaller the harder the ground is
	Ground.Dig({ To, Tune.CheatHollow / FMath::Max(Hard, 0.1f), EKraterLayer::VoidGlass }, true);
	Digger.GetCharacterMovement()->StopMovementImmediately();
	Digger.SetActorLocation(Ground.GetActorTransform().TransformPosition(To * 100), false, nullptr, ETeleportType::TeleportPhysics);
}

void UKraterCheats::ShowCore() const
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	AKraterDigger& Digger = *GetDigger();
	AKraterGround& Ground = *Digger.GetGround();
	if (Digger.GetShop() != EKraterShop::None)
	{
		Digger.LeaveShop();
	}
	const FVector Middle = FKraterCoreWork::ChooseRoom(Crew.GetFeet(), Tune);
	Ground.Dig(FKraterCoreWork::CutRoom(Middle, Tune), true);
	Crew.Maze.Done = FKraterMaze::Rings;
	Crew.Core = {};
	Crew.Core.Find(Ground.GetField(), Middle);
	Crew.ForceNetUpdate();
	Digger.PutAt(Ground.GetActorTransform().TransformPosition((Middle + FVector(0, 1.9, 0)) * 100), FRotator(-24, -90, 0)); // before its latch
}

void UKraterCheats::FeedMoon() const
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FKraterLoad More;
	for (int32 Layer = EKraterLayer::Dust; Layer <= EKraterLayer::VoidGlass; Layer++)
	{
		More.Ground[Layer] = Tune.CheatMoon / (EKraterLayer::VoidGlass - EKraterLayer::Dust + 1);
	}
	GetWorld()->GetGameStateChecked<AKraterGameState>()->Moon.Add(More, Tune);
}

void UKraterCheats::LightRing() const
{
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	if (Crew.Ring.State == FKraterMoonGateWork::Lit)
	{
		return;
	}
	if (Crew.Moon.Bands.IsEmpty())
	{
		FeedMoon();
	}
	Crew.Maze.Done = FKraterMaze::Rings;
	Crew.Core = {};
	Crew.Core.State = FKraterCoreWork::Stands;
	Crew.Ring.State = FKraterMoonGateWork::Lit;
}

void UKraterCheats::BurstMoon() const
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	AKraterDigger& Digger = *GetDigger();
	if (Digger.GetShop() != EKraterShop::None)
	{
		Digger.LeaveShop();
	}
	LightRing();
	Crew.Veins.Awake = (1 << FKraterVeinWork::Count) - 1;
	Crew.Veins.bHeart = true;
	Crew.Star = FKraterStarWork(); // pressed again, the wave of air comes again too
	Crew.Star.State = FKraterStarWork::Empty;
	Crew.Star.Since = Crew.GetServerWorldTimeSeconds();
	Crew.Gear.Held[EKraterGear::Mirror] += FMath::Max(0, Tune.CheatMirrors - Crew.Gear.GetOwned(EKraterGear::Mirror));
	Crew.ForceNetUpdate();
	int32 Nth = 0;
	for (TActorIterator<AKraterDigger> It(GetWorld()); It; ++It)
	{
		if (*It == &Digger || It->IsOnMoon()) // nobody stays up there
		{
			It->PutAt(FVector(420 - 150 * Nth++, -2150, 110), FRotator(13, -55, 0));
		}
	}
}

void UKraterCheats::OpenRing() const
{
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	AKraterDigger& Digger = *GetDigger();
	if (Digger.GetShop() != EKraterShop::None)
	{
		Digger.LeaveShop();
	}
	LightRing();
	const bool bAgain = Crew.Veins.bHeart || Crew.Star.State != FKraterStarWork::Calm; // the heart was lit: a new moon, whose veins sleep
	if (bAgain)
	{
		Crew.Veins = FKraterVeinWork();
		Crew.Star = FKraterStarWork();
	}
	if (AKraterMoonGround& Moon = *AKraterMoonGround::Of(*this); bAgain || !Moon.GetField().IsMade())
	{
		Crew.Ring.Bands = Crew.Moon.Bands;
		Moon.Make(Crew.Ring.Bands, true); // before the player is on it
	}
	Crew.ForceNetUpdate();
	const FTransform Out = AKraterMoonGate::GetWayOut(AKraterMoonGate::OnMoon, Digger.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	Digger.PutAt(Out.GetLocation(), Out.Rotator());
	Digger.FillUp();
}

void UKraterCheats::GrowMoon() const
{
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	AKraterDigger& Digger = *GetDigger();
	if (Digger.GetShop() != EKraterShop::None)
	{
		Digger.LeaveShop();
	}
	FeedMoon();
	Crew.Maze.Done = FKraterMaze::Rings;
	Crew.Core.Take(&Digger);
	Crew.ForceNetUpdate();
	Digger.PutAt(AKraterCore::GetSeat() + FVector(-60, 190, 0), FRotator(6, -68, 0)); // the moon is over the stand from there
}

void UKraterCheats::Rush(UWorld* World, ELevelTick Kind, float DeltaSeconds) const
{
	if (World != GetWorld() || Kind == LEVELTICK_PauseTick)
	{
		return;
	}
	const AKraterGameState& Crew = *World->GetGameStateChecked<AKraterGameState>();
	TArray<AActor*> Machines;
	for (AKraterMachine* Machine : Crew.GetMachines())
	{
		if (!Machine->IsBroken())
		{
			Machines.Add(Machine);
		}
	}
	for (TActorIterator<AKraterBelt> It(World); It; ++It)
	{
		Machines.Add(*It);
	}
	for (int32 N = 1; N < GetDefault<UKraterTuning>()->CheatSpeed; N++) // the engine has let them work once already
	{
		for (AActor* Machine : Machines)
		{
			Machine->Tick(DeltaSeconds);
		}
	}
}

#endif
