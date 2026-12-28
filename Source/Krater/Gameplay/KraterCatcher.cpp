#include "KraterCatcher.h"
#include "KraterDigger.h"
#include "KraterDust.h"
#include "KraterField.h"
#include "KraterGameState.h"
#include "KraterGround.h"
#include "KraterLumps.h"
#include "KraterSpeaker.h"
#include "KraterTuning.h"
#include "KraterUpgrades.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// Where make_sky.py put things, in centimetres: the hinges of the claws, the middle of the stone between them, the rollers, the chute and the bin
	constexpr double HingeOut = 112, HingeHigh = 210;
	const double HingeSides[] = { -90, 30, 150 };
	const FVector Clasp(0, 0, 305), Rollers(0, 0, 165), CatcherChute(0, 128, 150), BinBrim(0, 186, 136);
	const FVector2D PileLow(0.48, 0.45), PileHigh(0.70, 1.33);
	constexpr int32 BinLamps = 3;
	/** Degrees that the claws lean outwards: when they wait, for a stone that comes, and round it. */
	constexpr double ClawIdle = 26, ClawWide = 50, ClawShut = -5;
	/** The share of its way at which the claws begin to close on a stone. */
	constexpr double Snap = 0.95;
	/** Seconds into the sound of its fall at which it is there. */
	constexpr double FallSounds = 3;
	/** How near one has to be, in centimetres. */
	constexpr double CatcherReach = 400;
	/** How long and how wide the light over it is, in metres. */
	constexpr double BrakeLong = 30, BrakeWide = 1.9;
	const FColor BrakeGlow = FColor::FromHex("43e0cf"), StoneHeat = FColor::FromHex("ff7a22");
}

