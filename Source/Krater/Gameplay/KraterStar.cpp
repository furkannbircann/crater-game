#include "KraterStar.h"
#include "KraterDigger.h"
#include "KraterGameState.h"
#include "KraterMazeShape.h"
#include "KraterMoon.h"
#include "KraterMoonPlace.h"
#include "KraterSpeaker.h"
#include "KraterTuning.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** How many times as wide as the moon its sheet is. */
	constexpr float StarRoom = 2.f;
	/** Where it comes to rest, to the right and up from the moon's middle, in half widths of the moon: in the open side of the crescent. */
	const FVector2D StarRest(0.52, 0.28);
	/** Seconds into its sound at which that is loudest. */
	constexpr float StarHeard = 6;

	/** Half as wide as the moon is there. */
	double GetHalfMoon(const AKraterGameState& Crew)
	{
		const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
		return AKraterMoon::GetMiddle(Crew).Size() * FMath::Tan(FMath::DegreesToRadians(AKraterMoon::GetFullWidth(Crew, Crew.Ring.GetSink(Crew.GetServerWorldTimeSeconds(), Tune)) / 2));
	}

	/** Its middle in the world, when it has joined so far. */
	FVector GetPlace(const AKraterGameState& Crew, float Join)
	{
		const FVector Middle = AKraterMoon::GetMiddle(Crew);
		const FRotationMatrix Eye(Middle.Rotation());
		const FVector2D Aside = StarRest * FMath::SmoothStep(0.f, 1.f, Join) * GetHalfMoon(Crew);
		return Middle * 0.998 + Eye.GetScaledAxis(EAxis::Y) * Aside.X + Eye.GetScaledAxis(EAxis::Z) * Aside.Y;
	}
}

AKraterStar::AKraterStar()
{
	PrimaryActorTick.bCanEverTick = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Flat(TEXT("/Engine/BasicShapes/Plane.Plane"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Look(TEXT("/Game/Krater/Effects/M_MoonStar.M_MoonStar"));
	Sheet = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Sheet"));
	RootComponent = Sheet;
	Sheet->SetStaticMesh(Flat.Object);
	Sheet->SetMaterial(0, Look.Object);
	Sheet->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Sheet->SetCastShadow(false);
	Sheet->SetAffectDistanceFieldLighting(false);
	Sheet->SetAffectDynamicIndirectLighting(false);
	Sheet->SetVisibleInRayTracing(false);
	Sheet->SetTranslucentSortPriority(-7); // over the moon and its burst, and behind smoke and fire
	Sheet->SetVisibility(false);
	Speaker = CreateDefaultSubobject<UKraterSpeaker>(TEXT("Speaker")); // so far away it would be nowhere, so it is in the player's ears
	Speaker->SetupAttachment(RootComponent);
}

void AKraterStar::BeginPlay()
{
	Super::BeginPlay();
	Sheet->GetMaterial(0)->EnsureIsComplete(); // or the editor would draw a grey square, while it still readies the shaders
	Paint = Sheet->CreateDynamicMaterialInstance(0);
	Paint->SetScalarParameterValue(TEXT("Room"), StarRoom);
}

TOptional<FVector> AKraterStar::GetWay(const AKraterGameState& Crew)
{
	return Crew.Star.GetJoin(Crew.GetServerWorldTimeSeconds(), *GetDefault<UKraterTuning>()) >= 1 ? GetPlace(Crew, 1).GetSafeNormal() : TOptional<FVector>();
}

FVector AKraterStar::GetRest(const AKraterGameState& Crew)
{
	return GetPlace(Crew, 1);
}

bool AKraterStar::IsSeen() const
{
	return Sheet->IsVisible();
}

void AKraterStar::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const double Now = Crew.GetServerWorldTimeSeconds();
	const float Age = Crew.Star.GetBurst(Now, Tune) - FKraterStarWork::Still, Left = Tune.StarWaits + Tune.StarJoins - Age;
	const APlayerCameraManager* Eyes = UGameplayStatics::GetPlayerCameraManager(this, 0);
	const bool bSeen = Age > 0 && !(Eyes && (FKraterMazeShape::Holds(Eyes->GetCameraLocation()) || FKraterMoonPlace::Holds(Eyes->GetCameraLocation())));
	Sheet->SetVisibility(bSeen);
	if (LastLeft > StarHeard && Left <= StarHeard && Left > StarHeard - 1) // not when it was long ago, as in a save
	{
		Speaker->Play(EKraterSound::StarBorn);
	}
	if (LastLeft > 0 && Left <= 0 && Left > -1)
	{
		const APlayerController* Player = GetWorld()->GetFirstPlayerController();
		if (AKraterDigger* Own = Player ? Cast<AKraterDigger>(Player->GetPawn()) : nullptr)
		{
			Own->Say(TEXT("Işığı aşağı indir"), false, 8);
		}
	}
	LastLeft = Left;
	if (!bSeen)
	{
		return;
	}
	const float Join = Crew.Star.GetJoin(Now, Tune);
	const FVector Middle = AKraterMoon::GetMiddle(Crew);
	const FRotationMatrix Eye(Middle.Rotation());
	const double Unit = GetHalfMoon(Crew);
	Sheet->SetWorldTransform(FTransform(FRotationMatrix::MakeFromZX(-Eye.GetScaledAxis(EAxis::X), Eye.GetScaledAxis(EAxis::Y)).ToQuat(), GetPlace(Crew, Join), FVector(2 * Unit * StarRoom / 100)));
	Paint->SetScalarParameterValue(TEXT("Join"), Join);
	Paint->SetScalarParameterValue(TEXT("Show"), FMath::SmoothStep(1.f, 5.f, Age)); // it comes out of the flash as that goes down
	Paint->SetScalarParameterValue(TEXT("Day"), 0.45f * Crew.GetDay().Light); // more would leave none of its gold
	Paint->SetScalarParameterValue(TEXT("Pulse"), Left > 0 ? 0 : FMath::Exp(0.7f * Left));
}
