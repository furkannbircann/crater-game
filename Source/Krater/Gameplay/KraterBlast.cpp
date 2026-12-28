#include "KraterBlast.h"
#include "KraterDigger.h"
#include "KraterDust.h"
#include "KraterGameState.h"
#include "KraterGround.h"
#include "KraterMachine.h"
#include "KraterMoon.h"
#include "KraterShapes.h"
#include "KraterSpeaker.h"
#include "KraterTuning.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/UObjectIterator.h"

namespace
{
	/** Metres from the camp's middle at which the last machine is behind the front, and half of how wide its wall of dust is. */
	constexpr float BlastEnds = 48, WallHalf = 75;
	constexpr int32 WallAcross = 30, WallUp = 4;
	/** Metres that the sound is ahead of the front. */
	constexpr float BlastHeard = 21;
	/** Seconds for which the lights of the camp fail. */
	constexpr float FlickerLasts = 2.4f;
	/** Seconds for which dust still blows past the player. */
	constexpr float HazeLasts = 3.5f;
	/** So many of the nearest smoke as thick as the furnace. */
	constexpr int32 SmokeNear = 4;
	const FLinearColor BlastDust(0.86f, 0.50f, 0.33f);
}

AKraterBlast::AKraterBlast()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Wall = CreateDefaultSubobject<UKraterDust>(TEXT("Wall"));
	Smoke = CreateDefaultSubobject<UKraterDust>(TEXT("Smoke"));
	FarSmoke = CreateDefaultSubobject<UKraterDust>(TEXT("FarSmoke"));
	Sparks = CreateDefaultSubobject<UKraterDust>(TEXT("Sparks"));
	Sparks->bShines = true;
	for (UKraterDust* Dust : { Wall.Get(), Smoke.Get(), FarSmoke.Get(), Sparks.Get() })
	{
		Dust->SetupAttachment(RootComponent);
	}
	Alarms = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Alarms"));
	Alarms->SetupAttachment(RootComponent);
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Lamp(TEXT("/Game/Krater/Effects/M_LampGlass.M_LampGlass"));
	Glass = Lamp.Object;
	Alarms->SetStaticMesh(UKraterShapes::GetForm(FKraterShape::Cylinder));
	Alarms->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Alarms->SetCastShadow(false);
	Alarms->SetAffectDistanceFieldLighting(false);
	Alarms->SetAffectDynamicIndirectLighting(false);
	Alarms->SetVisibleInRayTracing(false);
	for (int32 N = 0; N < 2; N++)
	{
		UPointLightComponent* Glow = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("Glow%d"), N));
		Glow->SetupAttachment(RootComponent);
		Glow->SetCastShadows(false);
		Glow->bUseInverseSquaredFalloff = false;
		Glow->LightFalloffExponent = 3.f;
		Glow->SetLightColor(FLinearColor(1.f, 0.10f, 0.05f));
		Glow->SetAttenuationRadius(520.f);
		Glow->SetVisibility(false);
		Glows.Add(Glow);
	}
	Speaker = CreateDefaultSubobject<UKraterSpeaker>(TEXT("Speaker"));
	Speaker->SetupAttachment(RootComponent);
}

FVector AKraterBlast::GetWay()
{
	return -AKraterMoon::GetMiddle(1).GetSafeNormal2D();
}

void AKraterBlast::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!AlarmPaint)
	{
		AlarmPaint = UMaterialInstanceDynamic::Create(Glass, this);
		AlarmPaint->SetVectorParameterValue(TEXT("Colour"), FLinearColor(1, 0.03f, 0.015f));
		Alarms->SetMaterial(0, AlarmPaint);
	}
	const AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const float Front = Crew.Star.GetFront(Crew.GetServerWorldTimeSeconds(), *GetDefault<UKraterTuning>());
	if (Crew.HasAuthority())
	{
		Break(Front);
	}
	Roll(Front);
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	if (AKraterDigger* Own = Player ? Cast<AKraterDigger>(Player->GetPawn()) : nullptr)
	{
		Pass(*Own, Front, DeltaSeconds);
	}
	for (TActorIterator<AKraterDigger> It(GetWorld()); It; ++It) // the player's own game and the host's push at the same moment, or the host's would pull them back
	{
		const float Stands = It->GetActorLocation() / 100 | GetWay();
		if ((It->HasAuthority() || It->IsLocallyControlled()) && LastFront < Stands && Front >= Stands && Front < Stands + 10 && !It->IsInMaze() && !It->IsOnMoon() && It->GetDepth() < 3)
		{
			const float Push = GetDefault<UKraterTuning>()->BlastPush * 100;
			It->LaunchCharacter(GetWay() * Push + FVector(0, 0, 0.35f * Push), false, false);
		}
	}
	LastFront = Front;
	ShowBroken(DeltaSeconds);
}

