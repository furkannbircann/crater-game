#include "KraterStation.h"
#include "KraterDigger.h"
#include "KraterShapes.h"
#include "KraterSpeaker.h"
#include "KraterTuning.h"
#include "CableComponent.h"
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
	/** Seconds that a plug takes from its hook into a robot, or back. */
	constexpr float PlugTime = 0.35f;
	/** How long a plug is, from its tip to where the hose comes out of it, in centimetres. */
	constexpr double PlugLong = 21;
}

AKraterStation::AKraterStation()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics; // after the robots have moved
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(RootComponent);
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Speaker = CreateDefaultSubobject<UKraterSpeaker>(TEXT("Speaker"));
	Speaker->SetupAttachment(RootComponent);
	Speaker->SetRelativeLocation(FVector(0, 0, 110));
	Speaker->SetReach(2, 22);
	Lamp = CreateDefaultSubobject<UPointLightComponent>(TEXT("Lamp"));
	Lamp->SetupAttachment(RootComponent);
	Lamp->SetIntensityUnits(ELightUnits::Candelas);
	Lamp->SetAttenuationRadius(450);
	Lamp->SetRelativeLocation(FVector(0, 60, 150));
	Lamp->SetCastShadows(false);
}

void AKraterStation::Dress(int32 InKind, const TCHAR* BodyPath, const TCHAR* PlugPath)
{
	Kind = InKind;
	Body->SetStaticMesh(ConstructorHelpers::FObjectFinder<UStaticMesh>(BodyPath).Object);
	PlugModel = ConstructorHelpers::FObjectFinder<UStaticMesh>(PlugPath).Object;
	Lamp->SetLightColor(Glow);
}

void AKraterStation::BeginPlay()
{
	Super::BeginPlay();
	Light = CastChecked<UMaterialInstanceDynamic>(UKraterShapes::Paint(this, Glow, 3, 0.5f));
	Body->SetMaterial(1, Light); // the second material of a model is for the game to colour
	Rubber = UKraterShapes::Paint(this, Skin, 0, 0.62f);
	AddHose();

	UWidgetComponent* Sign = NewObject<UWidgetComponent>(this);
	Sign->SetupAttachment(RootComponent);
	Sign->SetSlateWidget(SNew(STextBlock).Text(Name).Font(FCoreStyle::GetDefaultFontStyle("Bold", 72)).ColorAndOpacity(FLinearColor(1, 0.72f, 0.36f)));
	Sign->SetDrawAtDesiredSize(true);
	Sign->SetBlendMode(EWidgetBlendMode::Transparent);
	Sign->SetTintColorAndOpacity(FLinearColor(1.8f, 1.8f, 1.8f));
	Sign->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Sign->SetCastShadow(false);
	Sign->SetRelativeLocationAndRotation(FVector(0, 2.9, 202), FRotator(0, 90, 0));
	Sign->SetRelativeScale3D(FVector(0.2f));
	Sign->RegisterComponent();
}

void AKraterStation::AddHose()
{
	FKraterHose& Hose = Hoses.AddDefaulted_GetRef();
	Hose.Plug = NewObject<UStaticMeshComponent>(this);
	Hose.Plug->SetupAttachment(RootComponent);
	Hose.Plug->SetStaticMesh(PlugModel);
	Hose.Plug->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Hose.Plug->SetRelativeTransform(Hook);
	Hose.Plug->RegisterComponent();
	Hose.From = GetHook();

	Hose.Line = NewObject<UCableComponent>(this);
	Hose.Line->SetupAttachment(RootComponent);
	Hose.Line->SetRelativeLocation(Outlet);
	Hose.Line->SetAttachEndToComponent(Hose.Plug);
	Hose.Line->EndLocation = FVector(-PlugLong, 0, 0);
	Hose.Line->CableLength = Long;
	Hose.Line->CableWidth = Thick;
	Hose.Line->bEnableStiffness = true;
	Hose.Line->NumSegments = 20;
	Hose.Line->NumSides = 8;
	Hose.Line->SolverIterations = 6;
	Hose.Line->SetMaterial(0, Rubber);
	Hose.Line->PrimaryComponentTick.TickGroup = TG_PostPhysics;
	Hose.Line->AddTickPrerequisiteActor(this); // or the hose would trail behind its plug
	Hose.Line->RegisterComponent();
}

