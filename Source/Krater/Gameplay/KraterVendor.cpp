#include "KraterVendor.h"
#include "KraterBore.h"
#include "KraterCatcher.h"
#include "KraterGameState.h"
#include "KraterGate.h"
#include "KraterHoist.h"
#include "KraterLaser.h"
#include "KraterMole.h"
#include "KraterNest.h"
#include "KraterShaker.h"
#include "KraterShapes.h"
#include "KraterSpeaker.h"
#include "KraterTablet.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// Where make_seller.py put things, in centimetres: the clerk on the floor; the window with the shelves, how far its rows are apart, a board, the box a grille winds into, and the back
	const FVector ClerkPlace(-165, 20, 31);
	constexpr double WindowLeft = -17, WindowWide = 270, Sill = 70, RowHigh = 65, Board = 2, Box = 9, GrilleOut = 106, BackAt = 15;
	constexpr double Clear = RowHigh - Board - Box;
	constexpr int32 Pieces = 7;
	/** Seconds a grille takes, as long as its sound runs before the stop. */
	constexpr float WindTime = 2.7f;
	/** How far the clerk turns before the register is in the way, in degrees. */
	constexpr float ClerkTurn = 35;
	// The crane on the roof and its hook, as make_showpieces.py has it
	const FVector CranePlace(-75, 55, 303), CraneHook(145, 0, 198);
	constexpr double CraneScale = 1.3;
	/** How far the digger on the hook turns and leans in the wind, in degrees, and the seconds that each takes. */
	constexpr float DiggerTurn = 7, DiggerLean = 1.4f, TurnTime = 11, LeanTime = 3.7f;
	/** From this far the small machines are too small to see, in centimetres. */
	constexpr float ShownFrom = 4000;

	/** What stands where: the row from the lowest up, the place in it and how many it has, and the degrees the machine is turned. */
	struct FShelf { int32 Row, At, Of; double Turn; };
	const FShelf Shelves[EKraterMachine::Count] = {
		{ 2, 0, 3, 65 }, { 2, 1, 3, -20 }, { 2, 2, 3, 25 }, // hoist, belt, shaker
		{ 1, 0, 3, 35 }, { 1, 1, 3, 60 }, { 0, 0, 4, 20 }, // drill, mole, gate
		{ 0, 1, 4, 20 }, { 0, 2, 4, 200 }, { 0, 3, 4, 30 }, { 1, 2, 3, 70 }, // nest, catcher, laser, bridge crane
	};

	/** The middle of a bay's front edge, on its board. */
	FVector FrontOf(int32 Machine)
	{
		const FShelf& Shelf = Shelves[Machine];
		return FVector(WindowLeft + (Shelf.At + 0.5) * WindowWide / Shelf.Of, GrilleOut, Sill + Shelf.Row * RowHigh);
	}
	double WideOf(int32 Machine) { return WindowWide / Shelves[Machine].Of; }
	bool IsForSale(int32 Machine) { return FKraterStock::BuildPrice(Machine, 0, *GetDefault<UKraterTuning>()).IsSet(); }

	/** The space that parts take on the axes of something, all as they stand now. */
	FBox SpaceOf(TConstArrayView<TObjectPtr<UStaticMeshComponent>> Parts, const FTransform& On)
	{
		FBox All(ForceInit);
		for (const UStaticMeshComponent* Part : Parts)
		{
			All += Part->GetStaticMesh()->GetBoundingBox().TransformBy(Part->GetComponentTransform().GetRelativeTransform(On));
		}
		return All;
	}
}

