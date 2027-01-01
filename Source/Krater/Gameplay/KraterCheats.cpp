#include "KraterCheats.h"
#include "KraterLid.h"
#include "KraterLight.h"
#include "KraterStar.h"
#include "KraterBelt.h"
#include "KraterBore.h"
#include "KraterCatcher.h"
#include "KraterCore.h"
#include "KraterDigger.h"
#include "KraterStage.h"
#include "Engine/Player.h"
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

bool AKraterPitController::InputKey(const FInputKeyEventArgs& Params)
{
	if (Params.Event == IE_Pressed && !Params.Key.IsAnalog())
	{
		if (auto* Digger = Cast<AKraterDigger>(GetPawn()); Digger && Digger->IsDancing())
		{
			Digger->ServerDance(INDEX_NONE);
		}
	}
	return Super::InputKey(Params);
}

void AKraterPitController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	if (auto* Miner = GetPawn<AKraterDigger>(); Miner && Player)
	{
		uint8 Paint;
		if (GetGameInstance()->GetSubsystem<UKraterWelcome>()->TravelPaint.RemoveAndCopyValue(Player.Get(), Paint))
		{
			Miner->LobbyPaint = Paint;
			Miner->SetDesign(Paint);
		}
	}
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
		for (int32 Machine = 0; Machine < EKraterMachine::Count; Machine++)
		{
			if (FKraterStock::BuildPrice(Machine, 0, Tune)) // what is not for sale has none
			{
				Crew.Stock.bOpen[Machine] = true;
			}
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
		if (Cheat == EKraterCheat::Giant)
		{
			CallGiant();
			break;
		}
		if (Cheat == EKraterCheat::SmallWorld)
		{
			BringCrystal();
			break;
		}
		if (Cheat == EKraterCheat::Sky)
		{
			OpenSky();
			break;
		}
		if (Cheat == EKraterCheat::Seal)
		{
			WakeSeal();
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
	Crew.Maze.Break();
	Crew.Core = {};
	Crew.Core.Find(Ground.GetField(), Middle);
	Crew.ForceNetUpdate();
	Digger.PutAt(Ground.GetActorTransform().TransformPosition((Middle + FVector(0, 1.9, -0.8)) * 100), FRotator(-24, -90, 0)); // before its latch, and not so high in the air that it is out of reach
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
	Crew.Maze.Break();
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

void UKraterCheats::WakeSeal() const
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	AKraterDigger& Digger = *GetDigger();
	AKraterGround& Ground = *Digger.GetGround();
	const double Now = Crew.GetServerWorldTimeSeconds();
	if (Digger.GetShop() != EKraterShop::None)
	{
		Digger.LeaveShop();
	}
	if (Crew.Star.GetJoin(Now, Tune) < 1) // the moon is long gone, and its wave of air is over
	{
		LightRing();
		Crew.Veins.Awake = (1 << FKraterVeinWork::Count) - 1;
		Crew.Veins.bHeart = true;
		Crew.Star = FKraterStarWork();
		Crew.Star.State = FKraterStarWork::Empty;
		Crew.Star.bBlown = true;
		for (TActorIterator<AKraterDigger> It(GetWorld()); It; ++It)
		{
			if (It->IsOnMoon())
			{
				It->GoHome();
			}
		}
	}
	FKraterSealWork& Seal = Crew.Seal;
	if (Seal.State == FKraterSealWork::Away)
	{
		Seal.Room = FKraterSealWork::ChooseRoom(Ground.GetField(), Crew.GetFeet(), Tune);
		for (const FKraterBite& Bite : Seal.CutRoom(Ground.GetField(), Tune))
		{
			Ground.Dig(Bite, true);
		}
	}
	const bool bAgain = Seal.State == FKraterSealWork::Lit;
	Seal.State = FKraterSealWork::Waits;
	Crew.Giant = FKraterGiantWork();
	Seal.Way.Reset();
	if (!bAgain) // or the light still falls on it, and wakes it again
	{
		const double Side = Seal.Room.X > 1 ? -1 : 1; // to where there is more room
		const FVector Foot = Seal.GetPlace(Ground.GetField());
		const auto Tunnel = [&](const FVector& From, const FVector& To, double Begins)
		{
			const double Long = FVector::Dist(From, To);
			for (double At = Begins; At < Long; At += 0.7)
			{
				const FVector Here = FMath::Lerp(From, To, At / Long);
				const int32 Layer = Ground.GetField().LayerAt(Here);
				const float Hard = Tune.LayerHardness.IsValidIndex(Layer) ? Tune.LayerHardness[Layer] : 1.f; // or it would be a crack in the hard layers
				Ground.Dig({ Here, 1.7f / FMath::Max(Hard, 0.1f), EKraterLayer::VoidGlass }, true);
			}
		};
		const FVector Bends[] = { FVector(Foot.X, Foot.Y, -15), FVector(Foot.X + 8 * Side, Foot.Y, -42) };
		FKraterLamp Places[3];
		Places[0].Place = FVector(Foot.X + 17 * Side, Foot.Y, Ground.GetField().TopAt(Foot.X + 17 * Side, Foot.Y, 3));
		Places[0].Out = FVector::UpVector;
		Tunnel(Places[0].Place + FVector(0, 0, FKraterMirror::Tall), Bends[0], 2.9);
		Tunnel(Bends[0], Bends[1], 0);
		Tunnel(Bends[1], Foot + FVector(0, 0, 2.2), 0); // not into its floor
		for (int32 N = 0; N < 2; N++) // on the wall that the light does not go through
		{
			FVector Hit = Bends[N];
			Ground.GetField().Ray(Bends[N], FVector(N ? Side : -Side, 0, 0), 5, Hit);
			Places[N + 1] = { Hit, Ground.GetField().Slope(Hit) };
		}
		const int32 First = Crew.Gear.Mirrors.Num();
		for (const FKraterLamp& Place : Places)
		{
			Crew.Gear.Held[EKraterGear::Mirror]++;
			Crew.Gear.PutUp(Place);
		}
		TArray<FKraterMirror>& Mirrors = Crew.Gear.Mirrors;
		for (int32 N = 0; N < 3; N++)
		{
			const FVector To = N < 2 ? Mirrors[First + N + 1].GetGlass() : Foot;
			Mirrors[First + N].Way = (To - Mirrors[First + N].GetGlass()).GetSafeNormal();
		}
	}
	Crew.ForceNetUpdate();
	Digger.PutAt(Ground.GetActorTransform().TransformPosition((Seal.GetPlace(Ground.GetField()) + FVector(0, -2.2, 1.2)) * 100), FRotator(-24, 90, 0));
}

void UKraterCheats::OpenSky() const
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	AKraterDigger& Digger = *GetDigger();
	const FKraterField& Field = Digger.GetGround()->GetField();
	if (Crew.Seal.State != FKraterSealWork::Lit)
	{
		WakeSeal();
		Crew.Seal.Wake(Field, FKraterLight::Trace(Field, Crew.Gear.Mirrors, AKraterStar::GetWay(Crew), Tune.LightReach), Crew.GetServerWorldTimeSeconds());
	}
	Crew.Giant = FKraterGiantWork();
	constexpr double Before = 8; // seconds, for the last of the lines on the land
	Crew.Seal.Since = Crew.GetServerWorldTimeSeconds();
	Crew.Seal.Since += Crew.Seal.GetOpening(Crew.Seal.Since, Tune) + Tune.SealRises + Before;
	Crew.ForceNetUpdate();
	const FVector Way = -AKraterLid::GetHinge(Tune);
	Digger.PutAt(FVector(3400, -1400, 110), FRotator(16, Way.Rotation().Yaw, 0));
}

