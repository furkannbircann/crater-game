#include "KraterGift.h"
#include "KraterArm.h"
#include "KraterCore.h"
#include "KraterCoreWork.h"
#include "KraterDigger.h"
#include "KraterDust.h"
#include "KraterGameState.h"
#include "KraterGiantWork.h"
#include "KraterGround.h"
#include "KraterLid.h"
#include "KraterShapes.h"
#include "KraterSpeaker.h"
#include "KraterTuning.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const FLinearColor GiftColour(0.10f, 0.95f, 0.88f);
	/** Half of how wide the crystal is, for one metre of its height. */
	constexpr double GiftWide = 0.17;
	/** How far its point is in the ground, in metres, and how it leans there. */
	constexpr double GiftSinks = 3;
	const FRotator GiftLeans(7, 0, -9);
	/** Seconds in which it flies to whoever takes it, and how tall it is then. */
	constexpr double GiftFlies = 1.3, GiftSmall = 0.3;
	/** How far the reach of its light is, in centimetres: as big as a house, and in the small world. */
	constexpr float GiftLights = 2600, SmallLights = 22;
	/** From the giver's eye to their left shoulder, and to where their hand comes from: ahead, to the right and up, in centimetres. */
	const FVector GiverShoulder(-10, -36, -44), GiverRests(34, -34, -46);
	/** How the small crystal stands in the sand, and how deep. */
	const FRotator SmallLeans(5, 24, -6);
	constexpr double SmallSinks = 0.012;
}