AKraterVendor::AKraterVendor()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ShellModel(TEXT("/Game/Krater/Machines/SM_Seller.SM_Seller"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> FrontModel(TEXT("/Game/Krater/Camp/SM_SellerShelves.SM_SellerShelves"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ClerkModel(TEXT("/Game/Krater/Machines/SM_Clerk.SM_Clerk"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> GrilleModel(TEXT("/Game/Krater/Machines/SM_BayGrille.SM_BayGrille"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> GrilleSkin(TEXT("/Game/Krater/Effects/M_BayGrilleSkin.M_BayGrilleSkin"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PadlockModel(TEXT("/Game/Krater/Machines/SM_Padlock.SM_Padlock"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> BeltRun(TEXT("/Game/Krater/Machines/SM_BeltRun.SM_BeltRun")), BeltLeg(TEXT("/Game/Krater/Machines/SM_BeltLeg.SM_BeltLeg")), BeltEnd(TEXT("/Game/Krater/Machines/SM_BeltEnd.SM_BeltEnd"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> BridgeHead(TEXT("/Game/Krater/Machines/SM_BridgeHead.SM_BridgeHead")), BridgeSpan(TEXT("/Game/Krater/Machines/SM_BridgeSpan.SM_BridgeSpan")), BridgeFoot(TEXT("/Game/Krater/Machines/SM_BridgeFoot.SM_BridgeFoot"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Satellite(TEXT("/Game/Krater/Machines/SM_Satellite.SM_Satellite"));
	BeltParts = { BeltRun.Object, BeltLeg.Object, BeltEnd.Object };
	BridgeParts = { BridgeHead.Object, BridgeSpan.Object, BridgeFoot.Object };
	PadlockMesh = PadlockModel.Object;
	SatelliteMesh = Satellite.Object;
	const auto Add = [this](const TCHAR* Name, UStaticMesh* Model, const FVector& Place = FVector::ZeroVector)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(RootComponent);
		Part->SetStaticMesh(Model);
		Part->SetRelativeLocation(Place);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return Part;
	};
	Add(TEXT("Shell"), ShellModel.Object);
	Front = Add(TEXT("Front"), FrontModel.Object);
	Clerk = Add(TEXT("Clerk"), ClerkModel.Object, ClerkPlace);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CraneModel(TEXT("/Game/Krater/Camp/SM_BigCrane.SM_BigCrane")), DiggerModel(TEXT("/Game/Krater/Camp/SM_BigDigger.SM_BigDigger"));
	Crane = UKraterShapes::AddShowpiece(this, CraneModel.Object, CranePlace, FVector(86, 14, 162), FRotator(-52, 23, 0), 30, 500);
	Crane->SetRelativeScale3D(FVector(CraneScale));
	Digger = Add(TEXT("Digger"), DiggerModel.Object, CranePlace + CraneHook * CraneScale);
	Digger->SetRelativeScale3D(FVector(CraneScale));
	Grilles = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Grilles"));
	Grilles->SetupAttachment(RootComponent);
	Grilles->SetStaticMesh(GrilleModel.Object);
	Grilles->SetMaterial(0, GrilleSkin.Object);
	Grilles->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Grilles->SetCastShadow(false);
	for (int32 N = 0; N < EKraterMachine::Count * Pieces; N++)
	{
		Grilles->AddInstance(FTransform::Identity);
	}
	UKraterShapes::AddWalls(this, {
		FBox(FVector(-2.75, -1.2, 0), FVector(2.75, 1.2, 3.1)), // the container
		FBox(FVector(-2.68, 1.2, 0), FVector(-0.18, 1.56, 1.05)), // the counter
		FBox(FVector(-2.75, 1.2, 2.5), FVector(-0.18, 2.12, 3.0)), // the awning
		FBox(FVector(-1.0, 0.3, 3.1), FVector(-0.5, 0.8, 5.4)), // the crane on the roof
		FBox(FVector(0.35, 0.1, 4.0), FVector(2.65, 1.0, 5.1)), // the digger on its hook
		FBox(FVector(2.75, -0.98, 0), FVector(3.43, 1.2, 0.9)), // the drums and the gear
	});

	const auto Light = [this](const TCHAR* Name, const FVector& Place, float Strength)
	{
		USpotLightComponent* Lamp = CreateDefaultSubobject<USpotLightComponent>(Name);
		Lamp->SetupAttachment(RootComponent);
		Lamp->SetRelativeLocationAndRotation(Place, FRotator(-90, 0, 0));
		Lamp->SetInnerConeAngle(50.f);
		Lamp->SetOuterConeAngle(80.f);
		Lamp->SetIntensityUnits(ELightUnits::Candelas);
		Lamp->SetIntensity(Strength);
		Lamp->SetLightColor(FLinearColor(1.f, 0.8f, 0.52f));
		Lamp->SetAttenuationRadius(700.f);
		Lamp->SetCastShadows(false);
	};
	Light(TEXT("CounterLamp"), FVector(-142, 75, 286), 6);

	Speaker = CreateDefaultSubobject<UKraterSpeaker>(TEXT("Speaker"));
	Speaker->SetupAttachment(RootComponent);
	Speaker->SetRelativeLocation(FVector(118, 110, 280));
	Speaker->SetReach(3, 32);
}

void AKraterVendor::BeginPlay()
{
	Super::BeginPlay();
	// The materials of a model after its first are for the game to colour
	Front->SetMaterial(1, UKraterShapes::Paint(this, FColor::FromHex("ffd9a0"), 5, 0.5f));
	Front->SetMaterial(2, UKraterShapes::Paint(this, FColor::FromHex("ff3a24"), 6, 0.5f));
	Clerk->SetMaterial(1, UKraterShapes::Paint(this, FColor::FromHex("ffd76a"), 5, 0.5f));

	Dark = UKraterShapes::Paint(this, FColor::FromHex("08070a"), 0, 1);
	StripOn = UKraterShapes::Paint(this, FColor::FromHex("ffd9a0"), 5, 0.5f);
	StripOff = UKraterShapes::Paint(this, FColor::FromHex("2a2420"), 0, 0.5f);
	for (int32 Machine = 0; Machine < EKraterMachine::Count; Machine++)
	{
		if (IsForSale(Machine))
		{
			Fill(Machine);
		}
		else
		{
			Wind(Machine); // an empty bay behind its shutter
		}
	}
	Crane->SetMaterial(1, UKraterShapes::Paint(this, FColor::FromHex("ffd9a0"), 5, 0.5f));
	Tablet = GetWorld()->SpawnActor<AKraterTablet>(GetActorLocation() + FVector(-88, 128, 104), FRotator::ZeroRotator);
}

void AKraterVendor::Fill(int32 Machine)
{
	FKraterBay& Bay = Bays[Machine];
	USceneComponent* Small = NewObject<USceneComponent>(this);
	Small->SetupAttachment(RootComponent);
	Small->SetRelativeRotation(FRotator(Machine == EKraterMachine::Belt ? 28 : 0, Shelves[Machine].Turn, 0)); // a belt climbs, and lying flat it could not be seen from below
	Small->RegisterComponent();
	const auto Add = [this, Small](UStaticMesh* Mesh, const FTransform& At)
	{
		UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
		Part->SetupAttachment(Small);
		Part->SetStaticMesh(Mesh);
		Part->SetRelativeTransform(At);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->RegisterComponent();
		return Part;
	};

	const TSubclassOf<AKraterMachine> Kinds[EKraterMachine::Count] = { nullptr, nullptr, AKraterShaker::StaticClass(), AKraterBore::StaticClass(), AKraterMole::StaticClass(), AKraterGate::StaticClass(), AKraterNest::StaticClass(), AKraterCatcher::StaticClass(), AKraterLaser::StaticClass(), nullptr };
	if (Machine == EKraterMachine::Hoist)
	{
		FKraterHoistModel::Build(Small, 3.4);
	}
	else if (Machine == EKraterMachine::Bridge)
	{
		FKraterHoistModel::Build(Small, 7.5, BridgeParts);
	}
	else if (Machine == EKraterMachine::Belt)
	{
		constexpr double Long = 2;
		for (int32 N = 0; N < Long; N++)
		{
			Add(BeltParts[0], FTransform(FVector(N * 100, 0, 0)));
		}
		Add(BeltParts[1], FTransform(FVector(Long * 50, 0, 0)));
		Add(BeltParts[2], FTransform(FVector(Long * 100, 0, 0)));
		Add(BeltParts[2], FTransform(FRotator(0, 180, 0), FVector::ZeroVector));
		UKraterShapes::Add(Small, { FKraterShape::Box, FVector(Long + 2.4, 0.65, 0.02), FColor::FromHex("1c1a1b"), FVector(Long / 2, 0, 0.445) }); // its rubber
	}
	else
	{
		// A real one stands here for a moment, to be copied: so the shelves always show what is sold
		AKraterMachine* Real = GetWorld()->SpawnActor<AKraterMachine>(Kinds[Machine]);
		TInlineComponentArray<UStaticMeshComponent*> Parts(Real);
		Parts.RemoveAll([](const UStaticMeshComponent* Part) { return !Part->IsVisible() || !Part->GetStaticMesh() || Part->IsA<UInstancedStaticMeshComponent>() || Part->IsUsingAbsoluteLocation(); });
		TArray<UStaticMeshComponent*> Copies;
		for (const UStaticMeshComponent* Part : Parts)
		{
			UStaticMeshComponent* Copy = Copies.Add_GetRef(Add(Part->GetStaticMesh(), FTransform::Identity));
			for (int32 N = 0; N < Part->GetNumMaterials(); N++)
			{
				UMaterialInterface* Paint = Part->GetMaterial(N);
				if (UMaterialInstanceDynamic* Own = Cast<UMaterialInstanceDynamic>(Paint)) // that goes with the real one
				{
					UMaterialInstanceDynamic* Mine = UMaterialInstanceDynamic::Create(Own->Parent, this);
					Mine->CopyParameterOverrides(Own);
					Paint = Mine;
				}
				Copy->SetMaterial(N, Paint);
			}
		}
		if (AKraterMole* Mole = Cast<AKraterMole>(Real))
		{
			Mole->Preview(FKraterMoleSpot::Plan(FVector2D(0, 27)), true); // into its station
		}
		for (int32 N = 0; N < Copies.Num(); N++)
		{
			Copies[N]->SetRelativeTransform(Parts[N]->GetComponentTransform().GetRelativeTransform(Real->GetActorTransform()));
		}
		Real->Destroy();
		if (Machine == EKraterMachine::Laser)
		{
			Add(SatelliteMesh, FTransform(FRotator::ZeroRotator, FVector(0, 0, 330), FVector(0.45)));
		}
	}

	TArray<USceneComponent*> All;
	Small->GetChildrenComponents(true, All);
	for (USceneComponent* Child : All)
	{
		UStaticMeshComponent* Part = Cast<UStaticMeshComponent>(Child);
		if (Part && Part->IsVisible())
		{
			Bay.Parts.Add(Part);
			Bay.Paints.Append(Part->GetMaterials());
			Part->SetCastShadow(false);
			Part->SetCullDistance(ShownFrom);
		}
	}
	// As big as its bay lets it be
	FBox Room;
	const FBox Is = GetShown(Machine, Room);
	const FVector Share = Room.GetSize() / Is.GetSize();
	const double Size = Share.GetMin();
	Small->SetRelativeScale3D(FVector(Size));
	Small->SetRelativeLocation(FVector(Room.GetCenter().X, Room.GetCenter().Y, Room.Min.Z) - FVector(Is.GetCenter().X, Is.GetCenter().Y, Is.Min.Z) * Size);

	const FVector Edge = FrontOf(Machine);
	Bay.Padlock = NewObject<UStaticMeshComponent>(this);
	Bay.Padlock->SetupAttachment(RootComponent);
	Bay.Padlock->SetStaticMesh(PadlockMesh);
	Bay.Padlock->SetRelativeLocation(Edge);
	Bay.Padlock->SetRelativeScale3D(FVector(0.4));
	Bay.Padlock->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Bay.Padlock->SetCullDistance(ShownFrom);
	Bay.Padlock->RegisterComponent();
	Bay.Strip = UKraterShapes::Add(RootComponent, { FKraterShape::Box, FVector(WideOf(Machine) / 100 - 0.16, 0.03, 0.012), FColor::White, (Edge + FVector(0, -11, Clear - 0.8)) / 100 });
	Bay.Strip->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Bay.Strip->SetCastShadow(false);
	Bay.Lamp = NewObject<UPointLightComponent>(this);
	Bay.Lamp->SetupAttachment(RootComponent);
	Bay.Lamp->SetRelativeLocation(Edge + FVector(0, -8, Clear - 8));
	Bay.Lamp->SetIntensityUnits(ELightUnits::Candelas);
	Bay.Lamp->SetIntensity(0.5f);
	Bay.Lamp->SetLightColor(FLinearColor(1.f, 0.8f, 0.52f));
	Bay.Lamp->SetAttenuationRadius(110);
	Bay.Lamp->SetCastShadows(false);
	Bay.Lamp->MaxDrawDistance = 3000;
	Bay.Lamp->MaxDistanceFadeRange = 600;
	Bay.Lamp->RegisterComponent();
	Dress(Machine, false);
	Wind(Machine);
}

FBox AKraterVendor::GetShown(int32 Machine, FBox& OutRoom) const
{
	const FVector Edge = FrontOf(Machine);
	const double Half = WideOf(Machine) / 2 - 3;
	OutRoom = FBox(FVector(Edge.X - Half, BackAt + 2, Edge.Z), FVector(Edge.X + Half, Edge.Y - 13, Edge.Z + Clear - 3));
	return SpaceOf(Bays[Machine].Parts, GetActorTransform());
}

void AKraterVendor::Dress(int32 Machine, bool bOn)
{
	FKraterBay& Bay = Bays[Machine];
	int32 Next = 0;
	for (UStaticMeshComponent* Part : Bay.Parts)
	{
		for (int32 N = 0; N < Part->GetNumMaterials(); N++, Next++)
		{
			Part->SetMaterial(N, bOn ? Bay.Paints[Next] : Dark);
		}
	}
	Bay.Strip->SetMaterial(0, bOn ? StripOn : StripOff);
	Bay.Lamp->SetVisibility(bOn);
	Bay.Padlock->SetVisibility(!bOn);
}

void AKraterVendor::Wind(int32 Machine)
{
	const FVector Edge = FrontOf(Machine);
	constexpr double Tall = Clear / Pieces;
	for (int32 N = 0; N < Pieces; N++)
	{
		const FVector Place(Edge.X, Edge.Y, FMath::Min(Edge.Z + (N + Bays[Machine].Opened * Pieces) * Tall, Edge.Z + Clear + 0.6)); // the last is the box
		Grilles->UpdateInstanceTransform(Machine * Pieces + N, FTransform(FQuat::Identity, Place, FVector(WideOf(Machine) / 100 - 0.025, 1, 1)), false, N == Pieces - 1, true);
	}
}

void AKraterVendor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Now = GetGameTimeSinceCreation() * UE_TWO_PI;
	Digger->SetRelativeRotation(FRotator(DiggerLean * FMath::Sin(Now / LeanTime), DiggerTurn * FMath::Sin(Now / TurnTime), 0));
	const FKraterStock& Stock = GetWorld()->GetGameStateChecked<AKraterGameState>()->Stock;
	const bool bKept = GetGameTimeSinceCreation() < 1; // a save has opened them
	for (int32 Machine = 0; Machine < EKraterMachine::Count; Machine++)
	{
		FKraterBay& Bay = Bays[Machine];
		if (Bay.Opened == 1 || !Stock.bOpen[Machine] || !IsForSale(Machine) || Tablet->IsInUse()) // whoever paid shall see it
		{
			continue;
		}
		if (Bay.Opened == 0)
		{
			Dress(Machine, true);
			if (!bKept)
			{
				Speaker->SetRelativeLocation(FrontOf(Machine) + FVector(0, 4, Clear));
				Speaker->Play(EKraterSound::Shutter);
			}
			bool bAll = true;
			for (int32 Other = 0; Other < EKraterMachine::Count; Other++)
			{
				bAll &= Stock.bOpen[Other] || !IsForSale(Other);
			}
			if (bAll)
			{
				Front->SetMaterial(2, UKraterShapes::Paint(this, FColor::FromHex("3dff7a"), 6, 0.5f));
			}
		}
		Bay.Opened = bKept ? 1.f : FMath::Min(1.f, Bay.Opened + DeltaSeconds / WindTime);
		Wind(Machine);
	}

	// The clerk looks at a customer, and otherwise about
	const float Time = GetWorld()->GetTimeSeconds();
	float Turn = 14 * FMath::Sin(Time * 0.7f);
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	if (const APawn* Customer = Player ? Player->GetPawn() : nullptr; Customer && IsInReach(Customer->GetActorLocation()))
	{
		const FVector Way = Customer->GetActorLocation() - Clerk->GetComponentLocation();
		Turn = FMath::Clamp(FMath::FindDeltaAngleDegrees(90.0, Way.HeadingAngle() * 180 / UE_PI), -ClerkTurn, ClerkTurn);
	}
	Clerk->SetRelativeRotation(FRotator(0, FMath::FInterpTo(Clerk->GetRelativeRotation().Yaw, Turn, DeltaSeconds, 3), 0));
	Clerk->SetRelativeLocation(ClerkPlace + FVector(0, 0, 1.5 * FMath::Sin(Time * 2.1f)));
}

bool AKraterVendor::IsInReach(const FVector& Place) const
{
	const FVector Way = Place - GetActorLocation();
	return FMath::Abs(Way.X) < 380 && FMath::Abs(Way.Y) < GetDefault<UKraterTuning>()->VendorReach * 100 && FMath::Abs(Way.Z) < 250;
}
