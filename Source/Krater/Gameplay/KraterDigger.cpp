#include "KraterDigger.h"
#include "KraterFurnace.h"
#include "KraterGround.h"
#include "KraterShapes.h"
#include "KraterTuning.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Kismet/GameplayStatics.h"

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

	Hand = CreateDefaultSubobject<USceneComponent>(TEXT("Hand"));
	Hand->SetupAttachment(Camera);
	Hand->SetRelativeLocation(FVector(48, 26, -30));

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
	Ground = Cast<AKraterGround>(UGameplayStatics::GetActorOfClass(this, AKraterGround::StaticClass()));
	Furnace = Cast<AKraterFurnace>(UGameplayStatics::GetActorOfClass(this, AKraterFurnace::StaticClass()));

	using S = FKraterShape;
	const FColor Wood = FColor::FromHex("8a5535"), Steel = FColor::FromHex("95999e"), Orange = FColor::FromHex("ff8a2b");
	for (const S& Shape : { S{ S::Cylinder, { 0.034, 0.034, 0.62 }, Wood, { 0.08, 0, 0 }, { 90, 0, 0 } }, S{ S::Cylinder, { 0.034, 0.034, 0.13 }, Wood, { -0.23, 0, 0 }, { 0, 0, 90 } },
		S{ S::Box, { 0.26, 0.18, 0.014 }, Steel, { 0.48, 0, 0.01 }, { 6, 0, 0 } }, S{ S::Cylinder, { 0.05, 0.05, 0.09 }, Orange, { 0.35, 0, 0.005 }, { 90, 0, 0 } } })
	{
		UStaticMeshComponent* Part = UKraterShapes::Add(Hand, Shape);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCastShadow(false);
		Part->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
	}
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
	UseAction = Action(EInputActionValueType::Boolean);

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
	Keys->MapKey(UseAction, EKeys::E);

	UEnhancedInputComponent* Input = CastChecked<UEnhancedInputComponent>(PlayerInputComponent);
	Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AKraterDigger::OnMove);
	Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &AKraterDigger::OnLook);
	Input->BindActionValueLambda(JumpAction, ETriggerEvent::Started, [this](const FInputActionValue&) { SetJumping(true); });
	Input->BindActionValueLambda(JumpAction, ETriggerEvent::Completed, [this](const FInputActionValue&) { SetJumping(false); });
	Input->BindActionValueLambda(RunAction, ETriggerEvent::Started, [this](const FInputActionValue&) { SetRunning(true); });
	Input->BindActionValueLambda(RunAction, ETriggerEvent::Completed, [this](const FInputActionValue&) { SetRunning(false); });
	Input->BindActionValueLambda(DigAction, ETriggerEvent::Started, [this](const FInputActionValue&) { SetDigging(true); });
	Input->BindActionValueLambda(UseAction, ETriggerEvent::Started, [this](const FInputActionValue&) { Sell(); });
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

	NoticeTime -= DeltaSeconds;
	if (NoticeTime <= 0)
	{
		Notice.Reset();
	}
	if (Selling > 0)
	{
		AKraterFurnace* Open = GetFurnaceInReach();
		if (Open && Bag.Kg > 0)
		{
			Open->Burn(Bag.Take(Selling * DeltaSeconds));
		}
		else
		{
			Selling = 0;
		}
	}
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
	const double Room = Tune.BagCap - Bag.Kg;
	if (Room <= 0.5)
	{
		Say(TEXT("Çanta dolu: fırına boşalt"), true);
		return;
	}
	FKraterBite Cut;
	Cut.Radius = Tune.ToolRadius + (Level - 1) * Tune.ToolRadiusStep;
	Cut.Center = Hit + Way * Cut.Radius * Tune.BiteSink;
	Cut.MaxLayer = Tune.ToolMaxLayer[Level - 1];
	const FKraterBiteResult Result = Ground->Dig(Cut);
	if (Result.Volume < 0.03 && Result.Crystals.IsEmpty())
	{
		if (Result.BlockedLayer == EKraterLayer::Bedrock)
		{
			Say(TEXT("Ana kaya: daha derine inilmez"), true);
		}
		else if (Result.BlockedLayer != INDEX_NONE)
		{
			Say(FString::Printf(TEXT("%s bu alet için çok sert"), KraterLayerNames[Result.BlockedLayer]), true);
		}
		else if (FMath::Max(FMath::Abs(Cut.Center.X), FMath::Abs(Cut.Center.Y)) > FKraterField::Edge - Cut.Radius)
		{
			Say(TEXT("Kazı alanının dışı"), true);
		}
	}
	Bag.Pack(Result.Load, !Result.Crystals.IsEmpty(), Room);
	if (!Result.Crystals.IsEmpty())
	{
		Say(KraterCrystalNames[Ground->GetField().GetCrystals()[Result.Crystals.Last()].Kind], false);
	}
}

void AKraterDigger::Say(const FString& Line, bool bBad)
{
	Notice = Line;
	bNoticeBad = bBad;
	NoticeTime = 2;
}

AKraterFurnace* AKraterDigger::GetFurnaceInReach() const
{
	return Furnace && Furnace->IsInReach(GetActorLocation()) ? Furnace : nullptr;
}

void AKraterDigger::Sell()
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	if (GetFurnaceInReach() && Bag.Kg > 0)
	{
		Selling = FMath::Max<double>(Tune.SellSpeed, Bag.Kg / Tune.SellTime);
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