AKraterGift::AKraterGift()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics; // after the hand that has it
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Skin(TEXT("/Game/Krater/Effects/M_GiftCrystal.M_GiftCrystal"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Heap(TEXT("/Game/Krater/Machines/SM_SoilMound.SM_SoilMound"));
	Look = Skin.Object;
	Foot = CreateDefaultSubobject<USceneComponent>(TEXT("Foot"));
	Foot->SetupAttachment(RootComponent);
	Crystal = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Crystal"));
	Crystal->SetupAttachment(Foot);
	Crystal->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Lamp = CreateDefaultSubobject<UPointLightComponent>(TEXT("Lamp"));
	Lamp->SetupAttachment(RootComponent);
	Lamp->SetIntensityUnits(ELightUnits::Candelas);
	Lamp->SetLightColor(GiftColour);
	Lamp->SetAttenuationRadius(GiftLights);
	Lamp->SetCastShadows(false); // it is inside the crystal
	Mound = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mound"));
	Mound->SetupAttachment(RootComponent);
	Mound->SetStaticMesh(Heap.Object);
	Mound->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Block = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Block"));
	Block->SetupAttachment(RootComponent);
	Block->SetCapsuleSize(320, 950);
	Block->SetCollisionProfileName(TEXT("BlockAll"));
	Block->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Arm = CreateDefaultSubobject<UKraterArm>(TEXT("Arm"));
	Arm->SetupAttachment(RootComponent);
	Trail = CreateDefaultSubobject<UKraterDust>(TEXT("Trail"));
	Trail->SetupAttachment(RootComponent);
	Trail->bShines = true;
	Sand = CreateDefaultSubobject<UKraterDust>(TEXT("Sand"));
	Sand->SetupAttachment(RootComponent);
	Sand->bSmall = true;
	SmallSpeaker = CreateDefaultSubobject<UKraterSpeaker>(TEXT("SmallSpeaker"));
	SmallSpeaker->SetupAttachment(Foot);
	Speaker = CreateDefaultSubobject<UKraterSpeaker>(TEXT("Speaker"));
	Speaker->SetupAttachment(Block);
	Ears = CreateDefaultSubobject<UKraterSpeaker>(TEXT("Ears"));
	Ears->SetupAttachment(RootComponent);
}

void AKraterGift::Cut()
{
	constexpr int32 Sides = 6;
	constexpr double Wide[Sides] = { 1, 0.88, 1.06, 0.92, 1.1, 0.95 }, Heights[] = { 0.24, 0.66 }, Girths[] = { 0.94, 1 };
	TArray<FVector> Corners, Normals;
	TArray<FVector2D> Sheet;
	TArray<int32> Triangles;
	const auto At = [&](int32 Ring, int32 Side)
	{
		const double Turn = UE_DOUBLE_TWO_PI * (Side % Sides + 0.12 * (Side % 2)) / Sides, Out = Wide[Side % Sides] * Girths[Ring] * GiftWide;
		return FVector(FMath::Cos(Turn) * Out, FMath::Sin(Turn) * Out, Heights[Ring] + 0.03 * (Side % 3 - 1)) * 100;
	};
	const auto Face = [&](TConstArrayView<FVector> Rim) // flat, and the paint knows how far it is to the next edge
	{
		FVector Middle = FVector::ZeroVector;
		for (const FVector& Corner : Rim)
		{
			Middle += Corner / Rim.Num();
		}
		const FVector Out = ((Rim[1] - Rim[0]) ^ (Rim[2] - Rim[0])).GetSafeNormal() * ((((Rim[1] - Rim[0]) ^ (Rim[2] - Rim[0])) | FVector(Middle.X, Middle.Y, Middle.Z - 45)) > 0 ? 1 : -1);
		for (int32 N = 0; N < Rim.Num(); N++)
		{
			const int32 First = Corners.Num();
			const FVector A = Rim[N], B = Rim[(N + 1) % Rim.Num()];
			const bool bTurn = (((B - A) ^ (Middle - A)) | Out) > 0; // the engine shows a triangle to whom it runs round clockwise
			Corners.Append({ Middle, bTurn ? B : A, bTurn ? A : B });
			Normals.Append({ Out, Out, Out });
			Sheet.Append({ FVector2D(0, 1), FVector2D(0, 0), FVector2D(0, 0) });
			Triangles.Append({ First, First + 1, First + 2 });
		}
	};
	const FVector Point(2, -1, 0), Top(-3, 2, 100);
	for (int32 N = 0; N < Sides; N++)
	{
		Face({ Point, At(0, N), At(0, N + 1) });
		Face({ At(0, N), At(1, N), At(1, N + 1), At(0, N + 1) });
		Face({ At(1, N), Top, At(1, N + 1) });
	}
	Crystal->CreateMeshSection(0, Corners, Triangles, Normals, Sheet, {}, {}, false);
}

void AKraterGift::BeginPlay()
{
	Super::BeginPlay();
	Cut();
	Look->EnsureIsComplete();
	Paint = UMaterialInstanceDynamic::Create(Look, this);
	Crystal->SetMaterial(0, Paint);
	const FBoxSphereBounds Heap = Mound->GetStaticMesh()->GetBounds();
	MoundSize = FVector(FVector2D(580 / Heap.BoxExtent.X), 210 / (2 * Heap.BoxExtent.Z));
	for (int32 N = 0; N < Mound->GetNumMaterials(); N++)
	{
		Mound->SetMaterial(N, UKraterShapes::Paint(Mound, FColor(0xb0, 0x4a, 0x24), 0, 0.95f));
	}
	Speaker->SetReach(12, 90);
	SmallSpeaker->SetReach(1.5f, 14);
	Foot->SetVisibility(false, true);
	Mound->SetVisibility(false);
	Lid = Cast<AKraterLid>(UGameplayStatics::GetActorOfClass(this, AKraterLid::StaticClass()));
	Core = Cast<AKraterCore>(UGameplayStatics::GetActorOfClass(this, AKraterCore::StaticClass()));
}

bool AKraterGift::IsSeen() const
{
	return Crystal->IsVisible();
}

void AKraterGift::Land()
{
	const FVector Landing = GetWorld()->GetGameStateChecked<AKraterGameState>()->Giant.GetLanding(*GetDefault<UKraterTuning>()) * 100;
	Speaker->Play(EKraterSound::CrystalLand);
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	AKraterDigger* Own = Player ? Cast<AKraterDigger>(Player->GetPawn()) : nullptr;
	if (!Own || !Own->GetGround())
	{
		return;
	}
	Own->Jolt(FMath::GetMappedRangeValueClamped(FVector2f(15, 90), FVector2f(1.7f, 0.7f), float(FVector::Dist(Own->GetActorLocation(), Landing) / 100)));
	FKraterSpray& Spray = Own->GetGround()->GetDust()->Spray;
	for (int32 N = 0; N < 26; N++)
	{
		const FVector Way = FRotator(0, 360.0 * N / 26, 0).Vector();
		if (N % 3 == 0)
		{
			Spray.Burst(Landing + Way * 380 + FVector(0, 0, 30), (Way + FVector(0, 0, 1.6)).GetSafeNormal(), FLinearColor(0.40f, 0.15f, 0.08f), 1);
		}
		Spray.Add({ Landing + Way * 400 + FVector(0, 0, 90), Way * FMath::FRandRange(500.f, 1000.f) + FVector(0, 0, FMath::FRandRange(60.f, 420.f)), FLinearColor(0.80f, 0.44f, 0.28f) * FMath::FRandRange(0.75f, 1.f),
			300, FMath::FRandRange(800.f, 1200.f), 0.7f, 3.4f, 0, 0, 0.9f });
	}
}

void AKraterGift::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const UKraterTuning& Tuning = *GetDefault<UKraterTuning>();
	const FKraterGiantWork& Work = Crew.Giant;
	const double Now = Crew.GetServerWorldTimeSeconds(), Gone = Now - Work.Since, Fall = Work.GetFall(Now, Tuning);
	const FVector Landing = Work.GetLanding(Tuning);
	const bool bLies = Work.IsLying(Now, Tuning), bFlies = Work.HasCrystal() && Gone < GiftFlies;
	const bool bHeld = Work.State == FKraterGiantWork::Comes && Fall < 0 && Lid && Lid->IsGiantSeen() && Work.GetPose(Now, Tuning).Gives > 0;
	const bool bSmall = Work.bPassedOn && Core && Crew.Core.State == FKraterCoreWork::Stands;
	const bool bSeen = bHeld || Fall >= 0 || bFlies || bSmall;
	Foot->SetVisibility(bSeen, true);
	const float Sinks = Work.State == FKraterGiantWork::Given ? FMath::Clamp(1 - float(Gone) / 5, 0.f, 1.f) : 1; // the earth falls back when the crystal is gone
	if (const FVector Under = Landing * 100 - FVector(0, 0, 15); !Mound->GetRelativeLocation().Equals(Under, 1)) // it is known only when the giant has seen the player
	{
		Mound->SetRelativeLocation(Under);
		Block->SetRelativeLocationAndRotation(Landing * 100 + FVector(0, 0, 820), GiftLeans);
	}
	Mound->SetVisibility(bLies || (Work.State == FKraterGiantWork::Given && Sinks > 0));
	Mound->SetRelativeScale3D(MoundSize * FVector(1, 1, FMath::Max(0.01f, Sinks)));
	if (WasFall < Tuning.CrystalFalls && bLies && Fall < Tuning.CrystalFalls + 1) // not when it was long ago, as in a save
	{
		Land();
	}
	if (WasState == FKraterGiantWork::Comes && bFlies)
	{
		Ears->Play(EKraterSound::CrystalTake);
	}
	WasFall = Fall;
	WasState = Work.State;
	bool bFree = bLies; // it does not close round somebody who stands there
	for (TActorIterator<AKraterDigger> It(GetWorld()); bFree && It; ++It)
	{
		bFree = FVector::Dist2D(It->GetActorLocation(), Landing * 100) > 400 || Block->GetCollisionEnabled() != ECollisionEnabled::NoCollision;
	}
	if (const ECollisionEnabled::Type Wants = bFree ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision; Block->GetCollisionEnabled() != Wants)
	{
		Block->SetCollisionEnabled(Wants);
	}
	Lamp->SetVisibility(bSeen);
	Lamp->SetAttenuationRadius(bSmall ? SmallLights : GiftLights);
	if (!bSmall)
	{
		Arm->PutAway();
		WasPassed = MAX_dbl;
	}
	if (!bSeen)
	{
		return;
	}
	if (bSmall)
	{
		PassOn(Now, Crew.GetDay().Light);
		return;
	}
	const FVector Stands = Landing - GiftLeans.RotateVector(FVector(0, 0, GiftSinks));
	double Size = FKraterGiantWork::Tall;
	FVector Place = Stands;
	FRotator Turn = GiftLeans;
	if (bHeld)
	{
		Left = Lid->GetHand() / 100 - FVector(0, 0, Size * FKraterGiantWork::Hangs); // between the tips of its fingers
		Place = Left;
		Turn = FRotator::ZeroRotator;
	}
	else if (Fall >= 0 && !bLies)
	{
		const FVector From = Left.IsZero() ? Work.GetHand(Tuning) - FVector(0, 0, Size * FKraterGiantWork::Hangs) : Left;
		const double Share = Fall / Tuning.CrystalFalls;
		Place = Work.GetFalling(Fall, From, Tuning) + (Stands - Landing) * Share;
		Turn = FRotator(GiftLeans.Pitch * Share, 50 * Share, GiftLeans.Roll * Share);
	}
	else if (bFlies)
	{
		const double Share = FMath::SmoothStep(0.0, 1.0, Gone / GiftFlies);
		const FVector To = Work.Taker ? Work.Taker->GetPawnViewLocation() / 100 - FVector(0, 0, 0.45) : Landing;
		Size = FMath::Lerp(FKraterGiantWork::Tall, GiftSmall, FMath::Pow(Share, 0.45));
		Place = FMath::Lerp(Stands, To, Share * Share) + FVector(0, 0, 2.5 * FMath::Sin(Share * UE_DOUBLE_PI));
		Turn = FRotator(GiftLeans.Pitch * (1 - Share), 540 * Share, GiftLeans.Roll * (1 - Share));
	}
	Foot->SetWorldLocationAndRotation(Place * 100, Turn);
	Foot->SetWorldScale3D(FVector(Size));
	const FVector Middle = Place + Turn.RotateVector(FVector(0, 0, Size * 0.55));
	const float Day = Crew.GetDay().Light, Breathes = 1 + 0.12f * FMath::Sin(float(Now) * 1.7f);
	Lamp->SetWorldLocation(Middle * 100);
	Lamp->SetIntensity((bFlies ? 60 : 160) * Breathes);
	Paint->SetScalarParameterValue(TEXT("Glow"), FMath::Lerp(0.45f, 1.f, Day) * Breathes * (Fall < Tuning.CrystalFalls ? 1.7f : 1.f));
	for (TrailTime += DeltaSeconds; TrailTime > 0; TrailTime -= 0.03f)
	{
		if (!bLies)
		{
			Trail->Spray.Add({ (Middle + FMath::VRand() * Size * 0.12) * 100, FMath::VRand() * 60, FLinearColor(0.5f, 3.4f, 3.2f), float(Size * 26), float(Size * 6), 0.55f, bFlies ? 0.5f : 1.5f });
		}
	}
}

