#include "KraterHoist.h"
#include "KraterBore.h"
#include "KraterDigger.h"
#include "KraterGameState.h"
#include "KraterGround.h"
#include "KraterLumps.h"
#include "KraterSite.h"
#include "KraterSpeaker.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	enum EPiece { Tower, HeadPiece, Jib, Tip, TrolleyPiece, HookPiece, BucketPiece, DrumPiece, Mound };

	// Where make_hoist.py put things, in metres
	constexpr double BoomRoot = 0.9, JibLength = 1.25, SpanLength = 2.5, BoomTop = 5.95, Overhang = 0.45;
	constexpr double Trunnion = 0.5, HookSheave = 1.46, TrolleySheave = 5.125;
	const FVector Winch(0, -0.95, 5.55), Mast(0, -0.05, 6.92);
	const FVector ChuteMouth(0, 1.1, 3.1), HopperMiddle(0, -1.8, 1.9);

	/** Draws a rope between two places, in metres. */
	void Span(UStaticMeshComponent* Rope, const FVector& From, const FVector& To)
	{
		Rope->SetRelativeLocationAndRotation((From + To) * 50, FRotationMatrix::MakeFromZ(To - From).Rotator());
		Rope->SetRelativeScale3D(FVector(0.026, 0.026, FVector::Distance(From, To)));
	}

}

FLinearColor FKraterHoistModel::LoadColour(const FKraterLoad& Load)
{
	FLinearColor Mix(0,0,0,0);
	float Total = 0;
	for (int32 Layer = 0; Layer < UE_ARRAY_COUNT(Load.Ground); ++Layer)
	{
		const float Weight = Load.Ground[Layer];
		if (Weight <= 0) { continue; }
		Mix += AKraterGround::GetPaint(Layer) * Weight;
		Total += Weight;
	}
	return Total > 0 ? (Mix / Total).CopyWithNewOpacity(1) : AKraterGround::GetPaint(EKraterLayer::Dust);
}

static void ShowLoad(UStaticMeshComponent* Mound, const FKraterLoad& Load)
{
	if (Load.Kg <= 0) { return; }
	const FLinearColor Colour = FKraterHoistModel::LoadColour(Load);
	auto* Paint = Cast<UMaterialInstanceDynamic>(Mound->GetMaterial(0));
	if (!Paint)
	{
		Paint = CastChecked<UMaterialInstanceDynamic>(UKraterShapes::Paint(Mound, Colour.ToFColor(true), 0, 0.95f));
		Mound->SetMaterial(0, Paint);
	}
	Paint->SetVectorParameterValue(TEXT("BaseColorFactor"), Colour);
	const float Iron = Load.Ground[EKraterLayer::MeteorIron] / Load.Kg;
	const float Glass = Load.Ground[EKraterLayer::VoidGlass] / Load.Kg;
	Paint->SetScalarParameterValue(TEXT("RoughnessFactor"), .95f - .43f * Iron - .65f * Glass);
	Paint->SetScalarParameterValue(TEXT("MetallicFactor"), .6f * Iron);
}

