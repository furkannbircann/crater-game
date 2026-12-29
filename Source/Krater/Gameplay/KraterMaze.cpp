#include "KraterMaze.h"
#include "KraterDigger.h"
#include "KraterGameState.h"
#include "KraterShapes.h"
#include "KraterSpeaker.h"
#include "KraterTuning.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** Metres: half as thick as a wall, how high the light walls are, and how high nobody gets over what they walk against. */
	constexpr double HalfWall = 0.09, WallTall = 2.4, BlockTall = 5;
	constexpr double SlabThick = 0.35;
	/** Seconds in which a light wall comes or goes. */
	constexpr float Shutting = 0.35f;
	/** How high the heart hangs over the middle until the seal breaks, and over its floor after that. */
	constexpr double HeartHigh = 3.2, HeartLow = 1.7;
	const FColor Turquoise = FColor::FromHex("19f0d8"), Pink = FColor::FromHex("ff4fb4"), Gold = FColor::FromHex("ffd98a");
	/** What each ring shines in, after the layers of the pit: dust, clay, blue rock, basalt, meteor iron, void glass. */
	const TCHAR* const RingColours[FKraterMaze::Rings] = { TEXT("e8b27c"), TEXT("f0683a"), TEXT("4a90ff"), TEXT("9aa6d8"), TEXT("ffab2e"), TEXT("9a62ff") };
	enum EShutter { TurquoiseWall, PinkWall, DoorWall, Shutters3 };
}