void AKraterGift::PassOn(double Now, float Day)
{
	const FKraterGiantWork& Work = GetWorld()->GetGameStateChecked<AKraterGameState>()->Giant;
	const double Passed = Work.GetPassed(Now), Giving = Work.GetGiving(Now), Size = FKraterGiantWork::SmallTall;
	const FVector Landing = Core->GetSmallLanding() - FVector(0, 0, SmallSinks * 100), Hangs(0, 0, Size * 100 * FKraterGiantWork::Hangs);
	FVector Tips = Core->GetSmallHand();
	const AKraterDigger* Who = Work.Giver;
	if (Who && Who->IsLocallyControlled() && Who->IsGiving())
	{
		const FTransform Eye(FRotator(0, Who->GetControlRotation().Yaw, 0), Who->GetPawnViewLocation());
		Tips = FMath::Lerp(Eye.TransformPosition(GiverRests), Tips, Giving);
		Arm->Reach(Who->GetDesign(), Tips, Eye.TransformPosition(GiverShoulder), Work.GetGiverOpen(Now));
	}
	else
	{
		Arm->PutAway();
		Tips = Who ? Who->GetGiverTips().Get(Tips) : Tips;
	}
	const double Share = FMath::Clamp((Passed - FKraterGiantWork::GiverOpens) / (FKraterGiantWork::SmallLands - FKraterGiantWork::GiverOpens), 0.0, 1.0);
	const FVector Place = Share > 0 ? FMath::Lerp(Core->GetSmallHand() - Hangs, Landing, Share * Share) : Tips - Hangs;
	Foot->SetVisibility(Share > 0 || Giving > 0.15, true); // before that it comes out of the belt
	Foot->SetWorldLocationAndRotation(Place, FQuat::Slerp(FQuat::Identity, SmallLeans.Quaternion(), Share));
	Foot->SetWorldScale3D(FVector(Size));
	if (WasPassed < FKraterGiantWork::SmallLands && Passed >= FKraterGiantWork::SmallLands && Passed < FKraterGiantWork::SmallLands + 1)
	{
		SmallSpeaker->Play(EKraterSound::SmallLand);
		SmallSpeaker->Play(EKraterSound::Step, 0.5f, 1.5f); // the sand that it goes into
		for (int32 N = 0; N < 18; N++)
		{
			const FVector Way = FRotator(0, 20 * N, 0).Vector();
			Sand->Spray.Add({ Landing + Way * 1.6 + FVector(0, 0, 1.4), Way * FMath::FRandRange(4.f, 9.f) + FVector(0, 0, FMath::FRandRange(2.f, 7.f)), FLinearColor(0.80f, 0.40f, 0.22f), 1.2f, FMath::FRandRange(3.f, 4.6f), 0.7f, 1.6f, 0, FMath::FRand(), 0.9f });
		}
	}
	WasPassed = Passed;
	const float Breathes = 1 + 0.12f * FMath::Sin(float(Now) * 1.7f);
	Lamp->SetWorldLocation(Place + FVector(0, 0, Size * 60));
	Lamp->SetIntensity(0.008f * Breathes);
	Paint->SetScalarParameterValue(TEXT("Glow"), FMath::Lerp(0.45f, 1.f, Day) * Breathes * (Share < 1 ? 1.7f : 1.f));
}
