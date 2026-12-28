#include "KraterCore.h"
#include "KraterDay.h"
#include "KraterDigger.h"
#include "KraterDust.h"
#include "KraterField.h"
#include "KraterFurnace.h"
#include "KraterGameState.h"
#include "KraterGround.h"
#include "KraterMazeShape.h"
#include "KraterMoon.h"
#include "KraterRise.h"
#include "KraterRobot.h"
#include "KraterShapes.h"
#include "KraterSpeaker.h"
#include "KraterTool.h"
#include "KraterTuning.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** Metres, as in make_core.py: from the middle of the shell back to its hinge, and down to its foot. */
	constexpr double HingeBack = 0.372, FootLow = 0.366;
	/** As in make_scene.py: the radius and the height of each step of the altar, and the middle of the shell over the ground under it. */
	constexpr double AltarSteps[][2] = { { 2.30, 0.16 }, { 1.90, 0.32 }, { 1.50, 0.48 } }, SeatHigh = 1.63;
	/** Where the altar is in the camp, in centimetres: behind the gear shop, as the machine seller's stand in a mirror. */
	const FVector StandPlace(-1260, -3500, 0);
	/** How high the shell's middle hangs over the floor of its room, and how fast it falls, in metres and metres a second. */
	constexpr double HangHigh = 1.3, FallSpeed = 7;
	/** Degrees that the lid swings, the seconds that takes, and how near and how long somebody looks before it does for the first time. */
	constexpr double LidSwing = 108;
	constexpr float LidTime = 2.4f, LookTime = 1.2f;
	constexpr double LookNear = 700;
	/** Seconds that the seed stays over the small world on the stand, and that it flies to the moon. */
	constexpr float SeedStays = 2.5f, SeedFlies = 6;
	/** Rows of the small world that are read in a frame, and the size of its furnace. */
	constexpr int32 RowsAtOnce = 2;
	constexpr double OvenSize = 0.011;
	const FColor CoreGold = FColor::FromHex("ffd98a");
}