AKraterMaze::AKraterMaze()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	const auto Paint = [](const TCHAR* Name) { return ConstructorHelpers::FObjectFinder<UMaterialInterface>(*FString::Printf(TEXT("/Game/Krater/Effects/%s.%s"), Name, Name)).Object; };
	FloorPaint = Paint(TEXT("M_MazeFloor"));
	WallPaint = Paint(TEXT("M_MazeWall"));
	SpacePaint = Paint(TEXT("M_Space"));
	PadPaint = Paint(TEXT("M_GateLight"));
	GlowPaint = Paint(TEXT("M_BeamGlow"));
	LinePaint = Paint(TEXT("M_BeamSolid"));
	ColumnPaint = Paint(TEXT("M_SkyLight"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	Ball = Sphere.Object;

	Heart = CreateDefaultSubobject<USceneComponent>(TEXT("Heart"));
	Heart->SetupAttachment(RootComponent);
	Heart->SetRelativeLocation(FVector(0, 0, HeartHigh * 100));
	Lamp = CreateDefaultSubobject<UPointLightComponent>(TEXT("Lamp"));
	Lamp->SetupAttachment(Heart);
	Lamp->SetIntensityUnits(ELightUnits::Candelas);
	Lamp->SetIntensity(260);
	Lamp->SetLightColor(FLinearColor(1, 0.80f, 0.52f));
	Lamp->SetAttenuationRadius(6000);
	Lamp->SetCastShadows(false);
	Eye = CreateDefaultSubobject<UPostProcessComponent>(TEXT("Eye"));
	Eye->SetupAttachment(RootComponent);
	Eye->bUnbound = true;
	Eye->bEnabled = false;
	Eye->Priority = 1; // over the one of the crater's sky
	Eye->Settings.bOverride_AutoExposureMinBrightness = Eye->Settings.bOverride_AutoExposureMaxBrightness = true;
	Eye->Settings.AutoExposureMinBrightness = Eye->Settings.AutoExposureMaxBrightness = 2.3f;
	Speaker = CreateDefaultSubobject<UKraterSpeaker>(TEXT("Speaker"));
	Speaker->SetupAttachment(Heart);
	Speaker->SetReach(3, 34);
	Voice = CreateDefaultSubobject<UKraterSpeaker>(TEXT("Voice"));
	Voice->SetupAttachment(RootComponent);
	Voice->SetReach(4, 40);
}

void AKraterMaze::BeginPlay()
{
	Super::BeginPlay();
	SetActorLocation(FKraterMazeShape::GetMiddle());
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	Maze = FKraterMaze::Make(Tune);
	Shape.Emplace(Maze, Tune);
	for (int32 Ring = 0; Ring < FKraterMaze::Rings; Ring++)
	{
		BuildRing(Ring);
	}
	BuildHeart();
	Line = AddSet(UKraterShapes::GetForm(FKraterShape::Box), LinePaint, 0.06, {});
	UMaterialInstanceDynamic* Shine = Line->CreateDynamicMaterialInstance(0);
	Shine->SetVectorParameterValue(TEXT("Edge"), FLinearColor(Gold) * 2);
	Shine->SetVectorParameterValue(TEXT("Middle"), FLinearColor(Gold) * 2);
	SetActorHiddenInGame(true);
}

UInstancedStaticMeshComponent* AKraterMaze::AddSet(UStaticMesh* Mesh, UMaterialInterface* Paint, double Height, const TArray<double>& Turns, int32 Numbers)
{
	UInstancedStaticMeshComponent* Set = NewObject<UInstancedStaticMeshComponent>(this);
	Set->SetupAttachment(RootComponent);
	Set->SetStaticMesh(Mesh);
	Set->SetMaterial(0, Paint);
	Set->SetRelativeLocation(FVector(0, 0, Height * 100));
	Set->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Set->SetCastShadow(false);
	Set->NumCustomDataFloats = Numbers;
	for (const double Turn : Turns)
	{
		Set->AddInstance(FTransform(FRotator(0, FMath::RadiansToDegrees(Turn), 0)));
	}
	Set->RegisterComponent();
	return Set;
}

UInstancedStaticMeshComponent* AKraterMaze::AddBlocks()
{
	UInstancedStaticMeshComponent* Blocks = NewObject<UInstancedStaticMeshComponent>(this);
	Blocks->SetupAttachment(RootComponent);
	Blocks->SetStaticMesh(UKraterShapes::GetForm(FKraterShape::Box));
	Blocks->SetVisibility(false);
	Blocks->SetCollisionProfileName(TEXT("BlockAll"));
	return Blocks; // whoever asks for it registers it, once its boxes are in
}

void AKraterMaze::Block(UInstancedStaticMeshComponent& Blocks, double Radius, double From, double To, double Low, double High) const
{
	const int32 Count = FMath::Max(1, FMath::CeilToInt32((To - From) * Radius / 1.1));
	for (int32 N = 0; N < Count; N++)
	{
		const double Step = (To - From) / Count, Turn = From + (N + 0.5) * Step;
		const FVector Place = FKraterMazeShape::At(Turn, Radius, (Low + High) / 2);
		Blocks.AddInstance(FTransform(FRotator(0, FMath::RadiansToDegrees(Turn), 0), Place * 100, FVector(2 * HalfWall, 2 * Radius * FMath::Tan(Step / 2) + 0.02, High - Low)));
	}
}

void AKraterMaze::BuildRing(int32 Ring)
{
	const FKraterMazeRing& Mine = Maze.Ring[Ring];
	const int32 Count = Mine.Count;
	const double Cell = UE_DOUBLE_TWO_PI / Count, Floor = Shape->GetFloor(Ring), Outer = Shape->GetEdge(Ring, 0), Middle = Shape->GetEdge(Ring, 1), Inner = Shape->GetEdge(Ring, 2);
	const FLinearColor Colour = FLinearColor::FromSRGBColor(FColor::FromHex(RingColours[Ring]));
	const auto Dye = [this](UMaterialInterface* Paint, const FLinearColor& In)
	{
		UMaterialInstanceDynamic* New = UMaterialInstanceDynamic::Create(Paint, this);
		New->SetVectorParameterValue(TEXT("Colour"), In);
		return New;
	};
	const auto Arc = [this](double In, double Out, double Turn, double Low, double High) { return UKraterShapes::MakeArc(this, In, Out, Turn, Low, High); };
	TArray<double> All;
	for (int32 N = 0; N < Count; N++)
	{
		All.Add(N * Cell);
	}
	UInstancedStaticMeshComponent* Always = AddBlocks();
	UInstancedStaticMeshComponent* Shut[Shutters3] = { AddBlocks(), AddBlocks(), AddBlocks() };

	// The floor: two lanes of glass, and what they lie on
	for (int32 Lane = 0; Lane < 2; Lane++)
	{
		const double In = Lane ? Inner : Middle, Out = Lane ? Middle : Outer;
		UMaterialInstanceDynamic* Paint = Dye(FloorPaint, Colour);
		Paint->SetVectorParameterValue(TEXT("Size"), FLinearColor(Cell * (In + Out) / 2, Out - In, 0));
		FloorPaints.Add(Paint);
		Floors.Add(AddSet(Arc(In, Out, Cell, -SlabThick, 0), Paint, Floor, All, 2));
	}
	const int32 Slabs = Count * 2;
	for (int32 N = 0; N < Slabs; N++)
	{
		const double Turn = (N + 0.5) * UE_DOUBLE_TWO_PI / Slabs, Wide = Outer - Inner + 0.1;
		Always->AddInstance(FTransform(FRotator(0, FMath::RadiansToDegrees(Turn), 0), FKraterMazeShape::At(Turn, (Outer + Inner) / 2, Floor - 0.25) * 100, FVector(Wide, 2 * Outer * FMath::Tan(UE_DOUBLE_PI / Slabs) + 0.05, 0.5)));
	}

	// The walls between the cells, by what they are
	UMaterialInstanceDynamic* Plain = Dye(WallPaint, Colour);
	UMaterialInstanceDynamic* Lights[Shutters3] = { Dye(WallPaint, FLinearColor(Turquoise)), Dye(WallPaint, FLinearColor(Pink)), Dye(WallPaint, FLinearColor(Gold)) };
	for (int32 N = 0; N < Shutters3; N++)
	{
		Lights[N]->SetScalarParameterValue(TEXT("Kind"), N + 1);
		Shutters.Add(Lights[N]);
	}
	for (const uint8 Kind : { FKraterMazeRing::Wall, FKraterMazeRing::Turquoise, FKraterMazeRing::Pink })
	{
		UMaterialInstanceDynamic* Paint = Kind == FKraterMazeRing::Wall ? Plain : Lights[Kind == FKraterMazeRing::Pink];
		UInstancedStaticMeshComponent& Blocks = Kind == FKraterMazeRing::Wall ? *Always : *Shut[Kind == FKraterMazeRing::Pink];
		const double Bottom = Kind == FKraterMazeRing::Wall ? 0 : 0.01;
		for (int32 Lane = 0; Lane < 2; Lane++)
		{
			const double In = (Lane ? Inner : Middle) + HalfWall, Out = (Lane ? Middle : Outer) - HalfWall, Thin = 2 * HalfWall / ((In + Out) / 2);
			TArray<double> Turns;
			for (int32 N = 0; N < Count; N++)
			{
				if (Mine.Round[Lane * Count + N] == Kind)
				{
					const double Turn = (N + 1) * Cell;
					Turns.Add(Turn - Thin / 2);
					Blocks.AddInstance(FTransform(FRotator(0, FMath::RadiansToDegrees(Turn), 0), FKraterMazeShape::At(Turn, (In + Out) / 2, Floor + BlockTall / 2) * 100, FVector(Out - In + 0.1, 2 * HalfWall, BlockTall)));
				}
			}
			if (!Turns.IsEmpty())
			{
				AddSet(Arc(In, Out, Thin, Bottom, WallTall), Paint, Floor, Turns);
			}
		}
		TArray<double> Turns;
		for (int32 N = 0; N < Count; N++)
		{
			if (Mine.Across[N] == Kind)
			{
				Turns.Add(N * Cell);
				Block(Blocks, Middle, N * Cell, (N + 1) * Cell, Floor, Floor + BlockTall);
			}
		}
		if (!Turns.IsEmpty())
		{
			AddSet(Arc(Middle - HalfWall, Middle + HalfWall, Cell, Bottom, WallTall), Paint, Floor, Turns);
		}
	}

	// The edge inwards with the door in it, the step down under it, and the edge of the whole labyrinth
	const double Door = Shape->GetDoorTurn(Ring), Half = FKraterMazeShape::HalfDoor / Inner, Rest = UE_DOUBLE_TWO_PI - 2 * Half, Below = Shape->GetFloor(Ring + 1);
	TArray<double> Parts;
	for (int32 N = 0; N < Count; N++)
	{
		Parts.Add(Door + Half + N * Rest / Count);
	}
	AddSet(Arc(Inner - HalfWall, Inner + HalfWall, Rest / Count, 0, WallTall), Plain, Floor, Parts);
	Block(*Always, Inner, Door + Half, Door + Half + Rest, Floor, Floor + BlockTall);
	AddSet(Arc(Inner - HalfWall, Inner + HalfWall, 2 * Half, 0, WallTall), Lights[DoorWall], Floor, { Door - Half });
	Block(*Shut[DoorWall], Inner, Door - Half, Door + Half, Floor, Floor + BlockTall);
	UMaterialInstanceDynamic* Step = Dye(FloorPaint, Colour);
	Step->SetVectorParameterValue(TEXT("Size"), FLinearColor(Cell * Inner, Floor - Below, 0));
	AddSet(Arc(Inner - HalfWall / 2, Inner + HalfWall, Cell, Below - Floor, -0.001), Step, Floor, All, 2);
	Block(*Always, Inner + HalfWall, 0, UE_DOUBLE_TWO_PI, Below, Floor - 0.02);
	if (Ring == 0)
	{
		AddSet(Arc(Outer - HalfWall, Outer + HalfWall, Cell, 0, WallTall), Plain, Floor, All);
		Block(*Always, Outer, 0, UE_DOUBLE_TWO_PI, Floor, Floor + BlockTall);
	}

	// The switches, and the light that leads out
	UMaterialInstanceDynamic* Crystal = CastChecked<UMaterialInstanceDynamic>(UKraterShapes::Paint(this, Turquoise, 5, 0.2f));
	SwitchPaints.Add(Crystal);
	UStaticMesh* CrystalMesh = Mine.Switches.IsEmpty() ? nullptr : UKraterShapes::MakeCrystal(this);
	for (const int32 At : Mine.Switches)
	{
		const FVector Foot = Shape->GetSwitch({ Ring, At });
		UKraterShapes::Add(RootComponent, { FKraterShape::Cylinder, FVector(0.30, 0.30, 0.90), FColor::FromHex("20222e"), Foot + FVector(0, 0, 0.45) })->SetCastShadow(false);
		UStaticMeshComponent* Top = NewObject<UStaticMeshComponent>(this);
		Top->SetupAttachment(RootComponent);
		Top->SetStaticMesh(CrystalMesh);
		Top->SetMaterial(0, Crystal);
		Top->SetRelativeLocation((Foot + FVector(0, 0, 0.92)) * 100);
		Top->SetRelativeScale3D(FVector(0.8));
		Top->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Top->SetCastShadow(false);
		Top->RegisterComponent();
	}
	UStaticMeshComponent* Pad = UKraterShapes::Add(RootComponent, { FKraterShape::Cylinder, FVector(1.3, 1.3, 0.01), FColor::White, Shape->GetCell({ Ring, Mine.Start }) + FVector(0, 0, 0.02) });
	Pad->SetMaterial(0, PadPaint);
	Pad->SetCastShadow(false);
	Pad->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Always->RegisterComponent();
	for (UInstancedStaticMeshComponent* Blocks : Shut)
	{
		Blocks->RegisterComponent();
		ShutterBlocks.Add(Blocks);
	}
	FRingLook& Look = Looks[Ring];
	Look.Lit.Init(0, 2 * Count);
	Look.Way.Init(0, 2 * Count);
}

void AKraterMaze::BuildHeart()
{
	const double Floor = Shape->GetFloor(FKraterMaze::Rings);
	UMaterialInstanceDynamic* Ground = UMaterialInstanceDynamic::Create(FloorPaint, this);
	Ground->SetVectorParameterValue(TEXT("Colour"), FLinearColor(Gold));
	Ground->SetVectorParameterValue(TEXT("Size"), FLinearColor(UE_DOUBLE_TWO_PI / 12 * Shape->Core / 2, Shape->Core, 0));
	TArray<double> Turns;
	for (int32 N = 0; N < 12; N++)
	{
		Turns.Add(N * UE_DOUBLE_TWO_PI / 12);
	}
	AddSet(UKraterShapes::MakeArc(this, 0.02, Shape->Core, UE_DOUBLE_TWO_PI / 12, -SlabThick, 0), Ground, Floor, Turns, 2);
	UInstancedStaticMeshComponent* Blocks = AddBlocks();
	Blocks->AddInstance(FTransform(FQuat::Identity, FVector(0, 0, Floor - 0.25) * 100, FVector(2 * Shape->Core + 0.4, 2 * Shape->Core + 0.4, 0.5)));
	Blocks->RegisterComponent();

	const auto Add = [this](UStaticMesh* Mesh, UMaterialInterface* Paint, USceneComponent* To, const FVector& Scale)
	{
		UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
		Part->SetupAttachment(To);
		Part->SetStaticMesh(Mesh);
		Part->SetMaterial(0, Paint);
		Part->SetRelativeScale3D(Scale);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCastShadow(false);
		Part->RegisterComponent();
		return Part;
	};
	Add(Ball, UKraterShapes::Paint(this, FColor::FromHex("ffe9c4"), 14, 0.4f), Heart, FVector(0.62));
	UMaterialInstanceDynamic* Glow = UMaterialInstanceDynamic::Create(GlowPaint, this);
	Glow->SetVectorParameterValue(TEXT("Colour"), FLinearColor(1.5f, 0.75f, 0.3f));
	Glow->SetScalarParameterValue(TEXT("Long"), 0);
	Glow->SetScalarParameterValue(TEXT("Soft"), 3);
	Glow->SetScalarParameterValue(TEXT("Dim"), 0.1f);
	Add(Ball, Glow, Heart, FVector(3.4));
	for (int32 N = 0; N < 3; N++) // a hoop for every two rings, that turn round it
	{
		const double Wide = 0.85 + 0.38 * N;
		Hoops.Add(Add(UKraterShapes::MakeArc(this, Wide - 0.035, Wide + 0.035, UE_DOUBLE_TWO_PI, -0.05, 0.05, 48), UKraterShapes::Paint(this, FColor::FromHex(RingColours[5 - 2 * N]), 3, 0.3f), Heart, FVector::OneVector));
	}
	UMaterialInstanceDynamic* Light = UMaterialInstanceDynamic::Create(ColumnPaint, this);
	Light->SetVectorParameterValue(TEXT("Colour"), FLinearColor(0.75f, 0.42f, 0.16f));
	Light->SetScalarParameterValue(TEXT("Dim"), 0.15f);
	Light->SetScalarParameterValue(TEXT("Flow"), 0.3f);
	Add(UKraterShapes::GetForm(FKraterShape::Cylinder), Light, Heart, FVector(0.9, 0.9, 46))->SetRelativeLocation(FVector(0, 0, 2300));

	UStaticMeshComponent* Space = Add(Ball, SpacePaint, RootComponent, FVector(380));
	Space->CreateDynamicMaterialInstance(0)->SetScalarParameterValue(TEXT("Clouds"), 0.45f);
	Space->SetAffectDistanceFieldLighting(false);
	Space->SetVisibleInRayTracing(false);
	Space->SetTranslucentSortPriority(-10);
}

FTransform AKraterMaze::GetStart(int32 Ring) const
{
	if (Ring >= FKraterMaze::Rings)
	{
		return FTransform(FRotator(0, 180, 0), FKraterMazeShape::ToWorld(FVector(Shape->Core * 0.7, 0, Shape->GetFloor(FKraterMaze::Rings))));
	}
	const FKraterMazeRing& Mine = Maze.Ring[Ring];
	const FKraterMazeShape::FSpot Spot = { Ring, Mine.Start };
	FVector Ahead = FVector::ZeroVector;
	for (int32 Side = 2; Side >= 0; Side--) // along the lane, if that is open
	{
		uint8 Between;
		const int32 Next = Mine.GetNext(Spot.Cell, Side, Between);
		Ahead = Between == FKraterMazeRing::Wall && !Ahead.IsZero() ? Ahead : Shape->GetCell({ Ring, Next });
	}
	const FVector Place = Shape->GetCell(Spot);
	return FTransform(FRotator(0, (Ahead - Place).Rotation().Yaw, 0), FKraterMazeShape::ToWorld(Place));
}

bool AKraterMaze::ShowWay(const FKraterMazeShape::FSpot& From)
{
	const FKraterMazeWork& Work = GetWorld()->GetGameStateChecked<AKraterGameState>()->Maze;
	const TOptional<FKraterMazeWay> Way = Maze.Ring[From.Ring].FindWay(From.Cell, Work.IsFlipped(From.Ring));
	if (!Way)
	{
		return false;
	}
	for (FRingLook& Look : Looks)
	{
		Look.Way.Init(0, Look.Way.Num());
	}
	for (int32 N = 0; N < Way->Next.Num(); N++)
	{
		Looks[From.Ring].Way[Way->Next[N]] = N + 1;
	}
	Line->ClearInstances();
	for (int32 N = 0; N + 1 < Way->Next.Num(); N++)
	{
		const FVector A = Shape->GetCell({ From.Ring, Way->Next[N] }), B = Shape->GetCell({ From.Ring, Way->Next[N + 1] });
		const double Start = FMath::Atan2(A.Y, A.X), Turn = FMath::FindDeltaAngleRadians(Start, FMath::Atan2(B.Y, B.X));
		constexpr int32 Bits = 5; // it goes round with the lane
		const auto At = [&](int32 Bit) { return FKraterMazeShape::At(Start + Turn * Bit / Bits, FMath::Lerp(A.Size2D(), B.Size2D(), double(Bit) / Bits), A.Z); };
		for (int32 Bit = 0; Bit < Bits; Bit++)
		{
			const FVector To = At(Bit + 1) - At(Bit);
			Line->AddInstance(FTransform(To.Rotation(), (At(Bit) + At(Bit + 1)) * 50, FVector(To.Size() + 0.03, 0.10, 0.03)));
		}
	}
	WayTime = GetDefault<UKraterTuning>()->MazeShow;
	Wait = GetDefault<UKraterTuning>()->MazeWait;
	return true;
}

void AKraterMaze::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasAuthority() && GetNetMode() != NM_Client) // every game makes its own, so a friend's thinks it has the say too
	{
		Watch();
	}
	Wait -= DeltaSeconds;
	WayTime -= DeltaSeconds;
	const APlayerCameraManager* Eyes = UGameplayStatics::GetPlayerCameraManager(this, 0);
	const bool bHere = Eyes && FKraterMazeShape::Holds(Eyes->GetCameraLocation());
	if (IsHidden() == bHere)
	{
		SetActorHiddenInGame(!bHere);
		Eye->bEnabled = bHere;
	}
	Show(DeltaSeconds);
	Speaker->Run(EKraterSound::MazeHeart, bHere ? 1 : 0);
}

