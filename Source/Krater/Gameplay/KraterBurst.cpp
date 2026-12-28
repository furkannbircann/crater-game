#include "KraterBurst.h"
#include "KraterDigger.h"
#include "KraterGameState.h"
#include "KraterGround.h"
#include "KraterMazeShape.h"
#include "KraterMoon.h"
#include "KraterMoonPlace.h"
#include "KraterSpeaker.h"
#include "KraterTuning.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** How many times as wide as the moon the sheet with the ring of light is. */
	constexpr float WaveRoom = 6.5f;
	/** Seconds after the flash until its light on the ground, and until the ring and its dust are gone. */
	constexpr float FlashLasts = 3.5f, WaveLasts = 26;
}

AKraterBurst::AKraterBurst()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Flat(TEXT("/Engine/BasicShapes/Plane.Plane"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Stone(TEXT("/Game/Krater/Machines/SM_MoonBoulder.SM_MoonBoulder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Ring(TEXT("/Game/Krater/Effects/M_MoonWave.M_MoonWave"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Rock(TEXT("/Game/Krater/Effects/M_MoonShard.M_MoonShard"));
	const auto Bare = [this](UStaticMeshComponent* Part, UStaticMesh* Model, UMaterialInterface* Paint)
	{
		Part->SetupAttachment(RootComponent);
		Part->SetStaticMesh(Model);
		Part->SetMaterial(0, Paint);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCastShadow(false);
		Part->SetAffectDistanceFieldLighting(false);
		Part->SetVisibleInRayTracing(false);
		Part->SetVisibility(false);
	};
	Wave = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Wave"));
	Bare(Wave, Flat.Object, Ring.Object);
	Wave->SetTranslucentSortPriority(-8); // over the moon, and behind smoke and fire
	Pieces = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Pieces"));
	Pieces->SetNumCustomDataFloats(3);
	Bare(Pieces, Stone.Object, Rock.Object);
	Flash = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Flash"));
	Flash->SetupAttachment(RootComponent);
	Flash->SetMobility(EComponentMobility::Movable);
	Flash->SetAtmosphereSunLight(false);
	Flash->SetLightColor(FLinearColor(1.f, 0.93f, 0.82f));
	Flash->SetVisibility(false);
	Speaker = CreateDefaultSubobject<UKraterSpeaker>(TEXT("Speaker")); // so far away it would be nowhere, so it is in the player's ears
	Speaker->SetupAttachment(RootComponent);
}

void AKraterBurst::BeginPlay()
{
	Super::BeginPlay();
	Pieces->GetMaterial(0)->EnsureIsComplete();
	Wave->GetMaterial(0)->EnsureIsComplete(); // or the editor would draw a grey square, while it still readies the shaders
	WavePaint = Wave->CreateDynamicMaterialInstance(0);
	WavePaint->SetScalarParameterValue(TEXT("Room"), WaveRoom);
	PiecePaint = Pieces->CreateDynamicMaterialInstance(0);
	Half = Pieces->GetStaticMesh()->GetBounds().BoxExtent.GetMax();
	Shards = FKraterShard::Make();
	Places.Init(FTransform(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector), Shards.Num());
	Pieces->AddInstances(Places, false);
}

int32 AKraterBurst::GetPieces() const
{
	return Pieces->IsVisible() ? Pieces->GetInstanceCount() : 0;
}

void AKraterBurst::PaintPieces()
{
	const FKraterMoonWork& Moon = GetWorld()->GetGameStateChecked<AKraterGameState>()->Moon;
	for (int32 N = 0; N < Shards.Num(); N++)
	{
		const FLinearColor Paint = AKraterGround::GetPaint(Moon.LayerAt(Shards[N].Share));
		Pieces->SetCustomData(N, { Paint.R, Paint.G, Paint.B }, N == Shards.Num() - 1);
	}
}

void AKraterBurst::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const double Now = Crew.GetServerWorldTimeSeconds();
	const float Seconds = Crew.Star.GetBurst(Now, Tune), Age = Seconds - FKraterStarWork::Still;
	Tell(Seconds, DeltaSeconds);
	Last = Seconds;
	const APlayerCameraManager* Eyes = UGameplayStatics::GetPlayerCameraManager(this, 0);
	const bool bThere = !(Eyes && (FKraterMazeShape::Holds(Eyes->GetCameraLocation()) || FKraterMoonPlace::Holds(Eyes->GetCameraLocation())));
	const bool bWave = bThere && Seconds > 0 && Age < WaveLasts, bPieces = bThere && Age >= 0 && Age < FKraterShard::Lasts, bFlash = bThere && Age >= 0 && Age < FlashLasts;
	Wave->SetVisibility(bWave);
	Pieces->SetVisibility(bPieces);
	Flash->SetVisibility(bFlash);
	bPainted = bPainted && Seconds > 0; // the cheat gives a new moon, of other ground
	if (!bWave && !bPieces)
	{
		return;
	}
	const float Sunk = Crew.Ring.GetSink(Now, Tune);
	const FVector Middle = AKraterMoon::GetMiddle(Sunk);
	const FRotator Way = Middle.Rotation();
	const FRotationMatrix Eye(Way);
	const double Unit = Middle.Size() * FMath::Tan(FMath::DegreesToRadians(AKraterMoon::GetFullWidth(Crew, Sunk) / 2)); // half as wide as the moon
	const FKraterDay Day = Crew.GetDay();
	const FVector ToSun = -FRotator(-Day.Height, Day.Heading, 0).Vector();
	Wave->SetWorldTransform(FTransform(FRotationMatrix::MakeFromZX(-Eye.GetScaledAxis(EAxis::X), Eye.GetScaledAxis(EAxis::Y)).ToQuat(), Middle * 0.999, FVector(2 * Unit * WaveRoom / 100)));
	WavePaint->SetScalarParameterValue(TEXT("Age"), Age);
	WavePaint->SetScalarParameterValue(TEXT("Day"), Day.Light);
	if (bFlash)
	{
		Flash->SetWorldRotation(FRotator(-34, Way.Yaw + 180, 0)); // from higher up than it is, or the crater's wall would keep the camp dark
		Flash->SetIntensity(FMath::Lerp(9.f, 32.f, Day.Light) * FMath::Clamp(Age / 0.06f, 0.f, 1.f) * FMath::Exp(-1.7f * Age));
	}
	if (bPieces)
	{
		if (!bPainted)
		{
			PaintPieces();
			bPainted = true;
		}
		for (int32 N = 0; N < Shards.Num(); N++)
		{
			const FTransform At = Shards[N].At(Age);
			Places[N] = FTransform(At.GetRotation(), Middle + Way.RotateVector(At.GetLocation()) * Unit, At.GetScale3D() * Unit / Half);
		}
		Pieces->BatchUpdateInstancesTransforms(0, Places, true, true, true);
		PiecePaint->SetVectorParameterValue(TEXT("Sun"), FLinearColor(ToSun));
		PiecePaint->SetVectorParameterValue(TEXT("Middle"), FLinearColor(Middle.GetSafeNormal()));
		PiecePaint->SetScalarParameterValue(TEXT("Day"), Day.Light);
		PiecePaint->SetScalarParameterValue(TEXT("Hot"), FMath::Exp(-0.35f * Age));
	}
}

void AKraterBurst::Tell(float Seconds, float DeltaSeconds)
{
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	AKraterDigger* Own = Player ? Cast<AKraterDigger>(Player->GetPawn()) : nullptr;
	const AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const float Before = -GetDefault<UKraterTuning>()->BurstWaits, Still = FKraterStarWork::Still, Age = Seconds - Still;
	if (!Own || Seconds < Before)
	{
		return;
	}
	const auto Comes = [this, Seconds](float At) { return Last < At && Seconds >= At && Seconds < At + 1; }; // not when it was long ago, as in a save
	if (Comes(Before + 0.8f)) // when the light of the ring is out of the eyes
	{
		Own->Say(TEXT("Ay patlıyor: göğe bak!"), true, 5);
	}
	if (Comes(0))
	{
		Speaker->Play(EKraterSound::MoonBurst);
	}
	const float Quiet = Seconds < 0 || Age > 0.1f ? 1 : FMath::Lerp(1.f, 0.35f, FMath::SmoothStep(0.f, 1.f, Seconds));
	Own->Hush(Crew.Star.State == FKraterStarWork::Empty ? Quiet : 1);
	if (Age >= 0 && Age < 3)
	{
		Own->Jolt(0.75f * FMath::Exp(-1.3f * Age));
	}
}
