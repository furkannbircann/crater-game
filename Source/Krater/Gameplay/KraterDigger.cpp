#include "KraterDigger.h"
#include "KraterDust.h"
#include "KraterBench.h"
#include "KraterBore.h"
#include "KraterBuilder.h"
#include "KraterFurnace.h"
#include "KraterGameState.h"
#include "KraterGround.h"
#include "KraterHoist.h"
#include "KraterMole.h"
#include "KraterLumps.h"
#include "KraterShaker.h"
#include "KraterSpeaker.h"
#include "KraterTablet.h"
#include "KraterTool.h"
#include "KraterTuning.h"
#include "KraterVendor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/SpotLightComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "AudioDevice.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/ConfigCacheIni.h"
#include "Sound/ReverbEffect.h"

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
	Ears = CreateDefaultSubobject<UKraterSpeaker>(TEXT("Ears"));
	Ears->SetupAttachment(Camera);

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->MaxWalkSpeed = Tune.Walk * 100;
	Movement->JumpZVelocity = Tune.Jump * 100;
	Movement->GravityScale = Tune.Gravity / 9.8f;
	Movement->MaxStepHeight = Tune.StepUp * 100;
	Movement->SetWalkableFloorAngle(Tune.WalkableAngle);
	Movement->AirControl = 0.6f;
	Movement->BrakingDecelerationWalking = 2400.f;
	SpawnCollisionHandlingMethod = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn; // a friend whose place is taken would wait for a body forever
}

void AKraterDigger::BeginPlay()
{
	Super::BeginPlay();
	Cave = NewObject<UReverbEffect>(this);
	Cave->Gain = 0.5f;
	Cave->GainHF = 0.55f;
	Cave->DecayTime = 2.6f;
	Cave->DecayHFRatio = 0.55f;
	Cave->ReflectionsDelay = 0.02f;
	Cave->LateDelay = 0.03f;
	Ground = Cast<AKraterGround>(UGameplayStatics::GetActorOfClass(this, AKraterGround::StaticClass()));
	Furnace = Cast<AKraterFurnace>(UGameplayStatics::GetActorOfClass(this, AKraterFurnace::StaticClass()));
	Bench = Cast<AKraterBench>(UGameplayStatics::GetActorOfClass(this, AKraterBench::StaticClass()));
	Vendor = Cast<AKraterVendor>(UGameplayStatics::GetActorOfClass(this, AKraterVendor::StaticClass()));
}

void AKraterDigger::SetBase(FMovementBaseInterfaceData* NewBase, const FName BoneName, bool bNotifyActor)
{
	Super::SetBase(static_cast<FMovementBaseInterfaceData*>(nullptr), NAME_None, bNotifyActor);
}

bool AKraterDigger::IsOnlyVisiting()
{
	if (!IsNetMode(NM_Client))
	{
		return false;
	}
	Say(TEXT("Arkadaşının çukurunda şimdilik yalnızca gezebilirsin"), true, 4);
	return true;
}

void AKraterDigger::PawnClientRestart()
{
	Super::PawnClientRestart();
	const APlayerController* Player = Cast<APlayerController>(GetController());
	if (!Player || !Keys)
	{
		return;
	}
	float Kept = GetDefault<UKraterTuning>()->Volume;
	GConfig->GetFloat(TEXT("Krater"), TEXT("Volume"), Kept, GGameUserSettingsIni);
	SetVolume(Kept, bMuted);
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
		if (Builder->IsBuilding())
		{
			Build();
		}
		else if (!IsOnlyVisiting())
		{
			SetDigging(true);
		}
	});
	Input->BindActionValueLambda(UseAction, ETriggerEvent::Started, [this](const FInputActionValue&) { if (!IsOnlyVisiting()) { Use(); } });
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
	OnPress({ EKeys::Four }, [this] { if (!IsOnlyVisiting()) { Builder->Take(); } });
	OnPress({ EKeys::One, EKeys::RightMouseButton }, [this] { Builder->PutAway(); });
	OnPress({ EKeys::R }, [this] { Builder->Turn(); });
	OnPress({ EKeys::X }, [this] { if (!IsOnlyVisiting()) { TakeDown(); } });
	OnPress({ EKeys::F }, [this]
	{
		if (IsOnlyVisiting())
		{
			return;
		}
		if (Builder->Guide())
		{
			SetDigging(false);
			Ears->Play(EKraterSound::Click);
		}
		else if (Crew().Stock.Owned[EKraterMachine::Mole] > 0)
		{
			Say(TEXT("Önce köstebeğin istasyonunu kur"), true);
		}
	});
	OnPress({ EKeys::MouseScrollDown }, [this] { Builder->Deepen(1); });
	OnPress({ EKeys::MouseScrollUp }, [this] { Builder->Deepen(-1); });
	OnPress({ EKeys::M }, [this] { ChangeVolume(0); });
	OnPress({ EKeys::PageUp }, [this] { ChangeVolume(0.1f); });
	OnPress({ EKeys::PageDown }, [this] { ChangeVolume(-0.1f); });
}

