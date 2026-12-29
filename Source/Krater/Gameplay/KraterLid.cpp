#include "KraterLid.h"
#include "KraterDigger.h"
#include "KraterGameState.h"
#include "KraterGiantHand.h"
#include "KraterMazeShape.h"
#include "KraterMirrors.h"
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
	/** How tall a robot is, in metres. */
	constexpr double RobotTall = 1.8;
	/** How much slower than a player it moves: something so big would look like a toy otherwise. */
	constexpr float GiantSlow = 0.22f;
	/** Seconds from one bite of its shovel to the next, and degrees that it looks down at its work. */
	constexpr double BiteLasts = 5.5;
	constexpr double LooksDown = -24;
	/** Degrees that it looks down at the crater when it has turned round, and how slowly it moves then. */
	constexpr double LooksAtUs = -50, LooksWhenNear = -20;
	/** And at its shovel when it sticks that in the ground, or takes hold of it. */
	constexpr double LooksAtShovel = -44;
	constexpr float GiantTurnsSlow = 0.4f;
	/** Degrees that its head goes up to a sky of its own. */
	constexpr double LooksUpAt = 50;
	/** Its shovel in the ground before it, from where it stands and looks as it digs: the blade down. It comes there from so far over it. In a robot's centimetres. */
	const FTransform ShovelStuck(FRotationMatrix::MakeFromXY(FVector(0.10, 0.03, -1), FVector::RightVector).ToQuat(), FVector(34, 12, 50));
	constexpr double StuckFrom = 34;
	/** How slowly its hands go to it and back, for the gait. */
	constexpr double GiantGrabs = 1.5;
	/** The way out of its right palm then, from where it stands as it digs: over the bar at the end of the shaft, and not round it from ahead. */
	const FVector PalmOnBar(0.6, 0, -0.8);
	/** So far up the shaft the left hand goes for that, or it would not reach. */
	constexpr double SlidesUp = 38;
	/** How its left hand is held up beside its face: degrees down, and turned in to us. */
	constexpr double HandDown = 20, HandIn = 35;
	/** The glass of its lamp, and its eyes. */
	const FLinearColor LampShines(3, 2.4f, 1.5f), EyesShine(0.1f, 1.1f, 1);
	/** What it digs. */
	const FLinearColor SoilColour(0.55f, 0.22f, 0.09f);
	/** How bright that world is beside ours, and how much of the giant's feet is lost in its haze. */
	constexpr float FarBright = 0.24f, FarHaze = 0.16f;
	/** The first crack in degrees, how fast it comes, and how long the lid waits after it. */
	constexpr double Crack = 3.5, CrackLasts = 0.7, CrackWaits = 2.6;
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
	return FKraterGiantWork().GetPose(0, Tuning).Head.GetSafeNormal();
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
				if (bShines)
				{
					GiantLights.Add(New);
				}
				New->SetVectorParameterValue(TEXT("Shine"), bLamp ? LampShines : bShines ? EyesShine : FLinearColor::Black);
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
		Giant->Motion.Grabs = GiantGrabs;
		Giant->Lamp = -1;
		Giant->Height = [](const FVector&) { return 0.0; };
		Giant->RegisterComponent();
		Giant->Wear(0);
		Shovel = NewObject<UKraterTool>(this);
		Shovel->SetupAttachment(Giant->Holder);
		Shovel->RegisterComponent();
		Shovel->Hold(1, true);
		Hand = NewObject<UKraterGiantHand>(this);
		Hand->SetupAttachment(Giant);
		Hand->RegisterComponent();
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
	MoveGiant(DeltaSeconds, Own);
}

FVector AKraterLid::GetHand() const
{
	return Hand->GetComponentTransform().TransformPosition(UKraterGiantHand::Pinch);
}