AKraterCore::AKraterCore()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> BowlModel(TEXT("/Game/Krater/Machines/SM_CoreShell.SM_CoreShell")), LidModel(TEXT("/Game/Krater/Machines/SM_CoreLid.SM_CoreLid")), StandModel(TEXT("/Game/Krater/Machines/SM_CoreAltar.SM_CoreAltar"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Ball(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	const auto Add = [this](const TCHAR* Name, UStaticMesh* Model, USceneComponent* To)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(To);
		Part->SetStaticMesh(Model);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return Part;
	};
	Shell = CreateDefaultSubobject<USceneComponent>(TEXT("Shell"));
	Shell->SetupAttachment(RootComponent);
	Hinge = CreateDefaultSubobject<USceneComponent>(TEXT("Hinge"));
	Hinge->SetupAttachment(Shell);
	Hinge->SetRelativeLocation(FVector(0, -HingeBack * 100, 0));
	Bowl = Add(TEXT("Bowl"), BowlModel.Object, Shell);
	Lid = Add(TEXT("Lid"), LidModel.Object, Hinge);
	Lid->SetRelativeLocation(FVector(0, HingeBack * 100, 0));
	Seed = Add(TEXT("Seed"), Ball.Object, Shell);
	Land = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Land"));
	Land->SetupAttachment(Shell);
	Land->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Land->SetCanEverAffectNavigation(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Oven(TEXT("/Game/Krater/Machines/SM_Furnace.SM_Furnace"));
	Furnace = Add(TEXT("Furnace"), Oven.Object, Shell);
	Furnace->SetRelativeScale3D(FVector(OvenSize));
	Seed->SetCastShadow(false);
	Wake = CreateDefaultSubobject<UKraterDust>(TEXT("Wake"));
	Wake->SetupAttachment(RootComponent);
	Wake->bShines = true;
	Lamp = CreateDefaultSubobject<UPointLightComponent>(TEXT("Lamp"));
	Lamp->SetupAttachment(Shell);
	Lamp->SetIntensityUnits(ELightUnits::Candelas);
	Lamp->SetLightColor(FLinearColor(1, 0.74f, 0.42f));
	Lamp->SetAttenuationRadius(900);
	Lamp->SetCastShadows(false); // it is inside the shell
	Block = CreateDefaultSubobject<USphereComponent>(TEXT("Block"));
	Block->SetupAttachment(Shell);
	Block->SetSphereRadius(46);
	Block->SetCollisionProfileName(TEXT("BlockAll"));
	Block->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Speaker = CreateDefaultSubobject<UKraterSpeaker>(TEXT("Speaker"));
	Speaker->SetupAttachment(Shell);
	Speaker->SetReach(1.5f, 16);

	Stand = Add(TEXT("Stand"), StandModel.Object, RootComponent);
	Stand->SetRelativeLocation(StandPlace);
	const FVector At = StandPlace / 100;
	const auto Around = [&At](double X, double Y, double HalfX, double HalfY, double High) { return FBox(At + FVector(X - HalfX, Y - HalfY, 0), At + FVector(X + HalfX, Y + HalfY, High)); };
	TArray<FBox> Walls = { Around(0, 0, 0.24, 0.24, SeatHigh + 0.25) };
	for (const auto& [Radius, High] : AltarSteps)
	{
		for (const double Turn : { 22.5, 45.0, 67.5 }) // three boxes across each other are nearly round
		{
			Walls.Add(Around(0, 0, Radius * FMath::Cos(FMath::DegreesToRadians(Turn)), Radius * FMath::Sin(FMath::DegreesToRadians(Turn)), High));
		}
	}
	for (const double Side : { -1, 1 })
	{
		Walls.Add(Around(Side * 1.94, -0.12, 0.36, 0.28, 3.4)); // an arm
		Walls.Add(Around(Side * 1.28, 1.36, 0.17, 0.17, 0.9)); // a lantern
	}
	UKraterShapes::AddWalls(this, Walls);
}

void AKraterCore::BeginPlay()
{
	Super::BeginPlay();
	Ground = AKraterGround::InCamp(*this);
	UMaterialInterface* Light = UKraterShapes::Paint(this, FColor::FromHex("ffb95e"), 5, 0.4f);
	for (UStaticMeshComponent* Part : { Bowl.Get(), Lid.Get(), Stand.Get() })
	{
		Part->SetMaterial(1, Light); // the second material of a model is for the game to colour
	}
	Seed->SetMaterial(0, UKraterShapes::Paint(this, FColor::FromHex("ffe9c4"), 14, 0.4f));
	for (int32 N = 0; N < 3; N++) // as round the heart of the star labyrinth
	{
		const double Wide = 0.54 + 0.11 * N;
		UStaticMeshComponent* Hoop = NewObject<UStaticMeshComponent>(this);
		Hoop->SetupAttachment(Shell);
		Hoop->SetStaticMesh(UKraterShapes::MakeArc(this, Wide - 0.014, Wide + 0.014, UE_DOUBLE_TWO_PI, -0.02, 0.02, 48));
		Hoop->SetMaterial(0, UKraterShapes::Paint(this, CoreGold, 3, 0.3f));
		Hoop->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Hoop->SetCastShadow(false);
		Hoop->RegisterComponent();
		Hoops.Add(Hoop);
	}
	Random.Initialize(GetUniqueID());
	AddRobot(0); // now, or the game would halt for its model just when the core opens
	Shell->SetVisibility(false, true);
}

AKraterGameState& AKraterCore::Crew() const
{
	return *GetWorld()->GetGameStateChecked<AKraterGameState>();
}

FVector AKraterCore::GetSeat()
{
	return StandPlace + FVector(0, 0, SeatHigh * 100);
}

FVector AKraterCore::GetMiddle() const
{
	const FKraterCoreWork& Work = Crew().Core;
	const FVector Foot = Ground ? Ground->GetActorTransform().TransformPosition(Work.Place * 100) : FVector::ZeroVector;
	return Work.State == FKraterCoreWork::Stands ? GetSeat() : Foot + FVector(0, 0, 100 * (Work.State == FKraterCoreWork::Waits ? HangHigh : FootLow));
}

float AKraterCore::GetFlight() const
{
	if (Was == INDEX_NONE) // a dig that is opened again
	{
		return Crew().Core.State == FKraterCoreWork::Stands ? 1 : 0;
	}
	return FMath::Clamp((Rested - SeedStays) / SeedFlies, 0.f, 1.f);
}

bool AKraterCore::IsInReach(const FVector& World) const
{
	const uint8 State = Crew().Core.State;
	return (State == FKraterCoreWork::Waits || State == FKraterCoreWork::Lies) && FVector::Dist(GetMiddle(), World) < GetDefault<UKraterTuning>()->CoreReach * 100;
}

bool AKraterCore::IsStandInReach(const FVector& World) const
{
	return Crew().Core.State != FKraterCoreWork::Stands && FVector::Dist(GetSeat(), World) < GetDefault<UKraterTuning>()->CoreReach * 100;
}

FTransform AKraterCore::GetOwnGrip()
{
	return FTransform(FRotator(0, 90, 0), FVector(80, 0, -50)); // its latch looks at the player
}

FTransform AKraterCore::GetRobotGrip()
{
	return FTransform(FRotator(0, 90, 0), FVector(76, 10, -58));
}

FTransform AKraterCore::GetHandle(int32 Hand)
{
	const double Side = Hand ? 1 : -1;
	return FTransform(FRotationMatrix::MakeFromXY(FVector(0.35, -Side, 0.1), FVector(-1, 0, 0)).ToQuat(), GetRobotGrip().GetLocation() + FVector(0, 40 * Side, -8)); // under the handles, the fingers inwards
}

void AKraterCore::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Ground)
	{
		return;
	}
	if (HasAuthority() && GetNetMode() != NM_Client) // every game makes its own, so a friend's thinks it has the say too
	{
		Watch();
	}
	Follow(DeltaSeconds);
	Copy();
	Show(DeltaSeconds);
	Play(DeltaSeconds);
	Was = Crew().Core.State;
}

