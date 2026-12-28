#include "KraterMoonGate.h"
#include "KraterCatcher.h"
#include "KraterCore.h"
#include "KraterDigger.h"
#include "KraterDust.h"
#include "KraterGameState.h"
#include "KraterGate.h"
#include "KraterGround.h"
#include "KraterMoon.h"
#include "KraterMoonGround.h"
#include "KraterMoonPlace.h"
#include "KraterNest.h"
#include "KraterShapes.h"
#include "KraterSpeaker.h"
#include "KraterTuning.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** Its front looks into the camp, so that the moon stands behind it. FKraterSite keeps the place free. */
	const FVector RingPlace(-2010, -3440, 0);
	constexpr double RingFace = 100;
	/** How far before the ring one comes out, in centimetres. */
	constexpr double OutBefore = 190;
	/** The farthest that somebody goes between two moments, in centimetres. */
	constexpr double RingStride = 500;
	/** How much of the coming is over when the stones are heard. */
	constexpr float StonesHeard = 0.30f;
	/** Seconds that light needs from the small world into the ring. */
	constexpr float StreamFlows = 1.1f;
	const FLinearColor StreamGold(2.4f, 0.95f, 0.17f);

	float Slowly(float Low, float High, float Value) { return FMath::SmoothStep(Low, High, Value); }
}

