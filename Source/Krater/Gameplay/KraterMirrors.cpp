#include "KraterMirrors.h"
#include "KraterBeam.h"
#include "KraterDigger.h"
#include "KraterGameState.h"
#include "KraterGround.h"
#include "KraterSpeaker.h"
#include "KraterStar.h"
#include "KraterTuning.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** How fast the hands of a friend are seen to turn a mirror. */
	constexpr float FriendTurns = 14;
	/** From this many centimetres on a beam gets finer for the eye that comes near it, down to this share of its width. */
	constexpr double NearBeam = 250, Finest = 0.12;
	/** So far in front of a glass its light begins and ends, or the glow there would come out of the mirror's back. */
	constexpr double OffGlass = 14;

	/** The star's light. The one that comes down from the sky is finer: it is seen from everywhere. Only on the ground it ends in a wide glow, which would stand out behind a mirror. */
	FKraterBeamLook LookOf(bool bFromStar, bool bGround, bool bInAir)
	{
		return { .Colour = FColor(0xff, 0xb8, 0x3c), .Heart = FColor(0xff, 0xf8, 0xe2), .Core = bFromStar ? 2.2 : 3.2, .Halo = bFromStar ? 10.0 : 15.0, .Flare = bGround ? 2.6 : 0.7, .Near = bFromStar ? 9000.0 : 0.0, .bFades = bInAir, .Lamp = 7, .Scale = 1.6 };
	}
}

