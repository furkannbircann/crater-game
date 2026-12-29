#include "KraterLaser.h"
#include "KraterBeam.h"
#include "KraterDigger.h"
#include "KraterDust.h"
#include "KraterGameState.h"
#include "KraterGround.h"
#include "KraterLumps.h"
#include "KraterNestWork.h"
#include "KraterSpeaker.h"
#include "KraterTuning.h"
#include "KraterUpgrades.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** How high the satellite hangs, how much bigger than its model it is, how far under its middle its lens is, and how far off it comes from, in centimetres. */
	constexpr double OrbitHigh = 11000, OrbitBig = 1.6, OrbitLens = 199 * OrbitBig, OrbitFar = 42000;
	/** How near the post one has to be, from the side, in centimetres. */
	constexpr double LaserReach = 560;
	const FColor SunGlow = FColor::FromHex("ffa21a");
}

AKraterLaser::AKraterLaser()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PostModel(TEXT("/Game/Krater/Machines/SM_LaserPost.SM_LaserPost"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SatelliteModel(TEXT("/Game/Krater/Machines/SM_Satellite.SM_Satellite"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Glow(TEXT("/Game/Krater/Effects/M_SkyLight.M_SkyLight"));
	Haze = Glow.Object;
	Bulk = FKraterLaserWork::Bulk();
	Post = AddPart(TEXT("Post"), PostModel.Object);
	Satellite = AddPart(TEXT("Satellite"), SatelliteModel.Object);
	Satellite->SetRelativeScale3D(FVector(OrbitBig));
	Column = AddPart(TEXT("Column"), UKraterShapes::GetForm(FKraterShape::Cylinder));
	for (UStaticMeshComponent* Part : { Satellite.Get(), Column.Get() })
	{
		Part->SetUsingAbsoluteLocation(true);
		Part->SetUsingAbsoluteRotation(true);
		Part->SetUsingAbsoluteScale(true);
		Part->SetCastShadow(false);
		Part->SetVisibility(false);
	}
	Beam = CreateDefaultSubobject<UKraterBeam>(TEXT("Beam"));
	Beam->SetupAttachment(RootComponent);
	Speaker->SetReach(7, 85);
	UKraterShapes::AddWalls(this, { FBox(FVector(-0.20, -0.20, 0), FVector(0.20, 0.20, Bulk.Tall)) });
}

void AKraterLaser::BeginPlay()
{
	Super::BeginPlay();
	const auto Lit = [this](UStaticMeshComponent* Part)
	{
		UMaterialInstanceDynamic* Paint = CastChecked<UMaterialInstanceDynamic>(UKraterShapes::Paint(this, SunGlow, 1, 0.3f));
		Paint->SetVectorParameterValue(TEXT("BaseColorFactor"), FLinearColor(SunGlow) * 0.06f); // dark, or the sun lights it
		Part->SetMaterial(1, Paint); // the materials of a model after its first are for the game to colour
		return Paint;
	};
	Glass = Lit(Post);
	Lens = Lit(Satellite);
	ColumnPaint = UMaterialInstanceDynamic::Create(Haze, this);
	ColumnPaint->SetScalarParameterValue(TEXT("Soft"), 1.3f);
	ColumnPaint->SetScalarParameterValue(TEXT("Size"), 13);
	ColumnPaint->SetScalarParameterValue(TEXT("Flow"), 2.4f); // up, as it takes the ground along
	ColumnPaint->SetScalarParameterValue(TEXT("Break"), 0.7f);
	ColumnPaint->SetScalarParameterValue(TEXT("Fade"), 0);
	Column->SetMaterial(0, ColumnPaint);
}

FKraterLaserPower AKraterLaser::GetPower() const
{
	return FKraterLaserPower::At(GetWorld()->GetGameStateChecked<AKraterGameState>()->Upgrades.Level[EKraterUpgrade::Laser], *GetDefault<UKraterTuning>());
}

bool AKraterLaser::IsInReach(const FVector& Place) const
{
	return !IsHeld() && FVector::Dist2D(Place, GetActorLocation()) < LaserReach && Place.Z > GetActorLocation().Z - 100;
}

FKraterPlan AKraterLaser::PlanMove(const FKraterSite& Site, const FVector& Aim, const FVector& Player) const
{
	FKraterPlan Plan = Site.PlaceLaser(Ground->GetField(), Aim, Player);
	Plan.Problem = Plan.Problem || FKraterNestWork::IsOpen(Ground->GetField(), Plan.Stand.Foot) ? Plan.Problem : TEXT("Üstü kapalı: dron buraya inemez");
	return Plan;
}

void AKraterLaser::Leave()
{
	Super::Leave();
	Work.Start(GetClock());
}

bool AKraterLaser::IsClear() const
{
	for (TActorIterator<AKraterDigger> It(GetWorld()); It; ++It)
	{
		if (FVector::Dist2D(It->GetActorLocation(), GetActorLocation()) < (FKraterLaserWork::Shaft + FKraterLaserWork::Clear) * 100)
		{
			return false;
		}
	}
	return true;
}

void AKraterLaser::Start(const FKraterStand& NewStand)
{
	Super::Start(NewStand);
	if (!IsTold())
	{
		Work.Start(GetClock());
	}
	Beam->Dress(FKraterBeamLook::Orbit());
}

void AKraterLaser::Preview(const FKraterStand& NewStand, bool bCanStand)
{
	Place(NewStand);
	Sketch.Show(this, bCanStand, Ground->GetField(), Stand.Foot, FKraterLaserWork::Shaft);
}

void AKraterLaser::Sell(const FKraterLoad& Load)
{
	GetWorld()->GetGameStateChecked<AKraterGameState>()->Sell(Load); // the satellite pays what the furnace would
}

void AKraterLaser::Halt(bool bOn)
{
	Super::Halt(bOn);
	Column->SetHiddenInGame(bOn);
	Beam->SetHiddenInGame(bOn, true);
}

void AKraterLaser::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Seconds = FMath::Clamp(DeltaSeconds, 0.001f, 0.1f);
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const FKraterLaserPower Power = GetPower();
	Wind(DeltaSeconds);
	Settle(Seconds, 1.5);
	if (!IsTold())
	{
		FKraterBite Bite;
		if (!IsHeld() && Work.Run(GetClock(), Ground->GetField(), Stand.Foot, Power, IsClear(), Tune, Bite)) // in a friend's game the ground itself shows the dust of a bite
		{
			const FKraterBiteResult Result = Ground->Dig(Bite);
			Work.Take(Result, Power);
			if (Result.Volume > 0.03)
			{
				Ground->GetDust()->Spray.Burst(Ground->GetActorTransform().TransformPosition(Bite.Center * 100), FVector::UpVector, Ground->GetColour(Bite.Center - FVector(0, 0, 1)), 0.9f);
			}
		}
		if (const FKraterLoad Load = Work.Sell(GetClock(), Tune); Load.Kg > 0)
		{
			Sell(Load);
		}
	}
	if (Work.State != Known)
	{
		Known = Work.State;
		if (Known == FKraterLaserWork::Aims)
		{
			Speaker->Play(EKraterSound::OrbitAim);
		}
	}

	// The satellite comes over the edge of the crater and stays over the post
	const FVector Foot = GetActorLocation();
	const double Clock = GetClock(), Left = Work.State == FKraterLaserWork::Comes ? FMath::Clamp(1 - (Clock - Work.Began) / Tune.LaserCome, 0.0, 1.0) : 0;
	const FVector Orbit = FVector(Foot.X, Foot.Y, OrbitHigh) + FVector(0.5, 0.85, 0.12) * OrbitFar * FMath::Pow(Left, 2.2);
	Satellite->SetVisibility(true);
	Satellite->SetWorldLocationAndRotation(Orbit, FRotator(0, 25 + 60 * Left + FMath::Sin(Clock * 0.11) * 8, 0));

	const bool bCuts = Work.State == FKraterLaserWork::Cuts, bAims = Work.State == FKraterLaserWork::Aims;
	Going = FMath::FInterpTo(Going, bCuts ? 1.f : 0.f, Seconds, bCuts ? 5.f : 8.f);
	const float Wakes = bAims ? FMath::Clamp((Clock - Work.Began) / Tune.LaserAim, 0.0, 1.0) : Going;
	Glass->SetScalarParameterValue(TEXT("EmissiveStrength"), 1.5f + 9 * Wakes);
	Lens->SetScalarParameterValue(TEXT("EmissiveStrength"), 4 + 40 * Wakes);

	// A thin light finds the post first; then the beam itself is there
	const FVector Eye = Orbit - FVector(0, 0, OrbitLens);
	const double Wide = bAims ? 0.25 + 0.35 * Wakes : FKraterLaserWork::Shaft * 2 * FMath::Max(0.1f, Going), Pulse = 1 + 0.05 * FMath::Sin(Clock * 23) + 0.03 * FMath::Sin(Clock * 41);
	const float Strength = bAims ? 0.6f + 1.4f * Wakes : 0.45f * Going * float(Pulse);
	Column->SetVisibility(Strength > 0.004f);
	if (Strength > 0.004f)
	{
		const double Low = Foot.Z - 60;
		Column->SetWorldTransform(FTransform(FQuat::Identity, FVector(Foot.X, Foot.Y, (Eye.Z + Low) / 2), FVector(Wide, Wide, (Eye.Z - Low) / 100)));
		ColumnPaint->SetVectorParameterValue(TEXT("Colour"), FLinearColor(SunGlow) * Strength);
	}
	const FVector2D Sweep = FKraterLaserWork::GetSweep(Clock) * 100;
	const FVector2D Spot = (FVector2D(Foot) + Sweep) / 100;
	Beam->Fire(bCuts, Eye, FVector(Spot * 100, bCuts ? Ground->GetField().TopAt(Spot.X, Spot.Y) * 100 : Foot.Z), Seconds);
	UntilLump -= Seconds;
	if (bCuts && Going > 0.5f && UntilLump <= 0) // the ground goes up the beam
	{
		UntilLump = 0.035f;
		const FVector2D Some = FVector2D(FKraterLaserWork::Shaft * 80 * FMath::Sqrt(FMath::FRand()), 0).GetRotated(FMath::FRandRange(0.0, 360.0));
		const FVector From = Foot + FVector(Some, 10);
		Ground->GetLumps()->Throw(From, From + FVector(-Some.X * 0.4, -Some.Y * 0.4, FMath::FRandRange(500.0, 1100.0)), 0, 0);
	}
	Speaker->Run(EKraterSound::OrbitBeam, Going > 0.02f ? Going * (1 + 0.06f * FMath::Sin(Clock * 0.7)) : 0, 0.85f + 0.15f * Going);
}