AKraterMoonGate::AKraterMoonGate()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Stone(TEXT("/Game/Krater/Machines/SM_MoonBoulder.SM_MoonBoulder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Rock(TEXT("/Game/Krater/Effects/M_MoonBoulder.M_MoonBoulder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Inside(TEXT("/Game/Krater/Effects/M_MoonGate.M_MoonGate"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Pillar(TEXT("/Game/Krater/Effects/M_SkyLight.M_SkyLight"));
	StonePaint = Rock.Object;
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Lit(TEXT("/Game/Krater/Effects/M_MoonStoneLight.M_MoonStoneLight"));
	StoneLight = Lit.Object;
	for (int32 End = 0; End < Ends; End++)
	{
		FKraterMoonRing& Ring = Rings[End];
		const auto Name = [End](const TCHAR* Part, int32 N = 0) { return FName(FString::Printf(TEXT("%s%d_%d"), Part, End, N)); };
		Ring.Foot = CreateDefaultSubobject<USceneComponent>(Name(TEXT("Foot")));
		Ring.Foot->SetupAttachment(RootComponent);
		const auto Bare = [&Ring](UStaticMeshComponent* Part, UStaticMesh* Model, UMaterialInterface* Paint)
		{
			Part->SetupAttachment(Ring.Foot);
			Part->SetStaticMesh(Model);
			Part->SetMaterial(0, Paint);
			Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Part->SetVisibility(false);
		};
		for (int32 N = 0; N < FKraterMoonGateWork::Stones; N++)
		{
			Ring.Stones.Add(CreateDefaultSubobject<UStaticMeshComponent>(Name(TEXT("Stone"), N)));
			Bare(Ring.Stones.Last(), Stone.Object, Rock.Object);
		}
		Ring.Crumbs = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name(TEXT("Crumbs")));
		Bare(Ring.Crumbs, Stone.Object, Rock.Object);
		Ring.Disc = CreateDefaultSubobject<UStaticMeshComponent>(Name(TEXT("Disc")));
		Bare(Ring.Disc, UKraterShapes::GetForm(FKraterShape::Cylinder), Inside.Object);
		constexpr double Wide = 2 * (FKraterMoonGateWork::Radius - 0.12); // its rim is behind the stones
		Ring.Disc->SetRelativeTransform(FTransform(FRotator(0, 0, 90), FVector(0, 0, FKraterMoonGateWork::Middle * 100), FVector(Wide, Wide, 0.01)));
		Ring.Disc->SetCastShadow(false);
		Ring.Lamp = CreateDefaultSubobject<UPointLightComponent>(Name(TEXT("Lamp")));
		Ring.Lamp->SetupAttachment(Ring.Foot);
		Ring.Lamp->SetRelativeLocation(FVector(0, 60, FKraterMoonGateWork::Middle * 100));
		Ring.Lamp->SetIntensityUnits(ELightUnits::Candelas);
		Ring.Lamp->SetIntensity(0);
		Ring.Lamp->SetAttenuationRadius(1100);
		Ring.Lamp->SetCastShadows(false);
		Ring.Speaker = CreateDefaultSubobject<UKraterSpeaker>(Name(TEXT("Speaker")));
		Ring.Speaker->SetupAttachment(Ring.Foot);
		Ring.Speaker->SetRelativeLocation(FVector(0, 0, FKraterMoonGateWork::Middle * 100));
		Ring.Speaker->SetReach(6, 45);
		TArray<FBox> Walls;
		for (const int32 N : { 0, 3, 4, 5 }) // those that somebody can run into
		{
			Walls.Add(FBox::BuildAABB(FKraterMoonGateWork::GetPlace(N), FVector(0.38, 0.34, 0.38)));
		}
		UKraterShapes::AddWalls(this, Walls, Ring.Foot);
	}
	const auto Column = [&](const TCHAR* Name, int32 End)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(Rings[End].Foot);
		Part->SetStaticMesh(UKraterShapes::GetForm(FKraterShape::Cylinder));
		Part->SetMaterial(0, Pillar.Object);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCastShadow(false);
		Part->SetVisibility(false);
		return Part;
	};
	Beam = Column(TEXT("Beam"), InCamp);
	Beacon = Column(TEXT("Beacon"), OnMoon);
	Dust = CreateDefaultSubobject<UKraterDust>(TEXT("Dust"));
	Dust->SetupAttachment(RootComponent);
	Stream = CreateDefaultSubobject<UKraterDust>(TEXT("Stream"));
	Stream->SetupAttachment(RootComponent);
	Stream->bShines = true;
}

FTransform AKraterMoonGate::GetFoot(int32 End)
{
	return End == InCamp ? FTransform(FRotator(0, RingFace - 90, 0), RingPlace)
		: FTransform(FKraterMoonPlace::GetMiddle() + FVector(0, 0, FKraterMoonPlace::Radius * 100)); // at the top of it, where up is the same as in the camp
}

FTransform AKraterMoonGate::GetWayOut(int32 End, double HalfHeight)
{
	const FTransform Foot = GetFoot(End);
	FVector Place = Foot.TransformPosition(FVector(0, OutBefore, 0));
	const FQuat Way = Foot.GetRotation() * FRotator(0, 90, 0).Quaternion();
	if (End == InCamp)
	{
		return FTransform(Way, Place + FVector(0, 0, HalfHeight + 3));
	}
	Place = FKraterMoonPlace::GetMiddle() + FKraterMoonPlace::Up(Place) * (FKraterMoonPlace::Radius * 100 + HalfHeight + 3);
	return FTransform(FKraterMoonPlace::Stand(Place) * Way, Place);
}

void AKraterMoonGate::BeginPlay()
{
	Super::BeginPlay();
	FRandomStream Random(11);
	for (int32 End = 0; End < Ends; End++)
	{
		FKraterMoonRing& Ring = Rings[End];
		Ring.Foot->SetWorldTransform(GetFoot(End));
		Ring.Light = Ring.Disc->CreateDynamicMaterialInstance(0);
		Ring.Light->SetScalarParameterValue(TEXT("Home"), End == OnMoon ? 1 : 0);
		Ring.Light->SetScalarParameterValue(TEXT("Bright"), 0.75f);
		constexpr int32 Order[] = { 2, 1, 5, 4, 3, 0 }; // no two bands of the moon that look alike hang side by side
		for (int32 N = 0; N < Ring.Stones.Num(); N++)
		{
			Ring.Stones[N]->CreateDynamicMaterialInstance(0)->SetVectorParameterValue(TEXT("Colour"), AKraterGround::GetPaint(EKraterLayer::Dust + Order[N]) * 0.85f);
		}
		Ring.Crumbs->CreateDynamicMaterialInstance(0)->SetVectorParameterValue(TEXT("Colour"), End == InCamp ? FLinearColor(0.30f, 0.11f, 0.06f) : FLinearColor(0.4f, 0.4f, 0.43f));
		for (int32 N = 0; N < 34; N++)
		{
			const double Turn = Random.FRandRange(0.f, UE_TWO_PI), Size = Random.FRandRange(0.05f, 0.13f), Far = Random.FRandRange(0.5f, 2.7f);
			const FVector Lies(Far * FMath::Cos(Turn), Far * FMath::Sin(Turn), 0.02); // on the ground, and a few in the air outside the ring
			const FVector Hangs((FKraterMoonGateWork::Radius + Random.FRandRange(0.35f, 0.9f)) * FMath::Cos(Turn), Random.FRandRange(-0.4f, 0.4f), FKraterMoonGateWork::Middle + (FKraterMoonGateWork::Radius + Random.FRandRange(0.3f, 0.7f)) * FMath::Abs(FMath::Sin(Turn)));
			Ring.Crumbs->AddInstance(FTransform(Random.VRand().ToOrientationQuat(), (N % 3 ? Lies : Hangs) * 100, FVector(Size)));
		}
	}
	for (int32 N = 0; N < FKraterMoonGateWork::Stones; N++)
	{
		StoneLights.Add(UMaterialInstanceDynamic::Create(StoneLight, this));
	}
	Rings[InCamp].Lamp->SetLightColor(FColor::FromHex("ffb04a"));
	Rings[OnMoon].Lamp->SetLightColor(FColor::FromHex("ffb04a"));
	Beam->SetRelativeTransform(FTransform(FRotator::ZeroRotator, FVector(0, 0, 3000), FVector(4, 4, 60)));
	BeamPaint = Beam->CreateDynamicMaterialInstance(0);
	Beacon->SetRelativeTransform(FTransform(FRotator::ZeroRotator, FVector(0, 0, 3000), FVector(2.4, 2.4, 60))); // so high that it is seen from half way round
	BeaconPaint = Beacon->CreateDynamicMaterialInstance(0);
	BeaconPaint->SetVectorParameterValue(TEXT("Colour"), FLinearColor(1.f, 0.42f, 0.08f) * 0.5f);
	BeaconPaint->SetScalarParameterValue(TEXT("Dim"), 0);
	BeaconPaint->SetScalarParameterValue(TEXT("Flow"), 0.9f);
	BeamPaint->SetVectorParameterValue(TEXT("Colour"), FLinearColor::Black);
	BeamPaint->SetScalarParameterValue(TEXT("Dim"), 0);
	BeamPaint->SetScalarParameterValue(TEXT("Flow"), -0.7f);
	Dust->IsSolid = [](const FVector& Place) { return Place.Z < 0; };
	TInlineComponentArray<UBoxComponent*> Walls(this);
	for (UBoxComponent* Wall : Walls)
	{
		Wall->SetCollisionEnabled(ECollisionEnabled::NoCollision); // until the stones are there
	}
}

AKraterGameState& AKraterMoonGate::Crew() const
{
	return *GetWorld()->GetGameStateChecked<AKraterGameState>();
}

bool AKraterMoonGate::IsInReach(const FVector& World) const
{
	const AKraterGameState& Of = Crew();
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	return Of.Ring.IsDull(Of.GetServerWorldTimeSeconds(), Tune) && FVector::Dist2D(World, RingPlace) < Tune.RingReach * 100 && FMath::Abs(World.Z - 90) < 300;
}

bool AKraterMoonGate::IsBlocked() const
{
	constexpr double Room = 480;
	const auto IsNear = [](const FVector& Place) { return FVector::Dist2D(Place, RingPlace) < Room; };
	const AKraterGameState& Of = Crew();
	return Of.Nests.ContainsByPredicate([&](const AKraterNest* Nest) { return IsNear(Nest->GetActorLocation()); })
		|| Of.Catchers.ContainsByPredicate([&](const AKraterCatcher* Catcher) { return IsNear(Catcher->GetActorLocation()); })
		|| Of.Gates.ContainsByPredicate([&](const AKraterGate* Gate) { return FVector::Dist2D(Gate->GetEnd(AKraterGate::InCamp).GetLocation(), RingPlace) < 360; });
}

void AKraterMoonGate::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (GetNetMode() != NM_Client)
	{
		Wake(DeltaSeconds);
		Watch();
		Empty();
	}
	MakeMoon();
	const double Now = Crew().GetServerWorldTimeSeconds();
	const float Rise = Crew().Ring.GetRise(Now, *GetDefault<UKraterTuning>());
	if (Rise != LastRise || Rise > 0)
	{
		ShowStones(Now);
	}
	ShowComing(DeltaSeconds, Now);
	ShowLight(DeltaSeconds, Now);
	ShowQuake(DeltaSeconds, Now);
	LastRise = Rise;
}