void UKraterCheats::CallGiant() const
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const double Now = Crew.GetServerWorldTimeSeconds();
	if (Crew.Seal.GetOpening(Now, Tune) < Tune.SkyOpens)
	{
		OpenSky();
		Crew.Seal.Since -= 60;
	}
	Crew.Giant = FKraterGiantWork();
	Crew.Giant.State = FKraterGiantWork::Comes;
	Crew.Giant.FindLanding(Crew.GetFloorFeet(), Tune);
	Crew.Giant.Since = Now;
	Crew.ForceNetUpdate();
	const FVector Way = -AKraterLid::GetHinge(Tune);
	GetDigger()->PutAt(FVector(3400, -1400, 110), FRotator(24, Way.Rotation().Yaw, 0));
}

void UKraterCheats::BringCrystal() const
{
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	CallGiant(); // for the open sky
	Crew.Giant.State = FKraterGiantWork::Given;
	Crew.Giant.Came = Crew.Giant.Since = -1e6; // it has long dug again
	if (Crew.Core.State != FKraterCoreWork::Stands) // another cheat has hung it in its room again
	{
		Crew.Maze.Break();
		Crew.Core = {};
		Crew.Core.State = FKraterCoreWork::Stands;
	}
	Crew.ForceNetUpdate();
	GetDigger()->PutAt(AKraterCore::GetSeat() + FVector(0, 105, 0), FRotator(-40, -90, 0));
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
		Crew.Seal = FKraterSealWork();
		Crew.Giant = FKraterGiantWork();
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
	Crew.Maze.Break();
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