void AKraterCore::Watch()
{
	AKraterGameState& All = Crew();
	FKraterCoreWork& Work = All.Core;
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	if (Work.State == FKraterCoreWork::Hidden)
	{
		for (TActorIterator<AKraterDigger> It(GetWorld()); It; ++It)
		{
			if (It->GetDepth() > Tune.CoreDepth - Tune.CoreNear && FVector::Dist(Ground->ToField(It->GetActorLocation()), FVector(0, 0, -Tune.CoreDepth)) < Tune.CoreNear)
			{
				const FVector Middle = FKraterCoreWork::ChooseRoom(All.GetFeet(), Tune);
				Ground->Dig(FKraterCoreWork::CutRoom(Middle, Tune));
				Work.Find(Ground->GetField(), Middle);
				break;
			}
		}
	}
	else if (Work.State == FKraterCoreWork::Carried)
	{
		AKraterDigger* Who = Work.Carrier;
		if (!IsValid(Who)) // they have left, or this is a save
		{
			Work.PutDown(Ground->GetField(), Work.Place, FVector::ZeroVector);
		}
		else if (Who->GetFuel().IsOut())
		{
			Who->LetCoreGo();
		}
		else if (const FVector Feet = Who->GetFeet(); FVector::Dist(Feet, Work.Place) > 1.5) // not every step has to be told
		{
			Work.Place = Feet;
		}
	}
	if (Work.Settle(Ground->GetField()))
	{
		All.ForceNetUpdate();
	}
}