void AKraterMoonGate::Wake(float DeltaSeconds)
{
	AKraterGameState& Of = Crew();
	if (Of.Ring.State != FKraterMoonGateWork::Away)
	{
		return;
	}
	const TActorIterator<AKraterCore> Core(GetWorld());
	const bool bBurns = Core && Core->GetFlight() == 1;
	Calm = bBurns && Of.GetDay().Light < 0.1f && !IsBlocked() ? Calm + DeltaSeconds : 0;
	if (Calm > GetDefault<UKraterTuning>()->RingWaits)
	{
		Of.Ring.Rise(Of.GetServerWorldTimeSeconds());
		Of.ForceNetUpdate();
	}
}

void AKraterMoonGate::MakeMoon()
{
	FKraterMoonGateWork& Ring = Crew().Ring;
	AKraterMoonGround* Moon = Ring.State == FKraterMoonGateWork::Away ? nullptr : AKraterMoonGround::Of(*this);
	if (!Moon || Moon->GetField().IsMade())
	{
		return;
	}
	if (GetNetMode() != NM_Client && Ring.Bands.IsEmpty())
	{
		Ring.Bands = Crew().Moon.Bands;
		if (Ring.Bands.IsEmpty()) // nothing was ever sold
		{
			Ring.Bands.AddDefaulted_GetRef().Kg = 1;
		}
		Crew().ForceNetUpdate();
	}
	if (!Ring.Bands.IsEmpty())
	{
		Moon->Make(Ring.Bands);
	}
}

