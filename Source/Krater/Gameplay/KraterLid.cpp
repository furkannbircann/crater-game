#include "KraterLid.h"
#include "KraterDigger.h"
#include "KraterGameState.h"
#include "KraterMazeShape.h"
#include "KraterMoonPlace.h"
#include "KraterRobot.h"
#include "KraterSpeaker.h"
#include "KraterTool.h"
#include "KraterTuning.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "MaterialShared.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** How wide the ball is, in metres: before the moon, the star and the clouds, and behind the giant. */
	constexpr double DomeWide = 3500;
	/** The giant's ground is so far under ours, in metres: the crater lies in a shell that lies on it. */
	constexpr double GiantDown = 270;
	/** Degrees that its back is turned aside, so that one sees the shovel that it digs with. */
	constexpr double TurnsAside = 38;
	/** How tall a robot is, in metres. */
	constexpr double RobotTall = 1.8;
	/** How much slower than a player it moves: something so big would look like a toy otherwise. */
	constexpr float GiantSlow = 0.22f;
	/** Seconds from one bite of its shovel to the next, and degrees that it looks down at its work. */
	constexpr double BiteLasts = 5.5;
	constexpr double LooksDown = -24;
	/** What it digs. */
	const FLinearColor SoilColour(0.55f, 0.22f, 0.09f);
	/** How bright that world is beside ours, and how much of the giant's feet is lost in its haze. */
	constexpr float FarBright = 0.24f, FarHaze = 0.16f;
	/** The first crack in degrees, how fast it comes, and how long the lid waits after it. */
	constexpr double Crack = 3.5, CrackLasts = 0.7, CrackWaits = 2.6;

	FVector GetGiantWay(const UKraterTuning& Tuning)
	{
		return FRotator(0, Tuning.MoonHeading + 180, 0).Vector();
	}
}

FVector AKraterLid::GetHinge(const UKraterTuning& Tuning)
{
	return FRotator(0, Tuning.MoonHeading, 0).Vector();
}

double AKraterLid::GetAngle(double Seconds, const UKraterTuning& Tuning)
{
	const double Lifts = FMath::Clamp((Seconds - CrackWaits) / FMath::Max(1.0, Tuning.SkyOpens - CrackWaits), 0.0, 1.0);
	return Crack * FMath::SmoothStep(0.0, CrackLasts, Seconds) + (Tuning.SkyWide - Crack) * Lifts * Lifts * Lifts * (Lifts * (6 * Lifts - 15) + 10);
}

bool AKraterLid::Covers(const FVector& Way, const FVector& Hinge, double Angle)
{
	const double Sine = FMath::Sin(FMath::DegreesToRadians(Angle)), Cosine = FMath::Cos(FMath::DegreesToRadians(Angle));
	const FVector Middle = Hinge * (1 - Cosine) + FVector(0, 0, Sine), Up = FVector(0, 0, Cosine) + Hinge * Sine;
	const double Along = Way | Middle, Inside = Along * Along - Middle.SizeSquared() + 1;
	if (Inside < 0)
	{
		return false;
	}
	const double Half = FMath::Sqrt(Inside);
	return (Along > Half && ((Way * (Along - Half) - Middle) | Up) >= 0) || (Along + Half > 0 && ((Way * (Along + Half) - Middle) | Up) >= 0);
}

FVector AKraterLid::GetHeadWay(const UKraterTuning& Tuning)
{
	return (GetGiantWay(Tuning) * Tuning.GiantFar + FVector(0, 0, Tuning.GiantTall - GiantDown)).GetSafeNormal();
}