void AKraterCore::Follow(float DeltaSeconds)
{
	const FKraterCoreWork& Work = Crew().Core;
	const AKraterDigger* Who = Work.State == FKraterCoreWork::Carried ? Work.Carrier.Get() : nullptr;
	const bool bOwn = Who && Who->IsLocallyControlled();
	USceneComponent* Grip = Who ? Who->GetCoreGrip() : nullptr;
	if (Work.State == FKraterCoreWork::Hidden || (Work.State == FKraterCoreWork::Carried && !Grip)) // a friend's game may not have that body yet
	{
		Shell->SetVisibility(false, true);
		return;
	}
	if (!Bowl->IsVisible())
	{
		Shell->SetVisibility(true, true);
	}
	if (Shell->GetAttachParent() != (Grip ? Grip : RootComponent.Get()))
	{
		Shell->AttachToComponent(Grip ? Grip : RootComponent.Get(), FAttachmentTransformRules::KeepWorldTransform);
		for (UStaticMeshComponent* Part : { Bowl.Get(), Lid.Get() })
		{
			Part->SetFirstPersonPrimitiveType(bOwn ? EFirstPersonPrimitiveType::FirstPerson : EFirstPersonPrimitiveType::None); // nearer than it is, so that it does not sink into the wall
		}
	}
	if (Grip)
	{
		Shell->SetRelativeTransform(bOwn ? GetOwnGrip() : GetRobotGrip());
		Fallen = 0;
		return;
	}
	const FVector To = GetMiddle();
	const bool bFalls = Was == Work.State && Height > To.Z + 1;
	Height = bFalls ? FMath::Max(To.Z, Height - FallSpeed * 100 * DeltaSeconds) : To.Z;
	Fallen = bFalls ? Fallen + FallSpeed * DeltaSeconds : 0;
	if (bFalls && Height <= To.Z && Fallen > 0.4 && Work.State == FKraterCoreWork::Lies)
	{
		Speaker->Play(EKraterSound::CoreDown);
	}
	const bool bHangs = Work.State == FKraterCoreWork::Waits;
	const float Time = GetWorld()->GetTimeSeconds();
	Shell->SetWorldLocationAndRotation(FVector(To.X, To.Y, Height + (bHangs ? 5 * FMath::Sin(Time * 1.1f) : 0)), FRotator(0, 0, 0));
}

void AKraterCore::Show(float DeltaSeconds)
{
	const FKraterCoreWork& Work = Crew().Core;
	const bool bHangs = Work.State == FKraterCoreWork::Waits, bBroken = Crew().Maze.IsSealBroken();
	bFreed &= bHangs; // the cheat hangs it there again
	if (bHangs && bBroken && !bFreed) // it opens before the eyes of whoever comes back from the labyrinth
	{
		const APlayerCameraManager* Eyes = UGameplayStatics::GetPlayerCameraManager(this, 0);
		Seen = Eyes && FVector::Dist(Eyes->GetCameraLocation(), Shell->GetComponentLocation()) < LookNear ? Seen + DeltaSeconds : 0;
		bFreed = Seen > LookTime;
		if (bFreed)
		{
			Speaker->Play(EKraterSound::CoreOpen);
		}
	}
	const float To = Work.State == FKraterCoreWork::Lies || Work.State == FKraterCoreWork::Stands || (bHangs && bFreed) ? 1 : 0;
	const float Before = Open;
	Open = Was == INDEX_NONE ? To : FMath::FInterpConstantTo(Open, To, DeltaSeconds, (To > 0 ? 1.f : 4.f) / LidTime); // it is shut before it is lifted
	if (Before < 1 && Open == 1 && Was != INDEX_NONE && Work.State != FKraterCoreWork::Lies)
	{
		Tell(bHangs ? TEXT("Biri kazıyor.") : TEXT("Yavaş."));
	}
	const float Share = FMath::SmoothStep(0.f, 1.f, Open);
	Hinge->SetRelativeRotation(FRotator(0, 0, -LidSwing * Share));
	Seed->SetVisibility(Bowl->IsVisible() && Open > 0.05f);
	const float Beat = GetWorld()->GetTimeSeconds();
	Seed->SetRelativeLocation(FVector(0, 0, FMath::Lerp(-2.f, 24.f, Share) + 1.5f * FMath::Sin(Beat * 1.7f)));
	Seed->SetRelativeScale3D(FVector(0.07 * Share + 0.01));
	Send(DeltaSeconds);
	Lamp->SetIntensity(Bowl->IsVisible() ? FMath::Lerp(5.f, 6.f, Share) : 0);
	Lamp->SetRelativeLocation(FVector(0, 0, FMath::Lerp(30.f, 80.f, Share))); // so far over the sand that it does not turn white
	for (int32 N = 0; N < Hoops.Num(); N++)
	{
		const float Left = !bHangs ? 0 : !bBroken ? 1 : 1 - Share;
		Hoops[N]->SetVisibility(Bowl->IsVisible() && Left > 0.01f);
		Hoops[N]->SetRelativeScale3D(FVector(FMath::Max(0.01f, Left)));
		Hoops[N]->SetRelativeRotation(FRotator(Beat * (17 + 9 * N), Beat * (23 - 7 * N), 40 * N));
	}
	const ECollisionEnabled::Type Now = bHangs ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision;
	if (Block->GetCollisionEnabled() != Now)
	{
		Block->SetCollisionEnabled(Now);
	}
	Speaker->Run(EKraterSound::MazeHeart, !Bowl->IsVisible() || Work.State == FKraterCoreWork::Carried ? 0 : bHangs ? 0.8f : 0.2f);
	Speaker->Run(EKraterSound::TinyPick, Bowl->IsVisible() && Diggers.ContainsByPredicate([](const FKraterTinyDigger& One) { return One.bDigs; }) ? Share : 0);
}

