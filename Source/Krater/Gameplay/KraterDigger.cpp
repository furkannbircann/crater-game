#include "KraterDigger.h"
#include "KraterBench.h"
#include "KraterBuilder.h"
#include "KraterFurnace.h"
#include "KraterGameState.h"
#include "KraterGround.h"
#include "KraterHoist.h"
#include "KraterLumps.h"
#include "KraterTool.h"
#include "KraterTuning.h"
#include "KraterVendor.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SpotLightComponent.h"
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

	Tool = CreateDefaultSubobject<UKraterTool>(TEXT("Tool"));
	Tool->SetupAttachment(Camera);
	Builder = CreateDefaultSubobject<UKraterBuilder>(TEXT("Builder"));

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
	Bench = Cast<AKraterBench>(UGameplayStatics::GetActorOfClass(this, AKraterBench::StaticClass()));
	Vendor = Cast<AKraterVendor>(UGameplayStatics::GetActorOfClass(this, AKraterVendor::StaticClass()));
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
	Input->BindActionValueLambda(DigAction, ETriggerEvent::Started, [this](const FInputActionValue&)
	{
		if (!Builder->IsBuilding())
		{
			SetDigging(true);
		}
		else if (Builder->Build())
		{
			Say(TEXT("Kovalı vinç kuruldu: kovasının yanında kaz"), false);
		}
		else
		{
			Say(Builder->GetProblem(), true);
		}
	});
	Input->BindActionValueLambda(UseAction, ETriggerEvent::Started, [this](const FInputActionValue&) { Use(); });
	Input->BindActionValueLambda(DigAction, ETriggerEvent::Completed, [this](const FInputActionValue&) { SetDigging(false); });
	const auto OnPress = [&](std::initializer_list<FKey> Pressed, TFunction<void()> Then)
	{
		UInputAction* New = Action(EInputActionValueType::Boolean); // the key map keeps it alive
		for (const FKey& Key : Pressed)
		{
			Keys->MapKey(New, Key);
		}
		Input->BindActionValueLambda(New, ETriggerEvent::Started, [Then](const FInputActionValue&) { Then(); });
	};
	OnPress({ EKeys::Four }, [this] { Builder->Take(); });
	OnPress({ EKeys::One, EKeys::RightMouseButton }, [this] { Builder->PutAway(); });
	OnPress({ EKeys::R }, [this] { Builder->Turn(); });
	OnPress({ EKeys::X }, [this] { TakeDown(); });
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
	const double Rise = Crew().Give(EKraterUpgrade::Jet) * 100;
	if (bJumping && Movement->IsFalling() && Movement->Velocity.Z < Rise)
	{
		Movement->Velocity.Z = FMath::Min(Rise, Movement->Velocity.Z + Tune.JetPush * 100 * DeltaSeconds);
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
			LumpTime -= DeltaSeconds;
			if (LumpTime <= 0)
			{
				LumpTime = 0.06f;
				Ground->GetLumps()->Throw(GetActorLocation() - FVector(0, 0, 30), Open->GetMouth());
			}
		}
		else
		{
			Selling = 0;
		}
	}
	if ((Shop == EKraterShop::Bench && !GetBenchInReach()) || (Shop == EKraterShop::Machines && !GetVendorInReach()))
	{
		LeaveShop();
	}
	const FVector Feet = GetActorLocation() - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	Builder->Look(Camera->GetComponentLocation(), GetControlRotation().Vector(), Ground->ToField(Feet), *Ground);
	Tool->SetHiddenInGame(Builder->IsBuilding(), true);
	Cooldown = FMath::Max(0.f, Cooldown - DeltaSeconds);
	if (bDigging && Cooldown <= 0)
	{
		Bite();
	}
	FVector Hit;
	if (bCutting && Ground->Aim(Camera->GetComponentLocation(), GetControlRotation().Vector(), Tune.Reach, Hit)) // a beam follows the eye between two bites
	{
		CutAt = Ground->GetActorTransform().TransformPosition(Hit * 100);
	}
	Tool->Hold(Crew().Upgrades.Level[EKraterUpgrade::Tool]);
	Tool->Work(FMath::Square(Cooldown / StrokeTime), bCutting && Cooldown > 0, CutAt, DeltaSeconds);
}

