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
#include "UObject/ConstructorHelpers.h"

namespace
{
	enum EPiece { Tower, HeadPiece, Jib, Tip, TrolleyPiece, HookPiece, BucketPiece, DrumPiece, Mound };

	// Where make_hoist.py put things, in metres
	constexpr double BoomRoot = 0.9, JibLength = 1.25, BoomTop = 5.95, Overhang = 0.45;
	constexpr double Trunnion = 0.5, HookSheave = 1.46, TrolleySheave = 5.125;
	const FVector Winch(0, -0.95, 5.55), Mast(0, -0.05, 6.92);
	const FVector ChuteMouth(0, 1.1, 3.1), HopperMiddle(0, -1.8, 1.9);
	/** How far from the tower's middle the bucket tips, so that it pours into the chute's mouth whichever way the boom is turned. */
	constexpr double PourAt = 2;
	/** The share of its way in after which it is there and tips. */
	constexpr double TipFrom = 0.9;

	/** Draws a rope between two places, in metres. */
	void Span(UStaticMeshComponent* Rope, const FVector& From, const FVector& To)
	{
		Rope->SetRelativeLocationAndRotation((From + To) * 50, FRotationMatrix::MakeFromZ(To - From).Rotator());
		Rope->SetRelativeScale3D(FVector(0.026, 0.026, FVector::Distance(From, To)));
	}

	/** Fills something round that is wider at the top, between two places of X for the radius and Y for the height, in metres. */
	void Fill(UStaticMeshComponent* Heap, double Share, const FVector2D& Bottom, const FVector2D& Brim)
	{
		const FVector2D At = FMath::Lerp(Bottom, Brim, FMath::Min(1.0, Share));
		Heap->SetVisibility(Share > 0);
		Heap->SetRelativeScale3D(FVector(At.X, At.X, At.X * 1.1));
		FVector Place = Heap->GetRelativeLocation();
		Place.Z = At.Y * 100;
		Heap->SetRelativeLocation(Place);
	}
}

FKraterHoistModel FKraterHoistModel::Build(USceneComponent* Root, double L)
{
	const auto Add = [](USceneComponent* Parent, EPiece Piece, const FVector& Place = FVector::ZeroVector)
	{
		UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(Parent->GetOwner());
		Part->SetupAttachment(Parent);
		Part->SetStaticMesh(GetDefault<AKraterHoist>()->Pieces[Piece]);
		Part->SetRelativeLocation(Place * 100);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->RegisterComponent();
		return Part;
	};
	const auto AddRope = [](USceneComponent* Parent)
	{
		UStaticMeshComponent* Rope = UKraterShapes::Add(Parent, { FKraterShape::Cylinder, FVector::OneVector, FColor::FromHex("4a4744") });
		Rope->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return Rope;
	};
	const auto Light = [](UStaticMeshComponent* Part, int32 Slot, const TCHAR* Colour)
	{
		Part->SetMaterial(Slot, UKraterShapes::Paint(Part, FColor::FromHex(Colour), 6, 0.5f)); // the materials of a model after its first are for the game to colour
	};

	FKraterHoistModel Model;
	Light(Add(Root, Tower), 1, TEXT("3dff7a"));
	Model.Pile = Add(Root, Mound, FVector(HopperMiddle.X, HopperMiddle.Y, 0));
	Model.Head = Add(Root, HeadPiece);
	Light(Model.Head, 1, TEXT("ffd9a0"));
	Light(Model.Head, 2, TEXT("ff3a24"));
	Model.Drum = Add(Model.Head, DrumPiece, Winch);

	// The boom is as many equal pieces as fit, stretched a little to end where it should
	const double Long = L + Overhang - BoomRoot;
	const int32 Count = FMath::Max(1, FMath::RoundToInt32(Long / JibLength));
	for (int32 N = 0; N < Count; N++)
	{
		Add(Model.Head, Jib, FVector(0, BoomRoot + N * Long / Count, 0))->SetRelativeScale3D(FVector(1, Long / Count / JibLength, 1));
	}
	Light(Add(Model.Head, Tip, FVector(0, BoomRoot + Long, 0)), 1, TEXT("ff3a24"));
	const double Tied = BoomRoot + FMath::RoundToDouble(Count * 0.7) * Long / Count;
	for (const double Side : { -0.03, 0.03 })
	{
		Span(AddRope(Model.Head), Mast + FVector(Side, 0, 0), FVector(Side, Tied, BoomTop + 0.02));
	}

	Model.Trolley = Add(Model.Head, TrolleyPiece);
	Model.Hook = Add(Model.Head, HookPiece);
	Model.Bucket = Add(Model.Hook, BucketPiece, FVector(0, 0, Trunnion));
	Model.Heap = Add(Model.Bucket, Mound);
	for (int32 N = 0; N < 3; N++)
	{
		Model.Ropes.Add(AddRope(Model.Head));
	}
	Model.Pose(L, FKraterHoistWork::Top, 0, 0, 0);
	return Model;
}