FKraterHoistModel FKraterHoistModel::Build(USceneComponent* Root, double L, TConstArrayView<TObjectPtr<UStaticMesh>> Bridge)
{
	const auto AddMesh = [](USceneComponent* Parent, UStaticMesh* Mesh, const FVector& Place)
	{
		UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(Parent->GetOwner());
		Part->SetupAttachment(Parent);
		Part->SetStaticMesh(Mesh);
		Part->SetRelativeLocation(Place * 100);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->RegisterComponent();
		return Part;
	};
	const auto Add = [&AddMesh](USceneComponent* Parent, EPiece Piece, const FVector& Place = FVector::ZeroVector) { return AddMesh(Parent, GetDefault<AKraterHoist>()->Pieces[Piece], Place); };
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
	const bool bBridge = !Bridge.IsEmpty();
	Model.Head = bBridge ? AddMesh(Root, Bridge[0], FVector::ZeroVector) : Add(Root, HeadPiece);
	Light(Model.Head, 1, TEXT("ffd9a0"));
	Light(Model.Head, 2, TEXT("ff3a24"));
	Model.Drum = Add(Model.Head, DrumPiece, Winch);

	// The boom is as many equal pieces as fit, stretched a little to end where it should
	const double Long = L + (bBridge ? 0 : Overhang) - BoomRoot, PieceLong = bBridge ? SpanLength : JibLength;
	const int32 Count = FMath::Max(1, FMath::RoundToInt32(Long / PieceLong));
	for (int32 N = 0; N < Count; N++)
	{
		AddMesh(Model.Head, bBridge ? Bridge[1].Get() : GetDefault<AKraterHoist>()->Pieces[Jib].Get(), FVector(0, BoomRoot + N * Long / Count, 0))->SetRelativeScale3D(FVector(1, Long / Count / PieceLong, 1));
	}
	Light(bBridge ? AddMesh(Model.Head, Bridge[2], FVector(0, L, 0)) : Add(Model.Head, Tip, FVector(0, BoomRoot + Long, 0)), 1, TEXT("ff3a24"));
	const double Tied = BoomRoot + FMath::RoundToDouble(Count * 0.7) * Long / Count;
	for (const double Side : { -0.03, 0.03 })
	{
		if (bBridge)
		{
			break; // it rests on both its ends
		}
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
	UKraterShapes::Fill(Heap, BucketFull, FVector2D(0.39, 0.07 - Trunnion), FVector2D(0.525, 0.74 - Trunnion));
	UKraterShapes::Fill(Pile, FMath::Pow(HopperFull, 1.0 / 3), FVector2D(0.22, 0.63), FVector2D(0.93, 1.87)); // a cone fills like this
}

AKraterHoist::AKraterHoist()
{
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
	Model = MakeModel();
	if (IsTold())
	{
		Known = Work;
		Shown.Show(FVector(Work.Height, Work.RunIn, Work.GetOut(GetBoom())), 0);
		Start(Spot);
	}
}

FKraterHoistModel AKraterHoist::MakeModel()
{
	return FKraterHoistModel::Build(RootComponent, GetDefault<UKraterTuning>()->HoistBoom);
}

double AKraterHoist::GetHopperCap() const
{
	return GetPower().Cap * GetDefault<UKraterTuning>()->HopperTrips;
}

void AKraterHoist::Place(const FKraterHoistSpot& NewSpot)
{
	if (!IsTold())
	{
		Spot = NewSpot;
	}
	SetActorLocationAndRotation(FVector(Spot.Stand, 0) * 100, FRotator(0, Spot.Face, 0));
	Swung = Spot.BoomTurn;
	Model.Head->SetRelativeRotation(FRotator(0, Swung, 0));
}

const TCHAR* AKraterHoist::Swing()
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const FKraterSite Site = GetWorld()->GetGameStateChecked<AKraterGameState>()->GetSite(this);
	const int32 Side = Spot.BoomTurn > 1 ? 1 : Spot.BoomTurn < -1 ? -1 : 0;
	const TCHAR* Problem = nullptr;
	for (int32 Step = 1; Step <= 2; Step++)
	{
		const FKraterHoistSpot Next = FKraterHoistSpot::Plan(Spot.Hopper, (Side + 1 + Step) % 3 - 1, Tune); // in the order of UKraterBuilder::Turn
		Problem = Next.Bucket.GetAbsMax() + 1 > FKraterField::Edge ? TEXT("Kova kazı alanının dışına iner") : Site.BucketProblem(Next.Bucket);
		Problem = Problem ? Problem : Site.BoomProblem({ Next.Stand, Next.Bucket });
		if (!Problem)
		{
			Spot = Next;
			Work.Retarget(GetBoom(), GetBoom()); // the bucket comes up first
			return nullptr;
		}
	}
	return Problem;
}