void AKraterDigger::Build()
{
	const int32 Machine = Builder->GetInHand();
	const bool bGuides = Builder->GetGuided() != nullptr;
	if (!Builder->Build())
	{
		Say(Builder->GetProblem(), true);
		return;
	}
	if (bGuides)
	{
		Ears->Play(EKraterSound::Click);
		Say(TEXT("Köstebek yola çıktı"), false);
		return;
	}
	Ears->Play(EKraterSound::Build);
	const auto OnBelt = [this](double Along) { return Crew().Belt.Serves(Along); };
	switch (Machine)
	{
	case EKraterMachine::Belt: Say(TEXT("Bant kuruldu: üstündeki her makinenin yükünü fırına taşır"), false); break;
	case EKraterMachine::Shaker: Say(TEXT("Sarsıcı kuruldu: çatlattığı zemini hızlı kaz"), false); break;
	case EKraterMachine::Bore: Say(TEXT("Otomatik matkap kuruldu: kendi kazar, yükünü vinç ya da sen alırsın"), false); break;
	case EKraterMachine::Mole: Say(OnBelt(Crew().Moles.Last()->GetSpot().Along) ? TEXT("Köstebek bandın üstüne kuruldu. F: kazacağı yeri göster") : TEXT("Köstebek kuruldu. F: kazacağı yeri göster"), false); break;
	default: Say(OnBelt(Crew().Hoists.Last()->GetSpot().Along) ? TEXT("Kovalı vinç bandın üstüne kuruldu: yeni bant gerekmez") : TEXT("Kovalı vinç kuruldu: kovasının yanında kaz"), false);
	}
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
	if (bOn && IsOnlyVisiting()) // the host's game would not know of it, and pull them back
	{
		return;
	}
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	GetCharacterMovement()->MaxWalkSpeed = Tune.Walk * (bOn ? Tune.RunFactor : 1.f) * 100;
}

void AKraterDigger::SetJumping(bool bOn)
{
	if (bOn && GetCharacterMovement()->IsFalling() && IsOnlyVisiting())
	{
		return;
	}
	bJumping = bOn && !IsNetMode(NM_Client); // a friend jumps, and has no jetpack yet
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
	const bool bOwn = IsLocallyControlled();
	Lamp->SetVisibility(bOwn);
	if (!bOwn)
	{
		Tool->SetHiddenInGame(true, true); // shortcut: the others are not seen, until step 2 of docs/superpowers/specs/2026-12-25-coop-design.md
		return;
	}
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
			if (Open)
			{
				Ears->Play(EKraterSound::Coin);
			}
		}
	}
	if ((Shop == EKraterShop::Bench && !GetBenchInReach()) || (Shop == EKraterShop::Machines && !GetVendorInReach()))
	{
		LeaveShop();
	}
	const FVector Feet = GetActorLocation() - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	Builder->Look(Camera->GetComponentLocation(), GetControlRotation().Vector(), Ground->ToField(Feet), *Ground);
	const APlayerController* Player = Cast<APlayerController>(GetController());
	const bool bLeaning = Shop != EKraterShop::None || (Player && Player->PlayerCameraManager && Player->PlayerCameraManager->BlendTimeToGo > 0.15f);
	Away = FMath::FInterpConstantTo(Away, bLeaning ? 1.f : 0.f, DeltaSeconds, 4.f);
	Tool->SetHiddenInGame(Builder->IsBuilding() || Away >= 1, true);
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
	Tool->Work({ 1 - Cooldown / StrokeTime, bCutting, bDigging, bBounced, Hardness, CutAt, CutColour }, DeltaSeconds);
	Tool->AddRelativeLocation(FVector(0, 0, -70 * FMath::Square(Away)));
	Camera->ClearAdditiveOffset();
	Shaken = FMath::Max(0.f, Shaken - DeltaSeconds * 2);
	const float Swing = FMath::Square(Shaken) * 1.1f, Beat = GetWorld()->GetTimeSeconds();
	Camera->AddAdditiveOffset(FTransform(Tool->GetNod() + FRotator(Swing * FMath::Sin(Beat * 71), Swing * 0.5f * FMath::Sin(Beat * 53), Swing * 0.7f * FMath::Sin(Beat * 61))), 0);
	Sound(DeltaSeconds);
}

