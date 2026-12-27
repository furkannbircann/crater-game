#include "KraterBore.h"
#include "KraterDigger.h"
#include "KraterDust.h"
#include "KraterGameState.h"
#include "KraterGround.h"
#include "KraterLumps.h"
#include "KraterNest.h"
#include "KraterShaker.h"
#include "KraterSpeaker.h"
#include "Algo/AnyOf.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// Where make_bore.py put things, in metres: where the boom hangs, how far the head can slide out of it, and how far its middle is in front of the arm
	const FVector Pivot(0.62, 0, 0.84);
	constexpr double Shortest = 0.92, Longest = 2, HeadMiddle = 0.2;
	/** The arm dips no further, or it would run into the skirt. */
	constexpr double MostDip = 43, LeastDip = -35;
	constexpr int32 BoreLamps = 4;
}

AKraterBore::AKraterBore()
{
	Bulk = FKraterBoreWork::Bulk();
	static ConstructorHelpers::FObjectFinder<UStaticMesh> BodyModel(TEXT("/Game/Krater/Machines/SM_BoreBody.SM_BoreBody"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> TurretModel(TEXT("/Game/Krater/Machines/SM_BoreTurret.SM_BoreTurret"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CrownModel(TEXT("/Game/Krater/Machines/SM_BoreCrown.SM_BoreCrown"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> BoomModel(TEXT("/Game/Krater/Machines/SM_BoreBoom.SM_BoreBoom"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ArmModel(TEXT("/Game/Krater/Machines/SM_BoreArm.SM_BoreArm"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> HeadModel(TEXT("/Game/Krater/Machines/SM_BoreHead.SM_BoreHead"));
	Body = AddPart(TEXT("Body"), BodyModel.Object);
	Crown = AddPart(TEXT("Crown"), CrownModel.Object);
	Turret = AddPart(TEXT("Turret"), TurretModel.Object);
	Boom = AddPart(TEXT("Boom"), BoomModel.Object, Turret);
	Boom->SetRelativeLocation(Pivot * 100);
	Arm = AddPart(TEXT("Arm"), ArmModel.Object, Boom);
	Head = AddPart(TEXT("Head"), HeadModel.Object, Arm);
	Pose(0);
	constexpr double Wall = 0.75; // as wide as the deck: the arm has none, so that it pushes nobody around
	UKraterShapes::AddWalls(this, { FBox(FVector(-Wall, -Wall, 0), FVector(Wall, Wall, Bulk.Tall)) });
}

void AKraterBore::BeginPlay()
{
	Super::BeginPlay();
	Wire(Body, BoreLamps);
}

FKraterBorePower AKraterBore::GetPower() const
{
	return FKraterBorePower::At(GetWorld()->GetGameStateChecked<AKraterGameState>()->Upgrades.Level[EKraterUpgrade::Bore], *GetDefault<UKraterTuning>());
}

void AKraterBore::Place(const FKraterStand& NewStand)
{
	Super::Place(NewStand);
	Body->SetRelativeRotation(FRotator(0, Stand.Face - 90, 0)); // its gauge looks along Y
}

void AKraterBore::Preview(const FKraterStand& NewStand, bool bCanStand)
{
	Place(NewStand);
	Sketch.Show(this, bCanStand, Ground->GetField(), Stand.Foot, FKraterBoreWork::Ring + GetPower().Radius);
}

FKraterStand AKraterBore::GetDeck() const
{
	FKraterStand Deck = Stand;
	Deck.Foot = GetActorTransform().TransformPosition(FVector(0, 0, Bulk.Tall * 100)) / 100;
	return Deck;
}

AKraterShaker* AKraterBore::GetRider() const
{
	const TObjectPtr<AKraterShaker>* Found = GetWorld()->GetGameStateChecked<AKraterGameState>()->Shakers.FindByPredicate([this](const AKraterShaker* Shaker) { return Shaker->GetCarrier() == this; });
	return Found ? Found->Get() : nullptr;
}

bool AKraterBore::IsStuck() const
{
	const AKraterShaker* Rider = Work.State == FKraterBoreWork::Hard ? GetRider() : nullptr;
	return Work.State == FKraterBoreWork::Bottom || (Work.State == FKraterBoreWork::Hard && !(Rider && Rider->Breaks(Work.HardLayer)));
}

void AKraterBore::Call(const FKraterStand& NewGoal)
{
	Goal = NewGoal;
	Goal.Face = Stand.Face; // it does not turn on the way
	bCalled = true;
}

bool AKraterBore::IsHeld() const
{
	return GetWorld()->GetGameStateChecked<AKraterGameState>()->Nests.ContainsByPredicate([this](const AKraterNest* Nest) { return Algo::AnyOf(Nest->GetWork().Drones, [this](const FKraterDrone& Drone) { return Drone.Holds() && Drone.Cargo == this; }); });
}

void AKraterBore::Leave()
{
	AKraterShaker* Rider = GetRider();
	bCalled = false;
	Place(Goal);
	Work.Restart();
	if (Rider)
	{
		Rider->Start(GetDeck());
	}
}

void AKraterBore::Hang(const FVector& Foot, const FQuat& Lean)
{
	AKraterShaker* Rider = GetRider();
	SetActorLocationAndRotation(Foot, Lean);
	if (Rider)
	{
		Rider->SetActorLocationAndRotation(GetActorTransform().TransformPosition(FVector(0, 0, Bulk.Tall * 100)), Lean);
	}
}

void AKraterBore::TellStuck() const
{
	const FString Why = Work.State == FKraterBoreWork::Bottom ? FString(TEXT("ana kayaya vardı")) : FString::Printf(TEXT("%s çok sert"), KraterLayerNames[Work.HardLayer]);
	const TCHAR* Help = GetWorld()->GetGameStateChecked<AKraterGameState>()->Nests.IsEmpty() ? TEXT("söküp başka yere kur") : TEXT("yanına gidip dronla başka yere taşıt");
	for (TActorIterator<AKraterDigger> It(GetWorld()); It; ++It)
	{
		It->ClientTell(FString::Printf(TEXT("Otomatik matkap durdu, %s: %s"), *Why, Help), false);
	}
}

FVector AKraterBore::GetHatch() const
{
	return Body->GetComponentTransform().TransformPosition(FVector(-85, 0, 170));
}

void AKraterBore::Pose(float DeltaSeconds)
{
	const double Off = FRotator::NormalizeAxis(Work.Turn - Turn), Step = 100 * DeltaSeconds;
	Turn += FMath::Clamp(Off, -Step, Step);
	const double Height = Work.bArm ? Work.Place.Z - Stand.Foot.Z : 0.4; // it is lifted while the crown cuts
	const FVector2D Way(FKraterBoreWork::Ring - Pivot.X, Pivot.Z - Height);
	Dip = FMath::FInterpTo(Dip, FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X)), LeastDip, MostDip), DeltaSeconds, 5.0);
	Out = FMath::FInterpTo(Out, FMath::Clamp(Way.Size() - HeadMiddle, Shortest, Longest), DeltaSeconds, 5.0);
	Turret->SetRelativeRotation(FRotator(0, Turn, 0));
	Boom->SetRelativeRotation(FRotator(-Dip, 0, 0));
	Arm->SetRelativeLocation(FVector(Out * 100, 0, 0));
	Crown->AddRelativeRotation(FRotator(0, -110 * Going * DeltaSeconds, 0));
	Head->AddRelativeRotation(FRotator(0, 0, 500 * Going * DeltaSeconds));
}

void AKraterBore::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const double Seconds = FMath::Clamp(DeltaSeconds, 0.001f, 0.1f);
	const FKraterBorePower Power = GetPower();
	const FKraterField& Field = Ground->GetField();
	const bool bHeld = IsHeld();
	if (bWasHeld && !bHeld)
	{
		Place(Stand); // also when the nest was taken down while it hung in the air
	}
	bWasHeld = bHeld;
	Settle(Seconds, 0.6);
	const auto IsFree = [this](const FVector& At) // the arm works around those who stand in its way
	{
		for (TActorIterator<AKraterDigger> It(GetWorld()); It; ++It)
		{
			if (FVector::Dist2D(It->GetActorLocation(), At * 100) < 110 && FMath::Abs(It->GetActorLocation().Z - At.Z * 100) < 250)
			{
				return false;
			}
		}
		return true;
	};
	const FVector At = Work.Place;
	const bool bArm = Work.bArm;
	const auto Dust = [&](float Amount)
	{
		const FVector Here = bArm ? At : Stand.Foot + FVector(0.95, 0, 0).RotateAngleAxis(FMath::FRandRange(0.0, 360.0), FVector::UpVector);
		Ground->GetDust()->Spray.Burst(Ground->GetActorTransform().TransformPosition(Here * 100), FVector::UpVector, Ground->GetColour(At - FVector(0, 0, 0.1)), Amount);
	};
	FKraterBite Bite;
	if (!IsTold() && !bHeld && Work.Run(Seconds, Field, Stand.Foot, Power, IsFree, Bite)) // in a friend's game the ground itself shows the dust of a bite
	{
		const FKraterBiteResult Result = Ground->Dig(Bite);
		Work.Take(Result, Power);
		if (Result.Volume > 0.03)
		{
			Dust(0.5f);
			for (int32 N = 0; N < 3 && bArm; N++) // swept in under the machine
			{
				const FVector Side = FVector(FMath::FRandRange(-0.3, 0.3), FMath::FRandRange(-0.3, 0.3), 0), To = FMath::Lerp(Stand.Foot, At, 0.5) + FVector(0, 0, 0.3);
				Ground->GetLumps()->Throw(Ground->GetActorTransform().TransformPosition((At + Side) * 100), Ground->GetActorTransform().TransformPosition(To * 100), N * 0.05f, 35);
			}
		}
	}
	const bool bStuck = IsStuck();
	if (!IsTold() && bStuck && !bWasStuck)
	{
		TellStuck();
	}
	bWasStuck = bStuck;
	const bool bCuts = Work.State == FKraterBoreWork::Cuts && !bHeld;
	Going = FMath::FInterpTo(Going, bCuts ? 1.f : 0.f, DeltaSeconds, 2.5f);
	UntilDust -= DeltaSeconds;
	if (bCuts && Work.bBusy && UntilDust <= 0)
	{
		UntilDust = 0.35f;
		Dust(0.12f);
	}
	Pose(DeltaSeconds);
	Ease = FMath::FInterpTo(Ease, bArm ? 1.f : 0.87f, DeltaSeconds, 1.5f);
	const double Now = GetWorld()->GetTimeSeconds() + Stand.Foot.X * 7;
	const float Drift = 1 + 0.045 * FMath::Sin(Now * 0.37) + 0.045 * FMath::Sin(Now * 0.89); // or the loop is heard coming round
	Speaker->Run(EKraterSound::Bore, Going > 0.02f ? Going * (0.9f + 2 * (Drift - 1)) : 0, (0.75f + 0.25f * Going) * Ease * Drift);
	Shine(Work.Load.Kg / Power.Cap, !bCuts);
}
