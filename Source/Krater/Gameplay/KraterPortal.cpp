#include "KraterPortal.h"
#include "KraterDust.h"
#include "KraterShapes.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** How many times wider than the ring the flames round it reach. */
	constexpr double FlamesTo = 2.1;
	/** Seconds that the surge and the wave last, how far the surge comes out of the ring as a share of its radius, and the sparks of an opening and of each second after it. */
	constexpr float SurgeLasts = 0.85f, WaveLasts = 1.1f, SurgeFar = 1.5f, SparksEach = 16;
	constexpr int32 SparksAtFirst = 46;
}

UKraterPortal::UKraterPortal()
{
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> HaloLight(TEXT("/Game/Krater/Effects/M_GateHalo.M_GateHalo"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> SurgeLight(TEXT("/Game/Krater/Effects/M_GateSurge.M_GateSurge"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Ball(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	const auto Add = [this](const TCHAR* Name, UStaticMesh* Form, UMaterialInterface* Paint, int32 Order)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(this);
		Part->SetStaticMesh(Form);
		Part->SetMaterial(0, Paint);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCastShadow(false);
		Part->SetTranslucentSortPriority(Order); // after the light in the ring
		Part->SetVisibility(false);
		return Part;
	};
	Halo = Add(TEXT("Halo"), UKraterShapes::GetForm(FKraterShape::Cylinder), HaloLight.Object, 1);
	Surge = Add(TEXT("Surge"), Ball.Object, SurgeLight.Object, 2);
	Sparks = CreateDefaultSubobject<UKraterDust>(TEXT("Sparks"));
	Sparks->SetupAttachment(this);
	Sparks->bSparks = true;
}

void UKraterPortal::Fit(double InRadius, double InHigh, const FLinearColor& InColour, const FLinearColor& InSpark)
{
	Radius = InRadius;
	High = InHigh;
	Colour = InColour;
	Spark = InSpark;
	const double Wide = 2 * Radius * FlamesTo / 100;
	Halo->SetRelativeTransform(FTransform(FRotator(0, 0, 90), FVector::ZeroVector, FVector(Wide, Wide, 0.004)));
}

void UKraterPortal::BeginPlay()
{
	Super::BeginPlay();
	HaloPaint = Halo->CreateDynamicMaterialInstance(0);
	SurgePaint = Surge->CreateDynamicMaterialInstance(0);
	for (UMaterialInstanceDynamic* Paint : { HaloPaint.Get(), SurgePaint.Get() })
	{
		Paint->SetVectorParameterValue(TEXT("Colour"), Colour);
	}
	HaloPaint->SetScalarParameterValue(TEXT("Rim"), float(1 / FlamesTo));
	HaloPaint->SetScalarParameterValue(TEXT("Floor"), float(High / (Radius * FlamesTo)));
}

void UKraterPortal::Throw(int32 Count, float Wild)
{
	const FTransform& Here = GetComponentTransform();
	for (int32 N = 0; N < Count; N++)
	{
		const double Turn = FMath::FRandRange(0.f, UE_TWO_PI), Side = FMath::FRandRange(-1.f, 1.f), Luck = FMath::FRand();
		const FVector Out(FMath::Cos(Turn), 0, FMath::Sin(Turn)), Along(-Out.Z, 0, Out.X);
		const FVector Speed = (Along * FMath::FRandRange(60.f, 170.f) + Out * FMath::FRandRange(10.f, 90.f) + FVector(0, 95 * Side, 25)) * Wild;
		const float Size = 2.5f + 4.5f * Luck * Luck;
		Sparks->Spray.Add({ Here.TransformPosition(Out * Radius * 0.96), Here.TransformVectorNoScale(Speed), Spark * FMath::FRandRange(0.6f, 1.6f), Size, Size * 0.35f, 1, FMath::FRandRange(0.45f, 1.3f), 0, 0, 0.5f });
	}
}

void UKraterPortal::Show(float DeltaSeconds, float Open, float Flash, bool bSurges)
{
	if (bSurges && Open > 0 && WasOpen <= 0)
	{
		Age = 0;
		Throw(SparksAtFirst, 2.2f);
	}
	WasOpen = Open;
	Age += DeltaSeconds;
	const bool bWave = Age < WaveLasts, bSurge = Age < SurgeLasts;
	Halo->SetVisibility(Open > 0 || bWave);
	Surge->SetVisibility(bSurge);
	if (Open <= 0 && !bWave)
	{
		return;
	}
	HaloPaint->SetScalarParameterValue(TEXT("Open"), Open);
	HaloPaint->SetScalarParameterValue(TEXT("Flash"), Flash);
	HaloPaint->SetScalarParameterValue(TEXT("Wave"), FMath::Min(1.f, Age / WaveLasts));
	if (bSurge) // out fast, and back slowly
	{
		const float Share = Age / SurgeLasts, Out = FMath::Sin(UE_PI * FMath::Pow(Share, 0.45f));
		const double Wide = 2 * Radius * 0.97 / 100;
		Surge->SetRelativeTransform(FTransform(FRotator(0, 0, 90), FVector::ZeroVector, FVector(Wide, Wide, FMath::Max(0.02, Wide * SurgeFar * Out))));
		SurgePaint->SetScalarParameterValue(TEXT("Age"), Share);
	}
	Due += Open * SparksEach * DeltaSeconds;
	Throw(FMath::FloorToInt32(Due), 1);
	Due = FMath::Frac(Due);
}
