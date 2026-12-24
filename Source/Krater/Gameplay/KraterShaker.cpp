#include "KraterShaker.h"
#include "KraterDigger.h"
#include "KraterDust.h"
#include "KraterGameState.h"
#include "KraterGround.h"
#include "KraterSpeaker.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// Where make_shaker.py put things: how far the weight rises on its rails, in metres, and the lamps up the side
	constexpr double WeightRise = 1.05;
	constexpr int32 LampCount = 4;
	/** Voxels of firm ground that are worth a strike. */
	constexpr int32 LeastFirm = 40;
}

AKraterShaker::AKraterShaker()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> FrameModel(TEXT("/Game/Krater/Machines/SM_ShakerFrame.SM_ShakerFrame"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> WeightModel(TEXT("/Game/Krater/Machines/SM_ShakerWeight.SM_ShakerWeight"));
	const auto Add = [this](const TCHAR* Name, UStaticMesh* Model)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(RootComponent);
		Part->SetStaticMesh(Model);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return Part;
	};
	Frame = Add(TEXT("Frame"), FrameModel.Object);
	Weight = Add(TEXT("Weight"), WeightModel.Object);
	constexpr double Half = FKraterShakerStand::Half;
	UKraterShapes::AddWalls(this, { FBox(FVector(-Half, -Half, 0), FVector(Half, Half, FKraterShakerStand::Tall)) });
	Speaker = CreateDefaultSubobject<UKraterSpeaker>(TEXT("Speaker"));
	Speaker->SetupAttachment(RootComponent);
	Speaker->SetRelativeLocation(FVector(0, 0, 80));
	Speaker->SetReach(3, 40);
}

void AKraterShaker::BeginPlay()
{
	Super::BeginPlay();
	Ground = Cast<AKraterGround>(UGameplayStatics::GetActorOfClass(this, AKraterGround::StaticClass()));
	for (int32 N = 0; N < LampCount; N++)
	{
		Lamps.Add(CastChecked<UMaterialInstanceDynamic>(UKraterShapes::Paint(this, FColor::FromHex("ffb347"), 0, 0.5f)));
		Frame->SetMaterial(N + 1, Lamps[N]); // the materials of a model after its first are for the game to colour
	}
}

void AKraterShaker::Place(const FKraterShakerStand& NewStand)
{
	Stand = NewStand;
	SetActorLocationAndRotation(Stand.Foot * 100, FRotator(Stand.Lean.X, 0, -Stand.Lean.Y));
}

void AKraterShaker::Start(const FKraterShakerStand& NewStand)
{
	Place(NewStand);
	SetActorTickEnabled(true);
}

void AKraterShaker::Preview(const FKraterShakerStand& NewStand, bool bCanStand)
{
	Place(NewStand);
	Sketch.Show(this, bCanStand, Ground->GetField(), Stand.Foot, GetPower().Radius);
}

FKraterShakerPower AKraterShaker::GetPower() const
{
	return FKraterShakerPower::At(GetWorld()->GetGameStateChecked<AKraterGameState>()->Upgrades.Level[EKraterUpgrade::Shaker], *GetDefault<UKraterTuning>());
}

bool AKraterShaker::IsInReach(const FVector& Place) const
{
	return FVector::Dist2D(Place, GetActorLocation()) < 210 && Place.Z > GetActorLocation().Z - 100 && Place.Z < GetActorLocation().Z + 350;
}

bool AKraterShaker::IsAboveSomebody() const
{
	for (TActorIterator<AKraterDigger> It(GetWorld()); It; ++It)
	{
		const FVector Away = It->GetActorLocation() - GetActorLocation();
		if (FVector2D(Away).GetAbsMax() < (FKraterShakerStand::Half + 0.28) * 100 && Away.Z < 60 && Away.Z > -500) // not one who leans against its side
		{
			return true;
		}
	}
	return false;
}

