#include "KraterGate.h"
#include "KraterDigger.h"
#include "KraterGameState.h"
#include "KraterGround.h"
#include "KraterPortal.h"
#include "KraterSign.h"
#include "KraterSpeaker.h"
#include "KraterTuning.h"
#include "KraterUpgrades.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Styling/CoreStyle.h"
#include "UObject/ConstructorHelpers.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	/** How near one has to be to open it, in centimetres. */
	constexpr double GateReach = 330;
	constexpr int32 GateLamps = 2;
	/** Seconds in which the light unfolds, and how long before the end it begins to waver. */
	constexpr float Unfold = 0.45f, LastCall = 1.8f;
	/** The farthest that somebody goes between two moments, in centimetres. */
	constexpr double Stride = 500;
	const FColor GateGlow = FColor::FromHex("9a7bff");
}

AKraterGate::AKraterGate()
{
	Bulk = FKraterGateWork::Bulk();
	AddEnd(InPit, RootComponent);
	USceneComponent* CampFoot = CreateDefaultSubobject<USceneComponent>(TEXT("Camp"));
	CampFoot->SetupAttachment(RootComponent);
	CampFoot->SetUsingAbsoluteLocation(true);
	CampFoot->SetUsingAbsoluteRotation(true);
	AddEnd(InCamp, CampFoot);
	Rings[InCamp].Ring->SetVisibility(false); // until it stands
}