void FKraterHoistModel::Pose(double Out, double Height, double Tipped, double BucketFull, double HopperFull) const
{
	Trolley->SetRelativeLocation(FVector(0, Out, 0) * 100);
	Hook->SetRelativeLocation(FVector(0, Out, Height) * 100);
	Bucket->SetRelativeRotation(FRotator(0, 0, -105 * FMath::SmoothStep(0.0, 1.0, Tipped)));
	Drum->SetRelativeRotation(FRotator(0, 0, FMath::Fmod(Height * 115, 360.0)));
	for (int32 N = 0; N < 2; N++)
	{
		const double Side = N ? 0.11 : -0.11;
		Span(Ropes[N], FVector(0, Out + Side, Height + HookSheave), FVector(0, Out + Side, TrolleySheave));
	}
	Span(Ropes[2], Winch + FVector(0, 0, 0.24), FVector(0, Out - 0.21, TrolleySheave + 0.1));
	Fill(Heap, BucketFull, FVector2D(0.39, 0.07 - Trunnion), FVector2D(0.525, 0.74 - Trunnion));
	Fill(Pile, FMath::Pow(HopperFull, 1.0 / 3), FVector2D(0.22, 0.63), FVector2D(0.93, 1.87)); // a cone fills like this
}

AKraterHoist::AKraterHoist()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> TowerModel(TEXT("/Game/Krater/Machines/SM_HoistTower.SM_HoistTower"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> HeadModel(TEXT("/Game/Krater/Machines/SM_HoistHead.SM_HoistHead"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> JibModel(TEXT("/Game/Krater/Machines/SM_HoistJib.SM_HoistJib"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> TipModel(TEXT("/Game/Krater/Machines/SM_HoistTip.SM_HoistTip"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> TrolleyModel(TEXT("/Game/Krater/Machines/SM_HoistTrolley.SM_HoistTrolley"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> HookModel(TEXT("/Game/Krater/Machines/SM_HoistHook.SM_HoistHook"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> BucketModel(TEXT("/Game/Krater/Machines/SM_HoistBucket.SM_HoistBucket"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> DrumModel(TEXT("/Game/Krater/Machines/SM_HoistDrum.SM_HoistDrum"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> MoundModel(TEXT("/Game/Krater/Machines/SM_SoilMound.SM_SoilMound"));
	Pieces = { TowerModel.Object, HeadModel.Object, JibModel.Object, TipModel.Object, TrolleyModel.Object, HookModel.Object, BucketModel.Object, DrumModel.Object, MoundModel.Object }; // as in EPiece
	UKraterShapes::AddWalls(this, {
		FBox(FVector(-1.08, -1.1, 0), FVector(1.08, 1.2, 4.7)), // the tower
		FBox(FVector(-0.95, -2.75, 0), FVector(0.95, -1.1, 1.95)), // the hopper
	});
	Speaker = CreateDefaultSubobject<UKraterSpeaker>(TEXT("Speaker"));
	Speaker->SetupAttachment(RootComponent);
	Speaker->SetRelativeLocation(FVector(0, 0, 550)); // the winch on top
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
	Model.Head->SetRelativeRotation(FRotator(0, Spot.BoomTurn, 0));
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
		PreviewPaints = { UKraterShapes::Paint(this, FColor::FromHex("2ff0a0"), 0.5f, 0.6f, 0.35f), UKraterShapes::Paint(this, FColor::FromHex("ff4030"), 0.5f, 0.6f, 0.35f) };
		for (int32 N = 0; N <= PostCount; N++) // the last one is the line the bucket comes down along
		{
			UStaticMeshComponent* Post = UKraterShapes::Add(RootComponent, { FKraterShape::Box, N < PostCount ? FVector(0.12, 0.12, 0.7) : FVector(0.08, 0.08, 1) });
			Post->SetUsingAbsoluteLocation(true);
			Post->SetUsingAbsoluteScale(true);
			Posts.Add(Post);
		}
	}
	ForEachComponent<UStaticMeshComponent>(false, [this, bCanStand](UStaticMeshComponent* Part)
	{
		Part->SetCastShadow(false);
		for (int32 N = 0; N < Part->GetNumMaterials(); N++)
		{
			Part->SetMaterial(N, PreviewPaints[bCanStand ? 0 : 1]);
		}
	});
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
	return Model.Hook->GetComponentLocation();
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
	const FVector Brim = Model.Bucket->GetComponentLocation() + Model.Bucket->GetUpVector() * 35;
	LumpTime -= DeltaSeconds;
	if (LumpTime <= 0 && !Step.Took.IsEmpty())
	{
		LumpTime = 0.08f;
		for (const int32 N : Step.Took)
		{
			Lumps->Throw(Near[N]->GetActorLocation(), Brim);
		}
	}
	if (Step.bEmptied)
	{
		Speaker->Play(EKraterSound::Dump);
		for (int32 N = 0; N < 32; N++) // out of the bucket into the chute, and down that into the hopper
		{
			const FVector Side(FMath::FRandRange(-0.35, 0.35), FMath::FRandRange(-0.2, 0.2), 0), Chute = GetActorTransform().TransformPosition((ChuteMouth + Side) * 100);
			Lumps->Throw(Brim + GetActorTransform().TransformVector(Side * 60), Chute, N * 0.016f, 15);
			Lumps->Throw(Chute, GetActorTransform().TransformPosition((HopperMiddle + Side) * 100), N * 0.016f + UKraterLumps::Flight, 0);
		}
	}
	const bool bPours = Work.RunIn > TipFrom && (Work.State == FKraterHoistWork::Out || Work.Hopper.Kg < Power.Cap * Tune.HopperTrips); // it waits upright over a full hopper
	Tipped = FMath::FInterpConstantTo(Tipped, bPours ? 1.f : 0.f, DeltaSeconds, Power.Speed);
	Model.Pose(FMath::Lerp(double(Tune.HoistBoom), PourAt, FMath::Min(1.0, Work.RunIn / TipFrom)), Work.Height, Tipped, Work.Load.Kg / Power.Cap, Work.Hopper.Kg / (Power.Cap * Tune.HopperTrips));
}
