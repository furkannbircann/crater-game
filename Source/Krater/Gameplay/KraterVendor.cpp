#include "KraterVendor.h"
#include "KraterGameState.h"
#include "KraterHoist.h"
#include "KraterShapes.h"
#include "KraterTablet.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/World.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Text/STextBlock.h"

AKraterVendor::AKraterVendor()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	UPointLightComponent* Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(RootComponent);
	Light->SetRelativeLocation(FVector(0, 190, 290));
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(7.f);
	Light->SetLightColor(FLinearColor(1.f, 0.8f, 0.52f));
	Light->SetAttenuationRadius(800.f);
	Light->SetCastShadows(false);
}

void AKraterVendor::BeginPlay()
{
	Super::BeginPlay();
	using S = FKraterShape;
	const FColor Dark = FColor::FromHex("4a3a44"), Orange = FColor::FromHex("ff8a2b"), Black = FColor::FromHex("2b2027"), Steel = FColor::FromHex("8d97a3"), Cream = FColor::FromHex("f3d9b0"), Purple = FColor::FromHex("7a4bb0"), Eye = FColor::FromHex("ffd76a");
	const auto Joint = [this](const FVector& Place, double Size)
	{
		USceneComponent* New = NewObject<USceneComponent>(this);
		New->SetupAttachment(RootComponent);
		New->SetRelativeLocation(Place * 100);
		New->SetRelativeScale3D(FVector(Size));
		New->RegisterComponent();
		return New;
	};

	TArray<S> Stand = {
		{ S::Box, { 5.4, 2.3, 0.3 }, Dark, { 0, 0, 0.15 } },
		{ S::Box, { 5.4, 0.16, 3 }, FColor::FromHex("6d97b3"), { 0, -1.05, 1.8 } },
		{ S::Box, { 0.2, 0.2, 3.2 }, Dark, { -2.6, 0.95, 1.8 } },
		{ S::Box, { 0.2, 0.2, 3.2 }, Dark, { 2.6, 0.95, 1.8 } },
		{ S::Box, { 5.8, 2.7, 0.14 }, Cream, { 0, 0.05, 3.42 }, { 0, 0, 3 } },
		{ S::Cylinder, { 2.1, 2.1, 0.5 }, Black, { 0.9, -0.05, 0.55 } },
		{ S::Cylinder, { 2.16, 2.16, 0.08 }, Orange, { 0.9, -0.05, 0.82 } },
		{ S::Box, { 0.42, 0.42, 0.05 }, Black, { -0.72, 0.9, 0.325 } }, // the post its tablet stands on
		{ S::Cylinder, { 0.1, 0.1, 0.7 }, Dark, { -0.72, 0.9, 0.67 } },
		{ S::Box, { 0.36, 0.32, 0.04 }, Black, { -0.72, 0.9, 1.03 } },
	};
	constexpr int32 Stripes = 11;
	for (int32 N = 0; N < Stripes; N++)
	{
		Stand.Add({ S::Box, { 5.82 / Stripes, 0.14, 0.34 }, N % 2 ? Black : Orange, { (N + 0.5) * 5.82 / Stripes - 2.91, 1.42, 3.34 } });
	}
	for (const S& Part : Stand)
	{
		UKraterShapes::Add(RootComponent, Part);
	}

	// The hoist on its plinth, and the bars in front of it
	USceneComponent* Small = Joint(FVector(0.9, -0.2, 0.86), 0.33);
	Small->SetRelativeRotation(FRotator(0, 50, 0));
	const FKraterHoistModel Hoist = FKraterHoistModel::Build(Small, 3.4);
	for (UStaticMeshComponent* Part : Hoist.Parts)
	{
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	Cage = Joint(FVector(0.9, 1.05, 0.3), 1);
	for (int32 N = 0; N < 7; N++)
	{
		UKraterShapes::Add(Cage, { S::Cylinder, { 0.05, 0.05, 2.7 }, Steel, { N * 0.36 - 1.08, 0, 1.4 } });
	}
	UKraterShapes::Add(Cage, { S::Box, { 2.4, 0.08, 0.09 }, Steel, { 0, 0, 2.6 } });
	UKraterShapes::Add(Cage, { S::Box, { 2.4, 0.08, 0.09 }, Steel, { 0, 0, 0.35 } });
	UKraterShapes::Add(Cage, { S::Box, { 0.5, 0.16, 0.42 }, Orange, { 0, 0.1, 0.95 } });
	UKraterShapes::Add(Cage, { S::Box, { 0.08, 0.04, 0.18 }, Black, { 0, 0.2, 0.93 } });
	UKraterShapes::Add(Cage, { S::Box, { 0.3, 0.07, 0.07 }, Cream, { 0, 0.1, 1.33 } });
	UKraterShapes::Add(Cage, { S::Box, { 0.07, 0.07, 0.2 }, Cream, { -0.14, 0.1, 1.24 } });
	UKraterShapes::Add(Cage, { S::Box, { 0.07, 0.07, 0.2 }, Cream, { 0.14, 0.1, 1.24 } });

	Seller = Joint(FVector(-1.65, 0.2, 0.3), 1);
	const S Body[] = {
		{ S::Cylinder, { 0.6, 0.6, 0.5 }, Dark, { 0, 0, 0.3 } },
		{ S::Box, { 0.78, 0.55, 0.85 }, Purple, { 0, 0, 0.95 } },
		{ S::Box, { 0.6, 0.5, 0.48 }, Cream, { 0, 0, 1.64 } },
		{ S::Box, { 0.74, 0.64, 0.1 }, Black, { 0, 0.03, 1.92 } },
		{ S::Cylinder, { 0.5, 0.5, 0.3 }, Black, { 0, 0, 2.1 } },
		{ S::Cylinder, { 0.54, 0.54, 0.07 }, Orange, { 0, 0, 2 } },
		{ S::Box, { 0.16, 0.62, 0.16 }, Purple, { 0.47, 0.24, 1.1 }, { 0, 0, 12 } },
		{ S::Box, { 0.16, 0.62, 0.16 }, Purple, { -0.47, 0.24, 1.1 }, { 0, 0, 12 } },
		{ S::Box, { 0.5, 0.36, 0.05 }, Steel, { 0, 0.55, 1.02 }, { 0, 0, -14 } },
		{ S::Box, { 0.12, 0.04, 0.1 }, Eye, { 0.14, 0.26, 1.68 }, FRotator::ZeroRotator, 1.5f },
		{ S::Box, { 0.12, 0.04, 0.05 }, Eye, { -0.14, 0.26, 1.68 }, FRotator::ZeroRotator, 1.5f },
	};
	for (const S& Part : Body)
	{
		UKraterShapes::Add(Seller, Part);
	}

	UWidgetComponent* Sign = NewObject<UWidgetComponent>(this);
	Sign->SetupAttachment(RootComponent);
	Sign->SetSlateWidget(SNew(STextBlock).Text(NSLOCTEXT("KraterVendor", "Sign", "Makine satıcısı")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 72)).ColorAndOpacity(FLinearColor(1, 0.8f, 0.5f)));
	Sign->SetDrawAtDesiredSize(true);
	Sign->SetBlendMode(EWidgetBlendMode::Transparent);
	Sign->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Sign->SetCastShadow(false);
	Sign->SetRelativeLocationAndRotation(FVector(0, 145, 400), FRotator(0, 90, 0));
	Sign->SetRelativeScale3D(FVector(0.55f));
	Sign->RegisterComponent();
	Tablet = GetWorld()->SpawnActor<AKraterTablet>(GetActorLocation() + FVector(-72, 94, 105), FRotator::ZeroRotator);
}

void AKraterVendor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const bool bShut = !GetWorld()->GetGameStateChecked<AKraterGameState>()->Stock.bOpen[EKraterMachine::Hoist];
	if (Cage->IsVisible() != bShut)
	{
		Cage->SetVisibility(bShut, true);
	}
	const float Time = GetWorld()->GetTimeSeconds();
	Seller->SetRelativeRotation(FRotator(0, 14 * FMath::Sin(Time * 0.7f), 0));
	Seller->SetRelativeLocation(FVector(-165, 20, 30 + 2 * FMath::Sin(Time * 2.1f)));
}

bool AKraterVendor::IsInReach(const FVector& Place) const
{
	const FVector Way = Place - GetActorLocation();
	return FMath::Abs(Way.X) < 380 && FMath::Abs(Way.Y) < GetDefault<UKraterTuning>()->VendorReach * 100 && FMath::Abs(Way.Z) < 250;
}