void AKraterMaze::Watch()
{
	FKraterMazeWork& Work = GetWorld()->GetGameStateChecked<AKraterGameState>()->Maze;
	for (TActorIterator<AKraterDigger> It(GetWorld()); It; ++It)
	{
		if (!It->IsInMaze())
		{
			continue;
		}
		const FVector Place = FKraterMazeShape::FromWorld(It->GetActorLocation());
		const TOptional<FKraterMazeShape::FSpot> Spot = Shape->Find(Place);
		const int32 Ring = Spot ? Spot->Ring : Place.Size2D() < Shape->Core ? int32(FKraterMaze::Rings) : 0;
		if (Ring > Work.Done || Place.Z < Shape->GetFloor(Ring) - 2 || Place.Size2D() > Shape->GetEdge(0, 0)) // where nobody can have walked
		{
			It->GoToRing(FMath::Min(Ring, Work.Done));
			continue;
		}
		It->ReachRing(Ring);
		if (Spot)
		{
			Work.Walk(Maze, Spot->Ring, Spot->Cell);
		}
	}
	const FIntPoint AtHeart = CountAtHeart();
	Work.bSealBroken |= AtHeart.Y > 0 && AtHeart.X == AtHeart.Y;
}

FIntPoint AKraterMaze::CountAtHeart() const
{
	FIntPoint Count(0, 0);
	for (TActorIterator<AKraterDigger> It(GetWorld()); It; ++It)
	{
		Count += FIntPoint(It->GetMazeRing() >= FKraterMaze::Rings, 1);
	}
	return Count;
}

