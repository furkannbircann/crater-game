#include "KraterTablet.h"
#include "KraterShapes.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "UObject/ConstructorHelpers.h"
#include "Widgets/SViewport.h"
#include "Widgets/SWindow.h"

namespace
{
	// Where make_tablet.py put the screen, in centimetres, and how far from it the eyes stop
	const FVector ScreenMiddle(0, 0, 23.5), ScreenOut(0, 0.8660254, 0.5);
	constexpr float ScreenWide = 48, EyeAway = 56;
	/** Half of what must be in view up to the edges of the tablet, across and up. */
	constexpr float HalfWide = 33, HalfTall = 20.5f;
	/** Seconds between two pictures while nobody works on it. */
	constexpr float Idle = 0.5f;
	constexpr float Exposure = 1.6f;
}

AKraterTablet::AKraterTablet()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Model(TEXT("/Game/Krater/Machines/SM_Tablet.SM_Tablet"));
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetStaticMesh(Model.Object);
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RootComponent = Body;

	Screen = CreateDefaultSubobject<UKraterScreen>(TEXT("Screen"));
	Screen->SetupAttachment(Body);
	Screen->SetRelativeLocationAndRotation(ScreenMiddle + ScreenOut * 1.65, FRotator(30, 90, 0));
	Screen->SetRelativeScale3D(FVector(ScreenWide / Wide));
	Screen->SetDrawSize(FVector2D(Wide, Tall));
	Screen->SetBlendMode(EWidgetBlendMode::Opaque);
	Screen->SetTintColorAndOpacity(FLinearColor(2, 2, 2));
	Screen->SetRedrawTime(Idle);
	Screen->SetCastShadow(false);

	View = CreateDefaultSubobject<UCameraComponent>(TEXT("View"));
	View->SetupAttachment(Body);
	View->SetRelativeLocationAndRotation(ScreenMiddle + ScreenOut * EyeAway, FRotator(-30, -90, 0));
	View->bEnableFirstPersonScale = true; // as in the player's own camera, or the tool would jump as the view leaves it
	View->FirstPersonScale = 0.4f;
	View->PostProcessSettings.bOverride_AutoExposureMinBrightness = true; // the screen looks the same by day and in the dark
	View->PostProcessSettings.AutoExposureMinBrightness = Exposure;
	View->PostProcessSettings.bOverride_AutoExposureMaxBrightness = true;
	View->PostProcessSettings.AutoExposureMaxBrightness = Exposure;
}

void AKraterTablet::BeginPlay()
{
	Super::BeginPlay();
	Body->SetMaterial(1, UKraterShapes::Paint(this, FColor::FromHex("5affe6"), 4, 0.5f));
}

void AKraterTablet::Show(const TSharedRef<SWidget>& Picture)
{
	Screen->SetSlateWidget(Picture);
	const TSharedPtr<SViewport> Game = GEngine->GetGameViewportWidget();
	if (const TSharedPtr<SWindow> Window = Screen->GetSlateWindow(); Window && Game)
	{
		Window->AssignParentWidget(Game); // outside the editor a mouse button that comes up looks for its widget through the parents, and the engine gives this window none
	}
}

void AKraterTablet::LeanIn(APlayerController* Player)
{
	int32 X = 0, Y = 0;
	Player->GetViewportSize(X, Y);
	const float Shape = Y > 0 ? float(X) / Y : 16.f / 9;
	View->SetFieldOfView(FMath::RadiansToDegrees(2 * FMath::Atan(FMath::Max(HalfWide, HalfTall * Shape) / EyeAway))); // the whole tablet, on a window of any shape
	Player->SetViewTargetWithBlend(this, 0.7f, VTBlend_EaseInOut, 2);
	Screen->SetRedrawTime(0);
	bInUse = true;
}

void AKraterTablet::LeanOut(APlayerController* Player)
{
	Player->SetViewTargetWithBlend(Player->GetPawn(), 0.5f, VTBlend_EaseInOut, 2);
	Screen->SetRedrawTime(Idle);
	bInUse = false;
}