void AKraterCore::Send(float DeltaSeconds)
{
	if (Crew().Core.State != FKraterCoreWork::Stands)
	{
		Rested = 0; // the cheat takes it from the stand
		return;
	}
	Rested = Crew().Star.State == FKraterStarWork::Empty ? SeedStays + SeedFlies : Rested; // it flew long before the moon burst, also when the cheat has just put all of it there
	const float Before = GetFlight();
	Rested = Was == INDEX_NONE ? SeedStays + SeedFlies : Rested + (Open == 1 ? DeltaSeconds : 0);
	const float Flight = GetFlight();
	if (Before == 0 && Flight > 0 && Flight < 1)
	{
		Speaker->Play(EKraterSound::SeedFly);
	}
	if (Before < 1 && Flight == 1)
	{
		Speaker->Play(EKraterSound::MoonKindle);
	}
	if (Flight == 1)
	{
		Seed->SetVisibility(false);
	}
	else if (Flight > 0)
	{
		const FVector From = Seed->GetComponentLocation(), Place = FKraterRise::PlaceAt(From, AKraterMoon::GetMiddle(), FMath::Pow(Flight, 1.6f), 250); // so low that it stays before the eyes
		const double Size = 8 + 0.012 * FVector::Dist(From, Place); // far away it would be too small to be seen
		Seed->SetWorldLocation(Place);
		Seed->SetRelativeScale3D(FVector(Size / 100));
		for (WakeTime += DeltaSeconds; WakeTime > 0; WakeTime -= 0.02f)
		{
			Wake->Spray.Add({ Place, FVector::ZeroVector, FLinearColor(4, 2.1f, 0.7f), float(Size * 1.5), float(Size * 0.5), 0.8f, 1.6f });
		}
	}
}

void AKraterCore::Tell(const TCHAR* Line) const
{
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	AKraterDigger* Own = Player ? Cast<AKraterDigger>(Player->GetPawn()) : nullptr;
	if (Own && !Own->IsInMaze() && FVector::Dist(Own->GetActorLocation(), Shell->GetComponentLocation()) < LookNear)
	{
		Own->Say(Line, false, 4);
	}
}

void AKraterCore::Copy()
{
	const float Hour = Crew().GetDay().Hour;
	const bool bMorning = Hour >= FKraterDay::Dawn && (LastHour < FKraterDay::Dawn || Hour < LastHour), bBroken = Crew().Maze.IsSealBroken();
	const bool bOther = Restored != Ground->GetRestored(); // a friend's game gets its ground later than the core
	const bool bAsks = bMorning || bOther || bBroken != bWasBroken || !Tiny.IsThere();
	LastHour = Hour;
	bWasBroken = bBroken;
	if (Crew().Core.State == FKraterCoreWork::Hidden)
	{
		return;
	}
	if (bAsks && !Tiny.IsReading())
	{
		Tiny.Begin();
	}
	Restored = Ground->GetRestored();
	if (!Tiny.Read(Ground->GetField(), Was == INDEX_NONE || bOther ? FKraterTinyPit::Side : RowsAtOnce))
	{
		return;
	}
	const FKraterChunkMesh Mesh = Tiny.Draw();
	TArray<FProcMeshTangent> Tangents;
	Tangents.Reserve(Mesh.Normals.Num());
	for (const FVector& Up : Mesh.Normals)
	{
		Tangents.Add(FProcMeshTangent((FVector::ForwardVector - Up * Up.X).GetSafeNormal(), false));
	}
	TArray<FColor> Firm; // without a colour the ground would be drawn with the cracks of loose ground
	Firm.Init(FColor(0, 0, 0), Mesh.Vertices.Num());
	Land->CreateMeshSection(0, Mesh.Vertices, Mesh.Triangles, Mesh.Normals, Mesh.UVs, Mesh.Grain, {}, {}, Firm, Tangents, false);
	Land->SetMaterial(0, Ground->GetMaterial());
	if (const AActor* Real = UGameplayStatics::GetActorOfClass(this, AKraterFurnace::StaticClass()))
	{
		const FVector2D At = FKraterTinyPit::ToTiny(Ground->ToField(Real->GetActorLocation()));
		Furnace->SetRelativeLocationAndRotation(FVector(At, Tiny.HeightAt(At.X, At.Y)), Real->GetActorRotation());
	}
}