void AKraterBlast::Break(float Front)
{
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	FKraterStarWork& Star = Crew.Star;
	if (Star.State != FKraterStarWork::Empty || Star.bBlown || Front < -BlastEnds)
	{
		return;
	}
	const FVector Way = GetWay();
	for (AKraterMachine* Machine : Crew.GetMachines())
	{
		if ((Machine->GetHurt() / 100 | Way) < Front && Machine->GetDamage().Break())
		{
			Machine->ForceNetUpdate();
		}
	}
	if (Crew.Belt.IsLaid() && Front > 0)
	{
		Crew.Belt.Damage.Break();
	}
	Star.bBlown = Front > BlastEnds;
	Star.Struck = FMath::Max(Star.Struck, Crew.CountBroken());
	Crew.ForceNetUpdate();
}

void AKraterBlast::Roll(float Front)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const float From = -Tune.BlastFar;
	if (!(LastFront < From && Front >= From && Front < From + Tune.BlastSpeed)) // not when it was long ago, as in a save
	{
		return;
	}
	const FVector Way = GetWay(), Side = FVector::CrossProduct(FVector::UpVector, Way);
	const FVector Speed = Way * Tune.BlastSpeed * 100;
	Wall->Spray.Path = [Speed](FKraterSpray::FPuff& Puff) { Puff.Speed = Speed + FVector(0, 0, 160 * FMath::Sin(Puff.Age * 1.7f + Puff.Seed * 20)); }; // it does not slow down as other dust does
	const float Life = (Tune.BlastFar + BlastEnds + 30) / Tune.BlastSpeed;
	for (int32 Up = 0; Up < WallUp; Up++)
	{
		for (int32 N = 0; N < WallAcross; N++)
		{
			const double Across = (N + FMath::FRandRange(-0.4, 0.4)) / (WallAcross - 1) * 2 - 1;
			const FVector Place = Way * (Front - 14 * Across * Across - 2.2 * Up + FMath::FRandRange(-2.5, 2.5)) + Side * Across * WallHalf + FVector(0, 0, 2.5 + 5.5 * Up + FMath::FRandRange(-1.0, 1.5));
			Wall->Spray.Add({ Place * 100, Speed, BlastDust * FMath::FRandRange(0.75f, 1.05f), FMath::FRandRange(1100.f, 1500.f), FMath::FRandRange(1700.f, 2300.f), 0.85f - 0.13f * Up, Life, 0, 0, 0.35f });
		}
	}
}

void AKraterBlast::Pass(AKraterDigger& Own, float Front, float DeltaSeconds)
{
	const FVector Way = GetWay(), Feet = Own.GetActorLocation() - FVector(0, 0, 80);
	const float Past = Front - float(Feet / 100 | Way);
	const bool bLive = Past < 60 && !Own.IsInMaze() && !Own.IsOnMoon();
	if (bLive && LastPast < -BlastHeard && Past >= -BlastHeard)
	{
		Speaker->Play(EKraterSound::BlastWave);
	}
	if (bLive && LastPast < 0 && Past >= 0)
	{
		Hit = 0;
		Own.Jolt(1.1f);
		for (TObjectIterator<ULightComponent> It; It; ++It)
		{
			const AActor* Of = It->GetOwner();
			if (It->GetWorld() == GetWorld() && Of && Of != this && !It->IsA<UDirectionalLightComponent>() && !Of->IsA<AKraterMachine>() && !Of->IsA<APawn>())
			{
				Lights.Add(*It);
			}
		}
		for (int32 N = 0; N < 5; N++)
		{
			Own.GetGround()->GetDust()->Spray.Burst(Feet - Way * 250 + FMath::VRand() * FVector(260, 260, 20), Way, FLinearColor(0.34f, 0.15f, 0.09f), 1);
		}
	}
	LastPast = Past;
	UntilHaze -= DeltaSeconds;
	if (Hit < HazeLasts && UntilHaze <= 0) // the air behind the front is full of dust for a while
	{
		UntilHaze = 0.07f;
		const float Thin = 1 - Hit / HazeLasts;
		const FVector Place = Feet - Way * FMath::FRandRange(500.0, 1400.0) + FVector::CrossProduct(FVector::UpVector, Way) * FMath::FRandRange(-1300.0, 1300.0) + FVector(0, 0, FMath::FRandRange(40.0, 420.0));
		Own.GetGround()->GetDust()->Spray.Add({ Place, Way * FMath::FRandRange(900.f, 1500.f), BlastDust * FMath::FRandRange(0.7f, 1.f), 260, FMath::FRandRange(650.f, 950.f), 0.55f * Thin, 2.2f });
	}
	const bool bFlickers = Hit < FlickerLasts;
	Hit += DeltaSeconds;
	if (bFlickers)
	{
		Flicker();
		if (Hit >= FlickerLasts && GetWorld()->GetGameStateChecked<AKraterGameState>()->CountBroken() > 0)
		{
			Own.Say(TEXT("Hava dalgası makineleri bozdu: yanlarında E basılı tut, tamir et"), true, 8);
		}
	}
}