void AKraterDigger::Sound(float DeltaSeconds)
{
	Strain = FMath::FInterpTo(Strain, Hardness, DeltaSeconds, 6.f);
	const FKraterHum Hum = UKraterTool::Hum(Crew().Upgrades.Level[EKraterUpgrade::Tool], Tool->GetRun(), Strain);
	for (const EKraterSound Kind : { EKraterSound::Drill, EKraterSound::Laser, EKraterSound::Ion, EKraterSound::Gravity, EKraterSound::Singularity })
	{
		Ears->Run(Kind, Kind == Hum.Sound ? Hum.Volume : 0, Hum.Pitch);
	}
	Ears->Run(EKraterSound::Grind, Hum.Grind);

	const UCharacterMovementComponent* Movement = GetCharacterMovement();
	JetRun = FMath::FInterpTo(JetRun, bJumping && Movement->IsFalling() ? 1.f : 0.f, DeltaSeconds, 8.f);
	Ears->Run(EKraterSound::Jet, JetRun, 1 + 0.3f * JetRun);

	const float Speed = Movement->Velocity.Size2D() / 100;
	if (Movement->IsMovingOnGround() && Speed > 1)
	{
		Stride += Speed * DeltaSeconds;
		if (Stride > 1.1f + 0.19f * Speed) // longer steps when running
		{
			Stride = 0;
			Ears->Play(EKraterSound::Step, FMath::Clamp(Speed / 5.2f, 0.5f, 1.4f));
		}
	}

	const FKraterAir Air = FKraterAir::At(GetDepth());
	const float Light = Crew().GetDay().Light;
	Ears->Run(EKraterSound::Wind, Air.Wind * FMath::Lerp(0.45f, 1.f, Light)); // the air is still at night
	Ears->Run(EKraterSound::Night, Air.Wind * (1 - Light));
	Ears->Run(EKraterSound::Deep, Air.Deep);
	const float NewEcho = FMath::GridSnap(Air.Echo, 0.05f);
	if (NewEcho != Echo)
	{
		Echo = NewEcho;
		UGameplayStatics::ActivateReverbEffect(this, Cave, TEXT("Krater"), 0, Echo, 0.4f);
	}
}

void AKraterDigger::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	const float Speed = -GetCharacterMovement()->Velocity.Z / 100;
	if (Speed > 3 && IsLocallyControlled()) // not every bump in the ground
	{
		Ears->Play(EKraterSound::Land, FMath::GetMappedRangeValueClamped(FVector2f(3, 14), FVector2f(0.35f, 1.2f), Speed));
	}
}

void AKraterDigger::SetVolume(float NewVolume, bool bSilent)
{
	Volume = FMath::Clamp(NewVolume, 0.f, 1.f);
	bMuted = bSilent;
	if (FAudioDeviceHandle Device = GetWorld()->GetAudioDevice())
	{
		Device->SetTransientPrimaryVolume(bMuted ? 0 : Volume);
	}
}