void AKraterCore::Play(float DeltaSeconds)
{
	const bool bSeen = Bowl->IsVisible() && Open > 0.05f && Tiny.IsThere();
	TArray<int32, TInlineAllocator<4>> Designs;
	for (TActorIterator<AKraterDigger> It(GetWorld()); bSeen && It; ++It)
	{
		Designs.Add(It->GetDesign());
	}
	Land->SetVisibility(bSeen); // in the hands it could come out through the shell, which is drawn smaller there
	Furnace->SetVisibility(bSeen);
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const double Size = Tune.TinySize;
	Diggers.SetNum(bSeen ? Designs.Num() : Diggers.Num());
	while (Robots.Num() < Diggers.Num())
	{
		AddRobot(Designs[Robots.Num()]);
	}
	for (int32 N = 0; N < Robots.Num(); N++)
	{
		UKraterRobot& Robot = *Robots[N];
		const bool bHere = bSeen && Diggers.IsValidIndex(N);
		if (Robot.IsVisible() != bHere || Robot.IsComponentTickEnabled() != bHere) // the shell shows all that is in it when it comes into view
		{
			Robot.SetVisibility(bHere, true);
			Robot.SetComponentTickEnabled(bHere);
		}
		if (!bHere)
		{
			continue;
		}
		if (Worn[N] != Designs[N])
		{
			Worn[N] = Designs[N];
			Robot.Wear(Designs[N]);
		}
		FKraterTinyDigger& Digger = Diggers[N];
		Digger.Step(Tiny, Tune, Random, DeltaSeconds);
		Robot.SetRelativeLocationAndRotation(Digger.Place, FRotator(0, Digger.Yaw, 0));
		Robot.Motion.Velocity = Digger.Velocity / Size;
		Robot.Motion.bFlies = Digger.bFlies;
		Robot.Motion.Pitch = Digger.bDigs ? -30 : 0;
		Robot.Jet = Digger.bFlies ? 1 : 0;
		if (const APlayerCameraManager* Eyes = UGameplayStatics::GetPlayerCameraManager(this, 0))
		{
			Robot.Eye = Eyes->GetCameraLocation();
		}
		Shovels[N]->Work({ Digger.Phase, Digger.bDigs, Digger.bDigs, false, 0, FVector::ZeroVector, AKraterGround::GetStrata(Tiny.RealAt(Digger.Place.X, Digger.Place.Y)) }, DeltaSeconds);
		for (int32 Hand = 0; Hand < 2; Hand++)
		{
			Robot.Handles[Hand] = Shovels[N]->GetHandle(Hand);
		}
	}
}

void AKraterCore::AddRobot(int32 Design)
{
	const double Size = GetDefault<UKraterTuning>()->TinySize;
	UKraterRobot* Robot = NewObject<UKraterRobot>(this);
	Robot->SetupAttachment(Shell);
	Robot->bInside = true;
	Robot->Motion.bHolds = true;
	Robot->Height = [this, Size](const FVector& Place) { return Tiny.HeightAt(Place.X * Size, Place.Y * Size) / Size; };
	Robot->SetRelativeScale3D(FVector(Size));
	Robot->RegisterComponent();
	Robot->Wear(Design);
	Robots.Add(Robot);
	Worn.Add(Design);
	UKraterTool* Shovel = NewObject<UKraterTool>(this);
	Shovel->SetupAttachment(Robot->Holder);
	Shovel->RegisterComponent();
	Shovel->Hold(1, true);
	Shovels.Add(Shovel);
	Robot->SetVisibility(false, true);
	Robot->SetComponentTickEnabled(false);
}
