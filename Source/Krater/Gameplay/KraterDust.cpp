#include "KraterDust.h"
#include "KraterField.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

FVector FKraterSpray::ChipScale(int32 Layer)
{
	static const FVector Shapes[] = {
		{.58,.58,.52}, {1.35,1,.32}, {1.3,.68,.4}, {1.35,1.2,1.4}, {1.45,.26,.19}, {.95,.38,.15}
	};
	static_assert(UE_ARRAY_COUNT(Shapes) == EKraterLayer::Bedrock);
	return Layer >= 0 && Layer < EKraterLayer::Bedrock ? Shapes[Layer] : FVector::OneVector;
}

void FKraterSpray::Burst(const FVector& Place, const FVector& Away, const FLinearColor& Colour, float Amount, const FVector& Pull, int32 Layer)
{
	const FVector Up = -Pull.GetSafeNormal();
	const FVector Shape = ChipScale(Layer);
	const bool bFine = Layer == EKraterLayer::Dust;
	const int32 NewBits = FMath::RoundToInt32(5 + 21 * Amount), NewPuffs = Layer >= EKraterLayer::BlueRock ? 1 : FMath::RoundToInt32(2 + 4 * Amount);
	const FLinearColor Dust = (FMath::Lerp(Colour, FLinearColor(0.9f, 0.55f, 0.33f), 0.35f) * 2.3f).GetClamped(); // light goes through it, so only a pale one is as bright as the ground
	for (int32 N = 0; N < NewBits && Bits.Num() < MostBits; N++)
	{
		const FVector Side = FMath::VRand();
		const float Luck = FMath::FRand();
		Bits.Add({ Place + Away * 8 + Side * FMath::FRandRange(0.f, 14 + 22 * Amount), Away * FMath::FRandRange(110.f, 380.f) + Side * 140 + Up * FMath::FRandRange(60.f, 260.f),
			FRotator(FMath::FRandRange(0.f, 360.f), FMath::FRandRange(0.f, 360.f), 0), FRotator(FMath::FRandRange(-700.f, 700.f), FMath::FRandRange(-500.f, 500.f), 0),
			Colour * FMath::FRandRange(0.3f, Layer == EKraterLayer::MeteorIron ? .55f : 1.1f), 2 + 7 * Luck * Luck * Luck,
			Layer == EKraterLayer::VoidGlass ? .42f : FMath::FRandRange(0.8f, 1.3f), Pull * (Layer == EKraterLayer::Basalt ? 1.5 : 1.), Shape }); // many small ones, a few big ones
	}
	for (int32 N = 0; N < NewPuffs; N++)
	{
		const FVector Side = FMath::VRand();
		Add({ Place + Away * 10 + Side * 16, Away * FMath::FRandRange(50.f, 130.f) + Side * 45 + Up * (bFine ? -20 : 25), Dust, FMath::FRandRange(24.f, 40.f), FMath::FRandRange(80.f, 130.f), 0.35f + 0.25f * Amount, bFine ? .54f : FMath::FRandRange(0.8f, 1.4f) });
	}
}

void FKraterSpray::Add(const FPuff& Puff)
{
	if (Puffs.Num() < MostPuffs)
	{
		Puffs.Add_GetRef(Puff).Seed = FMath::FRand();
	}
}

void FKraterSpray::Step(float DeltaSeconds, const TFunction<bool(const FVector&)>& IsSolid)
{
	for (FBit& Bit : Bits)
	{
		Bit.Left -= DeltaSeconds;
		if (Bit.Speed.IsZero())
		{
			continue;
		}
		Bit.Speed += Bit.Pull * DeltaSeconds;
		const FVector Next = Bit.Place + Bit.Speed * DeltaSeconds;
		if ((Bit.Speed | Bit.Pull) > 0 && IsSolid && IsSolid(Next))
		{
			Bit.Speed = FVector::ZeroVector;
			Bit.Left = FMath::Min(Bit.Left, 0.35f);
			continue;
		}
		Bit.Place = Next;
		Bit.Turn += Bit.Spin * DeltaSeconds;
	}
	for (FPuff& Puff : Puffs)
	{
		Puff.Age += DeltaSeconds;
		Puff.Place += Puff.Speed * DeltaSeconds;
		Puff.Speed *= FMath::Exp(-DeltaSeconds * 1.6f / Puff.Life); // the air holds it up, a short one sooner
		if (Path)
		{
			Path(Puff);
		}
	}
	Bits.RemoveAll([](const FBit& Bit) { return Bit.Left <= 0; });
	Puffs.RemoveAll([](const FPuff& Puff) { return Puff.Age >= Puff.Life; });
}

