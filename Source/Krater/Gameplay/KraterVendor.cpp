#include "KraterVendor.h"
#include "KraterGameState.h"
#include "KraterHoist.h"
#include "KraterShapes.h"
#include "KraterSpeaker.h"
#include "KraterTablet.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Styling/CoreStyle.h"
#include "UObject/ConstructorHelpers.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	// Where make_seller.py put things, in centimetres: the clerk on the floor, and the grille from the sill up into its box
	const FVector ClerkPlace(-165, 20, 31), SillMiddle(118, 106, 70);
	constexpr int32 Pieces = 7;
	constexpr float PieceTall = 28, BoxBottom = 266;
	/** Seconds the grille takes, as long as its sound runs before the stop. */
	constexpr float WindTime = 2.7f;
	/** How far the clerk turns before the register is in the way, in degrees. */
	constexpr float ClerkTurn = 35;
}

AKraterVendor::AKraterVendor()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ShellModel(TEXT("/Game/Krater/Machines/SM_Seller.SM_Seller"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> FrontModel(TEXT("/Game/Krater/Machines/SM_SellerFront.SM_SellerFront"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ClerkModel(TEXT("/Game/Krater/Machines/SM_Clerk.SM_Clerk"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> GrilleModel(TEXT("/Game/Krater/Machines/SM_Grille.SM_Grille"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PadlockModel(TEXT("/Game/Krater/Machines/SM_Padlock.SM_Padlock"));
	const auto Add = [this](const TCHAR* Name, UStaticMesh* Model, const FVector& Place = FVector::ZeroVector)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(RootComponent);
		Part->SetStaticMesh(Model);
		Part->SetRelativeLocation(Place);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return Part;
	};
	Add(TEXT("Shell"), ShellModel.Object);
	Front = Add(TEXT("Front"), FrontModel.Object);
	Clerk = Add(TEXT("Clerk"), ClerkModel.Object, ClerkPlace);
	Padlock = Add(TEXT("Padlock"), PadlockModel.Object, SillMiddle);
	for (int32 N = 0; N < Pieces; N++)
	{
		Grille.Add(Add(*FString::Printf(TEXT("Grille%d"), N), GrilleModel.Object));
	}
	Wind(0);
	UKraterShapes::AddWalls(this, {
		FBox(FVector(-2.75, -1.2, 0), FVector(2.75, 1.2, 3.1)), // the container
		FBox(FVector(-2.68, 1.2, 0), FVector(-0.18, 1.56, 1.05)), // the counter
		FBox(FVector(-2.75, 1.2, 2.5), FVector(-0.18, 2.12, 3.0)), // the awning
		FBox(FVector(-2.0, 1.1, 3.1), FVector(2.0, 1.27, 3.97)), // the sign
		FBox(FVector(2.75, -0.98, 0), FVector(3.43, 1.2, 0.9)), // the drums and the gear
	});

	const auto Light = [this](const TCHAR* Name, const FVector& Place, float Strength)
	{
		USpotLightComponent* Lamp = CreateDefaultSubobject<USpotLightComponent>(Name);
		Lamp->SetupAttachment(RootComponent);
		Lamp->SetRelativeLocationAndRotation(Place, FRotator(-90, 0, 0));
		Lamp->SetInnerConeAngle(50.f);
		Lamp->SetOuterConeAngle(80.f);
		Lamp->SetIntensityUnits(ELightUnits::Candelas);
		Lamp->SetIntensity(Strength);
		Lamp->SetLightColor(FLinearColor(1.f, 0.8f, 0.52f));
		Lamp->SetAttenuationRadius(700.f);
		Lamp->SetCastShadows(false);
	};
	Light(TEXT("CounterLamp"), FVector(-142, 75, 286), 6);
	Light(TEXT("ShowLamp"), FVector(118, 75, 286), 8);

	Speaker = CreateDefaultSubobject<UKraterSpeaker>(TEXT("Speaker"));
	Speaker->SetupAttachment(RootComponent);
	Speaker->SetRelativeLocation(FVector(118, 110, 280));
	Speaker->SetReach(3, 32);
}

void AKraterVendor::BeginPlay()
{
	Super::BeginPlay();
	// The materials of a model after its first are for the game to colour
	Front->SetMaterial(1, UKraterShapes::Paint(this, FColor::FromHex("ffd9a0"), 5, 0.5f));
	Front->SetMaterial(2, UKraterShapes::Paint(this, FColor::FromHex("ff3a24"), 6, 0.5f));
	Clerk->SetMaterial(1, UKraterShapes::Paint(this, FColor::FromHex("ffd76a"), 5, 0.5f));

	// The hoist on its plinth
	USceneComponent* Small = NewObject<USceneComponent>(this);
	Small->SetupAttachment(RootComponent);
	Small->SetRelativeLocationAndRotation(FVector(118, 0, 63), FRotator(0, 50, 0));
	Small->SetRelativeScale3D(FVector(0.33));
	Small->RegisterComponent();
	for (UStaticMeshComponent* Part : FKraterHoistModel::Build(Small, 3.4).Parts)
	{
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	UWidgetComponent* Sign = NewObject<UWidgetComponent>(this);
	Sign->SetupAttachment(RootComponent);
	Sign->SetSlateWidget(SNew(STextBlock).Text(NSLOCTEXT("KraterVendor", "Sign", "Makine satıcısı")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 72)).ColorAndOpacity(FLinearColor(1, 0.72f, 0.36f)));
	Sign->SetDrawAtDesiredSize(true);
	Sign->SetBlendMode(EWidgetBlendMode::Transparent);
	Sign->SetTintColorAndOpacity(FLinearColor(1.8f, 1.8f, 1.8f));
	Sign->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Sign->SetCastShadow(false);
	Sign->SetRelativeLocationAndRotation(FVector(0, 122.5, 356), FRotator(0, 90, 0));
	Sign->SetRelativeScale3D(FVector(0.48f));
	Sign->RegisterComponent();
	Tablet = GetWorld()->SpawnActor<AKraterTablet>(GetActorLocation() + FVector(-88, 128, 104), FRotator::ZeroRotator);
}

void AKraterVendor::Wind(float Open)
{
	for (int32 N = 0; N < Pieces; N++)
	{
		Grille[N]->SetRelativeLocation(FVector(SillMiddle.X, SillMiddle.Y, FMath::Min(SillMiddle.Z + (N + Open * Pieces) * PieceTall, BoxBottom)));
	}
}

void AKraterVendor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Opened < 1 && GetWorld()->GetGameStateChecked<AKraterGameState>()->Stock.bOpen[EKraterMachine::Hoist] && !Tablet->IsInUse()) // so that whoever paid sees it
	{
		if (Opened == 0)
		{
			Speaker->Play(EKraterSound::Shutter);
			Padlock->SetVisibility(false);
			Front->SetMaterial(2, UKraterShapes::Paint(this, FColor::FromHex("3dff7a"), 6, 0.5f));
		}
		Opened = FMath::Min(1.f, Opened + DeltaSeconds / WindTime);
		Wind(Opened);
	}

	// The clerk looks at a customer, and otherwise about
	const float Time = GetWorld()->GetTimeSeconds();
	float Turn = 14 * FMath::Sin(Time * 0.7f);
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	if (const APawn* Customer = Player ? Player->GetPawn() : nullptr; Customer && IsInReach(Customer->GetActorLocation()))
	{
		const FVector Way = Customer->GetActorLocation() - Clerk->GetComponentLocation();
		Turn = FMath::Clamp(FMath::FindDeltaAngleDegrees(90.0, Way.HeadingAngle() * 180 / UE_PI), -ClerkTurn, ClerkTurn);
	}
	Clerk->SetRelativeRotation(FRotator(0, FMath::FInterpTo(Clerk->GetRelativeRotation().Yaw, Turn, DeltaSeconds, 3), 0));
	Clerk->SetRelativeLocation(ClerkPlace + FVector(0, 0, 1.5 * FMath::Sin(Time * 2.1f)));
}

bool AKraterVendor::IsInReach(const FVector& Place) const
{
	const FVector Way = Place - GetActorLocation();
	return FMath::Abs(Way.X) < 380 && FMath::Abs(Way.Y) < GetDefault<UKraterTuning>()->VendorReach * 100 && FMath::Abs(Way.Z) < 250;
}
