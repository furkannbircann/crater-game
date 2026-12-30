#include "KraterScene.h"
#include "KraterField.h"
#include "KraterShapes.h"
#include "KraterTuning.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** Where the yard is, in metres: between the furnace's back and the foot of the wall. */
	const FVector YardPlace(0, -37.2, 0);
	/** The way all flags blow, in degrees. */
	constexpr double WindYaw = 25;

	/** On the crater's wall, so deep in it that the lower side of something this wide does not hang in the air. In centimetres. */
	FVector OnWall(double Far, double Turn, double Wide)
	{
		const double X = Far * FMath::Cos(Turn), Y = Far * FMath::Sin(Turn), Low = (Far - Wide) / Far;
		return FVector(X, Y, FKraterField::CraterHeight(X * Low, Y * Low) - 0.04 * Wide) * 100;
	}
}

AKraterScene::AKraterScene()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Flag(TEXT("/Game/Krater/Machines/SM_BorderFlag.SM_BorderFlag")), Rock(TEXT("/Game/Krater/Machines/SM_CraterRock.SM_CraterRock")), Spire(TEXT("/Game/Krater/Machines/SM_CraterSpire.SM_CraterSpire"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Yard(TEXT("/Game/Krater/Machines/SM_Yard.SM_Yard")), Wreck(TEXT("/Game/Krater/Machines/SM_OldDigger.SM_OldDigger"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Cloth(TEXT("/Game/Krater/Effects/M_Pennant.M_Pennant")), Pole(TEXT("/Game/Krater/Effects/M_PennantPole.M_PennantPole"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> RockSkin(TEXT("/Game/Krater/Effects/M_RockSkin.M_RockSkin")), SpireSkin(TEXT("/Game/Krater/Effects/M_SpireSkin.M_SpireSkin"));

	UInstancedStaticMeshComponent* Flags = AddAll(TEXT("Flags"), Flag.Object, Pole.Object, PlaceFlags());
	Flags->SetMaterial(1, Cloth.Object);
	Flags->ShadowCacheInvalidationBehavior = EShadowCacheInvalidationBehavior::Static; // the waving is not worth a new shadow in every frame
	Flags->SetWorldPositionOffsetDisableDistance(4500);
	AddAll(TEXT("Rocks"), Rock.Object, RockSkin.Object, PlaceRocks(false));
	AddAll(TEXT("Spires"), Spire.Object, SpireSkin.Object, PlaceRocks(true));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Stone(TEXT("/Game/Krater/Machines/SM_CraterStone.SM_CraterStone"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Sandstone(TEXT("/Game/Krater/Effects/M_StoneSand.M_StoneSand")), Basalt(TEXT("/Game/Krater/Effects/M_StoneBasalt.M_StoneBasalt")), Salt(TEXT("/Game/Krater/Effects/M_StoneSalt.M_StoneSalt")), Copper(TEXT("/Game/Krater/Effects/M_StoneCopper.M_StoneCopper"));
	UMaterialInterface* const StoneSkins[StoneKinds] = { Sandstone.Object, Basalt.Object, Salt.Object, Copper.Object };
	for (int32 Kind = 0; Kind < StoneKinds; Kind++)
	{
		AddAll(*FString::Printf(TEXT("Stones%d"), Kind), Stone.Object, StoneSkins[Kind], PlaceStones(Kind));
	}

	const auto Put = [this](const TCHAR* Name, UStaticMesh* Model, const FVector& Place, const FRotator& Turn)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(RootComponent);
		Part->SetStaticMesh(Model);
		Part->SetRelativeLocationAndRotation(Place, Turn);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return Part;
	};
	Put(TEXT("Yard"), Yard.Object, YardPlace * 100, FRotator::ZeroRotator);
	Put(TEXT("Wreck"), Wreck.Object, OnWall(FKraterField::FlatTo + 13, FMath::DegreesToRadians(104.0), 5), FRotator(-6, 18, 9)); // across the pit, before the eyes of whoever comes out of the camp

	const auto At = [](double X0, double Y0, double X1, double Y1, double High) { return FBox(YardPlace + FVector(X0, -Y1, 0), YardPlace + FVector(X1, -Y0, High)); }; // the model's Y points the other way
	UKraterShapes::AddWalls(this, {
		At(-3.55, 0.28, -0.40, 1.62, 1.75), // the tank
		At(-3.75, -2.00, -0.55, -0.50, 1.05), // the pipes
		At(0.15, 0.05, 1.40, 2.50, 0.90), // the drums
		At(1.10, 2.10, 2.30, 2.55, 1.45), // the gear
		At(1.95, -1.50, 3.05, -1.05, 1.45), // the bottles
		At(2.20, -0.28, 2.90, 0.48, 0.70), // the copper
		At(2.55, 1.15, 3.55, 1.95, 1.20), // the crates
		At(1.55, 0.18, 1.69, 0.32, 3.00), // the post of the lamp
		At(-2.30, 2.05, -0.40, 3.45, 0.55) // the slag
	});

	// The border: boxes in a ring whose inside is where it has to be
	const double Radius = GetDefault<UKraterTuning>()->BorderRadius * 100;
	constexpr int32 Sides = 72;
	constexpr double Thick = 200, Tall = 2000;
	for (int32 N = 0; N < Sides; N++)
	{
		const FRotator Turn(0, 360.0 * N / Sides, 0);
		UBoxComponent* Side = CreateDefaultSubobject<UBoxComponent>(*FString::Printf(TEXT("Border%d"), N));
		Side->SetupAttachment(RootComponent);
		Side->SetRelativeLocationAndRotation(Turn.Vector() * (Radius * FMath::Cos(UE_DOUBLE_PI / Sides) + Thick) + FVector(0, 0, Tall / 2), Turn);
		Side->SetBoxExtent(FVector(Thick, (Radius + 2 * Thick) * FMath::Tan(UE_DOUBLE_PI / Sides) + 5, Tall));
		Side->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Side->SetCollisionObjectType(ECC_WorldStatic);
		Side->SetCollisionResponseToAllChannels(ECR_Ignore);
		Side->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
		Side->SetCanEverAffectNavigation(false);
	}
}

UInstancedStaticMeshComponent* AKraterScene::AddAll(const TCHAR* Name, UStaticMesh* Model, UMaterialInterface* Paint, const TArray<FTransform>& Places)
{
	UInstancedStaticMeshComponent* All = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
	All->SetupAttachment(RootComponent);
	All->SetStaticMesh(Model);
	All->SetMaterial(0, Paint);
	All->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	All->AddInstances(Places, false);
	return All;
}

bool AKraterScene::IsInside(const FVector& Place)
{
	return Place.Size2D() < GetDefault<UKraterTuning>()->BorderRadius * 100;
}

TArray<FTransform> AKraterScene::PlaceRocks(bool bSpires)
{
	const double Border = GetDefault<UKraterTuning>()->BorderRadius;
	FRandomStream Random(bSpires ? 41 : 17);
	TArray<FTransform> Places;
	const int32 Count = bSpires ? 8 : 11;
	for (int32 N = 0; N < Count; N++)
	{
		const double Turn = UE_DOUBLE_TWO_PI * (N + Random.FRandRange(-0.42f, 0.42f)) / Count, Out = bSpires ? Random.FRandRange(5.f, 20.f) : 14 * FMath::Square(Random.FRand());
		for (int32 Piece = 0; Piece < (bSpires ? 1 : 5); Piece++) // a big one with what broke off it lying round
		{
			const double Size = bSpires ? Random.FRandRange(0.7f, 1.35f) : Piece == 0 ? Random.FRandRange(0.9f, 1.9f) : Random.FRandRange(0.15f, 0.5f), Wide = Size * (bSpires ? 3.3 : 2.1);
			const double Aside = Piece == 0 ? 0 : Random.FRandRange(-0.09f, 0.09f), Far = Border + 0.5 + Wide + Out + (Piece == 0 ? 0 : Random.FRandRange(-1.f, 4.f) * Out / 14);
			Places.Add(FTransform(FRotator(0, Random.FRandRange(0.f, 360.f), 0), OnWall(Far, Turn + Aside, Wide), FVector(Size, Size, Size * Random.FRandRange(0.8f, 1.15f))));
		}
	}
	return Places;
}

TArray<FTransform> AKraterScene::PlaceStones(int32 Kind)
{
	constexpr int32 Heaps = 18, InHeap = 8;
	const double Border = GetDefault<UKraterTuning>()->BorderRadius;
	FRandomStream Random(100 + Kind);
	TArray<FTransform> Places;
	for (int32 Heap = 0; Heap < Heaps; Heap++)
	{
		const double Turn = UE_DOUBLE_TWO_PI * (Heap + Random.FRandRange(-0.5f, 0.5f) + 0.25 * Kind) / Heaps, Out = 26 * FMath::Square(Random.FRand());
		for (int32 N = 0; N < InHeap; N++) // one big one, and smaller ones that rolled away from it
		{
			const double Size = N == 0 ? Random.FRandRange(0.45f, 1.3f) : Random.FRandRange(0.10f, 0.42f), Away = N == 0 ? 0 : Random.FRandRange(-4.f, 4.f);
			const double Far = Border + 0.4 + 1.5 * Size + Out + (N == 0 ? 0 : Random.FRandRange(0.f, 5.f)), At = Turn + Away / Far;
			const double X = Far * FMath::Cos(At), Y = Far * FMath::Sin(At);
			constexpr double E = 1.5; // the slope is drawn with straight pieces about this long, which cut off its humps
			const double West = FKraterField::CraterHeight(X - E, Y), East = FKraterField::CraterHeight(X + E, Y), South = FKraterField::CraterHeight(X, Y - E), North = FKraterField::CraterHeight(X, Y + E);
			const double High = FMath::Min(FKraterField::CraterHeight(X, Y), (West + East + South + North) / 4) - 0.12 * Size;
			const FQuat Lie = FQuat::FindBetweenNormals(FVector::UpVector, FVector(West - East, South - North, 2 * E).GetSafeNormal()) * FRotator(Random.FRandRange(-20.f, 20.f), Random.FRandRange(0.f, 360.f), Random.FRandRange(-20.f, 20.f)).Quaternion();
			Places.Add(FTransform(Lie, FVector(X, Y, High) * 100, FVector(Size, Size * Random.FRandRange(0.7f, 1.2f), Size * Random.FRandRange(0.5f, 1.f))));
		}
	}
	return Places;
}

TArray<FTransform> AKraterScene::PlaceFlags()
{
	constexpr double Out = FKraterField::Edge + 0.4;
	constexpr int32 Gaps = 10;
	TArray<FTransform> Places;
	for (int32 Side = 0; Side < 4; Side++)
	{
		for (int32 N = 0; N < Gaps; N++)
		{
			const FVector Place = FRotator(0, 90 * Side, 0).RotateVector(FVector(Out, Out * (2.0 * N / Gaps - 1), 0));
			Places.Add(FTransform(FRotator(0, WindYaw, 0), Place * 100, FVector(N == 0 ? 1.8 : 1)));
		}
	}
	return Places;
}