AKraterMirrors::AKraterMirrors()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Foot(TEXT("/Game/Krater/Machines/SM_MirrorFoot.SM_MirrorFoot"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Dish(TEXT("/Game/Krater/Machines/SM_MirrorDish.SM_MirrorDish"));
	FootMesh = Foot.Object;
	DishMesh = Dish.Object;
}

AKraterMirrors* AKraterMirrors::Of(const UObject& Context)
{
	for (TActorIterator<AKraterMirrors> It(Context.GetWorld()); It; ++It)
	{
		if (!It->bPreview)
		{
			return *It;
		}
	}
	return nullptr;
}

void AKraterMirrors::BeginPlay()
{
	Super::BeginPlay();
	Ground = AKraterGround::InCamp(*this);
	Lost = GetWorld()->GetGameStateChecked<AKraterGameState>()->Gear.Lost;
	if (Ground)
	{
		Ground->OnChanged.AddWeakLambda(this, [this](const FKraterChange&) { bDug = true; });
	}
}

void AKraterMirrors::Draw(int32 Number, float DeltaSeconds)
{
	if (!Models.IsValidIndex(Number))
	{
		FKraterMirrorModel& New = Models.AddDefaulted_GetRef();
		const auto Add = [this](UStaticMesh* Mesh)
		{
			UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
			Part->SetupAttachment(RootComponent);
			Part->SetStaticMesh(Mesh);
			Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Part->RegisterComponent();
			return Part;
		};
		New.Foot = Add(FootMesh);
		New.Dish = Add(DishMesh);
		New.Glass = CastChecked<UMaterialInstanceDynamic>(UKraterShapes::Paint(New.Dish, FColor::FromHex("ffe9c4"), 0, 0.06f));
		New.Glass->SetScalarParameterValue(TEXT("MetallicFactor"), 1);
		New.Dish->SetMaterial(1, New.Glass); // the second material of a model is for the game to colour
		if (!bPreview)
		{
			New.Speaker = NewObject<UKraterSpeaker>(this);
			New.Speaker->SetupAttachment(New.Dish);
			New.Speaker->RegisterComponent();
			New.Speaker->SetReach(3, 40);
		}
	}
	FKraterMirrorModel& Model = Models[Number];
	const bool bThere = Shown.IsValidIndex(Number), bLit = Light.IsLit(Number);
	Model.Foot->SetVisibility(bThere);
	Model.Dish->SetVisibility(bThere);
	if (!bThere)
	{
		Model.Glow = 0;
		if (Model.Speaker)
		{
			Model.Speaker->Run(EKraterSound::MirrorTurn, 0);
		}
		return;
	}
	const FKraterMirror& Mirror = Shown[Number];
	const FVector Face = bLit ? FKraterLight::Face(Light.In[Number], Mirror.Way) : Mirror.Way;
	Model.Foot->SetRelativeLocationAndRotation(Mirror.Place * 100, FRotationMatrix::MakeFromZ(Mirror.Out).Rotator());
	Model.Dish->SetRelativeLocationAndRotation(Mirror.GetGlass() * 100, FRotationMatrix::MakeFromZX(Face, FVector::CrossProduct(FVector::UpVector, Face)).Rotator()); // its handles stay level
	const float Was = Model.Glow;
	Model.Glow = FMath::FInterpConstantTo(Was, bLit ? 1.f : 0.f, DeltaSeconds, bLit ? 5.f : 3.f);
	Model.Glass->SetScalarParameterValue(TEXT("EmissiveStrength"), 1.1f * Model.Glow);
	if (Model.Speaker && Was == 0 && Model.Glow > 0 && bKnown)
	{
		Model.Speaker->Play(EKraterSound::MirrorCatch);
	}
}

void AKraterMirrors::ShowBeams(float DeltaSeconds)
{
	while (Beams.Num() < Light.Rays.Num())
	{
		UKraterBeam* New = NewObject<UKraterBeam>(this);
		New->SetupAttachment(RootComponent);
		New->RegisterComponent();
		Beams.Add(New);
		Dressed.Add(INDEX_NONE);
	}
	const AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const TOptional<FVector> Giant = bSkyOpen ? Crew.Giant.GetTarget(Crew.GetServerWorldTimeSeconds(), *GetDefault<UKraterTuning>()) : TOptional<FVector>();
	const APlayerCameraManager* Eyes = UGameplayStatics::GetPlayerCameraManager(this, 0);
	const FVector Eye = Eyes ? Eyes->GetCameraLocation() : FVector(0, 0, 1e6);
	for (int32 N = 0; N < Beams.Num(); N++)
	{
		if (!Light.Rays.IsValidIndex(N))
		{
			Beams[N]->Fire(false, FVector::ZeroVector, FVector::ZeroVector, 1); // at once: it has no place any more
			continue;
		}
		const FKraterRay& Ray = Light.Rays[N];
		const bool bOnGiant = Giant && FKraterGiantWork::Touches(Ray, *Giant);
		if (const int32 Kind = Ray.Source == INDEX_NONE || bOnGiant ? 0 : Ray.bGround ? 1 : Ray.Mirror != INDEX_NONE ? 2 : 3; Dressed[N] != Kind)
		{
			Dressed[N] = Kind;
			Beams[N]->Dress(LookOf(Kind == 0, Kind == 1, Kind == 3));
		}
		const FVector Off = (Ray.To - Ray.From).GetSafeNormal() * OffGlass;
		const FVector From = Ray.Source == INDEX_NONE ? AKraterStar::GetRest(Crew) : Ray.From * 100 + Off, To = Ray.To * 100 - (Ray.Mirror == INDEX_NONE ? FVector::ZeroVector : Off);
		if (bOnGiant) // the other way round, or it would be too fine to be seen up there
		{
			Beams[N]->Fire(true, *Giant * 100, From, DeltaSeconds, FMath::Clamp(FMath::PointDistToSegment(Eye, From, *Giant * 100) / NearBeam, Finest, 1.0));
			continue;
		}
		Beams[N]->Fire(true, From, To, DeltaSeconds, FMath::Clamp(FMath::PointDistToSegment(Eye, From, To) / NearBeam, Finest, 1.0));
	}
}

void AKraterMirrors::Preview(const FKraterLamp& Mirror, bool bCanStand, const FKraterField& Field)
{
	bPreview = true;
	Shown.SetNum(1);
	Shown[0].Place = Mirror.Place;
	Shown[0].Out = Shown[0].Way = Mirror.Out;
	Draw(0, 0);
	Sketch.Show(this, bCanStand, Field, Mirror.Place, 0);
}

void AKraterMirrors::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bPreview || !Ground)
	{
		return;
	}
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	AKraterDigger* Own = Cast<AKraterDigger>(UGameplayStatics::GetPlayerPawn(this, 0));
	bool bChanged = bDug;
	if (bDug && !IsNetMode(NM_Client) && Crew.Gear.ShedMirrors(Ground->GetField(), Tune) > 0)
	{
		Crew.ForceNetUpdate();
	}
	bDug = false;
	if (Lost != Crew.Gear.Lost)
	{
		Lost = Crew.Gear.Lost;
		if (Own)
		{
			Own->Say(TEXT("Bir aynanın zemini kazıldı: stoğa döndü"), false);
		}
	}
	const TArray<FKraterMirror>& Now = Crew.Gear.Mirrors;
	const int32 Mine = Own ? Own->GetTurned() : INDEX_NONE;
	TArray<FKraterMirror> Next = Now;
	for (int32 N = 0; N < Next.Num(); N++)
	{
		if (N == Mine)
		{
			Next[N].Way = Own->GetTurnWay(); // the own hand does not wait for the host's word
		}
		else if (Shown.IsValidIndex(N) && Shown[N].Place == Next[N].Place && !Shown[N].Way.Equals(Next[N].Way, 1e-3))
		{
			Next[N].Way = FMath::QInterpTo(Shown[N].Way.ToOrientationQuat(), Next[N].Way.ToOrientationQuat(), DeltaSeconds, FriendTurns).GetForwardVector();
		}
	}
	const TOptional<FVector> Sky = AKraterStar::GetWay(Crew);
	bChanged |= Next != Shown || Sky.IsSet() != Star.IsSet() || (Sky && !Sky->Equals(*Star, 1e-4));
	Shown = MoveTemp(Next);
	Star = Sky;
	const bool bOpen = Crew.Seal.GetOpening(Crew.GetServerWorldTimeSeconds(), Tune) > 0;
	bChanged |= bOpen != bSkyOpen;
	bSkyOpen = bOpen;
	if (bChanged)
	{
		Light = FKraterLight::Trace(Ground->GetField(), Shown, Star, bOpen ? FKraterLight::SkyReach : Tune.LightReach);
	}
	for (int32 N = 0; N < FMath::Max(Shown.Num(), Models.Num()); N++)
	{
		Draw(N, DeltaSeconds);
		if (Shown.IsValidIndex(N))
		{
			Models[N].Speaker->Run(EKraterSound::MirrorTurn, IsValid(Shown[N].Hand) ? 0.5f : 0);
		}
	}
	ShowBeams(DeltaSeconds);
	bKnown = true;
}