void AKraterShaker::Settle(float DeltaSeconds)
{
	UntilSettle -= DeltaSeconds;
	if (bSettled && UntilSettle > 0)
	{
		return;
	}
	UntilSettle = 0.2f;
	FKraterShakerStand Next = FKraterShakerStand::On(Ground->GetField(), Stand.Foot);
	Next.Foot.Z = FMath::Min(Next.Foot.Z, Stand.Foot.Z);
	bSettled = (Stand.Foot.Z - Next.Foot.Z < 0.01 && Next.Lean.Equals(Stand.Lean, 0.5)) || IsAboveSomebody(); // it hangs on until they have stepped aside
	if (bSettled)
	{
		Fall = 0;
		return;
	}
	Fall = FMath::Min(8.0, Fall + 12 * DeltaSeconds);
	const double Way = Fall * DeltaSeconds;
	if (Stand.Foot.Z - Next.Foot.Z <= Way)
	{
		if (Fall > 1.5)
		{
			Speaker->Play(EKraterSound::Build, FMath::Min(1.0, Fall / 5), 0.8f);
		}
		Fall = 0;
	}
	else
	{
		Next.Foot.Z = Stand.Foot.Z - Way;
	}
	Next.Lean = FMath::Vector2DInterpConstantTo(Stand.Lean, Next.Lean, DeltaSeconds, 40);
	Place(Next);
}

void AKraterShaker::Strike(const FKraterShakerPower& Power)
{
	Ground->Loosen(Stand.Foot, Power.Radius, Power.MaxLayer);
	Speaker->Play(EKraterSound::Strike);
	const FKraterField& Field = Ground->GetField();
	constexpr int32 Bursts = 12;
	for (int32 N = 0; N < Bursts; N++) // dust jumps out of the cracks, most of it near the foot
	{
		const FVector2D Way = FVector2D(N % 2 ? Power.Radius * 0.75 : 1.0, 0).GetRotated(N * 360.0 / Bursts);
		const FVector Near = Stand.Foot + FVector(Way, 0), At(FVector2D(Near), Field.TopAt(Near.X, Near.Y, Stand.Foot.Z + 1));
		if (Stand.Foot.Z - At.Z < 3)
		{
			Ground->GetDust()->Spray.Burst(Ground->GetActorTransform().TransformPosition(At * 100), Ground->GetSlope(At), Ground->GetColour(At), N % 2 ? 0.1f : 0.35f);
		}
	}
	for (TActorIterator<AKraterDigger> It(GetWorld()); It; ++It)
	{
		It->Jolt(1 - FVector::Distance(It->GetActorLocation(), GetActorLocation()) / 1600);
	}
}

void AKraterShaker::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const double Seconds = FMath::Clamp(DeltaSeconds, 0.001f, 0.1f);
	const FKraterShakerPower Power = GetPower();
	Settle(Seconds);
	const auto HasWork = [&] { return bSettled && Ground->GetField().CountFirm(Stand.Foot, Power.Radius, Power.MaxLayer) >= LeastFirm; };
	const double Was = Work.Weight;
	if (Work.Run(Seconds, Power, HasWork))
	{
		Strike(Power);
	}
	const bool bWinds = !Work.bFalls && Work.Weight > Was;
	Speaker->Run(EKraterSound::Winch, bWinds ? 0.3f : 0, 0.55f + 0.25f * Work.Weight);
	Weight->SetRelativeLocation(FVector(0, 0, Work.Weight * WeightRise * 100));
	const float Blink = 0.5f + 0.5f * FMath::Sin(GetWorld()->GetTimeSeconds() * 4);
	for (int32 N = 0; N < LampCount; N++)
	{
		const float Lit = Work.bWaits ? Blink : FMath::Clamp(Work.Weight * LampCount - N, 0.0, 1.0);
		Lamps[N]->SetScalarParameterValue(TEXT("EmissiveStrength"), 0.15f + 7 * Lit);
	}
}
