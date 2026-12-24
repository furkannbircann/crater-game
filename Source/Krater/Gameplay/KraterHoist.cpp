#include "KraterHoist.h"
#include "KraterDigger.h"
#include "KraterGameState.h"
#include "KraterGround.h"
#include "KraterLumps.h"
#include "KraterShapes.h"
#include "KraterSpeaker.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"

FKraterHoistModel FKraterHoistModel::Build(USceneComponent* Root, double L)
{
	using S = FKraterShape;
	const FColor Dark = FColor::FromHex("4a3a44"), Orange = FColor::FromHex("ff8a2b"), Black = FColor::FromHex("2b2027"), Steel = FColor::FromHex("8d97a3"), Cream = FColor::FromHex("f3d9b0"), Red = FColor::FromHex("b8402c");
	FKraterHoistModel Model;
	const auto Joint = [Root](USceneComponent* Parent, const FVector& Place)
	{
		USceneComponent* New = NewObject<USceneComponent>(Root->GetOwner());
		New->SetupAttachment(Parent);
		New->SetRelativeLocation(Place * 100);
		New->RegisterComponent();
		return New;
	};
	const auto Add = [&Model](USceneComponent* Parent, const S& Shape, bool bSolid = false)
	{
		UStaticMeshComponent* Part = UKraterShapes::Add(Parent, Shape);
		if (!bSolid)
		{
			Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
		Model.Parts.Add(Part);
		return Part;
	};

	Add(Root, { S::Box, { 2.4, 2.4, 0.35 }, Dark, { 0, 0, 0.17 } }, true);
	for (int32 N = 0; N < 7; N++)
	{
		Add(Root, { S::Box, { 2.4 / 7, 0.08, 0.2 }, N % 2 ? Black : Orange, { (N + 0.5) * 2.4 / 7 - 1.2, 1.2, 0.42 } });
	}
	for (const double A : { -1.0, 1.0 })
	{
		for (const double B : { -1.0, 1.0 })
		{
			Add(Root, { S::Box, { 0.24, 0.24, 4.1 }, Orange, { A * 0.8, B * 0.8, 2.2 }, { A * 3.4, 0, B * -3.4 } }, true);
		}
		Add(Root, { S::Box, { 0.16, 1.7, 0.16 }, Orange, { A * 0.83, 0, 2.4 } });
		Add(Root, { S::Box, { 0.14, 0.14, 1.6 }, Dark, { A * 0.8, -1.8, 0.8 } });
	}
	Add(Root, { S::Box, { 1.7, 0.16, 0.16 }, Orange, { 0, 0.86, 1.7 } });
	Add(Root, { S::Box, { 1.9, 1.9, 0.25 }, Dark, { 0, 0, 4.25 } });
	// The hopper behind it
	Add(Root, { S::Cone, { 1.9, 1.9, 1.7 }, Steel, { 0, -1.8, 1.05 }, { 0, 0, 180 } }, true);
	Add(Root, { S::Cylinder, { 2.02, 2.02, 0.14 }, Orange, { 0, -1.8, 1.92 } }, true);
	Model.Pile = Add(Root, { S::Cone, { 1.7, 1.7, 0.9 }, KraterSoil, { 0, -1.8, 2.3 } });

	Model.Boom = Joint(Root, FVector::ZeroVector);
	Add(Model.Boom, { S::Box, { 0.34, L + 1.2, 0.3 }, Orange, { 0, L / 2 - 0.2, 4.75 } });
	Add(Model.Boom, { S::Box, { 0.12, L, 0.12 }, Dark, { 0, L / 2 - 0.3, 5.25 }, { 0, 0, 0.77 / L * 57.3 } });
	for (int32 N = 0; N < 6; N++)
	{
		Add(Model.Boom, { S::Box, { 0.1, 0.1, 0.62 }, Dark, { 0, 0.7 + N * (L - 1) / 6, 5 }, { 0, 0, N % 2 ? 28.0 : -28.0 } });
		Add(Model.Boom, { S::Box, { 0.22, 1.02, 0.18 }, N % 2 ? Black : Orange, { (N + 0.5) * 0.22 - 0.66, -0.6, 4.48 } });
	}
	Add(Model.Boom, { S::Box, { 1.3, 1, 1 }, Cream, { 0, -0.6, 4.95 } });
	Add(Model.Boom, { S::Box, { 0.8, 0.06, 0.45 }, FColor::FromHex("6fc9d8"), { 0, -0.08, 5.1 } });
	Add(Model.Boom, { S::Box, { 1.1, 0.7, 0.7 }, Black, { 0, -1.4, 4.85 } });
	Model.Drum = Joint(Model.Boom, FVector(0, 0.2, 5.7));
	Add(Model.Drum, { S::Cylinder, { 0.84, 0.84, 0.5 }, Steel, FVector::ZeroVector, { 90, 0, 0 } });
	Add(Model.Drum, { S::Box, { 0.6, 0.96, 0.1 }, Red });

	Model.Bucket = Joint(Model.Boom, FVector(0, L, FKraterHoistWork::Top));
	Add(Model.Bucket, { S::Cylinder, { 1.1, 1.1, 0.8 }, Red, { 0, 0, 0.42 } });
	Add(Model.Bucket, { S::Cylinder, { 1.3, 1.3, 0.12 }, Cream, { 0, 0, 0.86 } });
	Add(Model.Bucket, { S::Box, { 0.08, 0.08, 0.75 }, Dark, { 0.36, 0, 1.2 }, { 31, 0, 0 } });
	Add(Model.Bucket, { S::Box, { 0.08, 0.08, 0.75 }, Dark, { -0.36, 0, 1.2 }, { -31, 0, 0 } });
	Model.Heap = Add(Model.Bucket, { S::Cone, { 1.05, 1.05, 0.5 }, KraterSoil, { 0, 0, 1.1 } });
	Model.Cable = Add(Model.Boom, { S::Cylinder, { 0.06, 0.06, 1 }, Black });
	Model.Pose(L, FKraterHoistWork::Top, 0, 0);
	return Model;
}

void FKraterHoistModel::Pose(double Out, double Height, double BucketFull, double HopperFull) const
{
	Bucket->SetRelativeLocation(FVector(0, Out, Height) * 100);
	const double Low = Height + 1.45, High = 4.7;
	Cable->SetRelativeLocation(FVector(0, Out, (Low + High) / 2) * 100);
	Cable->SetRelativeScale3D(FVector(0.06, 0.06, FMath::Max(0.01, High - Low)));
	Drum->SetRelativeRotation(FRotator(0, 0, FMath::Fmod(Height * 115, 360.0)));
	const auto Fill = [](UStaticMeshComponent* Heap, double Full, double Tall, double Foot)
	{
		Heap->SetVisibility(Full > 0.02);
		FVector Size = Heap->GetRelativeScale3D(), Place = Heap->GetRelativeLocation();
		Size.Z = Tall * (0.25 + 0.75 * FMath::Min(1.0, Full));
		Place.Z = (Foot + Size.Z / 2) * 100;
		Heap->SetRelativeScale3D(Size);
		Heap->SetRelativeLocation(Place);
	};
	Fill(Heap, BucketFull, 0.6, 0.9);
	Fill(Pile, HopperFull, 1.3, 1.97);
}

AKraterHoist::AKraterHoist()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Speaker = CreateDefaultSubobject<UKraterSpeaker>(TEXT("Speaker"));
	Speaker->SetupAttachment(RootComponent);
	Speaker->SetRelativeLocation(FVector(0, 0, 480)); // the winch on top
	Speaker->SetReach(4, 45);
}