void AKraterDigger::ChangeVolume(float Step)
{
	SetVolume(Volume + Step, Step == 0 && !bMuted);
	if (Step != 0)
	{
		GConfig->SetFloat(TEXT("Krater"), TEXT("Volume"), Volume, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
	Say(bMuted ? FString(TEXT("Ses kapalı")) : FString::Printf(TEXT("Ses %%%d"), FMath::RoundToInt32(Volume * 100)), false);
}

bool AKraterDigger::Answer(bool bBought, EKraterSound Yes)
{
	Ears->Play(bBought ? Yes : EKraterSound::No);
	return bBought;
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
	const bool bSuper = Crew().bCheat[EKraterCheat::Tool] != 0;
	Cooldown = StrokeTime = bSuper ? Tune.CheatToolTime : Tune.ToolTime.IsEmpty() ? 0.5f : Tune.ToolTime[FMath::Min(Level, Tune.ToolTime.Num()) - 1];
	const double Room = GetBagCap() - Bag.Kg;
	if (Room <= 0.5)
	{
		Say(TEXT("Çanta dolu: fırına boşalt"), true);
		return;
	}
	FKraterBite Cut;
	Cut.Radius = bSuper ? Tune.CheatToolRadius : Crew().Give(EKraterUpgrade::Tool);
	Cut.Center = Hit + Way * Cut.Radius * Tune.BiteSink;
	Cut.MaxLayer = bSuper ? int32(EKraterLayer::VoidGlass) : FKraterUpgrades::Breaks(Level, Tune);
	bCutting = true;
	CutAt = Ground->GetActorTransform().TransformPosition(Hit * 100);
	Hardness = FMath::Min(1.f, float(Ground->GetField().LayerAt(Hit)) / FMath::Max(1, Cut.MaxLayer));
	CutColour = Ground->GetColour(Hit);
	const FVector Out = Ground->GetSlope(Hit); // before the bite changes it
	const FKraterBiteResult Result = Ground->Dig(Cut);
	const bool bNothing = Result.Volume < 0.03 && Result.Crystals.IsEmpty();
	bBounced = bNothing;
	const float Amount = FMath::Min(1.0, Result.Volume * 5) * FMath::Clamp(StrokeTime / 0.4f, 0.35f, 1.f); // a fast tool throws out less with each bite
	Ground->GetDust()->Spray.Burst(CutAt, (Out - Way * 0.5).GetSafeNormal(), CutColour, Amount);
	if (UKraterTool::IsShovel(Level))
	{
		Ears->Play(bNothing && Result.BlockedLayer != INDEX_NONE ? EKraterSound::Clank : EKraterSound::Dig);
	}
	if (bNothing)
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
		const int32 Kind = Ground->GetField().GetCrystals()[Result.Crystals.Last()].Kind;
		Say(KraterCrystalNames[Kind], false);
		constexpr float Notes[] = { 0, 2, 4, 7, 9 }; // the dearer the higher
		Ears->Play(EKraterSound::Crystal, 1, FMath::Pow(2.f, Notes[Kind] / 12));
	}
}

void AKraterDigger::Say(const FString& Line, bool bBad, float Seconds)
{
	if (bBad && Notice != Line)
	{
		Ears->Play(EKraterSound::No);
	}
	Notice = Line;
	bNoticeBad = bBad;
	NoticeTime = Seconds;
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
	return Crew().bCheat[EKraterCheat::Bag] ? UE_BIG_NUMBER : Crew().Give(EKraterUpgrade::Bag);
}

void AKraterDigger::Use()
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	if (GetFurnaceInReach())
	{
		if (Bag.Kg > 0 && Selling <= 0)
		{
			Ears->Play(EKraterSound::Pour);
		}
		Selling = Bag.Kg > 0 ? FMath::Max<double>(Tune.SellSpeed, Bag.Kg / Tune.SellTime) : 0;
	}
	else if (GetBenchInReach())
	{
		StepUp(EKraterShop::Bench);
	}
	else if (GetVendorInReach())
	{
		StepUp(EKraterShop::Machines);
	}
	else if (AKraterHoist* Hoist = GetHopperInReach())
	{
		TakeFrom(Hoist->GetHopper());
	}
	else if (AKraterMole* Mole = GetMoleInReach())
	{
		TakeFrom(Mole->GetHopper());
	}
	else if (AKraterBore* Bore = GetBoreInReach())
	{
		TakeFrom(Bore->GetLoad());
	}
}