void AKraterMoonGate::Watch()
{
	const AKraterGameState& Of = Crew();
	const bool bOpen = Of.Star.State != FKraterStarWork::Empty && Of.Ring.IsOpen(Of.GetServerWorldTimeSeconds(), *GetDefault<UKraterTuning>());
	TMap<TWeakObjectPtr<AKraterDigger>, FVector> Are;
	for (TActorIterator<AKraterDigger> It(GetWorld()); It; ++It)
	{
		AKraterDigger& Digger = **It;
		const FVector Is = Digger.GetActorLocation();
		const FVector* Was = Were.Find(&Digger);
		if (Was && bOpen && FVector::Dist(*Was, Is) < RingStride) // who comes from farther has not walked
		{
			for (int32 End = 0; End < Ends; End++)
			{
				const FTransform Foot = GetFoot(End);
				if (FKraterMoonGateWork::Crosses(Foot.InverseTransformPosition(*Was) / 100, Foot.InverseTransformPosition(Is) / 100))
				{
					Pass(Digger, End);
					break;
				}
			}
		}
		Are.Add(&Digger, Digger.GetActorLocation());
	}
	Were = MoveTemp(Are);
}

void AKraterMoonGate::Empty()
{
	AKraterGameState& Of = Crew();
	const double Now = Of.GetServerWorldTimeSeconds();
	if (Of.Veins.bHeart && Of.Star.Begin(Now))
	{
		Of.ForceNetUpdate();
	}
	if (Of.Star.State != FKraterStarWork::Quakes)
	{
		return;
	}
	TArray<AKraterDigger*> There;
	for (TActorIterator<AKraterDigger> It(GetWorld()); It; ++It)
	{
		if (It->IsOnMoon())
		{
			There.Add(*It);
		}
	}
	if (Of.Star.Finish(There.Num() > 0, Now, *GetDefault<UKraterTuning>()))
	{
		for (AKraterDigger* Digger : There)
		{
			Pass(*Digger, OnMoon);
		}
		Of.ForceNetUpdate();
	}
}

