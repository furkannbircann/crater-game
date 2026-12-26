#include "KraterGearShop.h"
#include "KraterShapes.h"
#include "KraterTablet.h"
#include "KraterTuning.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Styling/CoreStyle.h"
#include "UObject/ConstructorHelpers.h"
#include "Widgets/Text/STextBlock.h"

AKraterGearShop::AKraterGearShop()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CartModel(TEXT("/Game/Krater/Machines/SM_GearShop.SM_GearShop"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> LampModel(TEXT("/Game/Krater/Machines/SM_Lamp.SM_Lamp"));
	const auto Add = [this](const TCHAR* Name, UStaticMesh* Model, const FVector& Place, const FRotator& Turn)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(RootComponent);
		Part->SetStaticMesh(Model);
		Part->SetRelativeLocationAndRotation(Place, Turn);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return Part;
	};
	Cart = Add(TEXT("Cart"), CartModel.Object, FVector::ZeroVector, FRotator::ZeroRotator);
	// Where make_gear.py left room for them: on the board, looking at the customer, and in the crate
	for (int32 N = 0; N < 6; N++)
	{
		Lamps.Add(Add(*FString::Printf(TEXT("Lamp%d"), N), LampModel.Object, FVector(30 + 42 * (N % 3), -44.5, 152 + 44 * (N / 3)), FRotator(0, 0, 90)));
	}
	Lamps.Add(Add(TEXT("Lamp6"), LampModel.Object, FVector(178, 25, 7), FRotator::ZeroRotator));
	Lamps.Add(Add(TEXT("Lamp7"), LampModel.Object, FVector(205, 12, 7), FRotator::ZeroRotator));
	UKraterShapes::AddWalls(this, {
		FBox(FVector(-1.50, -0.55, 0), FVector(1.50, 0.81, 1.08)), // the cart and its counter
		FBox(FVector(0.20, -0.77, 0), FVector(1.04, -0.55, 0.76)), // the wheel behind it
		FBox(FVector(-1.46, -0.56, 1.08), FVector(1.46, -0.20, 2.45)), // the wall with the shelves
		FBox(FVector(-1.62, -0.75, 2.45), FVector(1.62, 1.09, 2.85)), // the awning
		FBox(FVector(-1.30, 0.28, 2.85), FVector(1.30, 0.42, 3.50)), // the sign
		FBox(FVector(-2.35, -0.22, 0), FVector(-1.50, 0.22, 0.54)), // the bar it is towed by
		FBox(FVector(1.60, -0.07, 0), FVector(2.24, 0.43, 0.42)), // the crate
	});

	USpotLightComponent* Lamp = CreateDefaultSubobject<USpotLightComponent>(TEXT("Light"));
	Lamp->SetupAttachment(RootComponent);
	Lamp->SetRelativeLocationAndRotation(FVector(0, 45, 258), FRotator(-90, 0, 0));
	Lamp->SetInnerConeAngle(50.f);
	Lamp->SetOuterConeAngle(80.f);
	Lamp->SetIntensityUnits(ELightUnits::Candelas);
	Lamp->SetIntensity(6.f);
	Lamp->SetLightColor(FLinearColor(1.f, 0.8f, 0.52f));
	Lamp->SetAttenuationRadius(700.f);
	Lamp->SetCastShadows(false);
}

void AKraterGearShop::BeginPlay()
{
	Super::BeginPlay();
	// The second material of a model is for the game to colour
	Cart->SetMaterial(1, UKraterShapes::Paint(this, FColor::FromHex("ffd9a0"), 5, 0.5f));
	for (UStaticMeshComponent* Lamp : Lamps)
	{
		Lamp->SetMaterial(1, UKraterShapes::Paint(this, FColor::FromHex("ffd9a0"), 3, 0.5f));
	}

	UWidgetComponent* Sign = NewObject<UWidgetComponent>(this);
	Sign->SetupAttachment(RootComponent);
	Sign->SetSlateWidget(SNew(STextBlock).Text(NSLOCTEXT("KraterGearShop", "Sign", "Gereç dükkânı")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 72)).ColorAndOpacity(FLinearColor(1, 0.72f, 0.36f)));
	Sign->SetDrawAtDesiredSize(true);
	Sign->SetBlendMode(EWidgetBlendMode::Transparent);
	Sign->SetTintColorAndOpacity(FLinearColor(1.8f, 1.8f, 1.8f));
	Sign->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Sign->SetCastShadow(false);
	Sign->SetRelativeLocationAndRotation(FVector(0, 38.5, 322), FRotator(0, 90, 0));
	Sign->SetRelativeScale3D(FVector(0.34f));
	Sign->RegisterComponent();
	Tablet = GetWorld()->SpawnActor<AKraterTablet>(GetActorLocation() + FVector(-45, 42, 106), FRotator::ZeroRotator);
}

bool AKraterGearShop::IsInReach(const FVector& Place) const
{
	const FVector Way = Place - GetActorLocation();
	return Way.Size2D() < GetDefault<UKraterTuning>()->GearReach * 100 && FMath::Abs(Way.Z) < 250;
}
