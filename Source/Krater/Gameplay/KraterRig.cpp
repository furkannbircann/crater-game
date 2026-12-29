#include "KraterRig.h"
#include "KraterDigger.h"
#include "KraterGameState.h"
#include "KraterGround.h"
#include "KraterNest.h"
#include "KraterSpeaker.h"
#include "Algo/AnyOf.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"

AKraterRig::AKraterRig()
{
	Speaker = CreateDefaultSubobject<UKraterSpeaker>(TEXT("Speaker"));
	Speaker->SetupAttachment(RootComponent);
	Speaker->SetRelativeLocation(FVector(0, 0, 80));
	Speaker->SetReach(3, 40);
}

UStaticMeshComponent* AKraterRig::AddPart(const TCHAR* Name, UStaticMesh* Model, USceneComponent* Parent)
{
	UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	Part->SetupAttachment(Parent ? Parent : RootComponent.Get());
	Part->SetStaticMesh(Model);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	return Part;
}

void AKraterRig::BeginPlay()
{
	Super::BeginPlay();
	if (IsTold())
	{
		Start(Stand);
	}
}

void AKraterRig::Idle(float DeltaSeconds)
{
	Super::Idle(DeltaSeconds);
	Settle(FMath::Clamp(DeltaSeconds, 0.001f, 0.1f), 1.5); // the ground under it can still be dug away
}

void AKraterRig::Wire(UStaticMeshComponent* Part, int32 Count)
{
	for (int32 N = 0; N < Count; N++)
	{
		Lamps.Add(CastChecked<UMaterialInstanceDynamic>(UKraterShapes::Paint(this, FColor::FromHex("ffb347"), 0, 0.5f)));
		Lamps[N]->SetVectorParameterValue(TEXT("BaseColorFactor"), FLinearColor(0.05f, 0.025f, 0.01f)); // dark glass, or the sun lights them all
		Part->SetMaterial(N + 1, Lamps[N]); // the materials of a model after its first are for the game to colour
	}
}

void AKraterRig::Shine(double Share, bool bBlink)
{
	const float Blink = 0.5f + 0.5f * FMath::Sin(GetWorld()->GetTimeSeconds() * 4);
	for (int32 N = 0; N < Lamps.Num(); N++)
	{
		const float Lit = bBlink ? Blink : FMath::Clamp(Share * Lamps.Num() - N, 0.0, 1.0);
		Lamps[N]->SetScalarParameterValue(TEXT("EmissiveStrength"), 0.15f + 7 * Lit);
	}
}

void AKraterRig::Place(const FKraterStand& NewStand)
{
	if (!IsTold())
	{
		Stand = NewStand;
	}
	SetActorLocationAndRotation(NewStand.Foot * 100, FRotator(NewStand.Lean.X, 0, -NewStand.Lean.Y));
}

void AKraterRig::Start(const FKraterStand& NewStand)
{
	Place(NewStand);
	Go();
}

bool AKraterRig::IsHeld() const
{
	return GetWorld()->GetGameStateChecked<AKraterGameState>()->Nests.ContainsByPredicate([this](const AKraterNest* Nest) { return Algo::AnyOf(Nest->GetWork().Drones, [this](const FKraterDrone& Drone) { return Drone.Holds() && Drone.Cargo == this; }); });
}

void AKraterRig::Call(const FKraterStand& NewGoal)
{
	Goal = NewGoal;
	Goal.Face = Stand.Face; // it does not turn on the way
	bCalled = true;
	NextSearch = 0;
}

void AKraterRig::Leave()
{
	bCalled = false;
	Place(Goal);
}

bool AKraterRig::IsInReach(const FVector& Place) const
{
	const FVector Foot = GetWorkPlace() * 100;
	return !IsHeld() && FVector::Dist2D(Place, Foot) < 210 && Place.Z > Foot.Z - 100 && Place.Z < GetActorLocation().Z + 350;
}

bool AKraterRig::IsInSight(const FVector& Eye, const FVector& Way) const
{
	const FBox Space = FBox(FVector(-Bulk.Half, -Bulk.Half, 0), FVector(Bulk.Half, Bulk.Half, Bulk.Tall)).ShiftBy(Stand.Foot);
	return FMath::LineBoxIntersection(FBox(Space.Min * 100, Space.Max * 100), Eye, Eye + Way * 1400, Way * 1400);
}

bool AKraterRig::IsAboveSomebody() const
{
	for (TActorIterator<AKraterDigger> It(GetWorld()); It; ++It)
	{
		const FVector Away = It->GetActorLocation() - GetActorLocation();
		if (FVector2D(Away).GetAbsMax() < (Bulk.Half + 0.28) * 100 && Away.Z < 60 && Away.Z > -500) // not one who leans against its side
		{
			return true;
		}
	}
	return false;
}

void AKraterRig::Settle(float DeltaSeconds, double Slow)
{
	const bool bHeld = IsHeld();
	if (bWasHeld && !bHeld)
	{
		Place(Stand); // also when the nest was taken down while it hung in the air
	}
	bWasHeld = bHeld;
	if (IsTold())
	{
		FKraterStand Now = Stand;
		Now.Foot = ShownFoot.Show(Stand.Foot, DeltaSeconds);
		Now.Lean = ShownLean.Show(Stand.Lean, DeltaSeconds);
		if (!bHeld)
		{
			Place(Now);
		}
		return;
	}
	if (bHeld)
	{
		bSettled = false;
		UntilSettle = 0;
		Fall = 0;
		return;
	}
	UntilSettle -= DeltaSeconds;
	if (bSettled && UntilSettle > 0)
	{
		return;
	}
	UntilSettle = 0.2f;
	FKraterStand Next = FKraterStand::On(Ground->GetField(), Stand.Foot, Bulk);
	Next.Foot.Z = FMath::Min(Next.Foot.Z, Stand.Foot.Z);
	Next.Face = Stand.Face;
	const double Gap = Stand.Foot.Z - Next.Foot.Z;
	bSettled = (Gap < 0.01 && Next.Lean.Equals(Stand.Lean, 0.5)) || IsAboveSomebody(); // it hangs on until they have stepped aside
	if (bSettled)
	{
		Fall = 0;
		return;
	}
	Fall = FMath::Min(Gap < 1.2 ? Slow : 8.0, Fall + 12 * DeltaSeconds);
	const double Way = Fall * DeltaSeconds;
	if (Gap <= Way)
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
