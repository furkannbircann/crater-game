#include "KraterVeins.h"
#include "KraterDigger.h"
#include "KraterDust.h"
#include "KraterGameState.h"
#include "KraterMoonGround.h"
#include "KraterMoonPlace.h"
#include "KraterSpeaker.h"
#include "KraterTuning.h"
#include "Components/DecalComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const FColor VeinGold(255, 176, 74);
	/** Metres over the end of a vein that have to be free: its tip is as thick as that. */
	constexpr double TipThick = 0.42;
	/** Metres that the middle of somebody who lights the heart may be away from its shell. */
	constexpr double HeartReach = 1.7;
	/** A vein is made of some threads that wind round each other. */
	constexpr double RootWide = 1, ThroughWide = 1.5;
	constexpr int32 Threads = 4, Rounds = 72, Corners = 6;
}

static_assert(FKraterVeinWork::Count == 5); // as many as UKraterVeins::Veins

UKraterVeins::UKraterVeins()
{
	PrimaryComponentTick.bCanEverTick = true;
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Root(TEXT("/Game/Krater/Effects/M_MoonVein.M_MoonVein"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Through(TEXT("/Game/Krater/Effects/M_MoonVeinThrough.M_MoonVeinThrough"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Crack(TEXT("/Game/Krater/Effects/M_MoonCrack.M_MoonCrack"));
	RootBase = Root.Object;
	ThroughBase = Through.Object;
	CrackBase = Crack.Object;
}

AKraterGameState& UKraterVeins::Crew() const
{
	return *GetWorld()->GetGameStateChecked<AKraterGameState>();
}

void UKraterVeins::BeginPlay()
{
	Super::BeginPlay();
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const auto Add = [this]<class T>(TObjectPtr<T>& Part, const FVector& Metres)
	{
		Part = NewObject<T>(GetOwner());
		Part->SetupAttachment(this);
		Part->SetRelativeLocation(Metres * 100);
		return Part.Get();
	};
	const auto Lamp = [&Add](TObjectPtr<UPointLightComponent>& Part, const FVector& Metres, float Reach)
	{
		Add(Part, Metres);
		Part->SetIntensityUnits(ELightUnits::Candelas);
		Part->SetIntensity(0);
		Part->SetLightColor(VeinGold);
		Part->SetAttenuationRadius(Reach * 100);
		Part->SetCastShadows(false);
		Part->RegisterComponent();
	};
	for (int32 N = 0; N < FKraterVeinWork::Count; N++)
	{
		FKraterVein& Vein = Veins[N];
		Vein.Gone.Init(false, Rounds + 1);
		const FVector Way = FKraterVeinWork::GetWay(N), Tip = FKraterVeinWork::GetPlace(N, 0, Tune);
		const auto Tube = [&](TObjectPtr<UProceduralMeshComponent>& Part, TObjectPtr<UMaterialInstanceDynamic>& Paint, UMaterialInterface* Base, double Wider)
		{
			Add(Part, FVector::ZeroVector)->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Part->SetCastShadow(false);
			Part->RegisterComponent();
			Lay(*Part, N, Wider, Vein.Gone);
			Paint = UMaterialInstanceDynamic::Create(Base, this);
			Paint->SetScalarParameterValue(TEXT("Cover"), 1);
			Paint->SetScalarParameterValue(TEXT("Bright"), Wider > 1 ? 1.2f : 0.45f);
			Part->SetMaterial(0, Paint);
		};
		Tube(Vein.Root, Vein.RootPaint, RootBase, RootWide);
		Tube(Vein.Through, Vein.ThroughPaint, ThroughBase, ThroughWide);
		Vein.Through->SetVisibility(false);
		Add(Vein.Cracks, Way * FKraterField::Ball);
		Vein.Cracks->SetRelativeRotation((-Way).Rotation());
		Vein.Cracks->DecalSize = FVector(130, 260, 260);
		Vein.CrackPaint = UMaterialInstanceDynamic::Create(CrackBase, this);
		Vein.CrackPaint->SetScalarParameterValue(TEXT("Seed"), N * 3.7f);
		Vein.Cracks->SetDecalMaterial(Vein.CrackPaint);
		Vein.Cracks->RegisterComponent();
		Lamp(Vein.Lamp, Tip + Way * 0.9, 7);
		Add(Vein.Speaker, Tip)->SetReach(4, 40);
		Vein.Speaker->RegisterComponent();
	}
	Add(Heart, FVector::ZeroVector)->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")));
	Heart->SetRelativeScale3D(FVector(2 * (FKraterField::Heart + 0.08)));
	Heart->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Heart->SetCastShadow(false);
	Heart->RegisterComponent();
	HeartPaint = UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Krater/Effects/M_MoonHeartRock.M_MoonHeartRock")), this);
	Heart->SetMaterial(0, HeartPaint);
	FirePaint = UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Krater/Effects/M_MoonHeartFire.M_MoonHeartFire")), this);
	Lamp(HeartLamp, FVector::ZeroVector, 11);
	Add(HeartSpeaker, FVector::ZeroVector)->SetReach(5, 45);
	HeartSpeaker->RegisterComponent();
}

void UKraterVeins::Lay(UProceduralMeshComponent& Mesh, int32 Vein, double Wider, const TBitArray<>& Gone) const
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	TArray<FVector> Places, Normals;
	TArray<FVector2D> Sheet;
	TArray<int32> Triangles;
	FVector Side = FVector::ZeroVector;
	for (int32 At = 0; At < Threads * (Rounds + 1); At++)
	{
		const int32 Thread = At / (Rounds + 1), N = At % (Rounds + 1);
		const double Share = double(N) / Rounds;
		const FVector Here = FKraterVeinWork::GetPlace(Vein, Share, Tune);
		const FVector Along = (FKraterVeinWork::GetPlace(Vein, Share + 0.01, Tune) - FKraterVeinWork::GetPlace(Vein, Share - 0.01, Tune)).GetSafeNormal();
		if (N == 0)
		{
			FVector Other;
			Along.FindBestAxisVectors(Side, Other);
		}
		Side = FVector::VectorPlaneProject(Side, Along).GetSafeNormal(); // carried along, so that the tube does not twist
		const FVector Other = Along ^ Side;
		const double Knot = 1 - FMath::Square(FMath::Min(1.0, FMath::Abs(Share - 0.05) / 0.05)); // the thick end
		const double Winds = 1.57 * Thread + Share * 11 + 0.8 * FMath::Sin(Share * 17 + Thread * 2), Apart = (0.05 + 0.17 * Knot + 0.11 * FMath::Square(FMath::Sin(Share * 9 + Thread * 1.3 + Vein))) * FMath::Min(1.0, Share * 30);
		const FVector Mid = Here + (Side * FMath::Cos(Winds) + Other * FMath::Sin(Winds)) * Apart;
		const double Thick = Wider * (N == 0 || N == Rounds ? 0 : (Thread == 0 ? 0.055 : 0.028) * (1 + 0.45 * FMath::Sin(Share * 53 + 3 * Thread)) + 0.035 * Knot);
		for (int32 C = 0; C <= Corners; C++)
		{
			const double Turn = UE_DOUBLE_TWO_PI * C / Corners;
			const FVector Out = Side * FMath::Cos(Turn) + Other * FMath::Sin(Turn);
			Places.Add((Mid + Out * Thick) * 100);
			Normals.Add(Out);
			Sheet.Add(FVector2D(Share, double(C) / Corners));
			if (N < Rounds && C < Corners && !Gone[N] && !Gone[N + 1])
			{
				const int32 A = At * (Corners + 1) + C, B = A + Corners + 1;
				Triangles.Append({ A, B, A + 1, A + 1, B, B + 1 });
			}
		}
	}
	Mesh.CreateMeshSection(0, Places, Triangles, Normals, Sheet, {}, {}, false);
}

void UKraterVeins::Trim()
{
	const FKraterField& Field = CastChecked<AKraterMoonGround>(GetOwner())->GetField();
	if (!Field.IsMade())
	{
		return;
	}
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	for (int32 N = 0; N < FKraterVeinWork::Count; N++)
	{
		TBitArray<> Gone(false, Rounds + 1);
		for (int32 Round = 0; Round <= Rounds; Round++)
		{
			constexpr double Sticks = 0.25; // this far it still sticks out of the ground
			Gone[Round] = Field.Sample(FVector(0, 0, FKraterField::BallMiddle) + FKraterVeinWork::GetPlace(N, double(Round) / Rounds, Tune)) < -Sticks;
		}
		if (Gone != Veins[N].Gone)
		{
			Veins[N].Gone = MoveTemp(Gone);
			Lay(*Veins[N].Root, N, RootWide, Veins[N].Gone);
			Lay(*Veins[N].Through, N, ThroughWide, Veins[N].Gone);
		}
	}
}

void UKraterVeins::Watch(double Now)
{
	const AKraterMoonGround& Moon = *CastChecked<AKraterMoonGround>(GetOwner());
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FKraterVeinWork& Work = Crew().Veins;
	for (int32 N = 0; N < FKraterVeinWork::Count && Moon.GetField().IsMade(); N++)
	{
		const FVector Tip = FVector(0, 0, FKraterField::BallMiddle) + FKraterVeinWork::GetPlace(N, 0, Tune) + FKraterVeinWork::GetWay(N) * TipThick;
		if (!Work.IsAwake(N) && Moon.GetField().Sample(Tip) <= 0 && Work.Wake(N, Now))
		{
			Crew().ForceNetUpdate();
		}
	}
}

void UKraterVeins::Tell(double Now)
{
	const FKraterVeinWork& Work = Crew().Veins;
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const FKraterStarWork& Star = Crew().Star;
	const float Crack = Work.GetCrack(Now, Tune), Left = Star.GetLeft(Now, Tune);
	const bool bQuake = Star.State == FKraterStarWork::Quakes;
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	AKraterDigger* Own = Player ? Cast<AKraterDigger>(Player->GetPawn()) : nullptr;
	Own = Own && Own->IsOnMoon() ? Own : nullptr;
	if (LastCrack >= 0) // or it happened before this game was there
	{
		for (int32 N = 0; N < FKraterVeinWork::Count; N++)
		{
			if (Work.IsAwake(N) && (LastAwake >> N & 1) == 0)
			{
				Veins[N].Speaker->Play(EKraterSound::VeinLight);
				if (Own)
				{
					Own->Say(FString::Printf(TEXT("Işık damarı uyandı: %d/%d"), Work.GetAwake(), FKraterVeinWork::Count), false, 4);
				}
			}
		}
		if (Crack > 0 && LastCrack == 0)
		{
			HeartSpeaker->Play(EKraterSound::HeartCrack);
			if (Own)
			{
				Own->Say(TEXT("Ayın kalbi çatladı"), false, 4);
			}
		}
		if (Work.bHeart && !bLastHeart)
		{
			HeartSpeaker->Play(EKraterSound::HeartLight);
		}
		if (Own && bQuake && !bLastQuake)
		{
			Own->Say(TEXT("Ay dağılıyor! Hemen kampa dön!"), true, 8);
		}
		for (const int32 Seconds : { 30, 10 })
		{
			if (Own && bQuake && LastLeft > Seconds && Left <= Seconds)
			{
				Own->Say(FString::Printf(TEXT("Son %d saniye: halkaya koş!"), Seconds), true, 4);
			}
		}
	}
	if (Own && bQuake)
	{
		const float Time = GetWorld()->GetTimeSeconds(), Wave = FMath::Square(FMath::Sin(Time * 1.3f)) * FMath::Square(FMath::Sin(Time * 0.47f)); // it comes and goes, or one would get used to it
		Own->Jolt(Star.GetStrength(Now, Tune) * (0.4f + 0.45f * Wave));
	}
	bLastQuake = bQuake;
	LastLeft = Left;
	if (Own && Crack > 0 && Crack < 1)
	{
		Own->Jolt(0.4f * (1 - Crack));
	}
	LastAwake = Work.Awake;
	LastCrack = Crack;
	bLastHeart = Work.bHeart;
}

void UKraterVeins::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!GetWorld()->GetGameState<AKraterGameState>()) // a friend's game gets it a little later
	{
		return;
	}
	const double Now = Crew().GetServerWorldTimeSeconds();
	if (GetOwner()->GetNetMode() != NM_Client)
	{
		Watch(Now);
	}
	Tell(Now);
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const FKraterVeinWork& Work = Crew().Veins;
	const float Crack = Work.GetCrack(Now, Tune), Glow = Work.GetGlow(Now, Tune), Quake = Crew().Star.GetStrength(Now, Tune), Time = GetWorld()->GetTimeSeconds();
	const bool bHere = !GetOwner()->IsHidden();
	TrimTime -= DeltaTime;
	if (bHere && TrimTime <= 0)
	{
		TrimTime = 0.15f;
		Trim();
	}
	if (bHere)
	{
		const auto Spare = [](UPrimitiveComponent* Part) // the cracks are only laid onto the ground, not onto who stands there or what flies about
		{
			if (Part->bReceivesDecals)
			{
				Part->SetReceivesDecals(false);
			}
		};
		GetOwner()->ForEachComponent<UInstancedStaticMeshComponent>(false, Spare);
		for (TActorIterator<AKraterDigger> It(GetWorld()); It; ++It)
		{
			It->ForEachComponent<UPrimitiveComponent>(false, Spare);
		}
	}
	for (int32 N = 0; N < FKraterVeinWork::Count; N++)
	{
		FKraterVein& Vein = Veins[N];
		const float Flow = Work.GetFlow(N, Now, Tune), Beat = 0.75f + 0.25f * FMath::Sin(Time * 1.6f + N * 2);
		Vein.Shown = FMath::Max(0.f, Vein.Shown - DeltaTime);
		const float After = Work.IsAwake(N) ? 1 - FMath::SmoothStep(1.f, 1.6f, float((Now - Work.Since[N]) / Tune.VeinFlows)) : 0; // its light is seen through the ground on its way down
		const float Shine = FMath::Max(After, FMath::Min(1.f, FMath::Min(Vein.Shown, Tune.ScanShow - Vein.Shown) / Tune.ScanFade));
		Vein.Through->SetVisibility(Shine > 0.01f);
		Vein.ThroughPaint->SetScalarParameterValue(TEXT("Show"), Shine);
		Vein.ThroughPaint->SetScalarParameterValue(TEXT("Flow"), Flow);
		Vein.ThroughPaint->SetVectorParameterValue(TEXT("Colour"), Flow > 0 ? FLinearColor(1, 0.30f, 0.035f) : FLinearColor(1.1f, 2.4f, 2.8f)); // the scanner's look is cold, so that it is seen on any ground
		Vein.RootPaint->SetScalarParameterValue(TEXT("Flow"), Flow);
		Vein.CrackPaint->SetScalarParameterValue(TEXT("Glow"), Flow > 0 ? 2.2f + 5 * Quake * Beat : 0.8f * Beat);
		Vein.ThroughPaint->SetScalarParameterValue(TEXT("Bright"), Flow > 0 ? 3 : 1.2f); // it has to outshine the ground that its lamp lights
		Vein.Lamp->SetIntensity(Flow > 0 ? 4 * FMath::Min(1.f, Flow * 8) + 40 * Flow * FMath::Exp(-Flow * 9) : 0); // a flash first
		Vein.Speaker->Run(EKraterSound::GateHum, bHere ? Flow > 0 ? 0.30f : 0.16f * Beat : 0, Flow > 0 ? 0.8f : 0.55f, Flow > 0 ? 0 : 900);
	}
	const float Beat = FMath::Pow(0.5f + 0.5f * FMath::Sin(Time * 2.6f), 3.f);
	HeartPaint->SetScalarParameterValue(TEXT("Crack"), Crack);
	HeartPaint->SetScalarParameterValue(TEXT("Beat"), Beat);
	HeartPaint->SetScalarParameterValue(TEXT("Bright"), FMath::Lerp(1.f, 0.45f, Glow));
	FirePaint->SetScalarParameterValue(TEXT("Glow"), Glow);
	FirePaint->SetScalarParameterValue(TEXT("Bright"), 3);
	Heart->SetOverlayMaterial(Glow > 0 ? FirePaint : nullptr);
	if (const APlayerCameraManager* Eyes = bHere ? UGameplayStatics::GetPlayerCameraManager(this, 0) : nullptr)
	{
		HeartLamp->SetRelativeLocation(FKraterMoonPlace::Up(Eyes->GetCameraLocation()) * (FKraterField::Heart + 0.9) * 100); // before it on the player's side: out of its middle it would not reach the ground that lies on it
	}
	HeartLamp->SetIntensity(1.2f * Crack * (0.6f + 0.4f * Beat) + 7 * Glow * (0.9f + 0.1f * Beat));
	HeartSpeaker->Run(EKraterSound::Quake, bHere ? 0.35f * (Quake > 0) + 0.65f * Quake : 0);
	HeartSpeaker->Run(EKraterSound::MazeHeart, bHere ? 0.25f + 0.4f * Crack + 0.35f * Glow : 0, 0.7f);
}

FString UKraterVeins::Show(const FVector& World)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const FVector Place = (World - FKraterMoonPlace::GetMiddle()) / 100;
	const int32 Nearest = Crew().Veins.FindAsleep(Place, Tune);
	for (int32 N = 0; N < FKraterVeinWork::Count; N++)
	{
		if (Nearest == INDEX_NONE || N == Nearest)
		{
			Veins[N].Shown = Tune.ScanShow;
		}
	}
	return Nearest == INDEX_NONE ? FString::Printf(TEXT("Tarayıcı: ayın kalbi %.0f m derinde"), FMath::Max(0.0, Place.Size() - FKraterField::Heart))
		: FString::Printf(TEXT("Tarayıcı: en yakın uyuyan damar %.0f m uzakta"), FVector::Dist(Place, FKraterVeinWork::GetPlace(Nearest, 0, Tune)));
}

bool UKraterVeins::IsHeartInReach(const FVector& World) const
{
	const FKraterVeinWork& Work = Crew().Veins;
	return !Work.bHeart && Work.GetCrack(Crew().GetServerWorldTimeSeconds(), *GetDefault<UKraterTuning>()) == 1
		&& FVector::Dist(World, FKraterMoonPlace::GetMiddle()) < (FKraterField::Heart + HeartReach) * 100;
}