void AKraterBlast::Flicker()
{
	const bool bEnds = Hit >= FlickerLasts;
	// Three slow failures: quick flashes would hurt some eyes
	const bool bDark = !bEnds && ((Hit > 0.05f && Hit < 0.4f) || (Hit > 0.75f && Hit < 1.3f) || (Hit > 1.75f && Hit < 1.95f));
	for (const TWeakObjectPtr<ULightComponent>& Light : Lights)
	{
		if (Light.IsValid())
		{
			Light->SetHiddenInGame(bDark);
		}
	}
	if (bEnds)
	{
		Lights.Reset();
	}
}

void AKraterBlast::ShowBroken(float DeltaSeconds)
{
	const AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	const FVector Eye = Player && Player->PlayerCameraManager ? Player->PlayerCameraManager->GetCameraLocation() : FVector::ZeroVector;
	TArray<FVector> Hurts;
	for (const AKraterMachine* Machine : Crew.GetMachines())
	{
		if (Machine->IsBroken())
		{
			Hurts.Add(Machine->GetHurt());
		}
	}
	if (Crew.Belt.Damage.bBroken)
	{
		Hurts.Append(Crew.Belt.GetHurts());
	}
	const float Beat = FMath::Square(0.5f + 0.5f * FMath::Sin(GetWorld()->GetTimeSeconds() * 4)); // slower than once a second
	if (Alarms->GetInstanceCount() != Hurts.Num())
	{
		Alarms->ClearInstances();
		TArray<FTransform> Places;
		Places.Init(FTransform::Identity, Hurts.Num());
		Alarms->AddInstances(Places, false);
	}
	if (Hurts.IsEmpty())
	{
		for (UPointLightComponent* Glow : Glows)
		{
			Glow->SetVisibility(false);
		}
		return;
	}
	Hurts.Sort([&Eye](const FVector& A, const FVector& B) { return FVector::DistSquared(A, Eye) < FVector::DistSquared(B, Eye); });
	TArray<FTransform> Places;
	for (const FVector& Hurt : Hurts)
	{
		Places.Emplace(FQuat::Identity, Hurt, FVector(0.16, 0.16, 0.2));
	}
	Alarms->BatchUpdateInstancesTransforms(0, Places, true, true, true);
	AlarmPaint->SetScalarParameterValue(TEXT("Glow"), 0.03f + 0.4f * Beat);
	for (int32 N = 0; N < Glows.Num(); N++)
	{
		Glows[N]->SetVisibility(N < Hurts.Num());
		if (N < Hurts.Num())
		{
			Glows[N]->SetWorldLocation(Hurts[N] + FVector(0, 0, 45));
			Glows[N]->SetIntensity(5 * Beat);
		}
	}
	UntilSmoke -= DeltaSeconds;
	UntilFar -= DeltaSeconds;
	UntilSpark -= DeltaSeconds;
	const bool bSmoke = UntilSmoke <= 0, bFar = UntilFar <= 0, bSpark = UntilSpark <= 0;
	UntilSmoke = bSmoke ? 0.16f : UntilSmoke;
	UntilFar = bFar ? 1 : UntilFar;
	for (int32 N = 0; N < Hurts.Num(); N++)
	{
		const bool bNear = N < SmokeNear;
		if (bNear ? bSmoke : bFar)
		{
			const float Big = bNear ? 1 : 1.7f; // far away, one stands for several
			(bNear ? Smoke : FarSmoke)->Spray.Add({ Hurts[N] - FVector(0, 0, 20) + FMath::VRand() * 20, FVector(FMath::FRandRange(-25.f, 25.f), FMath::FRandRange(-25.f, 25.f), FMath::FRandRange(190.f, 270.f)),
				FLinearColor(0.035f, 0.03f, 0.03f) * FMath::FRandRange(0.7f, 1.5f), 55 * Big, FMath::FRandRange(260.f, 380.f) * Big, 0.85f, 4, 0, 0, 0.8f });
		}
	}
	if (bSpark)
	{
		UntilSpark = FMath::FRandRange(0.25f, 1.1f);
		const FVector Hurt = Hurts[FMath::RandHelper(FMath::Min(4, Hurts.Num()))] - FVector(0, 0, 60); // one of the nearest
		for (int32 N = 0; N < 14; N++)
		{
			const FVector Way = (FMath::VRand() + FVector(0, 0, 0.5)).GetSafeNormal();
			Sparks->Spray.Add({ Hurt + Way * 12, Way * FMath::FRandRange(180.f, 480.f), FLinearColor(9, 4.6f, 1.4f), FMath::FRandRange(4.f, 9.f), 2, 1, FMath::FRandRange(0.25f, 0.6f) });
		}
	}
}