UKraterDust::UKraterDust()
{
	PrimaryComponentTick.bCanEverTick = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ClodModel(TEXT("/Game/Krater/Machines/SM_SoilClod.SM_SoilClod"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane.Plane"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> GritPaint(TEXT("/Game/Krater/Effects/M_Grit.M_Grit"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> SmokePaint(TEXT("/Game/Krater/Effects/M_Puff.M_Puff"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ShinePaint(TEXT("/Game/Krater/Effects/M_ShiningDust.M_ShiningDust"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> SmallPaint(TEXT("/Game/Krater/Effects/M_SmallPuff.M_SmallPuff"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> SparkPaint(TEXT("/Game/Krater/Effects/M_Spark.M_Spark"));
	Shine = ShinePaint.Object;
	Spark = SparkPaint.Object;
	SmallSmoke = SmallPaint.Object;
	Clod = ClodModel.Object;
	Sheet = Plane.Object;
	Grit = GritPaint.Object;
	Smoke = SmokePaint.Object;
}

void UKraterDust::BeginPlay()
{
	Super::BeginPlay();
	Grit->EnsureIsComplete(); // or the editor would draw the first ones grey, while it still readies the shaders
	UMaterialInterface* Puffs = bSparks ? Spark : bShines ? Shine : bSmall ? SmallSmoke : Smoke;
	Puffs->EnsureIsComplete();
	BitPool = AddPool(Clod, Grit, FKraterSpray::MostBits, 3);
	PuffPool = AddPool(Sheet, Puffs, FKraterSpray::MostPuffs, 6);
	PuffPool->SetTranslucentSortPriority(bSparks ? 3 : bShines ? 1 : 0);
}

UInstancedStaticMeshComponent* UKraterDust::AddPool(UStaticMesh* Mesh, UMaterialInterface* Material, int32 Count, int32 Numbers)
{
	UInstancedStaticMeshComponent* Pool = NewObject<UInstancedStaticMeshComponent>(GetOwner());
	Pool->SetupAttachment(this);
	Pool->SetUsingAbsoluteLocation(true);
	Pool->SetUsingAbsoluteRotation(true);
	Pool->SetUsingAbsoluteScale(true);
	Pool->SetStaticMesh(Mesh);
	Pool->SetMaterial(0, Material);
	Pool->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Pool->SetCastShadow(false);
	Pool->SetAffectDistanceFieldLighting(false);
	Pool->SetVisibleInRayTracing(false);
	Pool->SetNumCustomDataFloats(Numbers);
	Pool->SetVisibility(false);
	Pool->RegisterComponent();
	TArray<FTransform> Places;
	Places.Init(FTransform(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector), Count);
	Pool->AddInstances(Places, false);
	return Pool;
}

void UKraterDust::TickComponent(float DeltaSeconds, ELevelTick Type, FActorComponentTickFunction* Function)
{
	Super::TickComponent(DeltaSeconds, Type, Function);
	Spray.Step(DeltaSeconds, IsSolid);
	TArray<FTransform> Places;
	TArray<float> Numbers;
	const auto Show = [&](UInstancedStaticMeshComponent* Pool, int32 Count)
	{
		const int32 Used = Places.Num();
		if (Used > 0) // or it is hidden, and nothing has to be moved
		{
			Numbers.SetNumZeroed(Count * Pool->NumCustomDataFloats);
			Places.SetNum(Count);
			for (int32 N = Used; N < Count; N++)
			{
				Places[N] = FTransform(FQuat::Identity, Places[0].GetLocation(), FVector::ZeroVector);
			}
			Pool->SetCustomData(0, Count - 1, Numbers, false);
			Pool->BatchUpdateInstancesTransforms(0, Places, true, true, true);
		}
		Pool->SetVisibility(Used > 0);
	};
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	const FVector Eye = Player && Player->PlayerCameraManager ? Player->PlayerCameraManager->GetCameraLocation() : FVector::ZeroVector;
	for (const FKraterSpray::FBit& Bit : Spray.Bits)
	{
		if (FVector::DistSquared(Eye, Bit.Place) > FMath::Square(Bit.Size * 350.)) { continue; }
		Places.Emplace(Bit.Turn, Bit.Place, Bit.Scale * (Bit.Size / 100 * FMath::Min(1.f, Bit.Left / 0.3f)));
		Numbers.Append({ Bit.Colour.R, Bit.Colour.G, Bit.Colour.B });
	}
	Show(BitPool, FKraterSpray::MostBits);

	Places.Reset();
	Numbers.Reset();
	for (const FKraterSpray::FPuff& Puff : Spray.Puffs)
	{
		const float Age = Puff.Age / Puff.Life;
		const FQuat Facing = bSparks ? FRotationMatrix::MakeFromXZ(Puff.Speed, Eye - Puff.Place).ToQuat()
			: FRotationMatrix::MakeFromZX(Eye - Puff.Place, FVector::UpVector).ToQuat() * FQuat(FVector::UpVector, (Puff.Seed * 6 + (Puff.Seed - 0.5f) * Puff.Age));
		const double Size = FMath::Lerp(Puff.Size, Puff.Grown, FMath::Pow(Age, 0.7f)) / 100;
		Places.Emplace(Facing, Puff.Place, FVector(bSparks ? Size + Puff.Speed.Size() * 0.0006 : Size, Size, Size));
		Numbers.Append({ Puff.Colour.R, Puff.Colour.G, Puff.Colour.B, Puff.Cover * FMath::Min(1.f, Puff.Age / 0.1f) * FMath::Pow(1 - Age, Puff.Wear), Puff.Seed, Age });
	}
	Show(PuffPool, FKraterSpray::MostPuffs);
}