void AKraterGate::AddEnd(int32 End, USceneComponent* Foot)
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Model(TEXT("/Game/Krater/Machines/SM_Gate.SM_Gate"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Paint(TEXT("/Game/Krater/Effects/M_GateVortex.M_GateVortex"));
	DiscPaint = Paint.Object;
	const auto Name = [End](const TCHAR* Part) { return FName(FString::Printf(TEXT("%s%d"), Part, End)); };
	FKraterGateEnd& New = Rings[End];
	New.Foot = Foot;
	New.Ring = AddPart(*Name(TEXT("Ring")).ToString(), Model.Object, Foot);
	New.Disc = AddPart(*Name(TEXT("Disc")).ToString(), UKraterShapes::GetForm(FKraterShape::Cylinder), Foot);
	New.Disc->SetRelativeLocationAndRotation(FVector(0, 0, FKraterGateWork::Middle * 100), FRotator(0, 0, 90));
	New.Disc->SetRelativeScale3D(FVector(FKraterGateWork::Radius * 2.06, FKraterGateWork::Radius * 2.06, 0.01));
	New.Disc->SetCastShadow(false);
	New.Disc->SetVisibility(false);
	New.Portal = CreateDefaultSubobject<UKraterPortal>(Name(TEXT("Portal")));
	New.Portal->SetupAttachment(Foot);
	New.Portal->SetRelativeLocation(FVector(0, 0, FKraterGateWork::Middle * 100));
	New.Portal->Fit(FKraterGateWork::Radius * 100, FKraterGateWork::Middle * 100, FLinearColor(0.38f, 0.17f, 1.f), FLinearColor(6.f, 2.3f, 0.6f));
	New.Lamp = CreateDefaultSubobject<UPointLightComponent>(Name(TEXT("Lamp")));
	New.Lamp->SetupAttachment(Foot);
	New.Lamp->SetRelativeLocation(FVector(0, 0, FKraterGateWork::Middle * 100));
	New.Lamp->SetIntensityUnits(ELightUnits::Candelas);
	New.Lamp->SetIntensity(0);
	New.Lamp->SetLightColor(GateGlow);
	New.Lamp->SetAttenuationRadius(800);
	New.Lamp->SetCastShadows(false);
	New.Speaker = Speaker;
	if (End == InCamp)
	{
		New.Speaker = CreateDefaultSubobject<UKraterSpeaker>(TEXT("CampSpeaker"));
		New.Speaker->SetupAttachment(Foot);
		New.Speaker->SetRelativeLocation(FVector(0, 0, FKraterGateWork::Middle * 100));
	}
	New.Speaker->SetReach(3, 26);
	UKraterShapes::AddWalls(this, {
		FBox(FVector(-1.20, -0.47, -0.6), FVector(1.20, 0.47, 0.15)), // the foot
		FBox(FVector(-1.26, -0.20, 0.15), FVector(-0.88, 0.20, 1.90)), // the sides of the ring, and its top
		FBox(FVector(0.88, -0.20, 0.15), FVector(1.26, 0.20, 1.90)),
		FBox(FVector(-1.05, -0.20, 1.98), FVector(1.05, 0.20, 2.48)),
	}, End == InCamp ? Foot : nullptr);
}

void AKraterGate::BeginPlay()
{
	Super::BeginPlay();
	Light = UMaterialInstanceDynamic::Create(DiscPaint, this);
	Light->SetScalarParameterValue(TEXT("Open"), 0);
	Band = CastChecked<UMaterialInstanceDynamic>(UKraterShapes::Paint(this, GateGlow, 0, 0.4f));
	Band->SetVectorParameterValue(TEXT("BaseColorFactor"), FLinearColor(0.02f, 0.015f, 0.05f)); // dark glass, or the sun lights it
	Wire(Rings[InPit].Ring, GateLamps);
	for (int32 End = 0; End < Ends; End++)
	{
		FKraterGateEnd& Mine = Rings[End];
		for (int32 N = 1; N <= GateLamps; N++)
		{
			Mine.Ring->SetMaterial(N, Rings[InPit].Ring->GetMaterial(N)); // both ends show what is stored
		}
		Mine.Ring->SetMaterial(GateLamps + 1, Band);
		Mine.Disc->SetMaterial(0, Light);
		for (const double Side : { 1.0, -1.0 })
		{
			UKraterSign* Sign = UKraterSign::Hang(Mine.Foot, TAttribute<FText>::CreateLambda([this, End] { return GetSign(End); }), GateGlow, FVector(0, 22.3 * Side, 233), 90 * Side, 23, false);
			Sign->SetVisibility(false); // until it stands
			Signs.Add(Sign);
		}
	}
}

FText AKraterGate::GetSign(int32 End) const
{
	return End == InPit ? INVTEXT("Yüzey") : FText::FromString(FString::Printf(TEXT("%d m"), FMath::RoundToInt32(GetDepth())));
}

void AKraterGate::Place(const FKraterStand& NewStand)
{
	Super::Place(NewStand);
	SetActorRotation(FRotator(0, NewStand.Face - 90, 0)); // its front looks along Y
	Rings[InCamp].Foot->SetWorldLocationAndRotation(FVector(Camp.X, Camp.Y, 0) * 100, FRotator(0, Camp.Z - 90, 0));
}

void AKraterGate::Preview(const FKraterStand& NewStand, bool bCanStand)
{
	Place(NewStand);
	Sketch.Show(this, bCanStand, Ground->GetField(), Stand.Foot, 0);
}

int32 AKraterGate::FindEnd(const FVector& Place) const
{
	for (int32 End = 0; End < Ends; End++)
	{
		const FVector Foot = GetEnd(End).GetLocation();
		if (FVector::Dist2D(Place, Foot) < GateReach && FMath::Abs(Place.Z - Foot.Z - 90) < 200)
		{
			return bHalf ? int32(InCamp) : End;
		}
	}
	return INDEX_NONE;
}

AKraterGameState& AKraterGate::Crew() const
{
	return *GetWorld()->GetGameStateChecked<AKraterGameState>();
}

double AKraterGate::GetOpenTime() const
{
	return FMath::Max(0.0, Crew().Gate.OpenUntil - Crew().GetServerWorldTimeSeconds());
}

double AKraterGate::GetWait() const
{
	return Crew().Gate.GetWait(Crew().Upgrades.Level[EKraterUpgrade::Gate], *GetDefault<UKraterTuning>());
}

bool AKraterGate::Open()
{
	return !bHalf && Crew().Gate.Open(Crew().GetServerWorldTimeSeconds(), *GetDefault<UKraterTuning>());
}

void AKraterGate::Watch()
{
	TMap<TWeakObjectPtr<AKraterDigger>, FVector> Are;
	for (TActorIterator<AKraterDigger> It(GetWorld()); It; ++It)
	{
		AKraterDigger& Digger = **It;
		const FVector Is = Digger.GetActorLocation();
		const FVector* Was = Were.Find(&Digger);
		if (Was && IsOpen() && FVector::Dist(*Was, Is) < Stride) // who comes from farther has not walked
		{
			for (int32 End = 0; End < Ends; End++)
			{
				const FTransform Foot = GetEnd(End);
				if (FKraterGateWork::Crosses(Foot.InverseTransformPosition(*Was) / 100, Foot.InverseTransformPosition(Is) / 100))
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

void AKraterGate::Pass(AKraterDigger& Digger, int32 From)
{
	if (Digger.IsCarrying())
	{
		Digger.ClientTell(TEXT("Çekirdek geçitten geçmez: onu kendin taşı"), true);
		return;
	}
	FVector Feet = GetEnd(InCamp).TransformPosition(FVector(0, FKraterGateWork::Before * 100, 0));
	double Face = Camp.Z;
	if (From == InCamp)
	{
		const FKraterWayOut Out = FKraterGateWork::FindWayOut(Ground->GetField(), Stand.Foot, Stand.Face);
		Feet = Ground->GetActorTransform().TransformPosition(Out.Feet * 100);
		Face = Out.Face;
	}
	Digger.PutAt(Feet + FVector(0, 0, Digger.GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 3), FRotator(0, Face, 0));
	MulticastPass(&Digger);
}

void AKraterGate::MulticastPass_Implementation(AKraterDigger* Who)
{
	Flash = 1;
	for (const FKraterGateEnd& End : Rings)
	{
		End.Speaker->Play(EKraterSound::GatePass, 1, FMath::FRandRange(0.96f, 1.04f));
	}
	if (Who && Who->IsLocallyControlled())
	{
		Who->Dazzle();
	}
}

void AKraterGate::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Seconds = FMath::Clamp(DeltaSeconds, 0.001f, 0.1f);
	if (bHalf)
	{
		return;
	}
	Settle(Seconds, 8);
	if (!IsTold())
	{
		Crew().Gate.Fill(Seconds, Crew().Upgrades.Level[EKraterUpgrade::Gate], *GetDefault<UKraterTuning>());
		Watch();
	}
	Glow(Seconds);
}

void AKraterGate::Halt(bool bOn)
{
	Super::Halt(bOn);
	Were.Reset(); // nobody has walked through it meanwhile
	for (const FKraterGateEnd& End : Rings)
	{
		End.Disc->SetHiddenInGame(bOn);
		End.Portal->SetHiddenInGame(bOn, true);
	}
}

void AKraterGate::Glow(float DeltaSeconds)
{
	if (!Rings[InCamp].Ring->IsVisible()) // it stands: from now on there are two of it
	{
		Rings[InCamp].Ring->SetVisibility(true);
		for (UWidgetComponent* Sign : Signs)
		{
			Sign->SetVisibility(true);
		}
		bWasOpen = IsOpen(); // somebody who has just come hears no gate open that has been open for a while
		Opened = bWasOpen;
	}
	const float Left = GetOpenTime();
	const bool bOpen = Left > 0;
	if (bOpen && !bWasOpen)
	{
		for (const FKraterGateEnd& End : Rings)
		{
			End.Speaker->Play(EKraterSound::GateOpen);
		}
	}
	bWasOpen = bOpen;
	Opened = FMath::FInterpConstantTo(Opened, Left > Unfold ? 1.f : 0.f, DeltaSeconds, 1 / Unfold); // it is gone when the way is
	Flash = FMath::FInterpTo(Flash, 0.f, DeltaSeconds, 5.f);
	const float Waver = bOpen && Left < LastCall ? 0.65f + 0.35f * FMath::Cos((LastCall - Left) * 14) : 1; // it shuts soon
	const float Strength = Opened * Waver;
	Light->SetScalarParameterValue(TEXT("Open"), Opened);
	Light->SetScalarParameterValue(TEXT("Bright"), Waver + 2.5f * Flash);
	Band->SetScalarParameterValue(TEXT("EmissiveStrength"), 0.2f + 6 * Strength + 8 * Flash);
	Shine(Crew().Gate.Stored / GetDefault<UKraterTuning>()->GateStore, false);
	for (const FKraterGateEnd& End : Rings)
	{
		End.Disc->SetVisibility(Opened > 0);
		End.Portal->Show(DeltaSeconds, Strength, Flash, bOpen);
		End.Lamp->SetIntensity(9 * Strength + 40 * Flash);
		End.Speaker->Run(EKraterSound::GateHum, 0.8f * Opened);
	}
}
