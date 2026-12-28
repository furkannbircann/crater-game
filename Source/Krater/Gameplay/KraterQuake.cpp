#include "KraterQuake.h"
#include "KraterDigger.h"
#include "KraterDust.h"
#include "KraterGameState.h"
#include "KraterGround.h"
#include "KraterMoonGround.h"
#include "KraterMoonPlace.h"
#include "KraterShapes.h"
#include "KraterSpeaker.h"
#include "KraterTuning.h"
#include "Components/DecalComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr int32 MostRocks = 340, CrackCount = 14, JetCount = 7;
	/** Seconds until a crack has gone dark, and a light is out. */
	constexpr float CrackLasts = 14, JetLasts = 2.6f;
}

AKraterQuake::AKraterQuake()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Stone(TEXT("/Game/Krater/Machines/SM_MoonBoulder.SM_MoonBoulder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Grit(TEXT("/Game/Krater/Effects/M_Grit.M_Grit"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Crack(TEXT("/Game/Krater/Effects/M_MoonCrack.M_MoonCrack"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Pillar(TEXT("/Game/Krater/Effects/M_SkyLight.M_SkyLight"));
	CrackBase = Crack.Object;
	const auto Bare = [this](UStaticMeshComponent* Part, UStaticMesh* Model, UMaterialInterface* Paint)
	{
		Part->SetupAttachment(RootComponent);
		Part->SetStaticMesh(Model);
		Part->SetMaterial(0, Paint);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetReceivesDecals(false);
		Part->SetVisibility(false);
	};
	Stones = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Stones"));
	Stones->SetNumCustomDataFloats(3);
	Bare(Stones, Stone.Object, Grit.Object);
	Stones->SetAffectDynamicIndirectLighting(false); // Lumen would photograph each of them anew in every frame, which took three times as long as all the rest
	Stones->SetAffectDistanceFieldLighting(false);
	Stones->SetVisibleInRayTracing(false);
	for (int32 N = 0; N < CrackCount; N++)
	{
		UDecalComponent* One = CreateDefaultSubobject<UDecalComponent>(FName(TEXT("Crack"), N + 1));
		One->SetupAttachment(RootComponent);
		One->SetVisibility(false);
		Cracks.Add(One);
	}
	for (int32 N = 0; N < JetCount; N++)
	{
		UStaticMeshComponent* One = CreateDefaultSubobject<UStaticMeshComponent>(FName(TEXT("Jet"), N + 1));
		Bare(One, UKraterShapes::GetForm(FKraterShape::Cylinder), Pillar.Object);
		One->SetCastShadow(false);
		Jets.Add(One);
	}
	Dust = CreateDefaultSubobject<UKraterDust>(TEXT("Dust"));
	Dust->SetupAttachment(RootComponent);
	Speaker = CreateDefaultSubobject<UKraterSpeaker>(TEXT("Speaker")); // the whole moon makes the sound, so it is in the player's ears
	Speaker->SetupAttachment(RootComponent);
}

void AKraterQuake::BeginPlay()
{
	Super::BeginPlay();
	Half = Stones->GetStaticMesh()->GetBounds().BoxExtent.GetMax();
	for (UDecalComponent* One : Cracks)
	{
		CrackPaints.Add(UMaterialInstanceDynamic::Create(CrackBase, this));
		CrackPaints.Last()->SetScalarParameterValue(TEXT("Seed"), 3.7f * CrackPaints.Num());
		One->SetDecalMaterial(CrackPaints.Last());
	}
	for (UStaticMeshComponent* One : Jets)
	{
		JetPaints.Add(One->CreateDynamicMaterialInstance(0));
		JetPaints.Last()->SetScalarParameterValue(TEXT("Dim"), 0);
		JetPaints.Last()->SetScalarParameterValue(TEXT("Flow"), 4);
	}
	CrackAges.Init(CrackLasts, CrackCount);
	JetAges.Init(JetLasts, JetCount);
}

FVector AKraterQuake::FindGround(const AKraterMoonGround& Moon, const FVector& From, float Near, float Far) const
{
	const FVector Up = FKraterMoonPlace::Up(From), Side = (FMath::VRand() ^ Up).GetSafeNormal(UE_SMALL_NUMBER, Up ^ FVector(0.6, 0.8, 0));
	const FVector Way = FKraterMoonPlace::Up(From + Side * FMath::FRandRange(Near, Far));
	return FKraterMoonPlace::GetMiddle() + Way * Moon.GetHeight(FKraterMoonPlace::GetMiddle() + Way * (FKraterMoonPlace::Radius + 1) * 100) * 100;
}

void AKraterQuake::Tear(const AKraterMoonGround& Moon, const FVector& Place, float Size)
{
	const FVector Up = FKraterMoonPlace::Up(Place);
	const TArray<FKraterMoonBand>& Bands = GetWorld()->GetGameStateChecked<AKraterGameState>()->Ring.Bands;
	const int32 Layer = Bands.IsEmpty() || FMath::FRand() < 0.35f ? Moon.GetField().LayerAt((Place - Up * 20 - FKraterMoonPlace::GetMiddle()) / 100) : Bands[FMath::RandHelper(Bands.Num())].Layer; // some come out of the depth, so that all of the moon's colours fly
	const FLinearColor Colour = AKraterGround::GetPaint(Layer);
	if (Rocks.Num() < MostRocks)
	{
		const float Fast = FMath::FRandRange(260.f, 620.f) / FMath::Sqrt(FMath::Max(Size, 12.f) / 25);
		Rocks.Add({ Place - Up * Size * 0.6, Up * Fast + FMath::VRand() * Fast * 0.45f, Up, FMath::VRand(), FMath::FRandRange(0.05f, 0.4f), Size, 0, FMath::FRandRange(6.f, 10.f), Colour });
	}
	Dust->Spray.Burst(Place, Up, Colour, FMath::Clamp(Size / 55, 0.2f, 1.6f), -Up * 220);
}

void AKraterQuake::Open(const FVector& Place, bool bLight)
{
	const FVector Up = FKraterMoonPlace::Up(Place);
	UDecalComponent& Crack = *Cracks[NextCrack];
	const double Wide = FMath::FRandRange(180.f, 420.f);
	Crack.SetWorldLocationAndRotation(Place, (-Up).Rotation());
	Crack.DecalSize = FVector(130, Wide, Wide);
	Crack.MarkRenderStateDirty();
	CrackAges[NextCrack] = 0;
	NextCrack = (NextCrack + 1) % CrackCount;
	if (bLight)
	{
		const double Tall = FMath::FRandRange(9.f, 20.f), Thick = FMath::FRandRange(0.35f, 0.9f);
		Jets[NextJet]->SetWorldTransform(FTransform(FQuat::FindBetweenNormals(FVector::UpVector, Up), Place + Up * Tall * 50, FVector(Thick, Thick, Tall)));
		JetAges[NextJet] = 0;
		NextJet = (NextJet + 1) % JetCount;
	}
}

void AKraterQuake::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const AKraterGameState* Crew = GetWorld()->GetGameState<AKraterGameState>();
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	AKraterDigger* Own = Player ? Cast<AKraterDigger>(Player->GetPawn()) : nullptr;
	const AKraterMoonGround* Moon = Crew && Own && Own->IsOnMoon() ? AKraterMoonGround::Of(*this) : nullptr;
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const double Now = Crew ? Crew->GetServerWorldTimeSeconds() : 0;
	const float Quake = Moon && Moon->GetField().IsMade() ? Crew->Star.GetStrength(Now, Tune) : 0;
	if (Quake <= 0)
	{
		Rocks.Reset();
		LastShock = -1;
	}
	else
	{
		const FVector Eye = Own->GetActorLocation();
		int32 Nth = 0;
		const float Shock = Crew->Star.GetShock(Now, Tune, Nth);
		const float Swells = FMath::Square(FMath::Sin(Now * 1.3)) * FMath::Square(FMath::Sin(Now * 0.47)); // it comes and goes between the shocks, or one would get used to it
		Own->Jolt(FMath::Max(Quake * (0.65f + 0.4f * Swells), Shock * (1.0f + 0.7f * Quake)));
		if (Nth != LastShock)
		{
			LastShock = Nth;
			Speaker->Play(EKraterSound::StoneFall, 0.7f + 0.6f * Quake, 0.55f);
			for (int32 N = FMath::RoundToInt32(8 + 14 * Quake); N > 0; N--) // to all sides, and as far as the horizon
			{
				const FVector Place = FindGround(*Moon, Eye, 450, 2400);
				Tear(*Moon, Place, FMath::Lerp(25.f, 130.f, FMath::Square(FMath::FRand())));
				if (N % 3 == 0)
				{
					Open(Place, true);
				}
			}
			for (int32 N = 0; N < 3; N++) // round the player's feet, where they are seen
			{
				Open(FindGround(*Moon, Eye, 200, 800), false);
			}
		}
		for (RockTime += DeltaSeconds * (8 + 22 * Quake); RockTime > 0; RockTime -= 1)
		{
			Tear(*Moon, FindGround(*Moon, Eye, 250, 1800), FMath::FRandRange(6.f, 26.f));
		}
		for (DustTime += DeltaSeconds * (4 + 10 * Quake); DustTime > 0; DustTime -= 1)
		{
			const FVector Place = FindGround(*Moon, Eye, 250, 1300);
			Dust->Spray.Burst(Place, FKraterMoonPlace::Up(Place), AKraterGround::GetPaint(EKraterLayer::Dust), 0.3f + 0.9f * Quake * FMath::FRand(), -FKraterMoonPlace::Up(Place) * 260);
		}
	}
	MoveRocks(DeltaSeconds);
	ShowCracks(Quake > 0 ? DeltaSeconds : CrackLasts);
}