void AKraterDigger::StepUp(EKraterShop To)
{
	Shop = To;
	Ears->Play(EKraterSound::Click);
	SetDigging(false);
	Builder->PutAway();
	APlayerController* Player = Cast<APlayerController>(GetController());
	if (AKraterTablet* Tablet = GetTablet(Shop); Tablet && Player)
	{
		Tablet->LeanIn(Player);
	}
}

void AKraterDigger::TakeFrom(FKraterLoad& Store)
{
	const double Room = GetBagCap() - Bag.Kg;
	if (Room < 1)
	{
		Say(TEXT("Çanta dolu: fırına boşalt"), true);
		return;
	}
	if (Store.Kg > 0)
	{
		Ears->Play(EKraterSound::Pour);
	}
	Bag.Add(Store.Take(Room));
}

AKraterTablet* AKraterDigger::GetTablet(EKraterShop At) const
{
	return At == EKraterShop::Machines ? Vendor->GetTablet() : At == EKraterShop::Bench ? Bench->GetTablet() : nullptr;
}

void AKraterDigger::LeaveShop()
{
	APlayerController* Player = Cast<APlayerController>(GetController());
	if (AKraterTablet* Tablet = GetTablet(Shop); Tablet && Player)
	{
		Tablet->LeanOut(Player);
	}
	Shop = EKraterShop::None;
	Ears->Play(EKraterSound::Click);
	if (BoughtMachine != INDEX_NONE)
	{
		// A belt goes to a hopper: the machine that was bought with it has to stand first
		const bool bWaits = BoughtMachine == EKraterMachine::Belt && Crew().GetHoppersWithoutBelt() == 0;
		const int32* Held = Crew().Stock.Held;
		Builder->Take(bWaits && Held[EKraterMachine::Hoist] > 0 ? int32(EKraterMachine::Hoist) : bWaits && Held[EKraterMachine::Mole] > 0 ? int32(EKraterMachine::Mole) : BoughtMachine);
	}
	BoughtMachine = INDEX_NONE;
}

void AKraterDigger::TakeDown()
{
	if (Builder->IsBuilding())
	{
		return;
	}
	AKraterHoist* Hoist = GetHopperInReach();
	AKraterMole* Mole = GetMoleInReach();
	if (!Hoist && !Mole)
	{
		AKraterRig* Rig = GetRigInReach();
		if (AKraterBore* Bore = Cast<AKraterBore>(Rig))
		{
			Crew().Bores.Remove(Bore);
			Crew().Stock.Held[EKraterMachine::Bore]++;
			Clear(Bore->GetLoad(), TEXT("Otomatik matkap söküldü: 4 ile yeniden kur"));
		}
		else if (AKraterShaker* Shaker = Cast<AKraterShaker>(Rig))
		{
			Crew().Shakers.Remove(Shaker);
			Crew().Stock.Held[EKraterMachine::Shaker]++;
			Clear({}, TEXT("Sarsıcı söküldü: 4 ile yeniden kur"));
		}
		if (Rig)
		{
			Rig->Destroy();
		}
		return;
	}
	const double Along = Hoist ? Hoist->GetSpot().Along : Mole->GetSpot().Along;
	const FString Name = Hoist ? TEXT("Kovalı vinç") : TEXT("Köstebek");
	FKraterLoad Left = Hoist ? Hoist->TakeAll() : Mole->TakeAll();
	Crew().Stock.Held[Hoist ? EKraterMachine::Hoist : EKraterMachine::Mole]++;
	if (Hoist)
	{
		Crew().Hoists.Remove(Hoist);
		Hoist->Destroy();
	}
	else
	{
		Crew().Moles.Remove(Mole);
		Mole->Destroy();
	}
	const int32 Side = FKraterBelts::SideOf(Along);
	TArray<double> Others;
	for (const FKraterRimHopper& Other : Crew().GetHoppers())
	{
		if (FKraterBelts::SideOf(Other.Along) == Side)
		{
			Others.Add(FKraterBelts::WayOf(Other.Along));
		}
	}
	const int32 Belts = Crew().Belt.Lines[Side].TakeUp(Others, Left);
	Crew().Stock.Held[EKraterMachine::Belt] += Belts;
	Clear(Left, Name + (Belts > 0 ? TEXT(" ve boş kalan bandı söküldü: 4 ile yeniden kur") : TEXT(" söküldü: 4 ile yeniden kur")));
}