AKraterCatcher::AKraterCatcher()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Body(TEXT("/Game/Krater/Machines/SM_Catcher.SM_Catcher"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Claw(TEXT("/Game/Krater/Machines/SM_CatcherClaw.SM_CatcherClaw"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Rock(TEXT("/Game/Krater/Machines/SM_SkyStone.SM_SkyStone"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Mound(TEXT("/Game/Krater/Machines/SM_SoilMound.SM_SoilMound"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Ball(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Glow(TEXT("/Game/Krater/Effects/M_BeamGlow.M_BeamGlow"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Point(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Light(TEXT("/Game/Krater/Effects/M_SkyLight.M_SkyLight"));
	Haze = Glow.Object;
	Streaks = Light.Object;
	Bulk = { .Half = 2.6, .Tall = 3.8 };
	Deck = AddPart(TEXT("Deck"), Body.Object);
	for (int32 N = 0; N < Claws; N++)
	{
		Arms[N] = AddPart(*FString::Printf(TEXT("Claw%d"), N), Claw.Object);
		Arms[N]->SetRelativeLocation(FVector(HingeOut, 0, HingeHigh).RotateAngleAxis(HingeSides[N], FVector::UpVector));
	}
	Pile = AddPart(TEXT("Pile"), Mound.Object);
	Pile->SetRelativeLocation(FVector(BinBrim.X, BinBrim.Y, 0));
	Pile->SetVisibility(false);
	const auto AddShown = [this](const TCHAR* Name, UStaticMesh* Mesh)
	{
		UStaticMeshComponent* Part = AddPart(Name, Mesh);
		Part->SetUsingAbsoluteLocation(true);
		Part->SetUsingAbsoluteRotation(true);
		Part->SetUsingAbsoluteScale(true);
		Part->SetVisibility(false);
		return Part;
	};
	Stone = AddShown(TEXT("Stone"), Rock.Object);
	Heat = AddShown(TEXT("Heat"), Ball.Object);
	Trail = AddShown(TEXT("Trail"), Point.Object);
	Beam = AddPart(TEXT("Beam"), UKraterShapes::GetForm(FKraterShape::Cylinder));
	Beam->SetRelativeLocation(FVector(0, 0, HingeHigh + BrakeLong * 50));
	Beam->SetRelativeScale3D(FVector(BrakeWide, BrakeWide, BrakeLong));
	Beam->SetVisibility(false);
	for (UStaticMeshComponent* Part : { Heat.Get(), Trail.Get(), Beam.Get() })
	{
		Part->SetCastShadow(false);
	}
	Lamp = CreateDefaultSubobject<UPointLightComponent>(TEXT("Lamp"));
	Lamp->SetupAttachment(RootComponent);
	Lamp->SetRelativeLocation(Clasp + FVector(0, 0, 60));
	Lamp->SetIntensityUnits(ELightUnits::Candelas);
	Lamp->SetIntensity(0);
	Lamp->SetLightColor(BrakeGlow);
	Lamp->SetAttenuationRadius(1200);
	Lamp->SetCastShadows(false);
	Lamp->SetVisibility(false);
	StoneSpeaker = CreateDefaultSubobject<UKraterSpeaker>(TEXT("StoneSpeaker"));
	StoneSpeaker->SetupAttachment(Stone);
	StoneSpeaker->SetReach(10, 150);
	Speaker->SetRelativeLocation(FVector(0, 0, 180));
	Speaker->SetReach(4, 55);
	UKraterShapes::AddWalls(this, {
		FBox(FVector(-0.80, -1.95, 0), FVector(0.80, 1.95, 0.36)), // the base, which has eight sides
		FBox(FVector(-1.95, -0.80, 0), FVector(1.95, 0.80, 0.36)),
		FBox(FVector(-1.38, -1.38, 0), FVector(1.38, 1.38, 0.36)),
		FBox(FVector(-0.90, -0.90, 0.36), FVector(0.90, 0.90, 2.05)), // the crusher
		FBox(FVector(-0.62, 1.22, 0.36), FVector(0.62, 2.50, 1.37)), // the bin
		FBox(FVector(-0.31, -1.64, 0.36), FVector(0.31, -0.90, 1.22)), // the cabinet
		FBox(FVector(0.90, -0.36, 0.36), FVector(1.68, 0.36, 0.98)), // the motor
		FBox(FVector(-1.64, -0.40, 0.36), FVector(-0.90, 0.40, 0.88)), // the tank
		FBox(FVector(-1.52, -0.91, 0.36), FVector(-1.36, -0.75, 3.1)), // the mast
	});
}

void AKraterCatcher::BeginPlay()
{
	Super::BeginPlay();
	Wire(Deck, BinLamps);
	Ring = CastChecked<UMaterialInstanceDynamic>(UKraterShapes::Paint(this, BrakeGlow, 1, 0.4f));
	Ring->SetVectorParameterValue(TEXT("BaseColorFactor"), FLinearColor(BrakeGlow) * 0.05f); // dark, or the sun lights it
	Deck->SetMaterial(BinLamps + 1, Ring);
	HeatPaint = UMaterialInstanceDynamic::Create(Haze, this);
	HeatPaint->SetScalarParameterValue(TEXT("Long"), 0);
	HeatPaint->SetScalarParameterValue(TEXT("Soft"), 3.2f);
	HeatPaint->SetScalarParameterValue(TEXT("Dim"), 0.5f);
	Heat->SetMaterial(0, HeatPaint);
	const auto Stream = [this](UStaticMeshComponent* Part, float Size, float Flow, float Break, float Fade)
	{
		UMaterialInstanceDynamic* Paint = UMaterialInstanceDynamic::Create(Streaks, this);
		Paint->SetScalarParameterValue(TEXT("Size"), Size);
		Paint->SetScalarParameterValue(TEXT("Flow"), Flow);
		Paint->SetScalarParameterValue(TEXT("Break"), Break);
		Paint->SetScalarParameterValue(TEXT("Fade"), Fade);
		Part->SetMaterial(0, Paint);
		return Paint;
	};
	TrailPaint = Stream(Trail, 4, 5, 0.85f, 0.7f);
	BeamPaint = Stream(Beam, 5, -1.1f, 0.6f, 1.3f); // down, as it draws the stone in
	Open = ClawIdle;
	ShowClaws(0, 1);
}

FKraterCatcherPower AKraterCatcher::GetPower() const
{
	return FKraterCatcherPower::At(GetWorld()->GetGameStateChecked<AKraterGameState>()->Upgrades.Level[EKraterUpgrade::Catcher], *GetDefault<UKraterTuning>());
}

double AKraterCatcher::GetWait() const
{
	const FKraterCatcherPower Power = GetPower();
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const double Left = 1 - Work.GetShare(GetClock(), Power, Tune);
	return Work.State == FKraterCatcherWork::Waits ? Left * (Power.Time - Tune.CatchFall - Tune.CatchGrind) + Tune.CatchFall : Work.State == FKraterCatcherWork::Falls ? Left * Tune.CatchFall : 0;
}

bool AKraterCatcher::IsInReach(const FVector& Place) const
{
	const FVector Away = Place - GetActorLocation();
	return Away.Size2D() < CatcherReach && FMath::Abs(Away.Z - 90) < 220;
}

FVector AKraterCatcher::GetBin() const
{
	return GetActorTransform().TransformPosition(BinBrim) / 100;
}

FVector AKraterCatcher::GetHover() const
{
	return GetActorTransform().TransformPosition(BinBrim + FVector(0, 60, 290)) / 100;
}

FVector AKraterCatcher::GetStonePlace() const
{
	return Stone->GetComponentLocation();
}

void AKraterCatcher::Place(const FKraterStand& NewStand)
{
	Super::Place(NewStand);
	SetActorRotation(FRotator(0, NewStand.Face - 90, 0)); // its front looks along Y
}

void AKraterCatcher::Start(const FKraterStand& NewStand)
{
	Super::Start(NewStand);
	if (!IsTold())
	{
		Work.Start(GetClock());
	}
}

void AKraterCatcher::Preview(const FKraterStand& NewStand, bool bCanStand)
{
	Place(NewStand);
	Sketch.Show(this, bCanStand, Ground->GetField(), Stand.Foot, 0);
}

void AKraterCatcher::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Seconds = FMath::Clamp(DeltaSeconds, 0.001f, 0.1f);
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const FKraterCatcherPower Power = GetPower();
	Wind(DeltaSeconds);
	if (!IsTold())
	{
		Work.Run(GetClock(), Power, Tune);
	}
	const double Share = Work.GetShare(GetClock(), Power, Tune);
	if (bAny && Work.State != Known)
	{
		bFell = false;
		if (Work.State == FKraterCatcherWork::Grinds)
		{
			Speaker->Play(EKraterSound::StoneCatch);
			bCrushed = false;
			Ground->GetDust()->Spray.Burst(GetActorTransform().TransformPosition(Clasp), FVector::UpVector, FLinearColor(0.16f, 0.09f, 0.06f), 0.8f);
			for (TActorIterator<AKraterDigger> It(GetWorld()); It; ++It)
			{
				It->Jolt(0.6f * (1 - FVector::Distance(It->GetActorLocation(), GetActorLocation()) / 1400));
			}
		}
	}
	bAny = true;
	Known = Work.State;
	const bool bGrinds = Work.State == FKraterCatcherWork::Grinds;
	if (Work.State == FKraterCatcherWork::Falls && !bFell && (1 - Share) * Tune.CatchFall < FallSounds)
	{
		bFell = true;
		StoneSpeaker->Play(EKraterSound::StoneFall);
	}
	if (bGrinds && !bCrushed && Share > 0.1)
	{
		bCrushed = true;
		Speaker->Play(EKraterSound::StoneCrush);
	}
	ShowStone(Share, Seconds);
	ShowClaws(Share, Seconds);

	// The ground comes down the chute while the stone is ground, and the pile grows with it
	const double Held = FMath::Clamp((Work.Hopper.Kg + (bGrinds ? Power.Kg * FMath::Clamp((Share - 0.3) / 0.7, 0.0, 1.0) : 0)) / Power.Cap, 0.0, 1.0);
	Full = FMath::FInterpTo(Full, Held, Seconds, 6.f);
	Pile->SetVisibility(Full > 0.01);
	UKraterShapes::Fill(Pile, FMath::Sqrt(Full), PileLow, PileHigh);
	UntilLump -= Seconds;
	if (bGrinds && Share > 0.25 && Share < 0.92 && UntilLump <= 0)
	{
		UntilLump = 0.045f;
		const FVector Side = FVector(FMath::FRandRange(-22.0, 22.0), 0, 0);
		Ground->GetLumps()->Throw(GetActorTransform().TransformPosition(CatcherChute + Side), GetActorTransform().TransformPosition(BinBrim + Side * 1.4 + FVector(0, FMath::FRandRange(-25.0, 25.0), -40)), 0, 14);
	}
	Shine(Work.Hopper.Kg / Power.Cap, Work.State == FKraterCatcherWork::Full);
}

void AKraterCatcher::Halt(bool bOn)
{
	Super::Halt(bOn);
	Stone->SetHiddenInGame(bOn && Work.State == FKraterCatcherWork::Falls); // or it would hang in the sky
	for (UStaticMeshComponent* Part : { Heat.Get(), Trail.Get(), Beam.Get() })
	{
		Part->SetHiddenInGame(bOn);
	}
}

void AKraterCatcher::ShowStone(double Share, float DeltaSeconds)
{
	const bool bFalls = Work.State == FKraterCatcherWork::Falls, bGrinds = Work.State == FKraterCatcherWork::Grinds;
	const double Down = bGrinds ? FMath::SmoothStep(0.12, 0.72, Share) : 0;
	const bool bThere = bFalls || (bGrinds && Down < 1);
	Stone->SetVisibility(bThere);
	const FVector Middle = GetActorTransform().TransformPosition(Clasp), Off = bFalls ? Work.GetStone(Share) * 100 : FVector::ZeroVector;
	if (bThere)
	{
		const double Turned = Work.Stones * 77 + (bFalls ? 420 * (1 - FMath::Square(1 - Share)) : 420 + 60 * Down), Time = GetWorld()->GetTimeSeconds();
		const FVector Shudder = Down > 0 ? FVector(FMath::Sin(Time * 71), FMath::Sin(Time * 83 + 1), 0) * 3 : FVector::ZeroVector;
		Stone->SetWorldTransform(FTransform(FRotator(Turned * 0.6, Turned, 0).Quaternion(), FMath::Lerp(Middle, GetActorTransform().TransformPosition(Rollers), Down) + Off + Shudder, FVector(1 - 0.45 * Down)));
	}

	// It glows as long as it is fast, and the light over the machine comes on to brake it
	const float Hot = bFalls ? FMath::Clamp(Off.Size() / 3500, 0.0, 1.0) : 0, Brakes = bFalls ? FMath::SmoothStep(0.35, 0.6, Share) : bGrinds ? 1 - FMath::SmoothStep(0.0, 0.15, Share) : 0;
	Heat->SetVisibility(Hot > 0.01f);
	Trail->SetVisibility(Hot > 0.01f);
	if (Hot > 0.01f)
	{
		const FVector Way = Off.GetSafeNormal(), At = Middle + Off;
		const double Long = 200 + 2800 * Hot, Thick = 1.7 + 1.5 * Hot;
		Heat->SetWorldTransform(FTransform(FQuat::Identity, At, FVector(3.4 + 2.6 * Hot)));
		Trail->SetWorldTransform(FTransform(FRotationMatrix::MakeFromZ(Way).ToQuat(), At + Way * Long / 2, FVector(Thick, Thick, Long / 100)));
		HeatPaint->SetVectorParameterValue(TEXT("Colour"), FLinearColor(StoneHeat) * 3.f * Hot);
		TrailPaint->SetVectorParameterValue(TEXT("Colour"), FLinearColor(StoneHeat) * 4.f * Hot);
		UntilSmoke -= DeltaSeconds;
		if (UntilSmoke <= 0)
		{
			UntilSmoke = 0.05f;
			Ground->GetDust()->Spray.Add({ At + Way * 260 + FMath::VRand() * 40, Way * 200 + FMath::VRand() * 60, FLinearColor(0.62f, 0.55f, 0.52f), 60, FMath::FRandRange(230.f, 330.f), 0.42f * FMath::Min(1.f, Hot * 3), FMath::FRandRange(1.8f, 2.6f) });
		}
	}
	Beam->SetVisibility(Brakes > 0.01f);
	BeamPaint->SetVectorParameterValue(TEXT("Colour"), FLinearColor(BrakeGlow) * 1.1f * Brakes);
	Ring->SetScalarParameterValue(TEXT("EmissiveStrength"), Work.State == FKraterCatcherWork::Full ? 0.3f : 1.2f + 9 * Brakes);
	Lamp->SetVisibility(Brakes > 0.01f);
	Lamp->SetIntensity(9 * Brakes);
}

void AKraterCatcher::ShowClaws(double Share, float DeltaSeconds)
{
	const bool bFalls = Work.State == FKraterCatcherWork::Falls, bGrinds = Work.State == FKraterCatcherWork::Grinds;
	const double Wish = bFalls ? Share < Snap ? ClawWide : FMath::Lerp(ClawWide, ClawShut, FMath::Square((Share - Snap) / (1 - Snap))) : bGrinds ? FMath::Lerp(ClawShut, ClawIdle, FMath::SmoothStep(0.55, 1.0, Share)) : ClawIdle;
	Open = bFalls && Share >= Snap ? Wish : FMath::FInterpTo(Open, Wish, DeltaSeconds, bGrinds ? 14.f : 2.5f);
	for (int32 N = 0; N < Claws; N++)
	{
		Arms[N]->SetRelativeRotation(FRotator(0, HingeSides[N] - 90, 0).Quaternion() * FQuat(FVector::XAxisVector, -FMath::DegreesToRadians(Open)));
	}
}