void AKraterDigger::Bite()
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const int32 Level = Crew().Upgrades.Level[EKraterUpgrade::Tool];
	const FVector Way = GetControlRotation().Vector();
	FVector Hit;
	bCutting = false;
	if (!Ground || !Ground->Aim(Camera->GetComponentLocation(), Way, Tune.Reach, Hit))
	{
		return;
	}
	Cooldown = StrokeTime = Tune.ToolTime.IsEmpty() ? 0.5f : Tune.ToolTime[FMath::Min(Level, Tune.ToolTime.Num()) - 1];
	const double Room = GetBagCap() - Bag.Kg;
	if (Room <= 0.5)
	{
		Say(TEXT("Çanta dolu: fırına boşalt"), true);
		return;
	}
	FKraterBite Cut;
	Cut.Radius = Crew().Give(EKraterUpgrade::Tool);
	Cut.Center = Hit + Way * Cut.Radius * Tune.BiteSink;
	Cut.MaxLayer = FKraterUpgrades::Breaks(Level, Tune);
	bCutting = true;
	CutAt = Ground->GetActorTransform().TransformPosition(Hit * 100);
	const FKraterBiteResult Result = Ground->Dig(Cut);
	if (Result.Volume < 0.03 && Result.Crystals.IsEmpty())
	{
		if (Result.BlockedLayer == EKraterLayer::Bedrock)
		{
			Say(TEXT("Ana kaya: daha derine inilmez"), true);
		}
		else if (Result.BlockedLayer != INDEX_NONE)
		{
			const int32 Needed = FKraterUpgrades::ToolFor(Result.BlockedLayer, Tune);
			Say(FString::Printf(TEXT("%s çok sert: %s gerekli"), KraterLayerNames[Result.BlockedLayer], Needed ? KraterToolNames[Needed - 1] : TEXT("daha güçlü bir alet")), true);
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

AKraterBench* AKraterDigger::GetBenchInReach() const
{
	return Bench && Bench->IsInReach(GetActorLocation()) ? Bench : nullptr;
}

AKraterGameState& AKraterDigger::Crew() const
{
	return *GetWorld()->GetGameStateChecked<AKraterGameState>();
}

double AKraterDigger::GetBagCap() const
{
	return Crew().Give(EKraterUpgrade::Bag);
}

void AKraterDigger::Use()
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	if (GetFurnaceInReach())
	{
		Selling = Bag.Kg > 0 ? FMath::Max<double>(Tune.SellSpeed, Bag.Kg / Tune.SellTime) : 0;
	}
	else if (GetBenchInReach())
	{
		Shop = EKraterShop::Bench;
	}
	else if (GetVendorInReach())
	{
		Shop = EKraterShop::Machines;
	}
	else if (AKraterHoist* Hoist = GetHopperInReach())
	{
		const double Room = GetBagCap() - Bag.Kg;
		if (Room < 1)
		{
			Say(TEXT("Çanta dolu: fırına boşalt"), true);
		}
		else
		{
			Bag.Add(Hoist->GetHopper().Take(Room));
		}
	}
	if (Shop != EKraterShop::None)
	{
		SetDigging(false);
		Builder->PutAway();
	}
}

void AKraterDigger::LeaveShop()
{
	Shop = EKraterShop::None;
	if (bBoughtMachine)
	{
		Builder->Take();
	}
	bBoughtMachine = false;
}

void AKraterDigger::TakeDown()
{
	AKraterHoist* Hoist = GetHopperInReach();
	if (!Hoist || Builder->IsBuilding())
	{
		return;
	}
	const FKraterLoad Left = Hoist->TakeAll();
	if (Left.Kg > 0 && Furnace)
	{
		Furnace->Burn(Left);
	}
	Crew().Hoists.Remove(Hoist);
	Crew().Stock.Held[EKraterMachine::Hoist]++;
	Hoist->Destroy();
	Say(TEXT("Kovalı vinç söküldü: 4 ile yeniden kur"), false);
}

AKraterVendor* AKraterDigger::GetVendorInReach() const
{
	return Vendor && Vendor->IsInReach(GetActorLocation()) ? Vendor : nullptr;
}

AKraterHoist* AKraterDigger::GetHopperInReach() const
{
	const TObjectPtr<AKraterHoist>* Found = Crew().Hoists.FindByPredicate([this](const AKraterHoist* Hoist) { return Hoist->IsHopperInReach(GetActorLocation()); });
	return Found ? Found->Get() : nullptr;
}

bool AKraterDigger::IsUnderHoist() const
{
	return Crew().Hoists.ContainsByPredicate([this](const AKraterHoist* Hoist) { return Hoist->Reaches(GetActorLocation()); });
}

bool AKraterDigger::Buy(int32 Kind)
{
	const EKraterShop Sells = Kind == EKraterUpgrade::Hoist ? EKraterShop::Machines : EKraterShop::Bench;
	return Shop == Sells && Crew().Upgrades.Buy(Kind, Crew().Money, *GetDefault<UKraterTuning>());
}

bool AKraterDigger::BuyMachine(int32 Machine)
{
	if (Shop != EKraterShop::Machines || !Crew().Stock.Buy(Machine, Crew().Money, *GetDefault<UKraterTuning>()))
	{
		return false;
	}
	bBoughtMachine = Crew().Stock.Held[Machine] > 0;
	return true;
}

float AKraterDigger::GetDepth() const
{
	return Ground ? FMath::Max(0.0, -Ground->ToField(GetActorLocation() - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight())).Z) : 0;
}

int32 AKraterDigger::GetLayer() const
{
	return Ground ? Ground->GetField().LayerAt(Ground->ToField(GetActorLocation() - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 20))) : 0;
}