void AKraterDigger::Clear(const FKraterLoad& Left, const FString& Line)
{
	if (Left.Kg > 0 && Furnace)
	{
		Furnace->Burn(Left);
	}
	Ears->Play(EKraterSound::Build, 0.8f, 0.85f);
	Say(Line, false);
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

AKraterMole* AKraterDigger::GetMoleInReach() const
{
	const TObjectPtr<AKraterMole>* Found = Crew().Moles.FindByPredicate([this](const AKraterMole* Mole) { return Mole->IsInReach(GetActorLocation()); });
	return Found ? Found->Get() : nullptr;
}

AKraterShaker* AKraterDigger::GetShakerInReach() const
{
	const TObjectPtr<AKraterShaker>* Found = Crew().Shakers.FindByPredicate([this](const AKraterShaker* Shaker) { return Shaker->IsInReach(GetActorLocation()); });
	return Found ? Found->Get() : nullptr;
}

AKraterBore* AKraterDigger::GetBoreInReach() const
{
	const TObjectPtr<AKraterBore>* Found = Crew().Bores.FindByPredicate([this](const AKraterBore* Bore) { return Bore->IsInReach(GetActorLocation()); });
	return Found ? Found->Get() : nullptr;
}

AKraterRig* AKraterDigger::GetRigInReach() const
{
	AKraterShaker* Shaker = GetShakerInReach();
	AKraterBore* Bore = GetBoreInReach();
	const bool bShaker = Shaker && (!Bore || Shaker->GetCarrier() == Bore || GetSquaredDistanceTo(Shaker) < GetSquaredDistanceTo(Bore));
	return bShaker ? static_cast<AKraterRig*>(Shaker) : Bore;
}

bool AKraterDigger::IsUnderHoist() const
{
	return Crew().Hoists.ContainsByPredicate([this](const AKraterHoist* Hoist) { return Hoist->Reaches(GetActorLocation()); });
}

bool AKraterDigger::Buy(int32 Kind)
{
	const EKraterShop Sells = Kind >= EKraterUpgrade::Hoist ? EKraterShop::Machines : EKraterShop::Bench;
	return Answer(Shop == Sells && Crew().Upgrades.Buy(Kind, Crew().Purse(), *GetDefault<UKraterTuning>()), EKraterSound::Buy);
}

bool AKraterDigger::BuyMachine(int32 Machine)
{
	const bool bUseful = Machine != EKraterMachine::Belt || Crew().HasUseForBelt();
	if (!Answer(Shop == EKraterShop::Machines && bUseful && Crew().Stock.Buy(Machine, Crew().Purse(), *GetDefault<UKraterTuning>()), EKraterSound::Sale))
	{
		return false;
	}
	BoughtMachine = Crew().Stock.Held[Machine] > 0 ? Machine : BoughtMachine;
	return true;
}

void AKraterDigger::Tap()
{
	Ears->Play(EKraterSound::Click, 0.6f, 1.25f);
}

float AKraterDigger::GetDepth() const
{
	return Ground ? FMath::Max(0.0, -Ground->ToField(GetActorLocation() - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight())).Z) : 0;
}

int32 AKraterDigger::GetLayer() const
{
	return Ground ? Ground->GetField().LayerAt(Ground->ToField(GetActorLocation() - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 20))) : 0;
}
