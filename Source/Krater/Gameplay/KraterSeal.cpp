#include "KraterSeal.h"
#include "KraterDigger.h"
#include "KraterGameState.h"
#include "KraterGround.h"
#include "KraterMirrors.h"
#include "KraterSpeaker.h"
#include "KraterTuning.h"
#include "Components/BoxComponent.h"
#include "Components/DecalComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const FLinearColor SealGold(1, 0.55f, 0.16f);
	/** Half of how wide a line's strip is, and how far it lies over the ground, in metres. */
	constexpr double StripHalf = 0.26, StripOver = 0.045;
	/** The same on the land, where they are seen from far away. */
	constexpr double LandHalf = 0.6, LandOver = 0.1;
	/** A lamp stays behind the light every so many metres of its way. */
	constexpr double LampEvery = 11;
	constexpr int32 LampsMost = 9;
	/** Half of how wide the floor shines, in centimetres. */
	constexpr float FloorHalf = 560;
	/** Seconds without another bite until the lines are laid again. */
	constexpr double Settled = 0.4;

	void Tune(UPointLightComponent& Light, float Reach)
	{
		Light.SetIntensityUnits(ELightUnits::Candelas);
		Light.SetIntensity(0);
		Light.SetLightColor(SealGold);
		Light.SetAttenuationRadius(Reach * 100);
		Light.SetCastShadows(false);
	}
}