void AKraterHoist::BeginPlay()
{
	Super::BeginPlay();
	Ground = Cast<AKraterGround>(UGameplayStatics::GetActorOfClass(this, AKraterGround::StaticClass()));
	Model = FKraterHoistModel::Build(RootComponent, GetDefault<UKraterTuning>()->HoistBoom);
}

void AKraterHoist::Place(const FKraterHoistSpot& NewSpot)
{
	Spot = NewSpot;
	SetActorLocationAndRotation(FVector(Spot.Stand, 0) * 100, FRotator(0, Spot.Face, 0));
	Model.Boom->SetRelativeRotation(FRotator(0, Spot.BoomTurn, 0));
}

void AKraterHoist::Start(const FKraterHoistSpot& NewSpot)
{
	Place(NewSpot);
	SetActorTickEnabled(true);
}

void AKraterHoist::Preview(const FKraterHoistSpot& NewSpot, bool bCanStand)
{
	Place(NewSpot);
	constexpr int32 PostCount = 16;
	if (Posts.IsEmpty())
	{
		SetActorEnableCollision(false);
		PreviewPaints = { UKraterShapes::Paint(this, FColor::FromHex("2ff0a0"), 0.5f, 0.6f), UKraterShapes::Paint(this, FColor::FromHex("ff4030"), 0.5f, 0.6f) };
		for (int32 N = 0; N <= PostCount; N++) // the last one is the line the bucket comes down along
		{
			UStaticMeshComponent* Post = UKraterShapes::Add(RootComponent, { FKraterShape::Box, N < PostCount ? FVector(0.12, 0.12, 0.7) : FVector(0.08, 0.08, 1) });
			Post->SetUsingAbsoluteLocation(true);
			Post->SetUsingAbsoluteScale(true);
			Posts.Add(Post);
			Model.Parts.Add(Post);
		}
		for (UStaticMeshComponent* Part : Model.Parts)
		{
			Part->SetCastShadow(false);
		}
	}
	for (UStaticMeshComponent* Part : Model.Parts)
	{
		Part->SetMaterial(0, PreviewPaints[bCanStand ? 0 : 1]);
	}
	const FKraterField& Field = Ground->GetField();
	const double Catch = GetPower().Catch;
	for (int32 N = 0; N < PostCount; N++)
	{
		const FVector2D Way = FVector2D(Catch, 0).GetRotated(N * 360.0 / PostCount), P = Spot.Bucket + Way;
		Posts[N]->SetWorldLocation(FVector(P, Field.TopAt(P.X, P.Y) + 0.3) * 100);
	}
	const double Floor = Field.TopAt(Spot.Bucket.X, Spot.Bucket.Y), Tall = FKraterHoistWork::Top - Floor;
	Posts[PostCount]->SetWorldLocation(FVector(Spot.Bucket, Floor + Tall / 2) * 100);
	Posts[PostCount]->SetWorldScale3D(FVector(0.08, 0.08, Tall));
}

