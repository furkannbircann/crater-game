#include "KraterCore.h"
#include "KraterDigger.h"
#include "KraterGameState.h"
#include "KraterGround.h"
#include "KraterMazeShape.h"
#include "KraterShapes.h"
#include "KraterSpeaker.h"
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
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** Metres, as in make_core.py: from the middle of the shell back to its hinge, down to its foot, and up to it from the ground under the stand. */
	constexpr double HingeBack = 0.372, FootLow = 0.366, SeatHigh = 1.15;
	/** Where the stand is in the camp, in centimetres: right of the furnace, as the fuel pump's gate is left of it. */
	const FVector StandPlace(530, -2530, 0);
	/** How high the shell's middle hangs over the floor of its room, and how fast it falls, in metres and metres a second. */
	constexpr double HangHigh = 1.3, FallSpeed = 7;
	/** Degrees that the lid swings, the seconds that takes, and how near and how long somebody looks before it does for the first time. */
	constexpr double LidSwing = 108;
	constexpr float LidTime = 2.4f, LookTime = 1.2f;
	constexpr double LookNear = 700;
	const FColor CoreGold = FColor::FromHex("ffd98a");
}

AKraterCore::AKraterCore()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> BowlModel(TEXT("/Game/Krater/Machines/SM_CoreBowl.SM_CoreBowl")), LidModel(TEXT("/Game/Krater/Machines/SM_CoreLid.SM_CoreLid")), StandModel(TEXT("/Game/Krater/Machines/SM_CoreStand.SM_CoreStand"));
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
	Seed->SetCastShadow(false);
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
	UKraterShapes::AddWalls(this, { FBox(At - FVector(0.40, 0.40, 0), At + FVector(0.40, 0.40, 0.07)), FBox(At - FVector(0.24, 0.24, 0), At + FVector(0.24, 0.24, 1.4)) });
}

void AKraterCore::BeginPlay()
{
	Super::BeginPlay();
	Ground = Cast<AKraterGround>(UGameplayStatics::GetActorOfClass(this, AKraterGround::StaticClass()));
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
	Show(DeltaSeconds);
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
	Open = Was == INDEX_NONE ? To : FMath::FInterpConstantTo(Open, To, DeltaSeconds, (To > 0 ? 1.f : 4.f) / LidTime); // it is shut before it is lifted
	const float Share = FMath::SmoothStep(0.f, 1.f, Open);
	Hinge->SetRelativeRotation(FRotator(0, 0, -LidSwing * Share));
	Seed->SetVisibility(Bowl->IsVisible() && Open > 0.05f);
	const float Beat = GetWorld()->GetTimeSeconds();
	Seed->SetRelativeLocation(FVector(0, 0, FMath::Lerp(-2.f, 24.f, Share) + 1.5f * FMath::Sin(Beat * 1.7f)));
	Seed->SetRelativeScale3D(FVector(0.10 * Share + 0.01));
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
	Speaker->Run(EKraterSound::MazeHeart, !Bowl->IsVisible() || Work.State == FKraterCoreWork::Carried ? 0 : bHangs ? 0.8f : 0.35f);
}