AKraterSeal::AKraterSeal()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(TEXT("/Game/Krater/Machines/SM_LightSeal.SM_LightSeal"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Glow(TEXT("/Game/Krater/Effects/M_SealGlow.M_SealGlow"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Shine(TEXT("/Game/Krater/Effects/M_SealFloor.M_SealFloor"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Line(TEXT("/Game/Krater/Effects/M_SealThread.M_SealThread"));
	GlowBase = Glow.Object;
	FloorBase = Shine.Object;
	LineBase = Line.Object;
	Disc = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Disc"));
	Disc->SetupAttachment(RootComponent);
	Disc->SetStaticMesh(Mesh.Object);
	Disc->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Disc->bReceivesDecals = false;
	for (int32 N = 0; N < 2; N++)
	{
		constexpr float Half = 106, High = 20; // its corners are at the rim, and its top is as high as the face
		Steps[N] = CreateDefaultSubobject<UBoxComponent>(N ? TEXT("StepTurned") : TEXT("Step"));
		Steps[N]->SetupAttachment(Disc);
		Steps[N]->SetRelativeLocationAndRotation(FVector(0, 0, 15 - High), FRotator(0, 45 * N, 0));
		Steps[N]->SetBoxExtent(FVector(Half, Half, High));
		Steps[N]->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);
		Steps[N]->SetCollisionEnabled(ECollisionEnabled::NoCollision); // until it is there
	}
	Floor = CreateDefaultSubobject<UDecalComponent>(TEXT("Floor"));
	Floor->SetupAttachment(Disc);
	Floor->SetRelativeRotation(FRotator(-90, 0, 0));
	Floor->DecalSize = FVector(220, FloorHalf, FloorHalf);
	Lamp = CreateDefaultSubobject<UPointLightComponent>(TEXT("Lamp"));
	Lamp->SetupAttachment(Disc);
	Lamp->SetRelativeLocation(FVector(0, 0, 170));
	Tune(*Lamp, 13);
	Runner = CreateDefaultSubobject<UPointLightComponent>(TEXT("Runner"));
	Runner->SetupAttachment(RootComponent);
	Tune(*Runner, 12);
	Speaker = CreateDefaultSubobject<UKraterSpeaker>(TEXT("Speaker"));
	Speaker->SetupAttachment(Disc);
	Climber = CreateDefaultSubobject<UKraterSpeaker>(TEXT("Climber"));
	Climber->SetupAttachment(Runner);
}

AKraterGameState& AKraterSeal::Crew() const
{
	return *GetWorld()->GetGameStateChecked<AKraterGameState>();
}

int32 AKraterSeal::CountKnots() const
{
	int32 Count = 0;
	for (const TArray<FKraterSealKnot>& Line : Knots)
	{
		Count += Line.Num();
	}
	return Count;
}

void AKraterSeal::BeginPlay()
{
	Super::BeginPlay();
	Speaker->SetReach(5, 60);
	Climber->SetReach(4, 45);
	GlowPaint = UMaterialInstanceDynamic::Create(GlowBase, this);
	FloorPaint = UMaterialInstanceDynamic::Create(FloorBase, this);
	LinePaint = UMaterialInstanceDynamic::Create(LineBase, this);
	Disc->SetMaterial(1, GlowPaint); // the second material of a model is for the game to colour
	Floor->SetDecalMaterial(FloorPaint);
	Disc->SetVisibility(false, true);
	Ground = AKraterGround::InCamp(*this);
	if (Ground)
	{
		Ground->OnChanged.AddWeakLambda(this, [this](const FKraterChange& Change)
		{
			const FVector& At = Change.Where.Center;
			const double Near = Change.Where.Radius + 1;
			bMoved |= FVector::Dist2D(At, Crew().Seal.Room) < Near;
			for (int32 Line = 0; ChangedAt < 0 && Line < 2 * FKraterSealWork::Lines; Line++)
			{
				if ((Line < FKraterSealWork::Lines ? Knots[Line] : Land[Line - FKraterSealWork::Lines]).ContainsByPredicate([&](const FKraterSealKnot& Knot) { return FVector::DistSquared(Knot.Place, At) < Near * Near; }))
				{
					ChangedAt = 0;
				}
			}
			ChangedAt = ChangedAt >= 0 ? GetWorld()->GetTimeSeconds() : ChangedAt;
		});
	}
}

void AKraterSeal::Watch(double Now)
{
	AKraterGameState& All = Crew();
	FKraterSealWork& Work = All.Seal;
	const UKraterTuning& Tuning = *GetDefault<UKraterTuning>();
	const FVector& Core = All.Core.Place;
	const bool bHangs = All.Core.State == FKraterCoreWork::Waits;
	if (bHangs ? Work.State != FKraterSealWork::Lit && (Work.State == FKraterSealWork::Away || FVector::Dist2D(Work.Room, Core) > 0.1) : Work.State == FKraterSealWork::Away && All.Core.State != FKraterCoreWork::Hidden) // an old dig may have a core that has left its room, or one that hangs higher than it would now
	{
		Work.Room = bHangs ? FVector(Core.X, Core.Y, Core.Z > -Tuning.CoreDepth ? Core.Z + Tuning.CoreRoom : -Tuning.CoreDepth) : FKraterSealWork::ChooseRoom(Ground->GetField(), All.GetFeet(), Tuning);
		for (const FKraterBite& Bite : Work.CutRoom(Ground->GetField(), Tuning))
		{
			Ground->Dig(Bite, true);
		}
		Work.State = FKraterSealWork::Waits;
		All.ForceNetUpdate();
	}
	const AKraterMirrors* Mirrors = AKraterMirrors::Of(*this);
	if (Mirrors && Work.Wake(Ground->GetField(), Mirrors->GetLight(), Now))
	{
		All.ForceNetUpdate();
	}
}

void AKraterSeal::Lay()
{
	const FKraterSealWork& Work = Crew().Seal;
	const double Long = Work.State == FKraterSealWork::Lit ? Work.GetLong() : 0;
	if (Long != WayWas)
	{
		WayWas = Long;
		Next = 0;
	}
	else if (ChangedAt > 0 && GetWorld()->GetTimeSeconds() - ChangedAt > Settled)
	{
		ChangedAt = -1;
		Next = 0;
	}
	if (Next == INDEX_NONE)
	{
		return;
	}
	const FKraterField& Field = Ground->GetField();
	const int32 Which = Next % FKraterSealWork::Lines;
	if (Next < FKraterSealWork::Lines)
	{
		Knots[Which].Reset();
		if (Long > 0)
		{
			Work.Follow(Field, Which, Knots[Which]);
		}
		Draw(Next, Knots[Which], StripHalf, StripOver);
	}
	else
	{
		Land[Which].Reset();
		if (Long > 0)
		{
			Work.Scatter(Field, Which, Knots[Which], Land[Which]);
		}
		Draw(Next, Land[Which], LandHalf, LandOver);
	}
	if (++Next == 2 * FKraterSealWork::Lines)
	{
		Next = INDEX_NONE;
		Top = -1e6;
		for (const TArray<FKraterSealKnot>& Each : Knots)
		{
			for (const FKraterSealKnot& Knot : Each)
			{
				Top = FMath::Max(Top, Knot.Place.Z);
			}
		}
	}
}

void AKraterSeal::Draw(int32 Strip, TConstArrayView<FKraterSealKnot> Line, double Half, double Over)
{
	while (!Strips.IsValidIndex(Strip))
	{
		UProceduralMeshComponent* New = NewObject<UProceduralMeshComponent>(this);
		New->SetupAttachment(RootComponent);
		New->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		New->SetCastShadow(false);
		New->SetMaterial(0, LinePaint);
		New->RegisterComponent();
		Strips.Add(New);
	}
	const FKraterField& Field = Ground->GetField();
	TArray<FVector> Places, Normals;
	TArray<FVector2D> Sheet;
	TArray<int32> Triangles;
	for (int32 N = 0; N < Line.Num(); N++)
	{
		const FKraterSealKnot& Knot = Line[N];
		const FVector Back = N > 0 && !Knot.bFirst ? Line[N - 1].Place : Knot.Place, Ahead = N + 1 < Line.Num() && !Line[N + 1].bFirst ? Line[N + 1].Place : Knot.Place;
		const FVector Across = FVector::CrossProduct(Knot.Out, Ahead - Back).GetSafeNormal(1e-4, FVector::ZeroVector);
		for (const double Side : { -1.0, 0.0, 1.0 }) // each side lies on the ground by itself
		{
			const FVector High = Knot.Place + Across * Side * Half + Knot.Out * 0.35;
			FVector Hit = High;
			const bool bHit = Side != 0 && Field.Sample(High) < 0 && Field.Ray(High, -Knot.Out, 0.7, Hit);
			Places.Add(((bHit ? Hit : Knot.Place + Across * Side * Half) + Knot.Out * Over) * 100);
			Normals.Add(Knot.Out);
			Sheet.Add(FVector2D(Knot.Along, (Side + 1) / 2));
		}
		if (N > 0 && !Knot.bFirst)
		{
			const int32 A = 3 * (N - 1), B = 3 * N;
			Triangles.Append({ A, B, A + 1, A + 1, B, B + 1, A + 1, B + 1, A + 2, A + 2, B + 1, B + 2 });
		}
	}
	Strips[Strip]->CreateMeshSection(0, Places, Triangles, Normals, Sheet, {}, {}, false);
}

void AKraterSeal::Show(double Now)
{
	const FKraterSealWork& Work = Crew().Seal;
	const UKraterTuning& Tuning = *GetDefault<UKraterTuning>();
	const bool bThere = Work.State != FKraterSealWork::Away;
	if (bMoved && bThere)
	{
		Place = Work.GetPlace(Ground->GetField());
		Disc->SetRelativeLocation(Place * 100);
		bMoved = false;
	}
	const float Fill = Work.GetFill(Now, Tuning), Time = GetWorld()->GetTimeSeconds();
	const double Front = Work.GetFront(Now, Tuning), Long = Work.GetLong();
	const bool bClimbs = Work.State == FKraterSealWork::Lit && Work.GetOpening(Now, Tuning) < 0;
	Floor->SetVisibility(Fill > 0);
	GlowPaint->SetScalarParameterValue(TEXT("Fill"), Fill);
	FloorPaint->SetScalarParameterValue(TEXT("Fill"), FMath::Clamp(Fill * 1.6f - 0.6f, 0.f, 1.f));
	LinePaint->SetScalarParameterValue(TEXT("Front"), Front);
	const float Flash = Fill > 0 && Fill < 1 ? 14 * Fill * FMath::Exp(-Fill * 5) : 0, Breath = 0.92f + 0.08f * FMath::Sin(Time * 1.4f);
	Lamp->SetIntensity(bThere ? Fill > 0 ? 5 * Fill * Breath + Flash : 0.35f * Breath : 0);
	Runner->SetRelativeLocation(Work.GetOnWay(Front) * 100);
	Runner->SetIntensity(bClimbs && Front > 0 ? 6 : 0);
	Climber->Run(EKraterSound::SealClimb, bClimbs && Front > 0 ? 0.9f : 0);
	Speaker->Run(EKraterSound::MazeHeart, bThere && Crew().Star.GetJoin(Now, Tuning) >= 1 ? Fill > 0 ? 0.45f : 0.2f : 0, 0.6f); // before that the core over it hums
	const int32 Count = Work.State == FKraterSealWork::Lit ? FMath::Min(LampsMost, FMath::FloorToInt32(Long / LampEvery)) : 0;
	while (Lamps.Num() < Count)
	{
		UPointLightComponent* New = NewObject<UPointLightComponent>(this);
		New->SetupAttachment(RootComponent);
		Tune(*New, 9);
		New->RegisterComponent();
		Lamps.Add(New);
	}
	for (int32 N = 0; N < Lamps.Num(); N++)
	{
		const double At = (N + 1) * LampEvery;
		Lamps[N]->SetRelativeLocation(Work.GetOnWay(At) * 100);
		Lamps[N]->SetIntensity(N < Count ? 1.6f * FMath::Clamp(float(Front - At) / 4, 0.f, 1.f) : 0);
	}
	if (Was == Work.State)
	{
		return;
	}
	Disc->SetVisibility(bThere);
	for (UBoxComponent* Step : Steps)
	{
		Step->SetCollisionEnabled(bThere ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	}
	if (Was == FKraterSealWork::Waits && Work.State == FKraterSealWork::Lit)
	{
		Speaker->Play(EKraterSound::SealWake);
		if (AKraterDigger* Own = Cast<AKraterDigger>(UGameplayStatics::GetPlayerPawn(this, 0)))
		{
			Own->Say(TEXT("Altın mühür uyandı!"), false);
			Own->Jolt(FMath::GetMappedRangeValueClamped(FVector2f(10, 60), FVector2f(0.8f, 0.2f), float(FVector::Dist(Own->GetActorLocation() / 100, Place))));
		}
	}
	bMoved |= bThere;
	Was = Work.State;
}

void AKraterSeal::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Ground || !Ground->GetField().IsMade())
	{
		return;
	}
	const double Now = Crew().GetServerWorldTimeSeconds();
	UntilLook -= DeltaSeconds;
	if (UntilLook <= 0 && !IsNetMode(NM_Client))
	{
		UntilLook = 0.2f;
		Watch(Now);
	}
	Lay();
	Show(Now);
}