AKraterLid::AKraterLid()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Ball(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Look(TEXT("/Game/Krater/Effects/M_SkyVault.M_SkyVault"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Skin(TEXT("/Game/Krater/Effects/M_SkyGiant.M_SkyGiant"));
	GiantBase = Skin.Object;
	Dome = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Dome"));
	Dome->SetupAttachment(RootComponent);
	Dome->SetStaticMesh(Ball.Object);
	Dome->SetMaterial(0, Look.Object);
	Dome->SetRelativeScale3D(FVector(DomeWide));
	Dome->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Dome->SetCastShadow(false);
	Dome->SetAffectDistanceFieldLighting(false);
	Dome->SetVisibleInRayTracing(false);
	Dome->SetTranslucentSortPriority(-6); // over the moon, the star and the clouds, and behind smoke and fire
	Dome->SetVisibility(false);
	Feet = CreateDefaultSubobject<USceneComponent>(TEXT("Feet"));
	Feet->SetupAttachment(RootComponent);
	Speaker = CreateDefaultSubobject<UKraterSpeaker>(TEXT("Speaker"));
	Speaker->SetupAttachment(RootComponent);
}

void AKraterLid::BeginPlay()
{
	Super::BeginPlay();
	const UKraterTuning& Tuning = *GetDefault<UKraterTuning>();
	Dome->GetMaterial(0)->EnsureIsComplete(); // or the editor would draw a grey sky, while it still readies the shaders
	GiantBase->EnsureIsComplete();
	DomePaint = Dome->CreateDynamicMaterialInstance(0);
	DomePaint->SetScalarParameterValue(TEXT("Far"), FarBright);
	DomePaint->SetVectorParameterValue(TEXT("Hinge"), FLinearColor(GetHinge(Tuning)));
	const FVector Way = GetGiantWay(Tuning);
	Feet->SetRelativeLocationAndRotation((Way * Tuning.GiantFar - FVector(0, 0, GiantDown)) * 100, FRotator(0, Way.Rotation().Yaw + TurnsAside, 0)); // it looks away from us
	Feet->SetRelativeScale3D(FVector(Tuning.GiantTall / RobotTall));
}

void AKraterLid::PaintGiant()
{
	TArray<USceneComponent*> Parts;
	Giant->GetChildrenComponents(true, Parts);
	Parts.Add(Giant);
	for (USceneComponent* Part : Parts)
	{
		UMeshComponent* Mesh = Cast<UMeshComponent>(Part);
		if (!Mesh)
		{
			continue;
		}
		Mesh->SetCastShadow(false);
		Mesh->SetAffectDistanceFieldLighting(false);
		Mesh->SetVisibleInRayTracing(false);
		for (int32 N = 0; N < Mesh->GetNumMaterials(); N++)
		{
			const UMaterialInterface* Own = Mesh->GetMaterial(N);
			if (!Own || IsTranslucentBlendMode(*Own)) // the flames of the jets stay what they are: it does not fly
			{
				continue;
			}
			UMaterialInstanceDynamic* New = UMaterialInstanceDynamic::Create(GiantBase, this);
			const FString Name = Own->GetName(), Folder = FPackageName::GetLongPackagePath(Own->GetPackage()->GetName()), Sheet = TEXT("T_") + Name.RightChop(2) + TEXT("_Color"); // M_X is painted with T_X_Color
			if (UTexture* Skin = LoadObject<UTexture>(nullptr, *FString::Printf(TEXT("%s/%s.%s"), *Folder, *Sheet, *Sheet), nullptr, LOAD_Quiet | LOAD_NoWarn))
			{
				New->SetTextureParameterValue(TEXT("Skin"), Skin);
			}
			else // what shines has no picture
			{
				New->SetScalarParameterValue(TEXT("Bare"), 1);
				const bool bLamp = Name.EndsWith(TEXT("Lamp")), bShines = bLamp || Name.EndsWith(TEXT("Light")) || Name.EndsWith(TEXT("Ore"));
				New->SetVectorParameterValue(TEXT("Tint"), bShines ? FLinearColor::Black : SoilColour); // the rest is the clod on the shovel
				New->SetVectorParameterValue(TEXT("Shine"), bLamp ? FLinearColor(3, 2.4f, 1.5f) : bShines ? FLinearColor(0.1f, 1.1f, 1) : FLinearColor::Black);
			}
			New->SetScalarParameterValue(TEXT("Far"), FarBright);
			New->SetScalarParameterValue(TEXT("Haze"), FarHaze);
			New->SetVectorParameterValue(TEXT("Hinge"), FLinearColor(GetHinge(*GetDefault<UKraterTuning>())));
			Mesh->SetMaterial(N, New);
			GiantPaints.Add(New);
		}
	}
}

bool AKraterLid::IsGiantSeen() const
{
	return Giant && Giant->IsVisible();
}

void AKraterLid::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const UKraterTuning& Tuning = *GetDefault<UKraterTuning>();
	const double Now = Crew.GetServerWorldTimeSeconds(), Opens = Crew.Seal.GetOpening(Now, Tuning), Angle = GetAngle(Opens, Tuning);
	const float Rise = Crew.Seal.GetRise(Now, Tuning);
	const APlayerCameraManager* Eyes = UGameplayStatics::GetPlayerCameraManager(this, 0);
	const bool bSeen = Rise > 0 && !(Eyes && (FKraterMazeShape::Holds(Eyes->GetCameraLocation()) || FKraterMoonPlace::Holds(Eyes->GetCameraLocation()))); // the star labyrinth and the moon have a sky of their own
	Dome->SetVisibility(bSeen);
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	AKraterDigger* Own = Player ? Cast<AKraterDigger>(Player->GetPawn()) : nullptr;
	if (WasOpen < 0 && Opens >= 0 && Opens < 2) // not when it was long ago, as in a save
	{
		Speaker->Play(EKraterSound::LidOpen);
		if (Own)
		{
			Own->Say(TEXT("Gök açılıyor!"), false, 6);
			Own->Jolt(1.5f);
		}
	}
	WasOpen = Opens;
	UntilShake -= DeltaSeconds;
	if (Own && bSeen && Opens > 1 && Opens < Tuning.SkyOpens && UntilShake <= 0) // the ground trembles for as long as it moves
	{
		UntilShake = 0.45f;
		Own->Jolt(0.35f);
	}
	const bool bGiant = bSeen && Opens > 0;
	if (bGiant && !Giant)
	{
		Giant = NewObject<UKraterRobot>(this);
		Giant->SetupAttachment(Feet);
		Giant->bInside = true;
		Giant->Motion.bHolds = true;
		Giant->Lamp = -1;
		Giant->Height = [](const FVector&) { return 0.0; };
		Giant->RegisterComponent();
		Giant->Wear(0);
		Shovel = NewObject<UKraterTool>(this);
		Shovel->SetupAttachment(Giant->Holder);
		Shovel->RegisterComponent();
		Shovel->Hold(1, true);
		PaintGiant();
		Giant->SetComponentTickEnabled(false); // it is moved from here, slower than the world
	}
	if (Giant && Giant->IsVisible() != bGiant)
	{
		Giant->SetVisibility(bGiant, true);
	}
	if (!bSeen)
	{
		return;
	}
	const FKraterDay Day = Crew.GetDay();
	const float Turn = FMath::DegreesToRadians(Angle);
	DomePaint->SetScalarParameterValue(TEXT("Rise"), Rise);
	DomePaint->SetScalarParameterValue(TEXT("Angle"), Turn);
	DomePaint->SetScalarParameterValue(TEXT("Day"), Day.Light);
	DomePaint->SetScalarParameterValue(TEXT("Glow"), FMath::Lerp(1.f, 0.35f, FMath::SmoothStep(0.f, 1.f, float(Opens / Tuning.SkyOpens))));
	DomePaint->SetVectorParameterValue(TEXT("Sun"), FLinearColor(-FRotator(-Day.Height, Day.Heading, 0).Vector()));
	if (!bGiant)
	{
		return;
	}
	for (UMaterialInstanceDynamic* Paint : GiantPaints)
	{
		Paint->SetScalarParameterValue(TEXT("Angle"), Turn);
		Paint->SetScalarParameterValue(TEXT("Day"), Day.Light);
	}
	const double Digs = Now / BiteLasts;
	const int32 Nth = FMath::FloorToInt32(Digs);
	if (Bites != INDEX_NONE && Nth != Bites && Opens > Tuning.SkyOpens)
	{
		Speaker->Play(EKraterSound::GiantDig, 0.7f);
		if (Own && Own->GetDepth() < 80)
		{
			Own->Jolt(0.12f);
		}
	}
	Bites = Nth;
	Giant->Motion.Pitch = LooksDown;
	Giant->TickComponent(DeltaSeconds * GiantSlow, LEVELTICK_All, nullptr);
	Shovel->Work({ float(Digs - Nth), true, true, false, 0, FVector::ZeroVector, SoilColour }, DeltaSeconds * GiantSlow);
	for (int32 Hand = 0; Hand < 2; Hand++)
	{
		Giant->Handles[Hand] = Shovel->GetHandle(Hand);
	}
}
