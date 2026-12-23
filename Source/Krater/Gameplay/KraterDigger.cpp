#include "KraterDigger.h"
#include "KraterGround.h"
#include "KraterTuning.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AKraterDigger::AKraterDigger()
{
	PrimaryActorTick.bCanEverTick = true;
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	GetCapsuleComponent()->InitCapsuleSize(Tune.BodyRadius * 100, 88.f);

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(FVector(0, 0, 72));
	Camera->bUsePawnControlRotation = true;
	Camera->FieldOfView = 90.f;
	Camera->bEnableFirstPersonScale = true; // the tool is drawn nearer than it is, so it does not sink into the wall
	Camera->FirstPersonScale = 0.4f;

	Lamp = CreateDefaultSubobject<USpotLightComponent>(TEXT("Lamp"));
	Lamp->SetupAttachment(Camera);
	Lamp->SetRelativeLocation(FVector(-20, 0, 6)); // behind the eye, so it lights the tool too
	Lamp->SetCastShadows(false); // beside the eye they hide nothing, and show only as thin cracks between voxels
	// Real falloff would burn out the wall in front of the face and leave the far one black
	Lamp->bUseInverseSquaredFalloff = false;
	Lamp->LightFalloffExponent = 4.f;
	Lamp->SetIntensity(Tune.LampBrightness);
	Lamp->SetLightColor(FLinearColor(1.f, 0.82f, 0.55f));
	Lamp->SetOuterConeAngle(48.f);
	Lamp->SetInnerConeAngle(16.f);
	Lamp->SetAttenuationRadius(2600.f);

	// A small shovel from the engine's own shapes, until the tools get their models
	Hand = CreateDefaultSubobject<USceneComponent>(TEXT("Hand"));
	Hand->SetupAttachment(Camera);
	Hand->SetRelativeLocation(FVector(48, 26, -30));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Plain(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	const auto Part = [&](const TCHAR* Name, UStaticMesh* Shape, FVector Location, FRotator Rotation, FVector Size)
	{
		UStaticMeshComponent* Piece = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Piece->SetupAttachment(Hand);
		Piece->SetStaticMesh(Shape);
		Piece->SetMaterial(0, Plain.Object);
		Piece->SetRelativeLocationAndRotation(Location, Rotation);
		Piece->SetRelativeScale3D(Size / 100); // the shapes are one metre across
		Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Piece->SetCastShadow(false);
		Piece->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
	};
	Part(TEXT("Shaft"), Cylinder.Object, FVector(8, 0, 0), FRotator(90, 0, 0), FVector(3.4, 3.4, 62));
	Part(TEXT("Grip"), Cylinder.Object, FVector(-23, 0, 0), FRotator(0, 0, 90), FVector(3.4, 3.4, 13));
	Part(TEXT("Blade"), Cube.Object, FVector(48, 0, 1), FRotator(6, 0, 0), FVector(26, 18, 1.4));
	Part(TEXT("Collar"), Cylinder.Object, FVector(35, 0, 0.5), FRotator(90, 0, 0), FVector(5, 5, 9));

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->MaxWalkSpeed = Tune.Walk * 100;
	Movement->JumpZVelocity = Tune.Jump * 100;
	Movement->GravityScale = Tune.Gravity / 9.8f;
	Movement->MaxStepHeight = Tune.StepUp * 100;
	Movement->SetWalkableFloorAngle(Tune.WalkableAngle);
	Movement->AirControl = 0.6f;
	Movement->BrakingDecelerationWalking = 2400.f;
}

void AKraterDigger::BeginPlay()
{
	Super::BeginPlay();
	for (TActorIterator<AKraterGround> It(GetWorld()); It; ++It)
	{
		Ground = *It;
		break;
	}
	struct FPaint { const TCHAR* Part; FLinearColor Colour; };
	const FPaint Paints[] = {
		{ TEXT("Shaft"), { .22f, .09f, .035f } }, { TEXT("Grip"), { .22f, .09f, .035f } }, { TEXT("Blade"), { .30f, .32f, .35f } }, { TEXT("Collar"), { 1.f, .25f, .03f } } };
	ForEachComponent<UStaticMeshComponent>(false, [&](UStaticMeshComponent* Piece)
	{
		for (const FPaint& Paint : Paints)
		{
			if (Piece->GetName() == Paint.Part)
			{
				Piece->CreateDynamicMaterialInstance(0)->SetVectorParameterValue(TEXT("Color"), Paint.Colour);
			}
		}
	});
}

void AKraterDigger::PawnClientRestart()
{
	Super::PawnClientRestart();
	const APlayerController* Player = Cast<APlayerController>(GetController());
	if (!Player || !Keys)
	{
		return;
	}
	if (auto* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Player->GetLocalPlayer()))
	{
		Input->AddMappingContext(Keys, 0);
	}
}