void AKraterStation::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	TArray<AKraterDigger*> Users;
	for (TActorIterator<AKraterDigger> It(GetWorld()); It; ++It)
	{
		if (It->IsFilling(Kind))
		{
			Users.Add(*It);
		}
	}
	const auto Send = [](FKraterHose& Hose, AKraterDigger* To)
	{
		Hose.User = To;
		Hose.From = Hose.Plug->GetComponentTransform();
		Hose.Way = 0;
	};
	for (FKraterHose& Hose : Hoses)
	{
		if (!Hose.User.IsExplicitlyNull() && !Users.Contains(Hose.User.Get())) // full, too far away, or gone from the game
		{
			Send(Hose, nullptr);
		}
	}
	for (AKraterDigger* User : Users)
	{
		if (Hoses.ContainsByPredicate([User](const FKraterHose& Hose) { return Hose.User == User; }))
		{
			continue;
		}
		if (!Hoses.ContainsByPredicate([](const FKraterHose& Hose) { return Hose.User.IsExplicitlyNull(); }))
		{
			AddHose();
		}
		Send(*Hoses.FindByPredicate([](const FKraterHose& Hose) { return Hose.User.IsExplicitlyNull(); }), User);
	}

	for (int32 N = 0; N < Hoses.Num(); N++)
	{
		FKraterHose& Hose = Hoses[N];
		const AKraterDigger* User = Hose.User.Get();
		const float Was = Hose.Way;
		Hose.Way = FMath::Min(1.f, Was + DeltaSeconds / PlugTime);
		if (Was < 1 && Hose.Way >= 1)
		{
			Speaker->Play(EKraterSound::Plug, User ? 1.f : 0.6f);
		}
		FTransform Now;
		Now.Blend(Hose.From, User ? User->GetPort(Kind) : GetHook(), FMath::SmoothStep(0.f, 1.f, Hose.Way));
		Hose.Plug->SetWorldTransform(Now);
		const FVector End = Now.TransformPosition(FVector(-PlugLong, 0, 0));
		Hose.Line->CableLength = FMath::Max<double>(Long, FVector::Dist(Hose.Line->GetComponentLocation(), End) * 1.05 + 12); // so much that it hangs, and stays off the ground
		const bool bShown = N == 0 || User || Hose.Way < 1;
		Hose.Plug->SetVisibility(bShown);
		Hose.Line->SetVisibility(bShown);
	}

	Busy = FMath::FInterpTo(Busy, Users.IsEmpty() ? 0.f : 1.f, DeltaSeconds, 8);
	Speaker->Run(Hum, Busy);
	const float Beat = 0.5f + 0.5f * FMath::Sin(GetWorld()->GetTimeSeconds() * 7);
	Light->SetScalarParameterValue(TEXT("EmissiveStrength"), 3 + 6 * Busy * Beat);
	Lamp->SetIntensity(1.2f + 2.5f * Busy * Beat);
}

bool AKraterStation::IsInReach(const FVector& Place) const
{
	const FVector Way = Place - GetActorLocation();
	return Way.Size2D() < GetDefault<UKraterTuning>()->StationReach * 100 && FMath::Abs(Way.Z) < 200; // not from the wall of the pit
}

AKraterPump::AKraterPump()
{
	// The numbers of make_stations.py: the hose comes out of the swan neck, and the nozzle hangs in its holster with the tip down
	Outlet = FVector(50.5, 6, 166);
	Hook = FTransform(FRotationMatrix::MakeFromXZ(FVector::DownVector, FVector(0, -1, 0)).ToQuat(), FVector(41.5, 6.8, 92.5));
	Long = 170;
	Thick = 4.4f;
	Skin = FColor::FromHex("1c1a1c");
	Glow = FColor::FromHex("ffcf80");
	Name = NSLOCTEXT("KraterStation", "Fuel", "Yakıt");
	Hum = EKraterSound::Pump;
	Dress(EKraterStation::Fuel, TEXT("/Game/Krater/Machines/SM_FuelPump.SM_FuelPump"), TEXT("/Game/Krater/Machines/SM_FuelNozzle.SM_FuelNozzle"));
	UKraterShapes::AddWalls(this, {
		FBox(FVector(-0.46, -0.60, 0), FVector(0.46, 0.34, 0.10)),
		FBox(FVector(-0.31, -0.21, 0.10), FVector(0.31, 0.21, 2.20)), // up to its sign
		FBox(FVector(-0.32, -0.70, 0.10), FVector(0.32, -0.21, 0.95)), // the drum
	});
}

AKraterCharger::AKraterCharger()
{
	Outlet = FVector(38.5, 3, 56);
	Hook = FTransform(FRotationMatrix::MakeFromXZ(FVector::DownVector, FVector(0, 1, 0)).ToQuat(), FVector(38.5, 5.5, 93));
	Long = 130;
	Thick = 3;
	Skin = FColor::FromHex("d8641c");
	Glow = FColor::FromHex("9fe6ff");
	Name = NSLOCTEXT("KraterStation", "Charge", "Şarj");
	Hum = EKraterSound::Charge;
	Dress(EKraterStation::Charge, TEXT("/Game/Krater/Machines/SM_Charger.SM_Charger"), TEXT("/Game/Krater/Machines/SM_ChargePlug.SM_ChargePlug"));
	UKraterShapes::AddWalls(this, {
		FBox(FVector(-0.42, -0.32, 0), FVector(0.42, 0.32, 0.10)),
		FBox(FVector(-0.36, -0.21, 0.10), FVector(0.33, 0.21, 2.20)),
	});
}