void AKraterLid::MoveGiant(float DeltaSeconds, AKraterDigger* Own)
{
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const UKraterTuning& Tuning = *GetDefault<UKraterTuning>();
	const double Now = Crew.GetServerWorldTimeSeconds(), Opens = Crew.Seal.GetOpening(Now, Tuning);
	const AKraterMirrors* Mirrors = AKraterMirrors::Of(*this);
	if (HasAuthority() && Mirrors && Opens > Tuning.SkyOpens && Crew.Giant.Step(Mirrors->GetLight(), Now, DeltaSeconds, Tuning))
	{
		if (Crew.Giant.State == FKraterGiantWork::Comes)
		{
			Crew.Giant.FindLanding(Crew.GetFloorFeet(), Tuning);
		}
		Crew.ForceNetUpdate();
	}
	if (HasAuthority() && Crew.Giant.GetOver(Now, Tuning) >= 0)
	{
		bool bAll = true;
		for (FConstPlayerControllerIterator Each = GetWorld()->GetPlayerControllerIterator(); Each; ++Each)
		{
			const AKraterDigger* One = Cast<AKraterDigger>(Each->Get()->GetPawn());
			bAll &= !One || One->HasReadTheEnd();
		}
		if (Crew.Giant.Watch(bAll, Now, Tuning))
		{
			Crew.ForceNetUpdate();
		}
	}
	const FKraterGiantWork& Work = Crew.Giant;
	const FKraterGiantPose Pose = Work.GetPose(Now, Tuning);
	const double Gone = Now - Work.Since;
	WasGone = WasState != Work.State ? -1 : WasGone;
	WasState = Work.State;
	const auto Passes = [&](double Moment) { return WasGone < Moment && Gone >= Moment && Gone < Moment + 1; }; // not when it was long ago, as in a save
	const double Moves = Work.State == FKraterGiantWork::Turns ? 0.6 : Work.State == FKraterGiantWork::Comes ? FKraterGiantWork::Starts : Work.State == FKraterGiantWork::Watches ? 1.2 : 2.4;
	if (Work.State != FKraterGiantWork::Digs && Passes(Moves))
	{
		Speaker->Play(EKraterSound::GiantTurn, 1, Work.State == FKraterGiantWork::Comes ? 0.9f : 1);
	}
	if (Work.State == FKraterGiantWork::Comes && Passes(0.25))
	{
		Speaker->Play(EKraterSound::GiantVoice);
	}
	WasGone = Gone;
	if (Own && UntilShake <= 0 && Pose.Near > 0.02 && Pose.Near < 0.98 && Own->GetDepth() < 80) // the ground feels what comes
	{
		UntilShake = 0.6f;
		Own->Jolt(0.3f);
	}
	const double Digs = Now / BiteLasts;
	const int32 Nth = FMath::FloorToInt32(Digs);
	if (Pose.bDigs && Bites != INDEX_NONE && Nth != Bites && Opens > Tuning.SkyOpens)
	{
		Speaker->Play(EKraterSound::GiantDig, 0.7f);
		if (Own && Own->GetDepth() < 80)
		{
			Own->Jolt(0.12f);
		}
	}
	Bites = Nth;

	Feet->SetRelativeLocationAndRotation(Pose.Feet.GetLocation() * 100, Pose.Feet.GetRotation());
	Giant->SetRelativeRotation(FRotator(0, Pose.Yaw, 0));
	const double Nods = Work.State == FKraterGiantWork::Given && Gone < 2.2 ? -9 * FMath::Square(FMath::Sin(Gone * UE_DOUBLE_PI / 1.1)) : 0;
	const bool bLooks = Work.State != FKraterGiantWork::Digs && !Pose.bDigs && !Pose.bRests;
	const FTransform Holder = Giant->Holder->GetRelativeTransform();
	const auto Grip = [&](int32 Side) { return Giant->GetShape().Bone[EKraterBone::Grip + Side]; };
	Stoops = FMath::FInterpConstantTo(Stoops, Pose.bGrips ? FMath::SmoothStep(0.0, 0.3, Pose.Stuck) : 0.0, double(DeltaSeconds), 1.2);
	Giant->Motion.bHolds = Pose.bDigs || Pose.bGrips || Pose.Gives > 0;
	Giant->Motion.Pitch = FMath::Lerp(bLooks ? FMath::Lerp(LooksAtUs, LooksWhenNear, Pose.Near) : Pose.bRests && !Pose.bGrips ? 0 : LooksDown, LooksAtShovel, Stoops) + Nods;
	Giant->Motion.Pitch *= 1 - Pose.Wonders; // the body stays upright, and only the head goes up
	Giant->Motion.Raise = LooksUpAt * Pose.Wonders;
	if (WasWonder == 0 && Pose.Wonders > 0 && Work.GetOver(Now, Tuning) < 0) // not in a save
	{
		Speaker->Play(EKraterSound::GiantVoice, 1.2f, 0.9f); // whoever gave the crystal stands with their back to it
	}
	WasWonder = Pose.Wonders;
	Giant->TickComponent(DeltaSeconds * (bLooks || Pose.bRests ? GiantTurnsSlow : GiantSlow), LEVELTICK_All, nullptr);

	// The shovel: as it digs, or on its way over its place and then down into the ground. It stays there when the giant turns away
	const double Size = Tuning.GiantTall / RobotTall;
	Shovel->Work({ float(Digs - Nth), Pose.bDigs, Pose.bDigs, false, 0, FVector::ZeroVector, SoilColour }, DeltaSeconds * GiantSlow);
	if (Pose.Stuck > 0)
	{
		FTransform Digging = FKraterGiantWork::GetDigging(Tuning);
		Digging.ScaleTranslation(100);
		Digging.SetScale3D(FVector(Size));
		FTransform Stands = ShovelStuck, Between;
		Stands.AddToTranslation(FVector(0, 0, StuckFrom * (1 - FMath::SmoothStep(0.65, 1.0, Pose.Stuck))));
		Between.Blend(Shovel->GetComponentTransform(), Stands * Digging, FMath::SmoothStep(0.0, 0.65, Pose.Stuck));
		Shovel->SetWorldTransform(Between);
	}
	if ((WasStuck < 0.95 && Pose.Stuck >= 0.95 && Pose.bGrips) || (WasStuck == 1 && Pose.Stuck < 1 && Pose.Stuck > 0.5)) // in, and out again
	{
		Speaker->Play(EKraterSound::GiantDig, 0.8f);
		if (Own && Own->GetDepth() < 80)
		{
			Own->Jolt(0.25f);
		}
	}
	WasStuck = Pose.Stuck;

	for (int32 Side = 0; Side < 2; Side++)
	{
		if (Pose.Near <= 0) // when it has let go too: the hands swing free from there, and come back there
		{
			Giant->Handles[Side] = Shovel->GetHandle(Side);
			Giant->Handles[Side].AddToTranslation(Shovel->GetRelativeRotation().RotateVector(FVector(Side ? 0 : -SlidesUp * FMath::SmoothStep(0.0, 0.6, Pose.Stuck), 0, 0)));
			if (Side && Pose.Stuck > 0)
			{
				const FQuat Over = Giant->Holder->GetComponentQuat().Inverse() * FKraterGiantWork::GetDigging(Tuning).GetRotation() * FRotationMatrix::MakeFromXY(PalmOnBar, FVector::RightVector).ToQuat();
				Giant->Handles[Side].SetRotation(FQuat::Slerp(Giant->Handles[Side].GetRotation(), Over, FMath::SmoothStep(0.0, 0.65, Pose.Stuck)));
			}
			continue;
		}
		if (Pose.Gives <= 0) // from where the free arms hang
		{
			Grips[Side] = Grip(Side).GetRelativeTransform(Holder);
		}
		Giant->Handles[Side] = Grips[Side];
	}
	if (Pose.Gives > 0) // the left one: the right arm would go across its face
	{
		const FVector Knuckles = FRotator(-HandDown, Pose.Yaw + HandIn, 0).Vector(), Across = FVector::UpVector ^ Knuckles;
		const FQuat Palm = FRotationMatrix::MakeFromXY(Knuckles, Across).ToQuat(), Turned = FRotationMatrix::MakeFromXY(Knuckles, -Across).ToQuat();
		const FVector Tips = Work.GetHand(Tuning), Wrist = (Tips + (Work.GetLanding(Tuning) - Tips).GetSafeNormal2D() * Pose.Swings) * 100 - Palm.RotateVector(UKraterGiantHand::Pinch) * Size;
		const FVector FromWrist = Grip(0).GetRotation().UnrotateVector(Grip(0).GetLocation() - Giant->GetShape().Bone[EKraterBone::Hand].GetLocation());
		const FTransform There = FTransform(Turned, Wrist + Turned.RotateVector(FromWrist) * Size).GetRelativeTransform(Giant->Holder->GetComponentTransform());
		Giant->Handles[0].Blend(Grips[0], There, Pose.Gives);
		Giant->Handles[0].SetScale3D(FVector::OneVector);
	}
	const bool bGiving = Pose.Near > 0;
	Giant->Without = bGiving ? int32(EKraterBone::Hand) : INDEX_NONE;
	if (const bool bHand = bGiving && Giant->IsVisible(); Hand->IsVisible() != bHand)
	{
		Hand->SetVisibility(bHand, true);
	}
	Hand->SetRelativeLocationAndRotation(Giant->GetShape().Bone[EKraterBone::Hand].GetLocation(), FRotationMatrix::MakeFromXY(Grip(0).GetRotation().GetAxisX(), -Grip(0).GetRotation().GetAxisY()).ToQuat());
	Hand->SetOpen(FMath::Lerp(0.5, Pose.Open, FMath::Min(1.0, Pose.Gives * 2)));
	const float Sees = Work.State == FKraterGiantWork::Comes ? FMath::Clamp(float(Gone), 0.f, 1.f) : Work.State == FKraterGiantWork::Given ? FMath::Clamp(float(3 - Gone), 0.f, 1.f) : float(Pose.Near);
	for (UMaterialInstanceDynamic* Light : GiantLights)
	{
		const bool bLamp = Light->K2_GetVectorParameterValue(TEXT("Shine")).R > Light->K2_GetVectorParameterValue(TEXT("Shine")).B;
		Light->SetVectorParameterValue(TEXT("Shine"), (bLamp ? LampShines : EyesShine) * (1 + (bLamp ? 0.6f : 2.2f) * Sees));
	}
}