void AKraterDigger::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const auto Action = [this](EInputActionValueType Type)
	{
		UInputAction* New = NewObject<UInputAction>(this);
		New->ValueType = Type;
		return New;
	};
	MoveAction = Action(EInputActionValueType::Axis2D);
	LookAction = Action(EInputActionValueType::Axis2D);
	JumpAction = Action(EInputActionValueType::Boolean);
	RunAction = Action(EInputActionValueType::Boolean);
	DigAction = Action(EInputActionValueType::Boolean);

	Keys = NewObject<UInputMappingContext>(this);
	const auto MoveKey = [&](const FKey& Key, bool bForward, bool bBack)
	{
		FEnhancedActionKeyMapping& Map = Keys->MapKey(MoveAction, Key);
		if (bForward)
		{
			Map.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(Keys)); // X to Y
		}
		if (bBack)
		{
			Map.Modifiers.Add(NewObject<UInputModifierNegate>(Keys));
		}
	};
	MoveKey(EKeys::W, true, false);
	MoveKey(EKeys::S, true, true);
	MoveKey(EKeys::D, false, false);
	MoveKey(EKeys::A, false, true);
	UInputModifierScalar* Speed = NewObject<UInputModifierScalar>(Keys);
	Speed->Scalar = FVector(Tune.LookSpeed, Tune.LookSpeed, 1);
	Keys->MapKey(LookAction, EKeys::Mouse2D).Modifiers.Add(Speed);
	Keys->MapKey(JumpAction, EKeys::SpaceBar);
	Keys->MapKey(RunAction, EKeys::LeftShift);
	Keys->MapKey(DigAction, EKeys::LeftMouseButton);

	UEnhancedInputComponent* Input = CastChecked<UEnhancedInputComponent>(PlayerInputComponent);
	Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AKraterDigger::OnMove);
	Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &AKraterDigger::OnLook);
	Input->BindActionValueLambda(JumpAction, ETriggerEvent::Started, [this](const FInputActionValue&) { SetJumping(true); });
	Input->BindActionValueLambda(JumpAction, ETriggerEvent::Completed, [this](const FInputActionValue&) { SetJumping(false); });
	Input->BindActionValueLambda(RunAction, ETriggerEvent::Started, [this](const FInputActionValue&) { SetRunning(true); });
	Input->BindActionValueLambda(RunAction, ETriggerEvent::Completed, [this](const FInputActionValue&) { SetRunning(false); });
	Input->BindActionValueLambda(DigAction, ETriggerEvent::Started, [this](const FInputActionValue&) { SetDigging(true); });
	Input->BindActionValueLambda(DigAction, ETriggerEvent::Completed, [this](const FInputActionValue&) { SetDigging(false); });
}

void AKraterDigger::OnMove(const FInputActionValue& Value)
{
	const FVector2D Way = Value.Get<FVector2D>();
	AddMovementInput(GetActorRightVector(), Way.X);
	AddMovementInput(GetActorForwardVector(), Way.Y);
}

void AKraterDigger::OnLook(const FInputActionValue& Value)
{
	// Degrees go straight onto the view: the controller's own input scales are the template's, not ours
	if (AController* Player = GetController())
	{
		const FVector2D Turn = Value.Get<FVector2D>();
		FRotator View = Player->GetControlRotation();
		View.Yaw += Turn.X;
		View.Pitch = FMath::Clamp(FRotator::NormalizeAxis(View.Pitch) + Turn.Y, -89.0, 89.0);
		Player->SetControlRotation(View);
	}
}

void AKraterDigger::SetRunning(bool bOn)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	GetCharacterMovement()->MaxWalkSpeed = Tune.Walk * (bOn ? Tune.RunFactor : 1.f) * 100;
}

void AKraterDigger::SetJumping(bool bOn)
{
	bJumping = bOn;
	if (bOn)
	{
		Jump();
	}
	else
	{
		StopJumping();
	}
}

void AKraterDigger::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (bJumping && Movement->IsFalling() && Movement->Velocity.Z < Tune.JetSpeed * 100)
	{
		Movement->Velocity.Z = FMath::Min(Tune.JetSpeed * 100, Movement->Velocity.Z + Tune.JetPush * 100 * DeltaSeconds);
	}

	RefusalTime -= DeltaSeconds;
	Cooldown = FMath::Max(0.f, Cooldown - DeltaSeconds);
	if (bDigging && Cooldown <= 0)
	{
		Bite();
	}
	// The shovel drives forward as the bite lands and comes back before the next one
	const float Stroke = FMath::Square(Cooldown / StrokeTime);
	Hand->SetRelativeRotation(FRotator(18 - 46 * Stroke, -14, 0));
	Hand->SetRelativeLocation(FVector(48 + 16 * Stroke, 26 - 8 * Stroke, -30 + 4 * Stroke));
}

void AKraterDigger::Bite()
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const int32 Level = FMath::Clamp(Tune.ToolLevel, 1, FMath::Min(Tune.ToolTime.Num(), Tune.ToolMaxLayer.Num()));
	const FVector Way = GetControlRotation().Vector();
	FVector Hit;
	if (!Ground || !Ground->Aim(Camera->GetComponentLocation(), Way, Tune.Reach, Hit))
	{
		return;
	}
	Cooldown = StrokeTime = Tune.ToolTime[Level - 1];
	FKraterBite Cut;
	Cut.Radius = Tune.ToolRadius + (Level - 1) * Tune.ToolRadiusStep;
	Cut.Center = Hit + Way * Cut.Radius * Tune.BiteSink;
	Cut.MaxLayer = Tune.ToolMaxLayer[Level - 1];
	const FKraterBiteResult Result = Ground->Dig(Cut);
	const bool bOutside = Result.Volume < 0.01 && FMath::Max(FMath::Abs(Cut.Center.X), FMath::Abs(Cut.Center.Y)) > FKraterField::Edge - Cut.Radius;
	if (Result.BlockedLayer != INDEX_NONE || bOutside)
	{
		Refusal = bOutside ? OutsideClaim : Result.BlockedLayer;
		RefusalTime = 2;
	}
}

float AKraterDigger::GetDepth() const
{
	return Ground ? FMath::Max(0.0, -Ground->ToField(GetActorLocation() - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight())).Z) : 0;
}

int32 AKraterDigger::GetLayer() const
{
	return Ground ? Ground->GetField().LayerAt(Ground->ToField(GetActorLocation() - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 20))) : 0;
}
