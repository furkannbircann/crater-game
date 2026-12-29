#include "KraterShaker.h"
#include "KraterBore.h"
#include "KraterDigger.h"
#include "KraterDust.h"
#include "KraterGameState.h"
#include "KraterGround.h"
#include "KraterNestWork.h"
#include "KraterSite.h"
#include "KraterSpeaker.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// Where make_shaker.py put things: how far the weight rises on its rails, in metres, and the lamps up the side
	constexpr double WeightRise = 1.05;
	constexpr int32 ShakerLamps = 4;
	/** Voxels of firm ground that are worth a strike. */
	constexpr int32 LeastFirm = 40;
}

AKraterShaker::AKraterShaker()
{
	Bulk = FKraterShakerWork::Bulk();
	static ConstructorHelpers::FObjectFinder<UStaticMesh> FrameModel(TEXT("/Game/Krater/Machines/SM_ShakerFrame.SM_ShakerFrame"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> WeightModel(TEXT("/Game/Krater/Machines/SM_ShakerWeight.SM_ShakerWeight"));
	Frame = AddPart(TEXT("Frame"), FrameModel.Object);
	Weight = AddPart(TEXT("Weight"), WeightModel.Object);
	UKraterShapes::AddWalls(this, { FBox(FVector(-Bulk.Half, -Bulk.Half, 0), FVector(Bulk.Half, Bulk.Half, Bulk.Tall)) });
}

void AKraterShaker::BeginPlay()
{
	Super::BeginPlay();
	Wire(Frame, ShakerLamps);
	Shown = Work;
}

void AKraterShaker::Preview(const FKraterStand& NewStand, bool bCanStand)
{
	Place(NewStand);
	Sketch.Show(this, bCanStand, Ground->GetField(), Stand.Foot, GetPower().Radius);
}

FKraterShakerPower AKraterShaker::GetPower() const
{
	return FKraterShakerPower::At(GetWorld()->GetGameStateChecked<AKraterGameState>()->Upgrades.Level[EKraterUpgrade::Shaker], *GetDefault<UKraterTuning>());
}

bool AKraterShaker::IsHeld() const
{
	const AKraterBore* Carrier = GetCarrier();
	return Carrier ? Carrier->IsHeld() : Super::IsHeld();
}

bool AKraterShaker::IsStuck() const
{
	const FKraterShakerPower Power = GetPower();
	return Work.bWaits && !GetCarrier() && Ground->GetField().LayerAt(Stand.Foot - FVector(0, 0, Power.Radius)) > Power.MaxLayer;
}

FKraterPlan AKraterShaker::PlanMove(const FKraterSite& Site, const FVector& Aim, const FVector& Player) const
{
	const FKraterField& Field = Ground->GetField();
	const FKraterShakerPower Power = GetPower();
	const double Whole = UE_DOUBLE_TWO_PI / 3 * FMath::Cube(Power.Radius / FKraterField::Cell); // the voxels of the half ball under its foot
	FKraterPlan Plan = Site.PlaceShaker(Field, Aim, Player);
	Plan.Problem = Plan.Problem ? Plan.Problem
		: !FKraterNestWork::IsOpen(Field, Plan.Stand.Foot) ? TEXT("Üstü kapalı: dron buraya inemez")
		: Field.CountFirm(Plan.Stand.Foot, Power.Radius, Power.MaxLayer) < Whole * 0.6 ? TEXT("Burası zaten gevşek") : nullptr;
	return Plan;
}

const AKraterBore* AKraterShaker::GetCarrier() const
{
	if (Carried.IsValid() && Carried->IsHeld())
	{
		return Carried.Get();
	}
	for (const AKraterBore* Bore : GetWorld()->GetGameStateChecked<AKraterGameState>()->Bores)
	{
		if (FKraterSite::IsOver(Bore->GetStand().Foot, FVector2D(Stand.Foot)) && FMath::Abs(Bore->GetStand().Foot.Z + FKraterBoreWork::Bulk().Tall - Stand.Foot.Z) < 1)
		{
			return Bore;
		}
	}
	return nullptr;
}

FVector AKraterShaker::GetWorkPlace() const
{
	const AKraterBore* Carrier = GetCarrier();
	return Carrier ? Carrier->GetStand().Foot : Stand.Foot;
}

void AKraterShaker::Strike(const FKraterShakerPower& Power)
{
	const FVector Foot = GetWorkPlace();
	if (!IsTold())
	{
		Ground->Loosen({ Foot, float(Power.Radius), Power.MaxLayer });
	}
	Speaker->Play(EKraterSound::Strike);
	const FKraterField& Field = Ground->GetField();
	constexpr int32 Bursts = 12;
	for (int32 N = 0; N < Bursts; N++) // dust jumps out of the cracks, most of it near the foot
	{
		const FVector2D Way = FVector2D(N % 2 ? Power.Radius * 0.75 : 1.0, 0).GetRotated(N * 360.0 / Bursts);
		const FVector Near = Foot + FVector(Way, 0), At(FVector2D(Near), Field.TopAt(Near.X, Near.Y, Foot.Z + 1));
		if (Foot.Z - At.Z < 3)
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
	const AKraterBore* Carrier = GetCarrier();
	Carried = Carrier;
	if (Carrier && Carrier->IsHeld())
	{
		bSettled = false; // the drill takes it along
	}
	else if (Carrier)
	{
		Place(Carrier->GetDeck());
		bSettled = true;
	}
	else
	{
		Settle(Seconds, 8);
	}
	FKraterShakerWork& Now = IsTold() ? Shown : Work;
	if (Now.Falls != Work.Falls)
	{
		Now.Fall();
		Now.Falls = Work.Falls;
	}
	const auto HasWork = [&] { return !IsTold() && bSettled && Ground->GetField().CountFirm(GetWorkPlace(), float(Power.Radius), Power.MaxLayer) >= LeastFirm; };
	const double Was = Now.Weight;
	if (Now.Run(Seconds, Power, HasWork))
	{
		Strike(Power);
	}
	const bool bWinds = !Now.bFalls && Now.Weight > Was;
	Speaker->Run(EKraterSound::Winch, bWinds ? 0.3f : 0, 0.55f + 0.25f * Now.Weight);
	Weight->SetRelativeLocation(FVector(0, 0, Now.Weight * WeightRise * 100));
	Shine(Now.Weight, Work.bWaits);
}