void AKraterMaze::Show(float DeltaSeconds)
{
	const FKraterMazeWork& Work = GetWorld()->GetGameStateChecked<AKraterGameState>()->Maze;
	const auto Say = [this](const FVector& Place, EKraterSound Sound)
	{
		Voice->SetRelativeLocation(Place * 100);
		Voice->Play(Sound);
	};
	const bool bHeard = bKnown && !IsHidden(); // who has just come hears nothing of what was done before
	if (bHeard && Work.IsSealBroken() && !bBroken)
	{
		Say(FVector(0, 0, HeartHigh), EKraterSound::MazeSeal);
	}
	else if (bHeard && Work.Done > Done)
	{
		const int32 Ring = Work.Done - 1;
		Say(FKraterMazeShape::At(Shape->GetDoorTurn(Ring), Shape->GetEdge(Ring, 2), Shape->GetFloor(Ring) + 1), EKraterSound::MazeDoor);
	}
	for (int32 Ring = 0; Ring < FKraterMaze::Rings; Ring++)
	{
		FRingLook& Look = Looks[Ring];
		const FKraterMazeRing& Mine = Maze.Ring[Ring];
		const bool bFlipped = Work.IsFlipped(Ring);
		if (bHeard && bFlipped != ((Flipped >> Ring & 1) != 0))
		{
			const APlayerCameraManager* Eyes = UGameplayStatics::GetPlayerCameraManager(this, 0);
			Say(FKraterMazeShape::FromWorld(Eyes->GetCameraLocation()), EKraterSound::MazeSwitch); // the walls change all round
			WayTime = 0;
		}
		const bool bShut[Shutters3] = { FKraterMazeRing::IsShut(FKraterMazeRing::Turquoise, bFlipped), FKraterMazeRing::IsShut(FKraterMazeRing::Pink, bFlipped), Ring >= Work.Done };
		for (int32 N = 0; N < Shutters3; N++)
		{
			const int32 At = Ring * Shutters3 + N;
			const ECollisionEnabled::Type Now = bShut[N] ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision;
			if (ShutterBlocks[At]->GetCollisionEnabled() != Now)
			{
				ShutterBlocks[At]->SetCollisionEnabled(Now);
			}
			Look.Shut[N] = bKnown ? FMath::FInterpConstantTo(Look.Shut[N], bShut[N] ? 1.f : 0.f, DeltaSeconds, 1 / Shutting) : bShut[N];
			Shutters[At]->SetScalarParameterValue(TEXT("Shut"), Look.Shut[N]);
		}
		const FLinearColor Crystal(bFlipped ? Pink : Turquoise);
		SwitchPaints[Ring]->SetVectorParameterValue(TEXT("BaseColorFactor"), Crystal);
		SwitchPaints[Ring]->SetVectorParameterValue(TEXT("EmissiveFactor"), Crystal);

		for (int32 Lane = 0; Lane < 2; Lane++)
		{
			UInstancedStaticMeshComponent& Floor = *Floors[2 * Ring + Lane];
			FloorPaints[2 * Ring + Lane]->SetScalarParameterValue(TEXT("Guide"), 0.5f * FMath::Clamp(WayTime * 2, 0.f, 1.f));
			bool bNew = false;
			for (int32 N = 0; N < Mine.Count; N++)
			{
				const int32 Cell = Lane * Mine.Count + N;
				const float Lit = Work.HasSeen(Ring, Cell) ? 1 : 0, Is = bKnown ? FMath::FInterpConstantTo(Look.Lit[Cell], Lit, DeltaSeconds, 2.5f) : Lit;
				if (Lit > 0 && Look.Lit[Cell] == 0 && bHeard)
				{
					Say(Shape->GetCell({ Ring, Cell }), EKraterSound::MazeTile);
				}
				Look.Lit[Cell] = Is;
				const TArray<float>& Numbers = Floor.PerInstanceSMCustomData;
				if (Numbers[2 * N] != Is || Numbers[2 * N + 1] != Look.Way[Cell])
				{
					Floor.SetCustomData(N, { Is, Look.Way[Cell] });
					bNew = true;
				}
			}
			if (bNew)
			{
				Floor.MarkRenderInstancesDirty(); // only the tiles that change, not the whole floor
			}
		}
	}
	Line->SetVisibility(WayTime > 0);
	Done = Work.Done;
	bBroken = Work.IsSealBroken();
	Flipped = Work.Flipped;
	bKnown = true;

	Sunk = FMath::FInterpConstantTo(Sunk, Work.IsSealBroken() ? 1.f : 0.f, DeltaSeconds, 0.22f);
	const double Time = GetWorld()->GetTimeSeconds();
	const double High = FMath::Lerp(HeartHigh, Shape->GetFloor(FKraterMaze::Rings) + HeartLow, FMath::SmoothStep(0.f, 1.f, Sunk));
	Heart->SetRelativeLocation(FVector(0, 0, (High + 0.07 * FMath::Sin(Time * 0.9)) * 100));
	for (int32 N = 0; N < Hoops.Num(); N++)
	{
		Hoops[N]->SetRelativeRotation(FQuat(FVector(1, 0.4 * N, 0).GetSafeNormal(), Time * (0.5 - 0.13 * N) + N) * FQuat(FVector::ForwardVector, 0.6 * N));
	}
	Lamp->SetIntensity(260 * (1 + 0.12f * FMath::Sin(Time * UE_PI)));
}