FKraterHoistPower AKraterHoist::GetPower() const
{
	return FKraterHoistPower::At(GetWorld()->GetGameStateChecked<AKraterGameState>()->Upgrades.Level[EKraterUpgrade::Hoist], *GetDefault<UKraterTuning>());
}

FVector AKraterHoist::GetBucketPlace() const
{
	return Model.Bucket->GetComponentLocation();
}

bool AKraterHoist::Reaches(const FVector& Place) const
{
	const FVector Bucket = GetBucketPlace();
	return FVector::Dist2D(Place, FVector(Spot.Bucket, 0) * 100) < GetPower().Catch * 100 && FMath::Abs(Place.Z - Bucket.Z) < 900;
}

bool AKraterHoist::IsHopperInReach(const FVector& Place) const
{
	return FVector::Dist2D(Place, FVector(Spot.Hopper, 0) * 100) < 240 && FMath::Abs(Place.Z) < 300;
}

FKraterLoad AKraterHoist::TakeAll()
{
	FKraterLoad All = Work.Hopper;
	All.Add(Work.Load);
	Work = FKraterHoistWork();
	return All;
}

void AKraterHoist::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const FKraterHoistPower Power = GetPower();
	TArray<AKraterDigger*> Near;
	TArray<FKraterLoad*> Bags;
	for (TActorIterator<AKraterDigger> It(GetWorld()); It; ++It)
	{
		FKraterLoad* Bag = It->GetBagForHoist();
		if (Bag && Reaches(It->GetActorLocation()))
		{
			Near.Add(*It);
			Bags.Add(Bag);
		}
	}
	const bool bLow = Work.State == FKraterHoistWork::Down || Work.State == FKraterHoistWork::Fill;
	const double Floor = bLow ? Ground->GetField().TopAt(Spot.Bucket.X, Spot.Bucket.Y) + 0.1 : 0;
	const double Seconds = FMath::Clamp(DeltaSeconds, 0.001f, 0.1f), Was = Work.Height + Work.RunIn * Tune.HoistBoom;
	const FKraterHoistWork::FStep Step = Work.Run(Seconds, Floor, Power, Bags, Tune);
	const double Turned = FMath::Abs(Work.Height + Work.RunIn * Tune.HoistBoom - Was) / (Power.Speed * Seconds);
	Winding = FMath::FInterpTo(Winding, float(FMath::Min(1.0, Turned)), DeltaSeconds, 6.f);
	Speaker->Run(EKraterSound::Winch, Winding, (0.7f + 0.3f * Winding) * FMath::Pow(Power.Speed / Tune.HoistSpeed, 0.3) * (1 - 0.12f * Work.Load.Kg / Power.Cap)); // a full bucket slows it

	UKraterLumps* Lumps = Ground->GetLumps();
	const FVector Bucket = GetBucketPlace() + FVector(0, 0, 90);
	LumpTime -= DeltaSeconds;
	if (LumpTime <= 0 && !Step.Took.IsEmpty())
	{
		LumpTime = 0.08f;
		for (const int32 N : Step.Took)
		{
			Lumps->Throw(Near[N]->GetActorLocation(), Bucket);
		}
	}
	if (Step.bEmptied)
	{
		Speaker->Play(EKraterSound::Dump);
		for (int32 N = 0; N < 8; N++)
		{
			Lumps->Throw(Bucket, FVector(Spot.Hopper, 2) * 100 + FVector(FMath::FRandRange(-50.f, 50.f), FMath::FRandRange(-50.f, 50.f), 0), N * 0.05f);
		}
	}
	Model.Pose(FMath::Lerp(double(Tune.HoistBoom), 1.7, Work.RunIn), Work.Height, Work.Load.Kg / Power.Cap, Work.Hopper.Kg / (Power.Cap * Tune.HopperTrips));
}
