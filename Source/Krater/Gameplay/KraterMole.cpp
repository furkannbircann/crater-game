#include "KraterMole.h"
#include "KraterDigger.h"
#include "KraterDust.h"
#include "KraterGameState.h"
#include "KraterGround.h"
#include "KraterLumps.h"
#include "KraterSpeaker.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// Where make_mole.py put things, in metres
	constexpr double JointAt = 1.15, TailAt = 2.53, WheelRadius = 0.30, WheelOut = 0.66, WheelDown = 0.78, WheelLean = 25;
	const FVector Spout(0, -1.2, 2.4), HopperPlace(0, -1.8, 1.5);
	enum EMoleLamp { FirstGauge, LastGauge = 3, Headlights, TailLights, Status, Floodlights, Beacon, MoleLampCount };

	/** A thin box between two places, in metres. */
	FTransform Line(const FVector& From, const FVector& To, double Thick, double Share = 1)
	{
		return FTransform(FRotationMatrix::MakeFromX(To - From).ToQuat(), (From + To) * 50, FVector(FVector::Distance(From, To) * Share, Thick, Thick));
	}
}

AKraterMole::AKraterMole()
{
	const auto Add = [this](const FString& Name, UStaticMesh* Model, USceneComponent* Parent, const FVector& At = FVector::ZeroVector)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(*Name);
		Part->SetupAttachment(Parent);
		Part->SetStaticMesh(Model);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetRelativeLocation(At * 100);
		return Part;
	};
	static ConstructorHelpers::FObjectFinder<UStaticMesh> StationModel(TEXT("/Game/Krater/Machines/SM_MoleStation.SM_MoleStation"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> FrontModel(TEXT("/Game/Krater/Machines/SM_MoleFront.SM_MoleFront"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CutterModel(TEXT("/Game/Krater/Machines/SM_MoleCutter.SM_MoleCutter"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> RearModel(TEXT("/Game/Krater/Machines/SM_MoleRear.SM_MoleRear"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> WheelModel(TEXT("/Game/Krater/Machines/SM_MoleWheel.SM_MoleWheel"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> MoundModel(TEXT("/Game/Krater/Machines/SM_SoilMound.SM_SoilMound"));
	Station = Add(TEXT("Station"), StationModel.Object, RootComponent);
	Pile = Add(TEXT("Pile"), MoundModel.Object, RootComponent, FVector(HopperPlace.X, HopperPlace.Y, 0));
	Front = Add(TEXT("Front"), FrontModel.Object, RootComponent);
	Cutter = Add(TEXT("Cutter"), CutterModel.Object, Front);
	Rear = Add(TEXT("Rear"), RearModel.Object, RootComponent);
	const TPair<UStaticMeshComponent*, double> Axles[] = { { Front, -0.72 }, { Rear, -0.40 }, { Rear, -1.12 } };
	for (const TPair<UStaticMeshComponent*, double>& Axle : Axles)
	{
		for (const double Side : { -1.0, 1.0 })
		{
			Wheels.Add(Add(FString::Printf(TEXT("Wheel%d"), Wheels.Num()), WheelModel.Object, Axle.Key, FVector(Axle.Value, Side * WheelOut, -WheelDown)));
		}
	}
	TailLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("TailLight"));
	TailLight->SetupAttachment(Rear);
	TailLight->SetRelativeLocation(FVector(-215, 0, 50));
	TailLight->SetCastShadows(false);
	TailLight->bUseInverseSquaredFalloff = false;
	TailLight->LightFalloffExponent = 3.f;
	TailLight->SetIntensity(1.6f);
	TailLight->SetLightColor(FLinearColor(1.f, 0.55f, 0.28f));
	TailLight->SetAttenuationRadius(700.f);
	TailLight->MaxDrawDistance = 4500;
	TailLight->MaxDistanceFadeRange = 800;

	UKraterShapes::AddWalls(this, {
		FBox(FVector(-1.06, -2.85, 0), FVector(1.06, -0.80, 1.95)), // the hopper
		FBox(FVector(-0.35, -0.80, 0), FVector(0.35, -0.42, 3.15)), // the elevator
		FBox(FVector(-1.46, -0.80, 0), FVector(-0.95, 1.72, 2.6)), FBox(FVector(0.95, -0.80, 0), FVector(1.46, 1.72, 2.6)), // its sides
		FBox(FVector(-1.46, -0.42, 2.6), FVector(1.46, 1.90, 2.86)), // its roof
		FBox(FVector(-1.88, 0.20, 0), FVector(-1.46, 1.20, 1.75)), FBox(FVector(1.46, 0.35, 0), FVector(2.24, 1.10, 1.28)), // the cabinet and the drum
	});
	UKraterShapes::AddWalls(this, { FBox(FVector(-1.10, -1.0, -0.95), FVector(0.30, 1.0, 1.0)) }, Front);
	UKraterShapes::AddWalls(this, { FBox(FVector(-1.40, -0.88, -1.0), FVector(0.05, 0.88, 0.95)) }, Rear);

	Speaker = CreateDefaultSubobject<UKraterSpeaker>(TEXT("Speaker"));
	Speaker->SetupAttachment(Front);
	Speaker->SetReach(3, 40);

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Through(TEXT("/Game/Krater/Effects/M_Through.M_Through"));
	const auto AddLines = [&](const TCHAR* Name)
	{
		UInstancedStaticMeshComponent* Lines = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
		Lines->SetupAttachment(RootComponent);
		Lines->SetUsingAbsoluteLocation(true);
		Lines->SetUsingAbsoluteRotation(true);
		Lines->SetStaticMesh(UKraterShapes::GetForm(FKraterShape::Box));
		Lines->SetMaterial(0, Through.Object);
		Lines->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Lines->SetCastShadow(false);
		Lines->SetVisibility(false);
		return Lines;
	};
	Tunnels = AddLines(TEXT("Tunnels"));
	Planned = AddLines(TEXT("Planned"));
}

void AKraterMole::BeginPlay()
{
	Super::BeginPlay();
	const auto Wire = [this](UStaticMeshComponent* Part, int32 Slot, const TCHAR* Colour)
	{
		UMaterialInstanceDynamic* Lamp = CastChecked<UMaterialInstanceDynamic>(UKraterShapes::Paint(this, FColor::FromHex(Colour), 0, 0.5f));
		Lamp->SetVectorParameterValue(TEXT("BaseColorFactor"), FLinearColor(0.05f, 0.03f, 0.02f)); // dark glass while it is off
		Part->SetMaterial(Slot, Lamp); // the materials of a model after its first are for the game to colour
		Lamps.Add(Lamp);
	};
	for (int32 N = FirstGauge; N <= LastGauge; N++)
	{
		Wire(Rear, N + 1, TEXT("ffb347"));
	}
	Wire(Front, 1, TEXT("ffd9a0"));
	Wire(Rear, 5, TEXT("ff3a24"));
	Wire(Station, 1, TEXT("3dff7a"));
	Wire(Station, 2, TEXT("ffd9a0"));
	Wire(Station, 3, TEXT("ffa02e"));
	check(Lamps.Num() == MoleLampCount);
	Tunnels->SetMaterial(0, UMaterialInstanceDynamic::Create(Tunnels->GetMaterial(0), this));
	CastChecked<UMaterialInstanceDynamic>(Tunnels->GetMaterial(0))->SetVectorParameterValue(TEXT("Colour"), FLinearColor(0.08f, 0.45f, 1.f)); // blue is what no ground here is
	PlannedPaint = UMaterialInstanceDynamic::Create(Planned->GetMaterial(0), this);
	Planned->SetMaterial(0, PlannedPaint);
	if (IsTold())
	{
		ShownDriven.Show(Work.Driven, 0);
		Start(Spot);
	}
}

FKraterMolePower AKraterMole::GetPower() const
{
	return FKraterMolePower::At(GetWorld()->GetGameStateChecked<AKraterGameState>()->Upgrades.Level[EKraterUpgrade::Mole], *GetDefault<UKraterTuning>());
}

double AKraterMole::GetHopperCap() const
{
	return GetPower().Cap * GetDefault<UKraterTuning>()->HopperTrips;
}

FKraterLoad AKraterMole::TakeAll()
{
	FKraterLoad All = Work.Hopper;
	All.Add(Work.Load);
	Work.Hopper = Work.Load = FKraterLoad();
	return All;
}

void AKraterMole::Place(const FKraterMoleSpot& NewSpot)
{
	if (!IsTold())
	{
		Spot = NewSpot;
		Work.Start(Spot);
	}
	SetActorLocationAndRotation(FVector(Spot.Stand, 0) * 100, FRotator(0, Spot.Face, 0));
	Pose(0);
	UKraterShapes::Fill(Pile, 0, FVector2D::ZeroVector, FVector2D::ZeroVector);
}

void AKraterMole::Start(const FKraterMoleSpot& NewSpot)
{
	Place(NewSpot);
	Go();
}

void AKraterMole::Resume()
{
	const FKraterMoleWork Kept = Work;
	Start(Spot);
	Work = Kept;
	Pose(0);
}

void AKraterMole::Preview(const FKraterMoleSpot& NewSpot, bool bCanStand)
{
	Place(NewSpot);
	Sketch.Show(this, bCanStand, Ground->GetField(), FVector(FVector2D(Spot.Home) + Spot.Inward * 1.6, 0), 1.5);
}

FVector AKraterMole::GetFront() const
{
	return Front->GetComponentLocation();
}

bool AKraterMole::IsInReach(const FVector& Where) const
{
	return FMath::Abs(Where.Z) < 300 && (FVector::Dist2D(Where, FVector(Spot.Hopper, 0) * 100) < 240 || FVector::Dist2D(Where, FVector(Spot.Stand, 0) * 100) < 330);
}

FKraterMoleWay AKraterMole::Plan(const FVector& Target) const
{
	const double Most = FKraterField::Edge - FKraterMoleWork::Half;
	const FVector Within(FMath::Clamp(Target.X, -Most, Most), FMath::Clamp(Target.Y, -Most, Most), FMath::Clamp(Target.Z, 1 - FKraterField::BedDepth, 0.0));
	return Work.Plan(Ground->GetField(), Within, GetPower(), GetWorld()->GetGameStateChecked<AKraterGameState>()->GetFeet());
}

void AKraterMole::Send(const FKraterMoleWay& Way)
{
	Work.Send(Way);
	MulticastDepart();
}

void AKraterMole::MulticastDepart_Implementation()
{
	Speaker->Play(EKraterSound::Depart);
}

void AKraterMole::ShowMap(const FKraterMoleWay& Way, const FVector& Above)
{
	if (Tunnels->GetInstanceCount() != Work.Nodes.Num() - 1)
	{
		Tunnels->ClearInstances();
		TArray<FTransform> Lines;
		for (int32 N = 1; N < Work.Nodes.Num(); N++)
		{
			Lines.Add(Line(Work.Nodes[Work.Nodes[N].Parent].Place, Work.Nodes[N].Place, 0.10));
		}
		Tunnels->AddInstances(Lines, false, true);
	}
	Planned->ClearInstances();
	TArray<FTransform> Lines;
	FVector Last = Work.Nodes[Way.From].Place;
	for (const FVector& Next : Way.Places) // dashes, as it is not there yet
	{
		Lines.Add(Line(Last, Next, 0.16, 0.6));
		Last = Next;
	}
	for (const FVector& Arm : { FVector(1, 0, 0), FVector(0, 1, 0), FVector(0, 0, 1) }) // and a star on the end of it
	{
		Lines.Add(Line(Last - Arm * 0.8, Last + Arm * 0.8, 0.14));
	}
	if (Above.Z - Last.Z > 1)
	{
		Lines.Add(Line(Last + FVector(0, 0, 0.8), Above, 0.05));
	}
	Planned->AddInstances(Lines, false, true);
	PlannedPaint->SetVectorParameterValue(TEXT("Colour"), Way.Problem == FKraterMoleWay::None ? FLinearColor(0.08f, 1.f, 0.5f) : FLinearColor(1.f, 0.08f, 0.04f));
	Tunnels->SetVisibility(true);
	Planned->SetVisibility(true);
}

void AKraterMole::HideMap()
{
	Tunnels->SetVisibility(false);
	Planned->SetVisibility(false);
}

void AKraterMole::Pose(float DeltaSeconds)
{
	// It drives along its tunnel, and over the floor where somebody has dug that away under it
	constexpr double Behind[3] = { 0, JointAt, TailAt };
	FVector At[3];
	for (int32 N = 0; N < 3; N++)
	{
		if (!IsTold())
		{
			Spine[N] = Work.At(Behind[N]);
		}
		At[N] = IsTold() ? ShownSpine[N].Show(Spine[N], DeltaSeconds) : Spine[N];
		const double Floor = Ground->GetField().TopAt(At[N].X, At[N].Y, At[N].Z), Below = At[N].Z - Floor - FKraterMoleWork::Half;
		Sunk[N] = FMath::FInterpConstantTo(Sunk[N], Below > 0.4 ? Below + 0.2 : 0.0, DeltaSeconds, 5.0);
		At[N].Z -= Sunk[N];
	}
	const FVector Ahead = (At[0] - At[1]).GetSafeNormal(), Joint = At[0] - Ahead * JointAt;
	Front->SetWorldLocationAndRotation(At[0] * 100, FRotationMatrix::MakeFromXZ(Ahead, FVector::UpVector).Rotator());
	Rear->SetWorldLocationAndRotation(Joint * 100, FRotationMatrix::MakeFromXZ(Joint - At[2], FVector::UpVector).Rotator());
	const FQuat Spin(FVector::YAxisVector, FMath::Fmod((IsTold() ? ShownDriven.Get() : Work.Driven) / WheelRadius, UE_DOUBLE_TWO_PI));
	for (int32 N = 0; N < Wheels.Num(); N++)
	{
		Wheels[N]->SetRelativeRotation(FQuat(FVector::XAxisVector, FMath::DegreesToRadians(N % 2 ? WheelLean : -WheelLean)) * Spin);
	}
	Cutter->AddRelativeRotation(FRotator(0, 0, 130 * Cutting * DeltaSeconds));
}

bool AKraterMole::IsBlocked() const
{
	const FVector Way = Work.Heading();
	if (Way.IsZero())
	{
		return false;
	}
	const FVector Next = Work.IsBacking() ? Work.At(FKraterMoleWork::Tail + 0.7) : Work.At() + Way * 1.1;
	for (TActorIterator<AKraterDigger> It(GetWorld()); It; ++It)
	{
		const FVector Away = It->GetActorLocation() / 100 - Next;
		if (Away.Size2D() < 1.5 && Away.Z > -2.2 && Away.Z < 2.5)
		{
			return true;
		}
	}
	return false;
}

float AKraterMole::Muffle() const
{
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	if (!Player || !Player->PlayerCameraManager)
	{
		return 0;
	}
	const FVector Ears = Ground->ToField(Player->PlayerCameraManager->GetCameraLocation()), Way = Ground->ToField(Front->GetComponentLocation()) - Ears;
	FVector Hit;
	return Way.Size() > 2 && Way.Size() < 45 && Ground->GetField().Ray(Ears, Way.GetSafeNormal(), Way.Size() - 1.5, Hit) ? 1 : 0;
}

void AKraterMole::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const double Seconds = FMath::Clamp(DeltaSeconds, 0.001f, 0.1f);
	const FKraterMolePower Power = GetPower();
	const FKraterField& Field = Ground->GetField();
	const TArray<FVector> Feet = GetWorld()->GetGameStateChecked<AKraterGameState>()->GetFeet();
	const double Was = IsTold() ? ShownDriven.Get() : Work.Driven, HopperWas = Work.Hopper.Kg;
	if (!IsTold())
	{
		Work.bBlocked = IsBlocked();
	}
	FKraterBite Bite;
	if (!IsTold() && Work.Run(Seconds, Field, Power, GetHopperCap() - Work.Hopper.Kg, Feet, Bite)) // in a friend's game the ground itself shows the dust of a bite
	{
		const FVector Way = Work.Heading();
		const FLinearColor Colour = Ground->GetColour(Bite.Center);
		const FKraterBiteResult Result = Ground->Dig(Bite);
		Work.Take(Result, Field, Power);
		if (Result.Volume > 0.3)
		{
			const FVector Side = FVector::CrossProduct(Way, FVector::UpVector).GetSafeNormal() * FMath::FRandRange(-0.9, 0.9);
			Ground->GetDust()->Spray.Burst(Ground->GetActorTransform().TransformPosition((Bite.Center + Side) * 100), -Way, Colour, 0.8f);
		}
	}
	const double Driven = IsTold() ? ShownDriven.Show(Work.Driven, Seconds) : Work.Driven;
	const bool bDigs = Work.State == FKraterMoleWork::Digs && !Work.bBlocked, bPours = Work.State == FKraterMoleWork::Pours;
	Cutting = FMath::FInterpTo(Cutting, bDigs ? 1.f : 0.f, DeltaSeconds, 2.f);
	Rolling = FMath::FInterpTo(Rolling, FMath::Abs(Driven - Was) > 1e-6 ? bDigs ? 0.7f : 1.f : 0.f, DeltaSeconds, 4.f);
	Pose(DeltaSeconds);

	UntilLook -= DeltaSeconds;
	if (UntilLook <= 0)
	{
		UntilLook = 0.25f;
		Muffled = FMath::Lerp(Muffled, Muffle(), 0.2f);
	}
	const float Clear = FMath::Lerp(1.f, 0.6f, Muffled), Below = 4500 * FMath::Pow(0.16f, Muffled), Pace = FMath::Pow(Power.Drive / GetDefault<UKraterTuning>()->MoleDrive, 0.25);
	const bool bRests = Work.State == FKraterMoleWork::Waits;
	const float Motor = bRests || bPours ? Rolling : FMath::Max(0.45f, Rolling); // it runs on while somebody is in its way
	const double Now = GetWorld()->GetTimeSeconds() + Spot.Along;
	const float Drift = 1 + 0.05 * FMath::Sin(Now * 0.41) + 0.05 * FMath::Sin(Now * 0.97); // or the loops are heard coming round
	Speaker->Run(EKraterSound::Mole, Motor > 0.02f ? Motor * Clear * (2 * Drift - 1) : 0, (bDigs ? 0.85f : 1.f) * (0.6f + 0.4f * Rolling) * Pace * Drift, Below);
	Speaker->Run(EKraterSound::Grind, Cutting > 0.02f ? 0.4f * Cutting * Clear : 0, 0.6f * FMath::Square(2 - Drift), Below);

	// Out of its tail, up the elevator and down the spout
	const bool bFlows = IsTold() ? bPours && Work.Load.Kg > 0.01 && Work.Hopper.Kg < GetHopperCap() : Work.Hopper.Kg > HopperWas;
	Speaker->Run(EKraterSound::Winch, bFlows ? 0.4f : 0, 1.15f);
	UntilPour -= DeltaSeconds;
	if (bFlows && UntilPour <= 0)
	{
		Speaker->Play(EKraterSound::Pour, 0.55f, 0.8f);
		UntilPour = 0.8f;
	}
	LumpTime -= DeltaSeconds;
	if (bFlows && LumpTime <= 0)
	{
		LumpTime = 0.05f;
		const FVector Side(FMath::FRandRange(-0.18, 0.18), 0, 0), Far(FMath::FRandRange(-0.3, 0.3), FMath::FRandRange(-0.25, 0.25), 0);
		Ground->GetLumps()->Throw(GetActorTransform().TransformPosition((Spout + Side) * 100), GetActorTransform().TransformPosition((HopperPlace + Far) * 100), 0, 5);
	}
	UKraterShapes::Fill(Pile, FMath::Pow(Work.Hopper.Kg / GetHopperCap(), 1.0 / 3), FVector2D(0.22, 0.63), FVector2D(0.93, 1.87)); // as in the hoist's

	const auto Light = [this](int32 Lamp, float Strength) { Lamps[Lamp]->SetScalarParameterValue(TEXT("EmissiveStrength"), 0.05f + Strength); };
	const float Blink = FMath::Max(0.f, FMath::Sin(GetWorld()->GetTimeSeconds() * 5)), Full = Work.Load.Kg / Power.Cap * 4;
	for (int32 N = FirstGauge; N <= LastGauge; N++)
	{
		Light(N, 2.2f * FMath::Clamp(Full - N, 0.f, 1.f));
	}
	Light(Headlights, bRests ? 0.6f : 8);
	Light(TailLights, Work.bBlocked ? 8 * Blink : bRests ? 0.5f : 5);
	TailLight->SetVisibility(!bRests && !bPours);
	const bool bNeedsSomebody = bRests || (bPours && !bFlows);
	Lamps[Status]->SetVectorParameterValue(TEXT("EmissiveFactor"), FLinearColor::FromSRGBColor(FColor::FromHex(bNeedsSomebody ? "ffa02e" : "3dff7a")));
	Light(Status, bNeedsSomebody ? 6 * Blink : 5);
	Light(Floodlights, 5);
	Light(Beacon, !bRests && !bPours && Spot.Home.Equals(Spine[0], 9) ? 7 * Blink : 0); // it comes or goes
}