void AKraterHoist::Start(const FKraterHoistSpot& NewSpot)
{
	Place(NewSpot);
	Go();
}

void AKraterHoist::Preview(const FKraterHoistSpot& NewSpot, bool bCanStand)
{
	Place(NewSpot);
	if (!Plumb)
	{
		Plumb = UKraterShapes::Add(RootComponent, {});
		Plumb->SetUsingAbsoluteLocation(true);
		Plumb->SetUsingAbsoluteScale(true);
	}
	const FKraterField& Field = Ground->GetField();
	Sketch.Show(this, bCanStand, Field, FVector(Spot.Bucket, 0), GetPower().Catch);
	const double Floor = Field.TopAt(Spot.Bucket.X, Spot.Bucket.Y), Tall = FKraterHoistWork::Top - Floor;
	Plumb->SetWorldLocation(FVector(Spot.Bucket, Floor + Tall / 2) * 100);
	Plumb->SetWorldScale3D(FVector(0.08, 0.08, Tall));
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

double AKraterHoist::GetFloor() const
{
	for (const AKraterBore* Bore : GetWorld()->GetGameStateChecked<AKraterGameState>()->Bores)
	{
		if (FKraterSite::IsOver(Bore->GetStand().Foot, Spot.Bucket))
		{
			return Bore->GetDeck().Foot.Z + 0.02;
		}
	}
	return Ground->GetField().TopAt(Spot.Bucket.X, Spot.Bucket.Y) + 0.1;
}

bool AKraterHoist::Covers(const FVector& Place) const
{
	return FVector::Dist2D(Place, FVector(Spot.Bucket, 0) * 100) < GetPower().Catch * 100 && FMath::Abs(Place.Z - GetFloor() * 100) < 900;
}

bool AKraterHoist::IsInReach(const FVector& Place) const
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
	TArray<FVector> From;
	TArray<FKraterLoad*> Bags;
	for (TActorIterator<AKraterDigger> It(GetWorld()); It; ++It)
	{
		FKraterLoad* Bag = It->GetBagForHoist();
		if (Bag && Reaches(It->GetActorLocation()))
		{
			From.Add(It->GetActorLocation());
			Bags.Add(Bag);
		}
	}
	for (AKraterBore* Bore : GetWorld()->GetGameStateChecked<AKraterGameState>()->Bores)
	{
		if (Work.State == FKraterHoistWork::Fill && Bore->GetLoad().Kg > 0 && Covers(Bore->GetActorLocation()))
		{
			From.Add(Bore->GetHatch());
			Bags.Add(&Bore->GetLoad());
		}
	}
	const bool bLow = Work.State == FKraterHoistWork::Down || Work.State == FKraterHoistWork::Fill;
	const double Seconds = FMath::Clamp(DeltaSeconds, 0.001f, 0.1f);
	FVector Was(Work.Height, Work.RunIn, Work.GetOut(GetBoom())), Now = Was;
	const FKraterLoad Previous = IsTold() ? Known.Load : Work.Load;
	FKraterHoistWork::FStep Step;
	if (IsTold())
	{
		const FVector Told = Was;
		Was = Shown.Get();
		Now = Shown.Show(Told, Seconds);
		for (int32 N = 0; N < Bags.Num() && Work.Load.Kg > Known.Load.Kg; N++)
		{
			if (Bags[N]->Kg > 0)
			{
				Step.Took.Add(N);
			}
		}
		Step.bEmptied = Known.State == FKraterHoistWork::In && Work.State == FKraterHoistWork::Out;
		Known = Work;
	}
	else if (Work.Height < FKraterHoistWork::Top || FMath::IsNearlyEqual(Swung, Spot.BoomTurn)) // it waits up there while the boom swings
	{
		Step = Work.Run(Seconds, bLow ? GetFloor() : 0, Power, Bags, Tune, GetBoom());
	}
	Now = IsTold() ? Now : FVector(Work.Height, Work.RunIn, Work.GetOut(GetBoom()));
	const double Aside = Now.X > FKraterHoistWork::Top - 0.05 ? FMath::Abs(Spot.BoomTurn - Swung) : 0;
	if (Aside > 0)
	{
		Swung = FMath::FInterpConstantTo(Swung, Spot.BoomTurn, Seconds, FMath::Min(double(Tune.HoistSwing), 2 + Aside * 3)); // slower at the end
		Model.Head->SetRelativeRotation(FRotator(0, Swung, 0));
	}
	const double Turned = (Aside > 0 ? 0.5 : 0) + FMath::Abs(Now.X - Was.X) / (Power.Speed * Seconds) + Roll(FMath::Min(1.0, FMath::Abs(Now.Y - Was.Y) * GetBoom() / (Power.Speed * Seconds)), DeltaSeconds);
	Winding = FMath::FInterpTo(Winding, float(FMath::Min(1.0, Turned)), DeltaSeconds, 6.f);
	Speaker->Run(EKraterSound::Winch, Winding, (0.7f + 0.3f * Winding) * FMath::Pow(Power.Speed / Tune.HoistSpeed, 0.3) * (1 - 0.12f * Work.Load.Kg / Power.Cap)); // a full bucket slows it

	// Keep individual clods distinct when a bucket contains several layers.
	const auto LayerAt = [](const FKraterLoad& Load, float Fraction)
	{
		float Total = 0;
		for (float Mass : Load.Ground) { Total += Mass; }
		float At = Fraction * Total;
		for (int32 I = 0; I < UE_ARRAY_COUNT(Load.Ground); ++I)
		{
			At -= Load.Ground[I];
			if (At < 0) { return I; }
		}
		return int32(INDEX_NONE);
	};
	UKraterLumps* Lumps = Ground->GetLumps();
	const FVector Brim = Model.Bucket->GetComponentLocation() + Model.Bucket->GetUpVector() * 35;
	LumpTime -= DeltaSeconds;
	if (LumpTime <= 0 && !Step.Took.IsEmpty())
	{
		LumpTime = 0.08f;
		FKraterLoad Added = Work.Load;
		for (int32 I = 0; I < UE_ARRAY_COUNT(Added.Ground); ++I)
		{
			Added.Ground[I] = FMath::Max(0.f, Added.Ground[I] - Previous.Ground[I]);
		}
		for (const int32 N : Step.Took)
		{
			Lumps->Throw(From[N], Brim, 0, 60, LayerAt(Added, FMath::FRand()));
		}
	}
	if (Step.bEmptied)
	{
		Speaker->Play(EKraterSound::Dump);
		for (int32 N = 0; N < 32; N++) // out of the bucket into the chute, and down that into the hopper
		{
			const FVector Side(FMath::FRandRange(-0.35, 0.35), FMath::FRandRange(-0.2, 0.2), 0), Chute = GetActorTransform().TransformPosition((ChuteMouth + Side) * 100);
			const int32 Layer = LayerAt(Previous, (N + 0.5f) / 32);
			Lumps->Throw(Brim + GetActorTransform().TransformVector(Side * 60), Chute, N * 0.016f, 15, Layer);
			Lumps->Throw(Chute, GetActorTransform().TransformPosition((HopperMiddle + Side) * 100), N * 0.016f + UKraterLumps::Flight, 0, Layer);
		}
	}
	const bool bPours = Now.Y > FKraterHoistWork::TipFrom && (Work.State == FKraterHoistWork::Out || Work.Hopper.Kg < GetHopperCap()); // it waits upright over a full hopper
	Tipped = FMath::FInterpConstantTo(Tipped, bPours ? 1.f : 0.f, DeltaSeconds, Power.Speed);
	ShowLoad(Model.Heap, Work.Load);
	ShowLoad(Model.Pile, Work.Hopper);
	Model.Pose(Now.Z, Now.X, Tipped, Work.Load.Kg / Power.Cap, Work.Hopper.Kg / GetHopperCap());
}