void AKraterQuake::MoveRocks(float DeltaSeconds)
{
	for (FRock& Rock : Rocks)
	{
		Rock.Age += DeltaSeconds;
		Rock.Speed += Rock.Up * 45 * DeltaSeconds; // the moon holds it no more
		Rock.Place += Rock.Speed * DeltaSeconds;
	}
	Rocks.RemoveAll([](const FRock& Rock) { return Rock.Age > Rock.Life; });
	Stones->SetVisibility(Rocks.Num() > 0);
	if (Rocks.IsEmpty())
	{
		return;
	}
	if (Stones->GetInstanceCount() == 0)
	{
		TArray<FTransform> None;
		None.Init(FTransform(FQuat::Identity, FKraterMoonPlace::GetMiddle(), FVector::ZeroVector), MostRocks);
		Stones->AddInstances(None, false, true);
	}
	TArray<FTransform> Places;
	Places.Init(FTransform(FQuat::Identity, FKraterMoonPlace::GetMiddle(), FVector::ZeroVector), MostRocks);
	for (int32 N = 0; N < Rocks.Num(); N++)
	{
		const FRock& Rock = Rocks[N];
		const float Seen = FMath::Min(1.f, (Rock.Life - Rock.Age) / 1.5f);
		Places[N] = FTransform(FQuat(Rock.Axis, UE_TWO_PI * Rock.Spin * Rock.Age), Rock.Place, FVector(Rock.Size * Seen / Half));
		Stones->SetCustomData(N, { Rock.Colour.R, Rock.Colour.G, Rock.Colour.B });
	}
	Stones->BatchUpdateInstancesTransforms(0, Places, true, true, true);
}

void AKraterQuake::ShowCracks(float DeltaSeconds)
{
	for (int32 N = 0; N < CrackCount; N++)
	{
		CrackAges[N] = FMath::Min(CrackLasts, CrackAges[N] + DeltaSeconds);
		const float Left = 1 - CrackAges[N] / CrackLasts;
		Cracks[N]->SetVisibility(Left > 0);
		CrackPaints[N]->SetScalarParameterValue(TEXT("Glow"), 7 * Left * FMath::Min(1.f, CrackAges[N] / 0.15f));
	}
	for (int32 N = 0; N < JetCount; N++)
	{
		JetAges[N] = FMath::Min(JetLasts, JetAges[N] + DeltaSeconds);
		const float Share = JetAges[N] / JetLasts;
		Jets[N]->SetVisibility(Share < 1);
		JetPaints[N]->SetVectorParameterValue(TEXT("Colour"), FLinearColor(1.f, 0.20f, 0.03f) * 2.2f * FMath::Square(1 - Share) * FMath::Min(1.f, JetAges[N] / 0.1f)); // redder than the light that shows the way home
	}
}