void AKraterMoonGate::Pass(AKraterDigger& Digger, int32 From)
{
	if (From == InCamp && Crew().Star.State == FKraterStarWork::Quakes)
	{
		Digger.ClientTell(TEXT("Ay dağılıyor: yukarı çıkılmaz"), true);
		return;
	}
	if (Digger.IsCarrying())
	{
		Digger.ClientTell(TEXT("Çekirdek geçitten geçmez"), true);
		return;
	}
	const FTransform Out = GetWayOut(From == InCamp ? OnMoon : InCamp, Digger.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	Digger.PutAt(Out.GetLocation(), Out.Rotator());
	Digger.FillUp();
	Digger.ClientDazzle(FLinearColor(1, 0.62f, 0.22f));
}

void AKraterMoonGate::ShowStones(double Now)
{
	const FKraterMoonGateWork& Work = Crew().Ring;
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const float Rise = Work.GetRise(Now, Tune), Time = GetWorld()->GetTimeSeconds();
	for (int32 End = 0; End < Ends; End++)
	{
		FKraterMoonRing& Ring = Rings[End];
		for (int32 N = 0; N < Ring.Stones.Num(); N++)
		{
			const float Up = Work.GetStone(N, Now, Tune);
			const FVector Hangs = FKraterMoonGateWork::GetPlace(N) * 100, Lay(Hangs.X * 0.9, N % 2 ? 60 : -60, -75);
			FVector Place = FMath::Lerp(Lay, Hangs, Up);
			Place.Z = FMath::Lerp(Lay.Z, Hangs.Z, FMath::Pow(Up, 1.3f)) + Up * 2.5 * FMath::Sin(Time * 0.7f + N * 1.9f);
			const FRotator Turn(37 * N + (1 - Up) * 70 + 3 * FMath::Sin(Time * 0.31f + N), 71 * N + (1 - Up) * 160 + 4 * FMath::Sin(Time * 0.23f + 2 * N), 53 * N);
			Ring.Stones[N]->SetRelativeTransform(FTransform(Turn, Place, FVector(0.86 + 0.05 * (N * 2 % 5))));
			Ring.Stones[N]->SetVisibility(Up > 0);
			const float Flow = Crew().Star.State == FKraterStarWork::Empty ? 0 : N < FKraterVeinWork::Count ? Crew().Veins.GetFlow(N, Now, Tune) : Crew().Veins.GetGlow(Now, Tune); // a stone for each vein, and one for the heart
			StoneLights[N]->SetScalarParameterValue(TEXT("Glow"), Flow);
			Ring.Stones[N]->SetOverlayMaterial(Flow > 0 ? StoneLights[N] : nullptr);
		}
		Ring.Crumbs->SetVisibility(Rise > 0.8f);
	}
	if ((Rise == 1) != (LastRise == 1))
	{
		TInlineComponentArray<UBoxComponent*> Walls(this);
		for (UBoxComponent* Wall : Walls)
		{
			Wall->SetCollisionEnabled(Rise == 1 ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		}
	}
}

void AKraterMoonGate::ShowComing(float DeltaSeconds, double Now)
{
	const FKraterMoonGateWork& Work = Crew().Ring;
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const float Rise = Work.GetRise(Now, Tune);
	const bool bComes = Rise > 0 && Rise < 1;
	const float Falls = Slowly(0.12f, 0.36f, Rise) * (1 - Slowly(0.82f, 1.f, Rise));
	Beam->SetVisibility(Falls > 0);
	BeamPaint->SetVectorParameterValue(TEXT("Colour"), FLinearColor(0.55f, 0.66f, 1.f) * 0.16f * Falls);
	const float Fill = Work.GetFill(Now, Tune);
	Rings[InCamp].Lamp->SetLightColor(Fill > 0 ? FColor::FromHex("ffb04a") : FColor::FromHex("a9bcff"));
	if (!bComes)
	{
		return;
	}
	if (LastRise >= 0 && LastRise < StonesHeard && Rise >= StonesHeard)
	{
		Rings[InCamp].Speaker->Play(EKraterSound::MoonStones);
	}
	const float Shakes = Slowly(0.25f, 0.45f, Rise) * (1 - Slowly(0.8f, 1.f, Rise));
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	if (AKraterDigger* Own = Player ? Cast<AKraterDigger>(Player->GetPawn()) : nullptr; Own && Shakes > 0)
	{
		Own->Jolt(0.45f * Shakes * FMath::Clamp(1 - (FVector::Dist(Own->GetActorLocation(), RingPlace) - 800) / 3000, 0.0, 1.0));
	}
	DustTime -= DeltaSeconds;
	for (int32 N = 0; N < FKraterMoonGateWork::Stones && DustTime <= 0; N++)
	{
		const FVector Place = Rings[InCamp].Stones[N]->GetComponentLocation();
		if (const float Up = Work.GetStone(N, Now, Tune); Up > 0.01f && Up < 0.7f)
		{
			const FVector Ground(Place.X, Place.Y, 4);
			Dust->Spray.Burst(Up < 0.35f ? Ground : Place - FVector(0, 0, 40), FVector::UpVector, FLinearColor(0.40f, 0.15f, 0.08f), Up < 0.35f ? 0.7f : 0.12f); // it breaks through, and then sand runs off it
		}
	}
	DustTime = DustTime <= 0 ? 0.22f : DustTime;
}

void AKraterMoonGate::ShowQuake(float DeltaSeconds, double Now)
{
	const float Quake = Crew().Star.GetStrength(Now, *GetDefault<UKraterTuning>());
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	const AKraterDigger* Own = Player ? Cast<AKraterDigger>(Player->GetPawn()) : nullptr;
	const bool bHere = Quake > 0 && Own && Own->IsOnMoon();
	Beacon->SetVisibility(bHere);
	const AKraterMoonGround* Moon = bHere ? AKraterMoonGround::Of(*this) : nullptr;
	if (!Moon || !Moon->GetField().IsMade())
	{
		return;
	}
	for (QuakeTime += DeltaSeconds * (2 + 7 * Quake); QuakeTime > 0; QuakeTime -= 1)
	{
		const FVector Up = FKraterMoonPlace::Up(Own->GetActorLocation() + FMath::VRand() * FMath::FRandRange(250.f, 1100.f)); // sand and stones jump up round the player
		const FVector Place = FKraterMoonPlace::GetMiddle() + Up * Moon->GetHeight(FKraterMoonPlace::GetMiddle() + Up * (FKraterMoonPlace::Radius + 1) * 100) * 100;
		Dust->Spray.Burst(Place, Up, AKraterGround::GetPaint(EKraterLayer::Dust), 0.3f + 0.6f * Quake * FMath::FRand(), -Up * 260);
	}
}

void AKraterMoonGate::ShowLight(float DeltaSeconds, double Now)
{
	const FKraterMoonGateWork& Work = Crew().Ring;
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const bool bOut = Crew().Star.State == FKraterStarWork::Empty;
	const float Fill = bOut ? 0 : Work.GetFill(Now, Tune);
	if (LastFill < 0) // a dig that is opened again, or a friend who comes later
	{
		Shown = Fill == 1 ? 1 : 0;
	}
	else if (LastFill == 0 && Fill > 0 && Fill < 1)
	{
		Rings[InCamp].Speaker->Play(EKraterSound::MoonFill);
	}
	LastFill = Fill;
	Shown = FMath::FInterpConstantTo(Shown, Fill == 1 ? 1.f : 0.f, DeltaSeconds, 0.55f);
	const float Dull = Slowly(0.8f, 1.f, Work.GetRise(Now, Tune)) * (Fill > 0 || bOut ? 0 : 1);
	const float Beats = 0.9f + 0.1f * FMath::Sin(GetWorld()->GetTimeSeconds() * 1.7f);
	for (int32 End = 0; End < Ends; End++)
	{
		FKraterMoonRing& Ring = Rings[End];
		Ring.Disc->SetVisibility(Fill > 0);
		Ring.Light->SetScalarParameterValue(TEXT("Fill"), Slowly(StreamFlows / Tune.RingFills * 0.6f, 1.f, Fill)); // the light has to get there first
		Ring.Light->SetScalarParameterValue(TEXT("Show"), Shown);
		Ring.Lamp->SetIntensity(End == InCamp && Dull > 0 ? 1.6f * Dull : (22 * Fill * (1 - 0.55f * Shown)) * Beats);
		Ring.Speaker->Run(EKraterSound::GateHum, 0.35f * Shown, 0.7f);
	}
	if (Fill <= 0 || Fill >= 1 - 0.5f * StreamFlows / Tune.RingFills)
	{
		return;
	}
	for (StreamTime += DeltaSeconds; StreamTime > 0; StreamTime -= 0.009f)
	{
		Stream->Spray.Add({ AKraterCore::GetSeat(), FVector::ZeroVector, StreamGold, 16, 16, 0.85f, StreamFlows, 0, 0, 0.2f }); // it does not wear away as smoke does
	}
	if (!Stream->Spray.Path)
	{
		Stream->Spray.Path = [From = AKraterCore::GetSeat() + FVector(0, 0, 12), Foot = GetFoot(InCamp)](FKraterSpray::FPuff& Puff)
		{
			constexpr double Rim = (FKraterMoonGateWork::Radius - 0.35) * 100;
			constexpr float Arrives = 0.62f; // from there on it runs round the ring
			const float Share = FMath::Min(1.f, Puff.Age / Puff.Life), Wild = FMath::Frac(Puff.Seed * 13.7f);
			const auto Round = [&Foot](double Turn, double Far) { return Foot.TransformPosition(FVector(Far * FMath::Cos(Turn), 0, FKraterMoonGateWork::Middle * 100 + Far * FMath::Sin(Turn))); };
			const double First = -0.25; // the side of the ring that looks to the altar
			if (Share < Arrives)
			{
				const double T = Share / Arrives;
				const FVector To = Round(First, Rim), Top = (From + To) / 2 + FVector(0, 0, 190);
				Puff.Place = FMath::Square(1 - T) * From + 2 * T * (1 - T) * Top + T * T * To;
				Puff.Place += FRotator(360 * Puff.Seed, 977 * Puff.Seed, 0).Vector() * (Wild > 0.8f ? 38 : 5) * FMath::Sin(T * UE_PI); // a stream, and a few sparks beside it
			}
			else
			{
				const double T = (Share - Arrives) / (1 - Arrives);
				Puff.Place = Round(First + T * 3.6, Rim * (1 - T * (0.15 + 0.5 * Wild)));
			}
			Puff.Size = Puff.Grown = Wild > 0.8f ? 9 : 44 - 26 * FMath::Max(0.f, Share - Arrives) / (1 - Arrives);
		};
	}
}
