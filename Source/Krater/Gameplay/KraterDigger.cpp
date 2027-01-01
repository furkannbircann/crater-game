#include "KraterDigger.h"
#include "KraterCatcher.h"
#include "KraterDust.h"
#include "KraterBench.h"
#include "KraterBore.h"
#include "KraterBridge.h"
#include "KraterBuilder.h"
#include "KraterCore.h"
#include "KraterFurnace.h"
#include "KraterGameState.h"
#include "GameFramework/PlayerState.h"
#include "KraterGate.h"
#include "KraterGearShop.h"
#include "KraterGround.h"
#include "KraterHoist.h"
#include "KraterHUD.h"
#include "KraterLaser.h"
#include "KraterLight.h"
#include "KraterMaze.h"
#include "KraterArm.h"
#include "KraterGiantHand.h"
#include "KraterMoonGate.h"
#include "KraterMoonGround.h"
#include "KraterVeins.h"
#include "KraterMoonPlace.h"
#include "KraterMole.h"
#include "KraterNest.h"
#include "KraterMovement.h"
#include "KraterLumps.h"
#include "KraterRobot.h"
#include "Krater.h"
#include "KraterOpening.h"
#include "KraterDance.h"
#include "KraterScanner.h"
#include "KraterShaker.h"
#include "KraterSpeaker.h"
#include "KraterStage.h"
#include "KraterStation.h"
#include "KraterTablet.h"
#include "KraterTool.h"
#include "KraterTuning.h"
#include "KraterVendor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Components/SpotLightComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "AudioDevice.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/ReverbEffect.h"

namespace
{
	/** Seconds that the others see somebody dig on without word of another stroke. */
	constexpr float Quiet = 0.25f;
	/** Seconds that the word of a machine just bought may take to a friend's game. */
	constexpr float WordTime = 2;
	/** Where the hose and the cable go in on their left side, the other way round on their right: into the robot's back, from its chest, or beside the player's own hips. */
	const FVector RobotPort(-25.3, 18.5, -14), OwnPort(-10, 34, -30);
	/** How many steps of a mole's tunnels go into one message, about 10 KB, and the seconds until a friend's game asks for more. */
	constexpr int32 TunnelPiece = 256;
	constexpr float TunnelsAgain = 0.5f;
	/** Centimetres from the middle of the body up to the eye. */
	constexpr double EyeHeight = 72;
}

static const FVector CameraLampOffset(-30, -10, 22);

AKraterDigger::AKraterDigger(const FObjectInitializer& Initializer) : Super(Initializer.SetDefaultSubobjectClass<UKraterMovement>(ACharacter::CharacterMovementComponentName))
{
	PrimaryActorTick.bCanEverTick = true;
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	GetCapsuleComponent()->InitCapsuleSize(Tune.BodyRadius * 100, 88.f);

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(FVector(0, 0, EyeHeight));
	Camera->bUsePawnControlRotation = true;
	Camera->FieldOfView = Tune.ViewAngle;
	Camera->bEnableFirstPersonScale = true; // the tool is drawn nearer than it is, so it does not sink into the wall
	Camera->FirstPersonScale = 0.4f;

	Lamp = CreateDefaultSubobject<USpotLightComponent>(TEXT("Lamp"));
	Lamp->SetupAttachment(Camera);
	Lamp->SetRelativeLocation(CameraLampOffset); // behind the eye, so it lights the tool too, and beside it: from the eye itself no bump of the ground would have a dark side
	Lamp->SetCastShadows(false); // beside the eye they hide nothing, and show only as thin cracks between voxels
	// Real falloff would burn out the wall in front of the face and leave the far one black
	Lamp->bUseInverseSquaredFalloff = false;
	Lamp->LightFalloffExponent = 4.f;
	Lamp->SetSpecularScale(0.25f);
	Lamp->SetIntensity(Tune.LampBrightness);
	Lamp->SetLightColor(FLinearColor(1.f, 0.9f, 0.76f));
	Lamp->SetOuterConeAngle(52.f);
	Lamp->SetInnerConeAngle(4.f);
	Lamp->SetAttenuationRadius(2600.f);

	Tool = CreateDefaultSubobject<UKraterTool>(TEXT("Tool"));
	Tool->SetupAttachment(Camera);
	Builder = CreateDefaultSubobject<UKraterBuilder>(TEXT("Builder"));
	Scanner = CreateDefaultSubobject<UKraterScanner>(TEXT("Scanner"));
	Ears = CreateDefaultSubobject<UKraterSpeaker>(TEXT("Ears"));
	Ears->SetupAttachment(Camera);

	GetMesh()->SetRelativeLocation(FVector(0, 0, -88)); // the engine moves this one evenly for the others
	Robot = CreateDefaultSubobject<UKraterRobot>(TEXT("Robot"));
	Robot->SetupAttachment(GetMesh());
	Robot->AddTickPrerequisiteActor(this);
	Robot->AddTickPrerequisiteComponent(GetCharacterMovement());
	GetReplicatedMovement_Mutable().RotationQuantizationLevel = ERotatorQuantization::ShortComponents; // in steps of a whole degree a friend would shake where up is not the world's
	bAlwaysRelevant = true; // the star labyrinth is far beside the pit, and the friends in both still belong together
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
	Ground = AKraterGround::InCamp(*this);
	Moon = AKraterMoonGround::Of(*this);
	Furnace = Cast<AKraterFurnace>(UGameplayStatics::GetActorOfClass(this, AKraterFurnace::StaticClass()));
	Bench = Cast<AKraterBench>(UGameplayStatics::GetActorOfClass(this, AKraterBench::StaticClass()));
	Vendor = Cast<AKraterVendor>(UGameplayStatics::GetActorOfClass(this, AKraterVendor::StaticClass()));
	GearShop = Cast<AKraterGearShop>(UGameplayStatics::GetActorOfClass(this, AKraterGearShop::StaticClass()));
	Maze = Cast<AKraterMaze>(UGameplayStatics::GetActorOfClass(this, AKraterMaze::StaticClass()));
	Core = Cast<AKraterCore>(UGameplayStatics::GetActorOfClass(this, AKraterCore::StaticClass()));
	MoonGate = Cast<AKraterMoonGate>(UGameplayStatics::GetActorOfClass(this, AKraterMoonGate::StaticClass()));
	for (TActorIterator<AKraterStation> It(GetWorld()); It; ++It)
	{
		Stations[It->GetKind()] = *It;
	}
}

void AKraterDigger::SetBase(FMovementBaseInterfaceData* NewBase, const FName BoneName, bool bNotifyActor)
{
	Super::SetBase(static_cast<FMovementBaseInterfaceData*>(nullptr), NAME_None, bNotifyActor);
}

void AKraterDigger::PawnClientRestart()
{
	Super::PawnClientRestart();
	const APlayerController* Player = Cast<APlayerController>(GetController());
	if (!Player || !Keys)
	{
		return;
	}
	Options = FKraterOptions::Load(*GetDefault<UKraterTuning>());
	ApplyOptions();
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
		if (GetTurned() != INDEX_NONE)
		{
			Use();
		}
		else if (Builder->IsBuilding())
		{
			Build();
		}
		else
		{
			SetDigging(true);
		}
	});
	Input->BindActionValueLambda(UseAction, ETriggerEvent::Started, [this](const FInputActionValue&) { Use(); });
	Input->BindActionValueLambda(UseAction, ETriggerEvent::Completed, [this](const FInputActionValue&)
	{
		if (bMending)
		{
			bMending = false;
			ServerMend(nullptr, false);
		}
	});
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
	UInputAction* Wheel = Action(EInputActionValueType::Boolean);
	Keys->MapKey(Wheel, EKeys::B);
	Input->BindActionValueLambda(Wheel, ETriggerEvent::Started, [this](const FInputActionValue&)
	{
		bDanceWheel = Shop == EKraterShop::None && !Builder->IsBuilding() && GetTurned() == INDEX_NONE
			&& !IsCarrying() && !IsOnMoon() && !IsInMaze() && !Fuel.IsOut();
		DanceCursor = FVector2D::ZeroVector;
	});
	Input->BindActionValueLambda(Wheel, ETriggerEvent::Completed, [this](const FInputActionValue&)
	{
		if (!bDanceWheel) { return; }
		bDanceWheel = false;
		const int32 Selected = KraterDance::Selection(DanceCursor);
		if (Selected != INDEX_NONE || bDanceView) { ServerDance(Selected); }
	});
	OnPress({ EKeys::G }, [this]
	{
		if (!Builder->IsBuilding() && Shop == EKraterShop::None && !IsCarrying() && GetTurned() == INDEX_NONE)
		{
			ServerSwarm(Camera->GetForwardVector());
		}
	});
	OnPress({ EKeys::Two, EKeys::Q }, [this] { Scan(); });
	OnPress({ EKeys::Three }, [this] // from one kind to the other, if there are both
	{
		const bool bMirror = Crew().Gear.Held[EKraterGear::Mirror] > 0 && (Builder->GetGear() == EKraterGear::Lamp || Crew().Gear.Held[EKraterGear::Lamp] <= 0);
		TakeGear(bMirror ? EKraterGear::Mirror : EKraterGear::Lamp);
	});
	OnPress({ EKeys::Four }, [this] { Builder->Take(); });
	OnPress({ EKeys::One, EKeys::RightMouseButton }, [this]
	{
		Builder->PutAway();
		if (GetTurned() != INDEX_NONE)
		{
			Use();
		}
	});
	OnPress({ EKeys::R }, [this] { Swing(); });
	OnPress({ EKeys::X }, [this] { TakeDown(); });
	OnPress({ EKeys::T }, [this] { SwitchLamp(); });
	OnPress({ EKeys::F }, [this]
	{
		const APlayerController* Player = Cast<APlayerController>(GetController());
		if (Player && (Player->IsInputKeyDown(EKeys::LeftControl) || Player->IsInputKeyDown(EKeys::RightControl)))
		{
			if (AKraterHUD* Screen = Player->GetHUD<AKraterHUD>())
			{
				Screen->SwitchPace();
			}
		}
		else if (Builder->Guide())
		{
			SetDigging(false);
			Ears->Play(EKraterSound::Click);
		}
		else if (Crew().Stock.Owned[EKraterMachine::Mole] > 0)
		{
			Say(TEXT("Önce köstebeğin istasyonunu kur"), true);
		}
	});
	OnPress({ EKeys::Tab }, [this]
	{
		const APlayerController* Player = Cast<APlayerController>(GetController());
		if (Shop == EKraterShop::None && Player && !Player->IsInputKeyDown(EKeys::LeftShift)) // with Shift it is Steam's own
		{
			StepUp(EKraterShop::Friends);
		}
	});
	OnPress({ EKeys::Escape, EKeys::Gamepad_Special_Right }, [this]
	{
		if (Shop == EKraterShop::None)
		{
			StepUp(EKraterShop::Menu);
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
	if (!Builder->GetProblem().IsEmpty())
	{
		Say(Builder->GetProblem(), true);
		return;
	}
	if (Builder->GetGear() != INDEX_NONE)
	{
		ServerHang(uint8(Builder->GetGear()), Camera->GetComponentLocation(), Sight.Vector()); // the next one stays in the hand
		return;
	}
	const int32 Machine = Builder->GetInHand();
	const bool bFirst = Builder->WantsCamp();
	AKraterMole* Mole = Builder->GetGuided();
	AKraterBore* Moved = Builder->GetMoved();
	Builder->PutAway();
	if (Moved)
	{
		ServerMoveBore(Moved, Camera->GetComponentLocation(), Sight.Vector());
	}
	if (Mole)
	{
		Ears->Play(EKraterSound::Click);
		ServerSend(Mole, Builder->GetTarget());
	}
	else if (Machine != INDEX_NONE)
	{
		ServerBuild(Machine, Builder->GetSide(), Camera->GetComponentLocation(), Sight.Vector());
		if (bFirst)
		{
			Builder->Take(Machine); // its other ring
		}
	}
}

bool AKraterDigger::CanMove(const AKraterBore& Bore) const
{
	return Crew().Nests.ContainsByPredicate([](const AKraterNest* Nest) { return !Nest->IsBroken(); }) && !Bore.IsBroken() && Bore.IsStuck() && !Bore.IsHeld() && FKraterNestWork::IsOpen(Ground->GetField(), Bore.GetStand().Foot);
}

void AKraterDigger::ServerMoveBore_Implementation(AKraterBore* Bore, FVector_NetQuantize10 Eye, FVector_NetQuantizeNormal Way)
{
	const FString Problem = FVector::Dist(Eye, Camera->GetComponentLocation()) >= GetDefault<UKraterTuning>()->FriendLeash * 100 ? TEXT("Buradan taşınamadı: bir daha dene")
		: !IsValid(Bore) || !CanMove(*Bore) ? TEXT("Bu matkap artık taşınamıyor")
		: *Builder->MoveTo(*Bore, Eye, Way.GetSafeNormal(UE_SMALL_NUMBER, FVector::DownVector), GetFeet(), *Ground);
	ClientTell(Problem.IsEmpty() ? TEXT("Dron matkabı almaya geliyor") : Problem, !Problem.IsEmpty());
}

const TCHAR* AKraterDigger::GetCampProblem(const FVector& Place) const
{
	if (const TCHAR* Reason = Crew().GetSite().CampProblem(Place))
	{
		return Reason;
	}
	const FTransform Foot(FRotator(0, Place.Z - 90, 0), FVector(Place.X, Place.Y, 0) * 100); // its front looks along Y
	for (const double Out : { 0.0, FKraterGateWork::Before * 100 })
	{
		const FVector At = Foot.TransformPosition(FVector(0, Out, 90));
		if ((Bench && Bench->IsInReach(At)) || (Vendor && Vendor->IsInReach(At)) || (GearShop && GearShop->IsInReach(At)) || (Core && Core->IsStandInReach(At)) || FVector::Dist2D(At, AKraterMoonGate::GetFoot(AKraterMoonGate::InCamp).GetLocation()) < 380)
		{
			return TEXT("Dükkânların ve sunağın önünü kapatma");
		}
	}
	FCollisionQueryParams Others(NAME_None, false, Ground);
	for (TActorIterator<AKraterDigger> It(GetWorld()); It; ++It)
	{
		Others.AddIgnoredActor(*It); // they step aside
	}
	const auto IsFree = [&](const FVector& At, const FVector& Half) { return !GetWorld()->OverlapBlockingTestByChannel(Foot.TransformPosition(At), Foot.GetRotation(), ECC_Pawn, FCollisionShape::MakeBox(Half), Others); };
	const bool bFree = IsFree(FVector(0, 0, 140), FVector(125, 50, 110)) && IsFree(FVector(0, 150, 110), FVector(60, 80, 90)) && IsFree(FVector(0, -110, 110), FVector(50, 50, 90)); // in it, before it and behind it
	return bFree ? nullptr : TEXT("Burada bir şey var: geçit sığmıyor");
}

void AKraterDigger::ServerBuild_Implementation(int32 Machine, int32 Side, FVector_NetQuantize10 Eye, FVector_NetQuantizeNormal Way)
{
	if (Machine < 0 || Machine >= EKraterMachine::Count)
	{
		return;
	}
	const FString Problem = FVector::Dist(Eye, Camera->GetComponentLocation()) >= GetDefault<UKraterTuning>()->FriendLeash * 100 ? TEXT("Buradan kurulamadı: bir daha dene")
		: Crew().Stock.Held[Machine] <= 0 ? TEXT("Bu makine az önce kuruldu")
		: *Builder->BuildAt(Machine, Side, Eye, Way.GetSafeNormal(UE_SMALL_NUMBER, FVector::DownVector), GetFeet(), *Ground);
	if (!Problem.IsEmpty())
	{
		ClientTell(Problem, true);
		return;
	}
	MulticastPlay(uint8(EKraterSound::Build), 1, 1);
	const auto OnBelt = [this](double Along) { return Crew().Belt.Serves(Along); };
	switch (Machine)
	{
	case EKraterMachine::Belt: ClientTell(TEXT("Bant kuruldu: üstündeki her makinenin yükünü fırına taşır"), false); break;
	case EKraterMachine::Shaker: ClientTell(TEXT("Sarsıcı kuruldu: çatlattığı zemini hızlı kaz"), false); break;
	case EKraterMachine::Bore: ClientTell(TEXT("Otomatik matkap kuruldu: kendi kazar, yükünü vinç ya da sen alırsın"), false); break;
	case EKraterMachine::Gate: ClientTell(Crew().GetHalfGate() ? TEXT("Geçidin ilk ucu kuruldu: şimdi çukura in, öbür ucunu kur") : TEXT("Geçit kuruldu: iki ucu da hazır. E: aç"), false); break;
	case EKraterMachine::Bridge: ClientTell(OnBelt(Crew().Hoists.Last()->GetSpot().Along) ? TEXT("Köprü vinci bandın üstüne kuruldu. Kovası kumanda direğinden ilerler") : TEXT("Köprü vinci kuruldu. Kovası kumanda direğinden ilerler"), false); break;
	case EKraterMachine::Nest: ClientTell(TEXT("Dron yuvası kuruldu: vincin uzanmadığı matkapların ve bantsız haznelerin yükünü fırına uçurur"), false); break;
	case EKraterMachine::Catcher: ClientTell(TEXT("Asteroit yakalayıcı kuruldu: gökten taş çeker, haznesini dronlar ya da sen boşaltırsın"), false); break;
	case EKraterMachine::Laser: ClientTell(TEXT("Yörünge lazeri kuruldu: uydu geliyor, dairenin dışına çık"), false); break;
	case EKraterMachine::Mole: ClientTell(OnBelt(Crew().Moles.Last()->GetSpot().Along) ? TEXT("Köstebek bandın üstüne kuruldu. F: kazacağı yeri göster") : TEXT("Köstebek kuruldu. F: kazacağı yeri göster"), false); break;
	default: ClientTell(OnBelt(Crew().Hoists.Last()->GetSpot().Along) ? TEXT("Kovalı vinç bandın üstüne kuruldu: yeni bant gerekmez") : TEXT("Kovalı vinç kuruldu: kovasının yanında kaz"), false);
	}
}

void AKraterDigger::TakeGear(int32 Gear)
{
	Builder->TakeGear(Gear);
	if (!Builder->IsBuilding())
	{
		Say(TEXT("Fener kalmadı: gereç dükkânından al"), true);
	}
}

void AKraterDigger::ServerHang_Implementation(uint8 Gear, FVector_NetQuantize10 Eye, FVector_NetQuantizeNormal Way)
{
	if (Gear >= EKraterGear::Count)
	{
		return;
	}
	FKraterLamp New;
	const TCHAR* Problem = FVector::Dist(Eye, Camera->GetComponentLocation()) >= GetDefault<UKraterTuning>()->FriendLeash * 100 ? TEXT("Buradan takılamadı: bir daha dene")
		: Builder->PlanGear(Gear, Eye, Way.GetSafeNormal(UE_SMALL_NUMBER, FVector::DownVector), *Ground, New);
	if (!*Problem)
	{
		Gear == EKraterGear::Mirror ? Crew().Gear.PutUp(New) : Crew().Gear.Hang(New);
		MulticastPlay(uint8(Gear == EKraterGear::Mirror ? EKraterSound::Build : EKraterSound::LampOn), 1, 1);
	}
	Settle(Problem);
}

int32 AKraterDigger::GetMirrorInSight() const
{
	return Ground && !IsOnMoon() ? Crew().Gear.FindMirror(Ground->GetField(), Ground->ToField(Camera->GetComponentLocation()), Sight.Vector(), *GetDefault<UKraterTuning>()) : INDEX_NONE;
}

int32 AKraterDigger::GetTurned() const
{
	return Crew().Gear.Mirrors.IndexOfByPredicate([this](const FKraterMirror& One) { return One.Hand == this; });
}

FKraterMirror* AKraterDigger::FindMirrorAt(const FVector& Place) const
{
	return Crew().Gear.Mirrors.FindByPredicate([&Place](const FKraterMirror& One) { return FVector::Dist(One.Place, Place) < 0.1; });
}

void AKraterDigger::ServerTakeMirror_Implementation(FVector_NetQuantize100 Place)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const FKraterMirror* Found = FindMirrorAt(Place);
	const TCHAR* Problem = !Found ? TEXT("Bu ayna az önce söküldü")
		: IsValid(Found->Hand) && Found->Hand != this ? TEXT("Bu aynayı arkadaşın çeviriyor")
		: FVector::Dist(Ground->ToField(Camera->GetComponentLocation()), Found->GetGlass()) >= Tune.MirrorReach + Tune.FriendLeash ? TEXT("Daha yakına gel") : TEXT("");
	if (!*Problem)
	{
		Crew().Gear.TakeUp(int32(Found - Crew().Gear.Mirrors.GetData()));
		MulticastPlay(uint8(EKraterSound::Clank), 0.8f, 1);
	}
	Settle(Problem);
}

void AKraterDigger::ServerTurn_Implementation(FVector_NetQuantize100 Place, bool bOn, FVector_NetQuantizeNormal Way)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FKraterMirror* Found = FindMirrorAt(Place);
	const TCHAR* Problem = !Found ? TEXT("Bu ayna az önce söküldü")
		: IsValid(Found->Hand) && Found->Hand != this ? TEXT("Bu aynayı arkadaşın çeviriyor")
		: bOn && FVector::Dist(Ground->ToField(Camera->GetComponentLocation()), Found->GetGlass()) >= Tune.MirrorReach + Tune.FriendLeash ? TEXT("Daha yakına gel") : TEXT("");
	if (!*Problem && bOn)
	{
		if (const int32 Other = GetTurned(); Other != INDEX_NONE)
		{
			Crew().Gear.Mirrors[Other].Hand = nullptr; // one at a time
		}
		Found->Hand = this;
	}
	else if (!*Problem && Found->Hand == this)
	{
		Found->Way = Way.GetSafeNormal(UE_SMALL_NUMBER, Found->Out);
		Found->Hand = nullptr;
	}
	Settle(Problem);
}

void AKraterDigger::ServerPoint_Implementation(FVector_NetQuantizeNormal Way)
{
	if (const int32 Which = GetTurned(); Which != INDEX_NONE)
	{
		Crew().Gear.Mirrors[Which].Way = Way.GetSafeNormal(UE_SMALL_NUMBER, Crew().Gear.Mirrors[Which].Out);
		Crew().ForceNetUpdate();
	}
}

void AKraterDigger::WatchMirror()
{
	const int32 Which = HasAuthority() && Ground ? GetTurned() : INDEX_NONE;
	if (Which == INDEX_NONE)
	{
		return;
	}
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FKraterMirror& Mirror = Crew().Gear.Mirrors[Which];
	if (IsInMaze() || IsOnMoon() || IsCarrying() || Fuel.IsOut() || FVector::Dist(Ground->ToField(Camera->GetComponentLocation()), Mirror.GetGlass()) > Tune.MirrorReach + Tune.FriendLeash)
	{
		Mirror.Hand = nullptr;
		Crew().ForceNetUpdate();
	}
}

void AKraterDigger::Turn(float DeltaSeconds)
{
	const int32 Which = GetTurned();
	if (Which == INDEX_NONE)
	{
		bLetsGo = false;
		TurnTo = INDEX_NONE;
		return;
	}
	if (bLetsGo) // the host has not heard of it yet
	{
		return;
	}
	Builder->PutAway();
	SetDigging(false);
	const TArray<FKraterMirror>& Mirrors = Crew().Gear.Mirrors;
	const int32 Was = TurnTo;
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const double Now = Crew().GetServerWorldTimeSeconds();
	const bool bOpen = Crew().Seal.GetOpening(Now, Tune) > 0;
	const FVector Way = FKraterLight::Aim(Ground->GetField(), Mirrors, Which, Ground->ToField(Camera->GetComponentLocation()), Sight.Vector(), bOpen ? FKraterLight::SkyReach : Tune.LightReach, TurnTo, Crew().Seal.State != FKraterSealWork::Away ? Crew().Seal.GetPlace(Ground->GetField()) : TOptional<FVector>(),
		bOpen ? Crew().Giant.GetTarget(Now, Tune) : TOptional<FVector>());
	if (TurnTo != Was && TurnTo != INDEX_NONE)
	{
		Ears->Play(EKraterSound::Click, 0.6f, 1.5f);
	}
	TurnWay = Way;
	UntilWord -= DeltaSeconds;
	if (UntilWord <= 0 && !Mirrors[Which].Way.Equals(Way, 1e-4))
	{
		UntilWord = 0.05f;
		ServerPoint(Way);
	}
}

int32 AKraterDigger::GetLampInSight() const
{
	return Ground ? Crew().Gear.FindLamp(Ground->GetField(), Ground->ToField(Camera->GetComponentLocation()), Sight.Vector(), *GetDefault<UKraterTuning>()) : INDEX_NONE;
}

void AKraterDigger::ServerTakeLamp_Implementation(FVector_NetQuantize100 Place)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const int32 Found = Crew().Gear.Lamps.IndexOfByPredicate([&Place](const FKraterLamp& One) { return FVector::Dist(One.Place, Place) < 0.1; });
	const TCHAR* Problem = Found == INDEX_NONE ? TEXT("Bu fener az önce söküldü")
		: FVector::Dist(Ground->ToField(Camera->GetComponentLocation()), Place) >= Tune.LampReach + Tune.FriendLeash ? TEXT("Daha yakına gel") : TEXT("");
	if (!*Problem)
	{
		Crew().Gear.TakeOff(Found);
		MulticastPlay(uint8(EKraterSound::LampOff), 1, 1);
	}
	Settle(Problem);
}

void AKraterDigger::Scan()
{
	if (IsInMaze())
	{
		const TOptional<FKraterMazeShape::FSpot> Spot = Maze->Find(GetActorLocation());
		if (Maze->GetWait() > 0)
		{
			Say(FString::Printf(TEXT("Yol %d sn sonra yine gösterilir"), FMath::CeilToInt32(Maze->GetWait())), true);
		}
		else if (Spot && Maze->ShowWay(*Spot))
		{
			Ears->Play(EKraterSound::Scan);
		}
		else if (Spot) // a friend has turned the walls over
		{
			Say(TEXT("Buradan yol kalmadı: X ile halkanın başına dön"), true, 4);
		}
		return;
	}
	if (IsOnMoon() && Moon && Scanner->Spend())
	{
		Ears->Play(EKraterSound::Scan);
		Say(Moon->GetVeins().Show(Camera->GetComponentLocation()), false, 4);
		return;
	}
	if (!Ground || IsOnMoon() || !Scanner->Scan(*Ground, Ground->ToField(Camera->GetComponentLocation())))
	{
		Say(FString::Printf(TEXT("Tarayıcı %d sn sonra hazır"), FMath::CeilToInt32(Scanner->GetWait())), true);
		return;
	}
	Ears->Play(EKraterSound::Scan);
	Say(Scanner->RelicsSeen > 0 ? FString::Printf(TEXT("Tarayıcı  •  %d eser altın renkte parlıyor"), Scanner->RelicsSeen)
		: Scanner->GetLook().Tell(Ground->GetField().GetCrystals()), false, 3);
}

void AKraterDigger::ServerSend_Implementation(AKraterMole* Mole, FVector_NetQuantize100 Target)
{
	if (!Crew().Moles.Contains(Mole))
	{
		ClientTell(TEXT("Bu köstebek az önce söküldü"), true);
		return;
	}
	if (Mole->IsBroken())
	{
		ClientTell(TEXT("Köstebek bozuk: önce istasyonunda tamir et"), true);
		return;
	}
	const FKraterMoleWay Way = Mole->Plan(Target);
	const FString Problem = Way.Explain(Mole->GetPower().Reach);
	if (Problem.IsEmpty())
	{
		Mole->Send(Way);
	}
	ClientTell(Problem.IsEmpty() ? TEXT("Köstebek yola çıktı") : *Problem, !Problem.IsEmpty());
}

void AKraterDigger::ServerAskTunnels_Implementation(AKraterMole* Mole, int32 Known)
{
	if (Crew().Moles.Contains(Mole))
	{
		const TArray<FKraterMoleNode>& Nodes = Mole->GetWork().Nodes;
		const int32 From = FMath::Clamp(Known, 0, Nodes.Num());
		if (const int32 Count = FMath::Min(TunnelPiece, Nodes.Num() - From); Count > 0)
		{
			ClientTunnels(Mole, From, TArray<FKraterMoleNode>(&Nodes[From], Count));
		}
	}
}

void AKraterDigger::ClientTunnels_Implementation(AKraterMole* Mole, int32 From, const TArray<FKraterMoleNode>& Steps)
{
	if (Mole)
	{
		Mole->Learn(From, Steps);
		TunnelTime = Steps.Num() < TunnelPiece ? TunnelsAgain : 0; // a full piece has more behind it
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
		const FVector2D Turn = Value.Get<FVector2D>() * Options.Look;
		if (bDanceWheel)
		{
			DanceCursor = (DanceCursor + FVector2D(Turn.X, -Turn.Y) / 22.).GetClampedToMaxSize(1.);
			return;
		}
		if (bDanceView)
		{
			DanceGoal.Yaw = FRotator::NormalizeAxis(DanceGoal.Yaw + Turn.X);
			DanceGoal.Pitch = FMath::Clamp(DanceGoal.Pitch - Turn.Y, -12., 48.);
			return;
		}
		const FQuat Stand = IsOnMoon() ? FKraterMoonPlace::Stand(GetActorLocation()) : FQuat::Identity;
		FRotator View = IsOnMoon() ? (Stand.Inverse() * Player->GetControlRotation().Quaternion()).Rotator() : Player->GetControlRotation();
		View.Yaw += Turn.X;
		View.Pitch = FMath::Clamp(FRotator::NormalizeAxis(View.Pitch) + Turn.Y, -89.0, 89.0);
		Player->SetControlRotation(IsOnMoon() ? (Stand * View.Quaternion()).Rotator() : View);
	}
}

bool AKraterDigger::IsOnMoon() const
{
	return FKraterMoonPlace::Holds(GetActorLocation());
}

void AKraterDigger::FaceRotation(FRotator View, float DeltaSeconds)
{
	if (!IsOnMoon()) // upright: the engine would keep the lean that a body was put down with, or has from the moon
	{
		SetActorRotation(FRotator(0, View.Yaw, 0));
		return;
	}
	const FQuat Stand = FKraterMoonPlace::Stand(GetActorLocation());
	SetActorRotation(Stand * FRotator(0, (Stand.Inverse() * View.Quaternion()).Rotator().Yaw, 0).Quaternion());
}

void AKraterDigger::PreReplication(IRepChangedPropertyTracker& Changed)
{
	Super::PreReplication(Changed);
	if (IsOnMoon() && GetController())
	{
		SetRemoteViewPitch((FKraterMoonPlace::Stand(GetActorLocation()).Inverse() * GetControlRotation().Quaternion()).Rotator().Pitch);
	}
}

UKraterMovement& AKraterDigger::GetLegs() const
{
	return *CastChecked<UKraterMovement>(GetCharacterMovement());
}

void AKraterDigger::SetRunning(bool bOn)
{
	GetLegs().Set(EKraterDoing::Runs, bOn);
}

void AKraterDigger::SetDigging(bool bOn)
{
	GetLegs().Set(EKraterDoing::Digs, bOn);
}

void AKraterDigger::SetJumping(bool bOn)
{
	GetLegs().Set(EKraterDoing::Jets, bOn);
	if (bOn)
	{
		Jump();
	}
	else
	{
		StopJumping();
	}
}

void AKraterDigger::MountLamp(bool bOnHead)
{
	if (bOnHead)
	{
		Lamp->AttachToComponent(Robot, FAttachmentTransformRules::KeepRelativeTransform, KraterBoneNames[EKraterBone::Head]);
	}
	else
	{
		Lamp->AttachToComponent(Camera, FAttachmentTransformRules::KeepRelativeTransform);
	}
	Lamp->SetRelativeLocation(bOnHead ? UKraterRobot::Lens : CameraLampOffset);
	Lamp->SetCastShadows(bOnHead);
}

void AKraterDigger::Embody()
{
	const bool bFirst = Worn == INDEX_NONE;
	Worn = Design;
	Robot->Wear(Design);
	if (!bFirst)
	{
		return;
	}
	Robot->Height = [this](const FVector& Place)
	{
		if (FKraterMoonPlace::Holds(Place))
		{
			return Moon->GetHeight(Place) * 100;
		}
		const FVector At = Ground->ToField(Place);
		return Ground->GetActorLocation().Z + 100 * Ground->GetField().TopAt(At.X, At.Y, At.Z + 0.6);
	};
	MountLamp(true);
	Tool->AttachToComponent(Robot->Holder, FAttachmentTransformRules::KeepRelativeTransform);
	Ears->SetReach(2, 30);
}

void AKraterDigger::LiftEye(double Lift)
{
	Camera->SetRelativeLocation(FVector(0, 0, EyeHeight + Lift));
}

FVector AKraterDigger::GetEye() const
{
	return Camera->GetComponentLocation();
}

void AKraterDigger::SetLobby(bool bOpen)
{
	if (!HasAuthority() || !IsLocallyControlled()) { return; }
	Crew().SetLobbyHost(bOpen ? GetPlayerState() : nullptr);
	for (APlayerState* Member : Crew().PlayerArray)
	{
		if (auto* Pawn = Member->GetPawn<AKraterDigger>())
		{
			Pawn->bLobbyReady = false;
			Pawn->LobbyAim = FIntPoint::ZeroValue;
			Pawn->ForceNetUpdate();
		}
	}
}

bool AKraterDigger::CanLaunch() const
{
	if (!HasAuthority() || !IsLocallyControlled() || !Crew().bInLobby || !bLobbyReady) { return false; }
	for (const APlayerState* Member : Crew().PlayerArray)
	{
		const auto* Pawn = Member->GetPawn<AKraterDigger>();
		if (!Pawn || !Pawn->bLobbyReady || !Crew().LobbySeats.Contains(Member)) { return false; }
	}
	return true;
}

void AKraterDigger::LookInLobby(FVector2D Aim)
{
	const double Now = GetWorld()->GetRealTimeSeconds();
	if (Now < NextLobbyLook || !Crew().bInLobby) { return; }
	const FIntPoint Angles(FMath::RoundToInt(Aim.X),FMath::RoundToInt(Aim.Y));
	if (Angles != LobbyAim)
	{
		ServerLookInLobby(Angles.X,Angles.Y);
		NextLobbyLook = Now + .066;
	}
}

void AKraterDigger::ServerLookInLobby_Implementation(int8 Horizontal, int8 Vertical)
{
	if (Crew().bInLobby)
	{
		LobbyAim = FIntPoint(FMath::Clamp<int32>(Horizontal,-42,42),FMath::Clamp<int32>(Vertical,-20,26));
	}
}

void AKraterDigger::ServerLobbyChoice_Implementation(uint8 Paint, bool bReady)
{
	if (Crew().bInLobby && Paint < 4)
	{
		bLobbyReady = Paint == LobbyPaint && bReady;
		LobbyPaint = Paint;
		SetDesign(Paint);
		ForceNetUpdate();
	}
}

void AKraterDigger::ServerJoinDig_Implementation(uint8 Paint)
{
	if (!bChoosingForDig || Crew().bInLobby || Paint >= 4) { return; }
	LobbyPaint = Paint;
	SetDesign(Paint);
	bChoosingForDig = false;
	ForceNetUpdate();
}

void AKraterDigger::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Sell(DeltaSeconds);
	Fill(DeltaSeconds);
	Mend(DeltaSeconds);
	WatchMirror();
	Burn(DeltaSeconds);
	const float Light = Fuel.IsOut() || (Stage || Shop == EKraterShop::Front) ? 0 : Battery.GetLight(*GetDefault<UKraterTuning>());
	Lamp->SetVisibility(Light > 0);
	Lamp->SetIntensity(GetDefault<UKraterTuning>()->LampBrightness * Light);
	const bool bOwn = IsLocallyControlled();
	if (!Ground || (!bOwn && GetLocalRole() == ROLE_AutonomousProxy)) // the player's own body comes a moment before the player does
	{
		return;
	}
	UKraterMovement& Legs = GetLegs();
	Cooldown = FMath::Max(-1.f, Cooldown - DeltaSeconds);
	if (bOwn)
	{
		if (!HasAuthority() && (Crew().bInLobby || bChoosingForDig) != bShowingLobby)
		{
			if ((Crew().bInLobby || bChoosingForDig) && Shop == EKraterShop::None)
			{
				StepUp(EKraterShop::Front);
				bShowingLobby = Shop == EKraterShop::Front;
			}
			else if (!Crew().bInLobby)
			{
				if (Shop == EKraterShop::Front) { LeaveShop(); }
				bShowingLobby = false;
			}
		}
		Sight = GetControlRotation();
		UseHands(DeltaSeconds);
	}
	else
	{
		if (Worn != Design)
		{
			Embody();
		}
		if (!HasAuthority())
		{
			Legs.Doing = Doing;
		}
		if (IsOnMoon())
		{
			const FQuat Look = GetController() ? GetControlRotation().Quaternion() : GetActorQuat() * FRotator(FRotator::DecompressAxisFromShort(GetRemoteViewPitch()), 0, 0).Quaternion();
			Sight = FMath::QInterpTo(Sight.Quaternion(), Look, DeltaSeconds, 18).Rotator();
		}
		else
		{
			Sight = FMath::RInterpTo(Sight, GetController() ? GetControlRotation() : GetBaseAimRotation(), DeltaSeconds, 18);
		}
		Tool->SetHiddenInGame((Legs.Does(EKraterDoing::Away) && !IsGiving()) || IsCarrying(), true);
	}
	if (HasAuthority())
	{
		Doing = Legs.Doing;
		Crew().Deepest = FMath::Max(Crew().Deepest, IsOnMoon() ? 0 : GetDepth());
	}

	bCutting = bCutting && Cooldown > -Quiet;
	FVector Hit;
	const AKraterGround& Here = *GetGroundHere();
	if (bCutting && Here.Aim(Camera->GetComponentLocation(), Sight.Vector(), GetDefault<UKraterTuning>()->Reach, Hit)) // a beam follows the eye between two bites
	{
		CutAt = Here.GetActorTransform().TransformPosition(Hit * 100);
	}
	Tool->Hold(Crew().Upgrades.Level[EKraterUpgrade::Tool], !bOwn);
	Tool->Work({ 1 - FMath::Max(0.f, Cooldown) / StrokeTime, bCutting, Legs.Does(EKraterDoing::Digs), bBounced, Hardness, CutAt, CutColour }, DeltaSeconds);
	const bool bOverload = !UKraterTool::IsShovel(Crew().Upgrades.Level[EKraterUpgrade::Tool])
		&& bStraining && bCutting && Legs.Does(EKraterDoing::Digs) && Shop == EKraterShop::None;
	ToolHeat = FMath::Clamp(ToolHeat + (bOverload ? 1.f : -2.f) * DeltaSeconds, 0.f, 5.f);
	SmokeDelay -= DeltaSeconds;
	if (bOverload && ToolHeat >= 3 && SmokeDelay <= 0 && !IsNetMode(NM_DedicatedServer))
	{
		SmokeDelay = .075f;
		// Ground dust fades near the lens. Tool exhaust needs the close-up puff material.
		static const FName ExhaustName(TEXT("ToolExhaust"));
		UKraterDust* Exhaust = FindObjectFast<UKraterDust>(this, ExhaustName);
		if (!Exhaust)
		{
			Exhaust = NewObject<UKraterDust>(this, ExhaustName);
			Exhaust->bSmall = true;
			Exhaust->SetupAttachment(GetRootComponent());
			Exhaust->RegisterComponent();
			UE_LOG(LogKrater, Verbose, TEXT("Tool exhaust started at heat %.2f"), ToolHeat);
		}
		const FVector Vent = Tool->GetComponentTransform().TransformPosition(FVector(6,0,13));
		const FVector Rise = FVector::UpVector * 47 + Tool->GetUpVector() * 27;
		Exhaust->Spray.Add({Vent, Rise + FMath::VRand()*10, FLinearColor(.54f,.56f,.59f), 8, 26, .76f, 1.05f});
	}
	Sound(DeltaSeconds);
	if (bDanceWheel && (Shop != EKraterShop::None || Builder->IsBuilding() || Fuel.IsOut())) { bDanceWheel = false; }
	const double Elapsed = Crew().GetServerWorldTimeSeconds() - DanceStart;
	const bool bStopDance = GetVelocity().SizeSquared() > 4 || Legs.IsFalling() || Legs.Does(EKraterDoing::Digs)
		|| IsCarrying() || IsGiving() || Fuel.IsOut() || IsOnMoon() || IsInMaze()
		|| (bOwn && (Shop != EKraterShop::None || Builder->IsBuilding() || GetTurned() != INDEX_NONE));
	if (HasAuthority() && DanceStart >= 0 && bStopDance) { DanceStart = -1; }
	const bool bDance = DanceStart >= 0 && !bStopDance;
	if (bOwn && bDanceView != bDance)
	{
		bDanceView = bDance;
		if (bDance)
		{
			DanceOrbit = DanceGoal = FRotator(3, GetActorRotation().Yaw, 0);
			DanceDistance = 310;
			Robot->Height = [this](const FVector&) { return Robot->GetComponentLocation().Z; };
			Robot->Wear(Design);
		}
		else if (!HasAuthority() && DanceStart >= 0) { ServerDance(INDEX_NONE); }
		MountLamp(bDance);
		Robot->SetHiddenInGame(!bDance, true);
		Robot->SetComponentTickEnabled(bDance);
	}
	if (bDanceView) { DanceOrbit = FMath::RInterpTo(DanceOrbit, DanceGoal, DeltaSeconds, 14); }
	Robot->Lamp = Light;
	Robot->DanceStyle = DanceStyle;
	Robot->DanceTime = bDance ? FMath::Max(0., Elapsed) : -1;
	if (bDance) { Tool->SetHiddenInGame(true, true); }
	if (bOwn)
	{
		Tool->AddRelativeLocation(FVector(0, 0, -70 * FMath::Square(Away)));
		Camera->ClearAdditiveOffset();
		Shaken = FMath::Max(0.f, Shaken - DeltaSeconds * 2);
		const float Swing = FMath::Square(Shaken) * 1.1f, Beat = GetWorld()->GetTimeSeconds();
		Camera->AddAdditiveOffset(FTransform(Tool->GetNod() + FRotator(Swing * FMath::Sin(Beat * 71), Swing * 0.5f * FMath::Sin(Beat * 53), Swing * 0.7f * FMath::Sin(Beat * 61))), 0);
		return;
	}
	Robot->Middle = IsOnMoon() ? FKraterMoonPlace::GetMiddle() : TOptional<FVector>();
	Robot->Motion.Pitch = IsOnMoon() ? (GetActorQuat().Inverse() * Sight.Quaternion()).Rotator().Pitch : FRotator::NormalizeAxis(Sight.Pitch); // a controller counts from 0 to 360
	Robot->Motion.Velocity = GetVelocity();
	Robot->Motion.bFlies = Legs.IsFalling();
	const bool bCarries = IsCarrying();
	Robot->Motion.bHolds = bCarries || IsGiving() || !Legs.Does(EKraterDoing::Away);
	Robot->Jet = JetRun;
	if (const APlayerCameraManager* Eyes = UGameplayStatics::GetPlayerCameraManager(this, 0))
	{
		Robot->Eye = Eyes->GetCameraLocation();
	}
	for (int32 Hand = 0; Hand < 2; Hand++)
	{
		Robot->Handles[Hand] = bCarries ? AKraterCore::GetHandle(Hand) : Tool->GetHandle(Hand);
	}
	GiveByHand();
}

void AKraterDigger::GiveByHand()
{
	const bool bGives = IsGiving() && Robot->IsReady();
	Robot->Without = bGives ? int32(EKraterBone::Hand) : INDEX_NONE; // that one is a fist, made to hold a tool
	if (GiverHand && GiverHand->IsVisible() != bGives)
	{
		GiverHand->SetVisibility(bGives, true);
	}
	if (!bGives)
	{
		return;
	}
	if (!GiverHand)
	{
		GiverHand = NewObject<UKraterGiantHand>(this);
		GiverHand->SetupAttachment(Robot);
		GiverHand->RegisterComponent();
	}
	const double Now = Crew().GetServerWorldTimeSeconds();
	const FKraterBones& Shape = Robot->GetShape();
	const FTransform& Grip = Shape.Bone[EKraterBone::Grip], &Fist = Shape.Bone[EKraterBone::Hand];
	const FTransform Wrist = UKraterArm::GetWrist(Core->GetSmallHand(), Robot->GetComponentTransform().TransformPosition(Shape.Bone[EKraterBone::UpperArm].GetLocation()));
	const FQuat Turned = FRotationMatrix::MakeFromXY(Wrist.GetUnitAxis(EAxis::X), -Wrist.GetUnitAxis(EAxis::Y)).ToQuat(); // a grip has its thumb the other way
	const FTransform Over(Turned, Wrist.GetLocation() + Turned.RotateVector(Grip.GetRotation().UnrotateVector(Grip.GetLocation() - Fist.GetLocation())));
	Robot->Handles[0].Blend(FTransform(Robot->Handles[0]), Over.GetRelativeTransform(Robot->Holder->GetComponentTransform()), Crew().Giant.GetGiving(Now));
	GiverHand->SetRelativeLocationAndRotation(Fist.GetLocation(), FRotationMatrix::MakeFromXY(Grip.GetUnitAxis(EAxis::X), -Grip.GetUnitAxis(EAxis::Y)).ToQuat());
	GiverHand->SetOpen(Crew().Giant.GetGiverOpen(Now));
}

TOptional<FVector> AKraterDigger::GetGiverTips() const
{
	return GiverHand && GiverHand->IsVisible() ? GiverHand->GetComponentTransform().TransformPosition(UKraterGiantHand::Pinch) : TOptional<FVector>();
}

void AKraterDigger::UseHands(float DeltaSeconds)
{
	if ((Stage || Shop == EKraterShop::Front)) // their game has not begun
	{
		return;
	}
	NoticeTime -= DeltaSeconds;
	if (NoticeTime <= 0)
	{
		Notice.Reset();
		NoticeCrystal = INDEX_NONE;
	}
	WatchFuel(DeltaSeconds);
	WatchLamp();
	if ((Shop == EKraterShop::Bench && !GetBenchInReach()) || (Shop == EKraterShop::Machines && !GetVendorInReach()) || (Shop == EKraterShop::Gear && !GetGearShopInReach()))
	{
		LeaveShop();
	}
	if (BoughtMachine != INDEX_NONE && Shop == EKraterShop::None)
	{
		TakeBought();
		BoughtTime -= DeltaSeconds;
		BoughtMachine = BoughtTime > 0 && !Builder->IsBuilding() ? BoughtMachine : INDEX_NONE;
	}
	if (IsInMaze() || IsCarrying() || IsOnMoon())
	{
		Builder->PutAway();
	}
	if (IsInMaze() || IsCarrying())
	{
		SetDigging(false);
	}
	Turn(DeltaSeconds);
	const int32 HadGear = Builder->GetGear();
	const bool bHadAny = Builder->IsBuilding(), bHadMole = Builder->GetGuided() != nullptr, bHadBore = Builder->GetMoved() != nullptr;
	Builder->Look(Camera->GetComponentLocation(), Sight.Vector(), GetFeet(), *Ground);
	if (bHadAny && !Builder->IsBuilding())
	{
		Say(bHadMole ? TEXT("Bu köstebek az önce söküldü") : bHadBore ? TEXT("Bu matkap az önce taşındı ya da söküldü") : HadGear != INDEX_NONE ? HadGear == EKraterGear::Mirror ? TEXT("Ayna kalmadı: gereç dükkânından al") : TEXT("Fener kalmadı: gereç dükkânından al") : TEXT("Bu makine az önce kuruldu"), HadGear == INDEX_NONE);
	}
	if (Builder->IsBuilding())
	{
		SetDigging(false);
	}
	TunnelTime = Builder->GetGuided() ? TunnelTime - DeltaSeconds : 0;
	if (Builder->GetGuided() && TunnelTime <= 0 && !HasAuthority())
	{
		TunnelTime = TunnelsAgain;
		ServerAskTunnels(Builder->GetGuided(), Builder->GetGuided()->GetWork().Nodes.Num());
	}
	const APlayerController* Player = Cast<APlayerController>(GetController());
	const AKraterBridge* Post = GetPostInReach();
	const bool bLeaning = Shop != EKraterShop::None || GetTurned() != INDEX_NONE || IsInMaze() || IsCarrying() || (Crew().Giant.Giver == this && Core && Core->IsSmallWorldInReach(GetActorLocation()) && Crew().Giant.IsShown(Crew().GetServerWorldTimeSeconds())) || (Post && Post->IsPanelAimed(Camera->GetComponentLocation(), Sight.Vector())) || (Player && Player->PlayerCameraManager && Player->PlayerCameraManager->PendingViewTarget.Target && Player->PlayerCameraManager->BlendTimeToGo > 0.15f);
	Away = FMath::FInterpConstantTo(Away, bLeaning ? 1.f : 0.f, DeltaSeconds, 4.f);
	const bool bEmpty = Builder->IsBuilding() || Away >= 1;
	GetLegs().Set(EKraterDoing::Away, bEmpty);
	Tool->SetHiddenInGame(bEmpty, true);
	const FVector Eye = Camera->GetComponentLocation(), Way = Sight.Vector();
	if (GetLegs().Does(EKraterDoing::Digs) && Cooldown <= 0 && Bite(Eye, Way) && !HasAuthority())
	{
		ServerBite(Eye, Way);
	}
}

void AKraterDigger::Burn(float DeltaSeconds)
{
	if (!HasAuthority() || !Ground || bChoosingForDig || Stage || Shop == EKraterShop::Front || IsInMaze())
	{
		return;
	}
	if (Crew().bCheat[EKraterCheat::Fuel])
	{
		FillUp();
		return;
	}
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const bool bWasOut = Fuel.IsOut();
	Battery.Step(GetDepth(), Crew().Give(EKraterUpgrade::Charger), Tune, DeltaSeconds);
	if (Fuel.Step(GetDepth(), GetLegs().IsJetting(), GetTank(), Tune, DeltaSeconds))
	{
		Bag.Take(Bag.Kg * Tune.FuelLost);
		GoHome();
	}
	else if (Fuel.IsOut() && !bWasOut)
	{
		MulticastPlay(uint8(EKraterSound::PowerDown), 1, 1);
	}
}

void AKraterDigger::WatchFuel(float DeltaSeconds)
{
	if (Fuel.IsOut() == InputEnabled()) // since the last frame it ran dry, or woke
	{
		if (Fuel.IsOut())
		{
			if (Shop != EKraterShop::None)
			{
				LeaveShop();
			}
			Builder->PutAway();
			StopJumping();
			GetLegs().Doing = 0; // the keys that are held now are not heard to come up
			DisableInput(nullptr);
		}
		else
		{
			EnableInput(nullptr);
			Say(Bag.Kg > 0 ? TEXT("Yakıtın bitti: yükünün yarısı çukurda kaldı. E ile tankını doldur") : TEXT("Yakıtın bitti: E ile tankını doldur"), true, 5);
		}
	}

	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const float Home = GetWayHome();
	const bool bLow = Fuel.Full < Home && !Fuel.IsOut();
	WarnTime -= DeltaSeconds;
	if (bLow && WarnTime <= 0)
	{
		Ears->Play(EKraterSound::Reserve);
		WarnTime = FKraterFuel::Pause(Fuel.Full, Home, Tune);
		if (!bWarned)
		{
			Say(Home < 1 ? TEXT("Yakıt azaldı: yukarı dön") : TEXT("Tankın bu derinlik için küçük: tezgâhtan büyüt"), false, 4);
		}
	}
	bWarned = bLow || (bWarned && WarnTime > 0);
}

void AKraterDigger::WatchLamp()
{
	const float Fade = GetDefault<UKraterTuning>()->ChargeFade;
	if (Battery.Full < Fade && LastCharge >= Fade)
	{
		Ears->Play(EKraterSound::LampLow);
		Say(TEXT("Kafa fenerin zayıflıyor: T ile kapat ya da yukarıda şarj et"), false, 4);
	}
	else if (Battery.Full <= 0 && LastCharge > 0)
	{
		Say(TEXT("Kafa fenerinin pili bitti: fener as ya da yukarıda şarj et"), false, 4);
	}
	LastCharge = Battery.Full;
}

void AKraterDigger::ServerSell_Implementation()
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	Selling = Bag.Kg > 0 && GetFurnaceInReach() ? FMath::Max<double>(Tune.SellSpeed, Bag.Kg / Tune.SellTime) : 0;
}

void AKraterDigger::Sell(float DeltaSeconds)
{
	AKraterFurnace* Open = Selling > 0 || bSold ? GetFurnaceInReach() : nullptr;
	if (HasAuthority() && (!Open || Bag.Kg <= 0))
	{
		Selling = 0;
	}
	if (Selling > 0 && Open)
	{
		FKraterLoad Seen = Bag; // a friend's game only shows it, and is told what is left
		Open->Burn((HasAuthority() ? Bag : Seen).Take(Selling * DeltaSeconds));
		LumpTime -= DeltaSeconds;
		if (LumpTime <= 0)
		{
			LumpTime = 0.06f;
			Ground->GetLumps()->Throw(GetActorLocation() - FVector(0, 0, 30), Open->GetMouth());
		}
	}
	if (bSold && Selling <= 0 && Open)
	{
		Ears->Play(EKraterSound::Coin);
	}
	bSold = Selling > 0;
}

void AKraterDigger::Sound(float DeltaSeconds)
{
	const UKraterMovement& Legs = GetLegs();
	Strain = FMath::FInterpTo(Strain, Hardness, DeltaSeconds, 6.f);
	const FKraterHum Hum = UKraterTool::Hum(Crew().Upgrades.Level[EKraterUpgrade::Tool], Tool->GetRun(), Strain);
	for (const EKraterSound Kind : { EKraterSound::Drill, EKraterSound::Laser, EKraterSound::Ion, EKraterSound::Gravity, EKraterSound::Singularity })
	{
		Ears->Run(Kind, Kind == Hum.Sound ? Hum.Volume : 0, Hum.Pitch);
	}
	Ears->Run(EKraterSound::Grind, Hum.Grind);

	JetRun = FMath::FInterpTo(JetRun, Legs.IsJetting() ? 1.f : 0.f, DeltaSeconds, 8.f);
	Ears->Run(EKraterSound::Jet, JetRun, 1 + 0.3f * JetRun);

	const bool bMaze = IsInMaze();
	const EKraterSound Step = bMaze ? EKraterSound::GlassStep : EKraterSound::Step;
	const float Speed = Legs.Velocity.Size2D() / 100, Tread = FMath::Clamp(Speed / 5.2f, 0.5f, 1.4f);
	if (!IsLocallyControlled())
	{
		if (LastStamps != Robot->GetGait().Stamps)
		{
			LastStamps = Robot->GetGait().Stamps;
			Ears->Play(Step, Tread);
		}
		return;
	}
	if (Legs.IsMovingOnGround() && Speed > 1)
	{
		Stride += Speed * DeltaSeconds;
		if (Stride > 1.1f + 0.19f * Speed) // longer steps when running
		{
			Stride = 0;
			Ears->Play(Step, Tread);
		}
	}

	FKraterAir Air = bMaze ? FKraterAir{ 0, 0, 0.35f } : FKraterAir::At((Stage || Shop == EKraterShop::Front) ? 0 : GetDepth());
	Air.Wind *= !IsOnMoon();
	const float Light = Crew().GetDay().Light;
	Ears->Run(EKraterSound::Wind, Air.Wind * FMath::Lerp(0.45f, 1.f, Light)); // the air is still at night
	Ears->Run(EKraterSound::Night, Air.Wind * (1 - Light));
	Ears->Run(EKraterSound::Deep, Air.Deep);
	Ears->Run(EKraterSound::MazeAir, bMaze ? 1 : 0);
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
	const float Speed = -GetLegs().Velocity.Z / 100;
	if (Speed > 3 && IsLocallyControlled()) // not every bump in the ground
	{
		Ears->Play(EKraterSound::Land, FMath::GetMappedRangeValueClamped(FVector2f(3, 14), FVector2f(0.35f, 1.2f), Speed));
	}
}

void AKraterDigger::SetVolume(float NewVolume, bool bSilent)
{
	Options.Volume = FMath::Clamp(NewVolume, 0.f, 1.f);
	bMuted = bSilent;
	if (FAudioDeviceHandle Device = GetWorld()->GetAudioDevice())
	{
		Device->SetTransientPrimaryVolume(bMuted ? 0 : Options.Volume * Hushed);
	}
}

void AKraterDigger::ApplyOptions()
{
	SetVolume(Options.Volume, bMuted);
	Camera->SetFieldOfView(Options.View);
}

void AKraterDigger::SetOptions(const FKraterOptions& New)
{
	bMuted = bMuted && New.Volume == Options.Volume;
	Options = New;
	Options.Fit(*GetDefault<UKraterTuning>());
	Options.Keep();
	ApplyOptions();
}

void AKraterDigger::ChangeVolume(float Step)
{
	SetVolume(Options.Volume + Step, Step == 0 && !bMuted);
	if (Step != 0)
	{
		Options.Keep();
	}
	Say(bMuted ? FString(TEXT("Ses kapalı")) : FString::Printf(TEXT("Ses %%%d"), FMath::RoundToInt32(Options.Volume * 100)), false);
}

float AKraterDigger::GetStrokeTime() const
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	return Crew().bCheat[EKraterCheat::Tool] ? Tune.CheatToolTime : (Tune.ToolTime.IsEmpty() ? 0.5f : Tune.ToolTime[FMath::Min(Crew().Upgrades.Level[EKraterUpgrade::Tool], Tune.ToolTime.Num()) - 1]) * (IsOnMoon() ? Tune.MoonToil : 1.f);
}

void AKraterDigger::ServerBite_Implementation(FVector_NetQuantize10 Eye, FVector_NetQuantizeNormal Way)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	if ((!bStraining || Cooldown <= .08f) && FVector::Dist(Eye, Camera->GetComponentLocation()) < Tune.FriendLeash * 100 && Tempo.Allow(GetWorld()->GetRealTimeSeconds(), GetStrokeTime(), Tune.BiteSlack))
	{
		Bite(Eye, Way.GetSafeNormal(UE_SMALL_NUMBER, FVector::DownVector));
	}
}

bool AKraterDigger::Bite(const FVector& Eye, const FVector& Way)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const int32 Level = Crew().Upgrades.Level[EKraterUpgrade::Tool];
	FVector Hit;
	bCutting = false;
	AKraterGround* Here = GetGroundHere();
	if (!Here || Fuel.IsOut() || IsCarrying() || !Here->Aim(Eye, Way, Tune.Reach, Hit))
	{
		return false;
	}
	Cooldown = StrokeTime = GetStrokeTime();
	const bool bMoon = Here != Ground; // its ground turns into light and is not carried away
	const double Room = bMoon ? UE_BIG_NUMBER : GetBagCap() - Bag.Kg;
	if (Room <= 0.5)
	{
		Say(TEXT("Çanta dolu: fırına boşalt"), true);
		return false;
	}
	const bool bSuper = Crew().bCheat[EKraterCheat::Tool] != 0;
	FKraterBite Cut;
	Cut.Radius = bSuper ? Tune.CheatToolRadius : Crew().Give(EKraterUpgrade::Tool);
	Cut.Center = Hit + Way * Cut.Radius * (bMoon ? Tune.MoonSink : Tune.BiteSink);
	Cut.MaxLayer = bSuper ? int32(EKraterLayer::VoidGlass) : FKraterUpgrades::Breaks(Level, Tune);
	const int32 Layer = Here->GetField().LayerAt(Hit + Way * .12);
	const bool bStrained = !bMoon && !bSuper && Layer > Cut.MaxLayer && Layer < EKraterLayer::Bedrock;
	if (bStrained && Layer == Cut.MaxLayer + 1)
	{
		Cut.MaxLayer = Layer;
		Cut.Radius = FMath::Clamp(Cut.Radius * .52f, .46f, .62f);
		Cut.Center = Hit + Way * Cut.Radius * Tune.BiteSink;
	}
	const FVector Out = Here->GetSlope(Hit); // before the bite changes it
	const FKraterBiteResult Result = HasAuthority() ? Here->Dig(Cut) : Here->GetField().Try(Cut);
	const bool bNothing = Result.Volume < 0.03 && Result.Crystals.IsEmpty();
	const FKraterBlow New = { Here->GetActorTransform().TransformPosition(Hit * 100), bNothing, bNothing && Result.BlockedLayer != INDEX_NONE, uint8(Blow.Count + 1), bStrained };
	Show(New);
	if (HasAuthority())
	{
		Blow = New;
	}
	const float Amount = FMath::Min(1.0, Result.Volume * 5) * FMath::Clamp(StrokeTime / 0.4f, 0.35f, 1.f); // a fast tool throws out less with each bite
	Here->Scatter(CutAt, (Out - Way * 0.5).GetSafeNormal(), Hit, HasAuthority() ? Amount : Amount / 2); // in a friend's game the other half comes when the ground opens
	if (bNothing)
	{
		if (bMoon)
		{
			Say(Result.BlockedLayer == EKraterLayer::Bedrock ? Crew().Veins.GetAwake() < FKraterVeinWork::Count ? TEXT("Ayın kalbi uyuyor: önce beş damarı uyandır") : TEXT("Ayın kalbi: kabuğu kazılmaz") : TEXT("Halkanın altı kazılmaz"), true);
		}
		else if (Result.BlockedLayer == EKraterLayer::Bedrock)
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
	if (HasAuthority() && !bMoon)
	{
		Bag.Pack(Result.Load, !Result.Crystals.IsEmpty(), Room);
	}
	if (!Result.Crystals.IsEmpty() && Result.Crystals.Last() != LastCrystal) // a friend's game finds it again until the host's has dug it out
	{
		LastCrystal = Result.Crystals.Last();
		const int32 Kind = Here->GetField().GetCrystals()[LastCrystal].Kind;
		Say(FString::Printf(TEXT("%s cevher"), KraterCrystalNames[Kind]), false, 2, Kind);
		constexpr float Notes[] = { 0, 2, 4, 7, 9 }; // the dearer the higher
		Ears->Play(EKraterSound::Crystal, 1, FMath::Pow(2.f, Notes[Kind] / 12));
	}
	return true;
}

void AKraterDigger::Show(const FKraterBlow& New)
{
	const int32 Level = Crew().Upgrades.Level[EKraterUpgrade::Tool];
	const AKraterGround& Here = *GetGroundHere();
	const int32 Layer = Here.GetField().LayerAt(Here.ToField(New.Place));
	bStraining = New.bStrained;
	Cooldown = StrokeTime = bStraining ? FMath::Max(1.2f, 4 * GetStrokeTime()) : GetStrokeTime();
	bCutting = true;
	bBounced = New.bBounced;
	CutAt = New.Place;
	CutColour = AKraterGround::GetPaint(Layer);
	Hardness = FMath::Min(1.f, float(Layer) / FMath::Max(1, Crew().bCheat[EKraterCheat::Tool] ? int32(EKraterLayer::VoidGlass) : FKraterUpgrades::Breaks(Level, *GetDefault<UKraterTuning>())));
	const bool bShovel = UKraterTool::IsShovel(Level);
	if (New.bClanks || Here.GetField().IsBall() || Layer >= EKraterLayer::Bedrock)
	{
		if (bShovel) { Ears->Play(New.bClanks ? EKraterSound::Clank : EKraterSound::Dig); }
	}
	else if (bShovel || !New.bBounced)
	{
		static constexpr EKraterSound Hits[] = { EKraterSound::Dig, EKraterSound::Dig, EKraterSound::Strike,
			EKraterSound::Land, EKraterSound::Clank, EKraterSound::GlassStep };
		static constexpr float Pitch[] = { 1.f, .76f, 1.15f, .72f, 1.24f, 1.35f };
		static_assert(UE_ARRAY_COUNT(Hits) == EKraterLayer::Bedrock && UE_ARRAY_COUNT(Pitch) == UE_ARRAY_COUNT(Hits));
		Ears->Play(Hits[Layer], bShovel ? 1.f : .25f, Pitch[Layer]);
	}
}

void AKraterDigger::OnRep_Blow()
{
	if (GetLocalRole() == ROLE_SimulatedProxy && Worn != INDEX_NONE) // the player's own game has shown it already
	{
		Show(Blow);
	}
}

void AKraterDigger::Say(const FString& Line, bool bBad, float Seconds, int32 Crystal)
{
	if (!IsLocallyControlled())
	{
		return; // the player's own game says it
	}
	if (bBad && Notice != Line)
	{
		Ears->Play(EKraterSound::No);
	}
	NoticeCrystal = Crystal;
	Notice = Line;
	bNoticeBad = bBad;
	NoticeTime = FMath::Max(Seconds, Line.Len() / 14.f); // a long line takes its time to be read
}

void AKraterDigger::ClientTell_Implementation(const FString& Line, bool bBad)
{
	Asked.Key = bBad ? INDEX_NONE : Asked.Key;
	Say(Line, bBad);
}

void AKraterDigger::MulticastPlay_Implementation(uint8 Sound, float Loudness, float Pitch)
{
	Ears->Play(EKraterSound(Sound), Loudness, Pitch);
}

AKraterFurnace* AKraterDigger::GetFurnaceInReach() const
{
	return Furnace && Furnace->IsInReach(GetActorLocation()) ? Furnace : nullptr;
}

AKraterStation* AKraterDigger::GetStationInReach(int32 Kind) const
{
	return Stations[Kind] && Stations[Kind]->IsInReach(GetActorLocation()) ? Stations[Kind] : nullptr;
}

AActor* AKraterDigger::GetPlaceInSight() const
{
	const FVector Eye = GetEye(), Way = GetControlRotation().Vector();
	constexpr float Range = 1400.f;
	const FVector End = Eye + Way * Range;
	AActor* Found = nullptr;
	float Best = 1.f;
	for (AActor* Place : { static_cast<AActor*>(GetFurnaceInReach()), static_cast<AActor*>(GetStationInReach(EKraterStation::Fuel)),
		static_cast<AActor*>(GetStationInReach(EKraterStation::Charge)), static_cast<AActor*>(GetBenchInReach()),
		static_cast<AActor*>(GetVendorInReach()), static_cast<AActor*>(GetGearShopInReach()) })
	{
		if (!Place) { continue; }
		// Under the awning the eye is inside the combined bench mesh bounds.
		// Trace its separate table, equipment and backboard collision shapes.
		if (Place == Bench)
		{
			FHitResult Hit;
			if (Place->ActorLineTraceSingle(Hit, Eye, End, ECC_Visibility, FCollisionQueryParams::DefaultQueryParam) && Hit.Time < Best)
			{
				Found = Place;
				Best = Hit.Time;
			}
			continue;
		}
		// The camp models have no query collision. Test the visible pieces in local space.
		const auto* Station = Cast<AKraterStation>(Place);
		TInlineComponentArray<UStaticMeshComponent*> Parts(Place);
		for (const auto* Part : Parts)
		{
			if (!Part->IsVisible() || !Part->GetStaticMesh() || (Station && Part != Station->GetBodyMesh())) { continue; }
			const FTransform& Pose = Part->GetComponentTransform();
			const FVector Start = Pose.InverseTransformPosition(Eye);
			const FBox Box = Part->GetStaticMesh()->GetBoundingBox();
			if (Box.IsInside(Start)) { continue; }
			FVector Hit, Normal;
			float Time;
			if (FMath::LineExtentBoxIntersection(Box, Start, Pose.InverseTransformPosition(End), FVector::ZeroVector, Hit, Normal, Time) && Time < Best)
			{
				Found = Place;
				Best = Time;
			}
		}
	}
	FVector Soil;
	if (Found && Ground && Ground->Aim(Eye, Way, Best * Range / 100.f, Soil)) { return nullptr; }
	return Found;
}

FTransform AKraterDigger::GetPort(int32 Kind) const
{
	const bool bRobot = Robot->IsReady();
	const double Side = Kind == EKraterStation::Fuel ? -1 : 1;
	return FTransform(FRotator(0, -90 * Side, 0), (bRobot ? RobotPort : OwnPort) * FVector(1, Side, 1)) * (bRobot ? Robot->GetSocketTransform(KraterBoneNames[EKraterBone::Chest]) : GetActorTransform());
}

void AKraterDigger::ServerPlug_Implementation(uint8 Kind)
{
	if (Kind < EKraterStation::Count && GetStationInReach(Kind) && !Fuel.IsOut() && (Kind == EKraterStation::Fuel ? Fuel.Full : Battery.Full) < 1)
	{
		Filling |= 1 << Kind;
	}
}

void AKraterDigger::Fill(float DeltaSeconds)
{
	for (int32 Kind = 0; HasAuthority() && Kind < EKraterStation::Count; Kind++)
	{
		if (!IsFilling(Kind))
		{
			continue;
		}
		float& Full = Kind == EKraterStation::Fuel ? Fuel.Full : Battery.Full;
		const bool bHere = GetStationInReach(Kind) != nullptr;
		Full = bHere ? FKraterStationPower::At(Kind, Crew().Upgrades, *GetDefault<UKraterTuning>()).Fill(Full, DeltaSeconds) : Full;
		Filling &= bHere && Full < 1 ? 0xff : ~(1 << Kind);
	}
}

void AKraterDigger::SwitchLamp()
{
	Battery.bOn = !Battery.bOn;
	Ears->Play(EKraterSound::Switch);
	ServerSetLamp(Battery.bOn);
}

void AKraterDigger::ServerSetLamp_Implementation(bool bOn)
{
	Battery.bOn = bOn;
}

AKraterBench* AKraterDigger::GetBenchInReach() const
{
	return Bench && Bench->IsInReach(GetActorLocation()) ? Bench : nullptr;
}

AKraterGameState& AKraterDigger::Crew() const
{
	return *GetWorld()->GetGameStateChecked<AKraterGameState>();
}

float AKraterDigger::GetWayHome() const
{
	return Crew().bCheat[EKraterCheat::Fuel] ? 0 : FKraterFuel::WayHome(GetDepth(), GetTank(), Crew().Give(EKraterUpgrade::Jet), *GetDefault<UKraterTuning>());
}

double AKraterDigger::GetTank() const
{
	return Crew().Give(EKraterUpgrade::Tank) / (IsCarrying() ? GetDefault<UKraterTuning>()->CoreFuel : 1);
}

void AKraterDigger::GoHome()
{
	const FVector Home = Ground->GetActorTransform().TransformPosition(FVector(-190, -2800, 110));
	const AKraterStation* Pump = Stations[EKraterStation::Fuel];
	const FRotator Way = Pump ? FRotator(0, (Pump->GetActorLocation() - Home).Rotation().Yaw, 0) : GetActorRotation();
	PutAt(Home, Way);
}

void AKraterDigger::PutAt(const FVector& Place, const FRotator& Way)
{
	Filling = 0;
	GetLegs().StopMovementImmediately();
	if (!TeleportTo(Place, Way)) // beside whoever stands there
	{
		SetActorLocation(Place, false, nullptr, ETeleportType::TeleportPhysics);
	}
	FaceRotation(Way, 0); // upright at once: a friend's next move, which would do it, may be long in coming
	if (APlayerController* Player = Cast<APlayerController>(GetController()))
	{
		if (!Player->IsLocalController())
		{
			GetLegs().GetPredictionData_Server_Character()->bForceClientUpdate = true; // or a friend who was near this place would be believed that they are still there
		}
		Player->ClientSetRotation(Way);
	}
}

double AKraterDigger::GetBagCap() const
{
	return Crew().bCheat[EKraterCheat::Bag] ? UE_BIG_NUMBER : Crew().Relics.BagCapacity(Crew().Give(EKraterUpgrade::Bag));
}

bool AKraterDigger::IsInMaze() const
{
	return Maze && FKraterMazeShape::Holds(GetActorLocation());
}

void AKraterDigger::GoToRing(int32 Ring)
{
	const FTransform Start = Maze->GetStart(Ring);
	PutAt(Start.GetLocation() + FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 3), Start.Rotator());
}

FTransform AKraterDigger::GetSpotToKeep() const
{
	if (IsOnMoon()) // a save brings everybody back to the camp
	{
		return AKraterMoonGate::GetWayOut(AKraterMoonGate::InCamp, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	}
	return IsInMaze() && CameFrom ? *CameFrom : FTransform(GetControlRotation(), GetActorLocation());
}

void AKraterDigger::ServerMaze_Implementation(EKraterMazeWish Wish)
{
	if (!Maze || Fuel.IsOut() || (Wish == EKraterMazeWish::Enter) == IsInMaze())
	{
		return;
	}
	const TOptional<FKraterMazeShape::FSpot> Spot = Maze->Find(GetActorLocation());
	if (Wish == EKraterMazeWish::Enter)
	{
		if (Crew().Core.State == FKraterCoreWork::Waits && Core && Core->IsInReach(GetActorLocation()))
		{
			EnterMaze();
		}
		return;
	}
	if (Wish == EKraterMazeWish::Restart)
	{
		if (Spot)
		{
			GoToRing(Spot->Ring);
		}
		return;
	}
	else if (CameFrom)
	{
		PutAt(CameFrom->GetLocation(), CameFrom->Rotator());
	}
	else
	{
		GoHome();
	}
	ClientDazzle();
}

void AKraterDigger::EnterMaze()
{
	if (!Maze || Fuel.IsOut() || IsInMaze())
	{
		return;
	}
	LetCoreGo();
	CameFrom = FTransform(GetControlRotation(), GetActorLocation());
	GoToRing(FMath::Min(MazeRing, Crew().Maze.Done));
	ClientDazzle();
}

bool AKraterDigger::IsCarrying() const
{
	const AKraterGameState* State = GetWorld() ? GetWorld()->GetGameState<AKraterGameState>() : nullptr;
	return State && State->Core.IsCarriedBy(this);
}

USceneComponent* AKraterDigger::GetCoreGrip() const
{
	return IsLocallyControlled() ? static_cast<USceneComponent*>(Camera) : Worn != INDEX_NONE ? Robot->Holder.Get() : nullptr;
}

AKraterCore* AKraterDigger::GetCoreInSight() const
{
	if (!Core || IsInMaze())
	{
		return nullptr;
	}
	if (IsCarrying())
	{
		return Core->IsStandInReach(GetActorLocation()) ? Core : nullptr;
	}
	const FVector Way = Core->GetMiddle() - Camera->GetComponentLocation();
	return Core->IsInReach(GetActorLocation()) && (Way.Size2D() < 60 || (Way.GetSafeNormal() | Sight.Vector()) > 0.6) ? Core : nullptr;
}

void AKraterDigger::LetCoreGo()
{
	if (IsCarrying())
	{
		Crew().Core.PutDown(Ground->GetField(), GetFeet(), FRotator(0, Sight.Yaw, 0).Vector());
		MulticastPlay(uint8(EKraterSound::CoreDown), 1, 1);
		Crew().ForceNetUpdate();
	}
}

void AKraterDigger::ServerCore_Implementation(bool bTake)
{
	FKraterCoreWork& Work = Crew().Core;
	if (!Core || !Ground || Fuel.IsOut())
	{
		return;
	}
	if (!bTake)
	{
		if (IsCarrying() && Core->IsStandInReach(GetActorLocation()))
		{
			Work.State = FKraterCoreWork::Stands;
			Work.Carrier = nullptr;
			MulticastPlay(uint8(EKraterSound::CoreDown), 1, 1);
			ClientTell(TEXT("Çekirdek yerine kondu"), false);
			Crew().ForceNetUpdate();
		}
		else
		{
			LetCoreGo();
		}
		return;
	}
	const TCHAR* Problem = Work.State == FKraterCoreWork::Carried ? IsCarrying() ? TEXT("") : TEXT("Çekirdeği az önce arkadaşın aldı")
		: !Core->IsInReach(GetActorLocation()) ? TEXT("Daha yakına gel")
		: !Work.CanTake(Crew().Maze.IsSealBroken()) ? TEXT("Çekirdek mühürlü: önce yıldız labirentini geç") : TEXT("");
	if (!*Problem && Work.State != FKraterCoreWork::Carried)
	{
		Work.Take(this);
		MulticastPlay(uint8(EKraterSound::CoreLift), 1, 1);
	}
	Settle(Problem);
}

void AKraterDigger::ClientDazzle_Implementation(FLinearColor Colour)
{
	Ears->Play(EKraterSound::GatePass);
	Dazzle(Colour);
}

void AKraterDigger::ServerPress_Implementation(int32 Ring, int32 Cell)
{
	if (!IsInMaze() || Ring < 0 || Ring >= FKraterMaze::Rings || !Maze->GetMaze().Ring[Ring].Switches.Contains(Cell))
	{
		return;
	}
	if (FVector::Dist(Maze->GetSwitch({ Ring, Cell }), GetActorLocation()) > (GetDefault<UKraterTuning>()->MazeReach + GetDefault<UKraterTuning>()->FriendLeash) * 100)
	{
		ClientTell(TEXT("Daha yakına gel"), true);
		return;
	}
	Crew().Maze.Press(Maze->GetMaze(), Ring, Cell);
}

TOptional<FKraterMazeShape::FSpot> AKraterDigger::GetSwitchInReach() const
{
	const TOptional<FKraterMazeShape::FSpot> Spot = IsInMaze() ? Maze->Find(GetActorLocation()) : TOptional<FKraterMazeShape::FSpot>();
	const bool bHas = Spot && Maze->GetMaze().Ring[Spot->Ring].Switches.Contains(Spot->Cell);
	return bHas && FVector::Dist(Maze->GetSwitch(*Spot), GetActorLocation()) < GetDefault<UKraterTuning>()->MazeReach * 100 ? Spot : TOptional<FKraterMazeShape::FSpot>();
}

bool AKraterDigger::IsAtMazeExit() const
{
	const TOptional<FKraterMazeShape::FSpot> Spot = IsInMaze() ? Maze->Find(GetActorLocation()) : TOptional<FKraterMazeShape::FSpot>();
	return IsInMaze() && (Spot ? Spot->Cell == Maze->GetMaze().Ring[Spot->Ring].Start : Maze->IsAtHeart(GetActorLocation()));
}

void AKraterDigger::Use()
{
	if (IsInMaze())
	{
		if (const TOptional<FKraterMazeShape::FSpot> Spot = GetSwitchInReach())
		{
			ServerPress(Spot->Ring, Spot->Cell);
		}
		else if (IsAtMazeExit())
		{
			ServerMaze(EKraterMazeWish::Leave);
		}
		return;
	}
	if (IsCarrying())
	{
		ServerCore(false);
		return;
	}
	if (const int32 Which = GetTurned(); Which != INDEX_NONE)
	{
		if (!bLetsGo)
		{
			bLetsGo = !HasAuthority();
			Ears->Play(EKraterSound::Clank, 0.4f, 1.3f);
			ServerTurn(Crew().Gear.Mirrors[Which].Place, false, TurnWay);
		}
		return;
	}
	if (const int32 Seen = Fuel.IsOut() ? INDEX_NONE : GetMirrorInSight(); Seen != INDEX_NONE)
	{
		TurnWay = Crew().Gear.Mirrors[Seen].Way;
		ServerTurn(Crew().Gear.Mirrors[Seen].Place, true, TurnWay);
		return;
	}
	if (GetCoreInSight())
	{
		if (Crew().Core.CanTake(Crew().Maze.IsSealBroken()))
		{
			ServerCore(true);
		}
		else
		{
			ServerMaze(EKraterMazeWish::Enter);
		}
		return;
	}
	if (IsAtSmallWorld())
	{
		ServerPassOn();
		return;
	}
	if (const FKraterBroken Broken = GetBrokenInReach())
	{
		bMending = true;
		ServerMend(Broken.Machine, Broken.bBelt);
		return;
	}
	if (AKraterGate* Gate = GetGateInSight())
	{
		ServerOpen(Gate);
		return;
	}
	if (IsAtGift())
	{
		ServerTakeGift();
		return;
	}
	if (GetRingInReach() || IsAtMoonHeart())
	{
		ServerLight();
		return;
	}
	if (AActor* Place = GetPlaceInSight())
	{
		if (Place == Furnace)
		{
			if (Bag.Kg > 0 && Selling <= 0)
			{
				Ears->Play(EKraterSound::Pour);
			}
			ServerSell();
		}
		else if (const AKraterStation* Station = Cast<AKraterStation>(Place))
		{
			if (Station->GetKind() == EKraterStation::Fuel && Fuel.Full < 1 && !IsFilling(EKraterStation::Fuel))
			{
				Ears->Play(EKraterSound::Refuel);
			}
			ServerPlug(Station->GetKind());
		}
		else
		{
			StepUp(Place == Bench ? EKraterShop::Bench : Place == Vendor ? EKraterShop::Machines : EKraterShop::Gear);
		}
		return;
	}
	if (AKraterBridge* Bridge = GetPostInReach())
	{
		ServerMoveBridge(Bridge, Bridge->IsSwitchAimed(Camera->GetComponentLocation(), Sight.Vector()));
	}
	else if (AKraterHoist* Hoist = GetHopperInReach())
	{
		TakeFrom(*Hoist);
	}
	else if (AKraterMole* Mole = GetMoleInReach())
	{
		TakeFrom(*Mole);
	}
	else if (AKraterBore* Bore = GetBoreInReach(); Bore && CanMove(*Bore))
	{
		SetDigging(false);
		Ears->Play(EKraterSound::Click);
		Builder->Move(*Bore);
	}
	else if (Bore)
	{
		TakeFrom(*Bore);
	}
	else if (AKraterCatcher* Catcher = GetCatcherInReach())
	{
		TakeFrom(*Catcher);
	}
}

void AKraterDigger::StepUp(EKraterShop To)
{
	if (Fuel.IsOut() && !(bChoosingForDig && To == EKraterShop::Front))
	{
		return;
	}
	Shop = To;
	SetDigging(false);
	Builder->PutAway();
	APlayerController* Player = Cast<APlayerController>(GetController());
	if (Shop != EKraterShop::Front)
	{
		Ears->PlayFlat(EKraterSound::Click);
	}
	if (AKraterTablet* Tablet = GetTablet(Shop); Tablet && Player)
	{
		Tablet->LeanIn(Player);
	}
	else if (Shop == EKraterShop::Front && Player)
	{
		ShowStage(*Player, true);
	}
	else if (Shop == EKraterShop::Menu && Player && IsNetMode(NM_Standalone))
	{
		Player->SetPause(true);
	}
}

void AKraterDigger::PlayMenuSong()
{
	Ears->Sing(EKraterSound::MenuSong, true);
}

void AKraterDigger::ShowStage(APlayerController& Player, bool bOn)
{
	if (!bOn || !FKraterOpening::GetScreen()) { Ears->Sing(EKraterSound::MenuSong, bOn); }
	if (bOn && Ground)
	{
		Stage = GetWorld()->SpawnActor<AKraterStage>();
		Stage->Set(*Ground, Design);
		Player.SetViewTarget(Stage);
		Away = 1; // the hands come up again as the game begins
		Tool->SetHiddenInGame(true, true);
	}
	else if (Stage)
	{
		Player.SetViewTarget(this);
		Stage->Destroy();
		Stage = nullptr;
	}
	if (Player.PlayerCameraManager)
	{
		Player.PlayerCameraManager->SetGameCameraCutThisFrame();
		Player.PlayerCameraManager->OnAudioFadeChangeEvent.AddUniqueDynamic(this, &AKraterDigger::KeepVolume);
		Player.PlayerCameraManager->StartCameraFade(1, 0, bOn ? 0.8f : 0.5f, FLinearColor::Black);
	}
}

void AKraterDigger::TakeFrom(AKraterMachine& Machine)
{
	if (GetBagCap() - Bag.Kg < 1)
	{
		Say(TEXT("Çanta dolu: fırına boşalt"), true);
	}
	else if (Machine.GetStore()->Kg > 0)
	{
		Ears->Play(EKraterSound::Pour);
		ServerTakeFrom(&Machine);
	}
}

bool AKraterDigger::CanReach(const AKraterMachine* Machine)
{
	const TCHAR* Problem = !IsValid(Machine) ? TEXT("Bu makine az önce söküldü") : !Machine->IsInReach(GetActorLocation()) ? TEXT("Daha yakına gel") : nullptr;
	if (Problem)
	{
		ClientTell(Problem, true);
	}
	return !Problem;
}

void AKraterDigger::ServerTakeFrom_Implementation(AKraterMachine* Machine)
{
	if (!CanReach(Machine))
	{
		return;
	}
	FKraterLoad* Store = Machine->GetStore();
	if (!Store || Store->Kg <= 0)
	{
		ClientTell(TEXT("Yükü az önce alındı"), true);
		return;
	}
	Bag.Add(Store->Take(FMath::Max(0.0, GetBagCap() - Bag.Kg)));
}

AKraterTablet* AKraterDigger::GetTablet(EKraterShop At) const
{
	return At == EKraterShop::Machines ? Vendor->GetTablet() : At == EKraterShop::Bench ? Bench->GetTablet() : At == EKraterShop::Gear ? GearShop->GetTablet() : nullptr;
}

void AKraterDigger::LeaveShop()
{
	APlayerController* Player = Cast<APlayerController>(GetController());
	if (AKraterTablet* Tablet = GetTablet(Shop); Tablet && Player)
	{
		Tablet->LeanOut(Player);
	}
	else if (Shop == EKraterShop::Front && Player)
	{
		ShowStage(*Player, false);
	}
	else if (Shop == EKraterShop::Menu && Player && IsNetMode(NM_Standalone))
	{
		Player->SetPause(false);
	}
	Shop = Shop == EKraterShop::Friends && Stage && Crew().bInLobby ? EKraterShop::Front : EKraterShop::None;
	BoughtTime = WordTime;
	Ears->PlayFlat(EKraterSound::Click);
}

void AKraterDigger::TakeBought()
{
	// A belt goes to a hopper: the machine that was bought with it has to stand first
	const bool bWaits = BoughtMachine == EKraterMachine::Belt && Crew().GetHoppersWithoutBelt() == 0;
	const int32* Held = Crew().Stock.Held;
	const int32 First = bWaits && Held[EKraterMachine::Hoist] > 0 ? int32(EKraterMachine::Hoist) : bWaits && Held[EKraterMachine::Bridge] > 0 ? int32(EKraterMachine::Bridge) : bWaits && Held[EKraterMachine::Mole] > 0 ? int32(EKraterMachine::Mole) : BoughtMachine;
	if (Held[First] > 0)
	{
		Builder->Take(First);
	}
}

void AKraterDigger::TakeDown()
{
	if (IsInMaze())
	{
		ServerMaze(EKraterMazeWish::Restart);
		return;
	}
	if (IsCarrying())
	{
		return;
	}
	const bool bFree = !Builder->IsBuilding() || Builder->GetGear() != INDEX_NONE;
	if (const int32 Seen = GetLampInSight(); bFree && Seen != INDEX_NONE)
	{
		ServerTakeLamp(Crew().Gear.Lamps[Seen].Place);
		return;
	}
	if (const int32 Seen = GetMirrorInSight(); bFree && Seen != INDEX_NONE)
	{
		ServerTakeMirror(Crew().Gear.Mirrors[Seen].Place);
		return;
	}
	AKraterMachine* Machine = GetGateInSight();
	Machine = Machine ? Machine : GetPostInReach();
	Machine = Machine ? Machine : GetHopperInReach();
	Machine = Machine ? Machine : GetMoleInReach();
	Machine = Machine ? Machine : GetNestInReach();
	Machine = Machine ? Machine : GetCatcherInReach();
	Machine = Machine ? Machine : GetRigInReach();
	Machine = Machine ? Machine : GetLaserInReach(); // last: it is reached from farther than the others
	if (Machine && !Builder->IsBuilding())
	{
		ServerTakeDown(Machine);
	}
}

void AKraterDigger::Swing()
{
	if (Builder->IsBuilding())
	{
		Builder->Turn();
	}
	else if (AKraterHoist* Hoist = GetHopperInReach(); Hoist && Hoist->CanSwing() && !IsInMaze() && !IsCarrying())
	{
		ServerSwing(Hoist);
	}
}

void AKraterDigger::ServerSwing_Implementation(AKraterHoist* Hoist)
{
	if (!CanReach(Hoist) || !Hoist->CanSwing())
	{
		return;
	}
	const TCHAR* Problem = Hoist->IsBroken() ? TEXT("Bozuk vincin kolu dönmez: önce tamir et") : Hoist->Swing();
	if (Problem)
	{
		ClientTell(Problem, true);
		return;
	}
	MulticastPlay(uint8(EKraterSound::BridgeStep), 0.8f, 0.9f);
	ClientTell(TEXT("Vincin kolu dönüyor"), false);
}

void AKraterDigger::ServerTakeDown_Implementation(AKraterMachine* Machine)
{
	if (!CanReach(Machine))
	{
		return;
	}
	if (Machine->IsBroken()) // or putting it up again would mend it
	{
		ClientTell(TEXT("Bozuk makine sökülmez: önce tamir et"), true);
		return;
	}
	const int32 Kind = Machine->GetKind();
	const AKraterGate* Gate = Cast<AKraterGate>(Machine);
	const bool bInHand = Gate && Gate->IsHalf(); // it has never left the stock
	FKraterLoad Left = Machine->TakeAll();
	Crew().Enlist(*Machine, false);
	Machine->Destroy();
	TArray<double> Ways[2];
	for (const FKraterRimHopper& Other : Crew().GetHoppers())
	{
		Ways[FKraterBelts::SideOf(Other.Along)].Add(FKraterBelts::WayOf(Other.Along));
	}
	const int32 Belts = Crew().Belt.Lines[0].TakeUp(Ways[0], Left) + Crew().Belt.Lines[1].TakeUp(Ways[1], Left); // the lengths that no hopper needs any more
	Crew().Belt.Damage = Crew().Belt.IsLaid() ? Crew().Belt.Damage : FKraterDamage();
	Crew().Stock.Held[Kind] += bInHand ? 0 : 1;
	Crew().Stock.Held[EKraterMachine::Belt] += Belts;
	if (Left.Kg > 0 && Furnace)
	{
		Furnace->Burn(Left);
	}
	MulticastPlay(uint8(EKraterSound::Build), 0.8f, 0.85f);
	ClientTell(FString(KraterMachineNames[Kind]) + (Belts > 0 ? TEXT(" ve boş kalan bandı söküldü: 4 ile yeniden kur") : TEXT(" söküldü: 4 ile yeniden kur")), false);
}

AKraterVendor* AKraterDigger::GetVendorInReach() const
{
	return Vendor && Vendor->IsInReach(GetActorLocation()) ? Vendor : nullptr;
}

AKraterGearShop* AKraterDigger::GetGearShopInReach() const
{
	return GearShop && GearShop->IsInReach(GetActorLocation()) ? GearShop : nullptr;
}

FKraterBroken AKraterDigger::GetBrokenInReach() const
{
	if (!CanMend() || IsInMaze() || IsOnMoon() || IsCarrying() || GetCoreInSight() || IsAtSmallWorld() || GetRingInReach())
	{
		return {};
	}
	const AKraterGate* Gate = GetGateInSight();
	if (Gate && Gate->IsBroken())
	{
		return { GetGateInSight() };
	}
	if (Gate || GetPlaceInSight())
	{
		return {};
	}
	FKraterBroken Found;
	double Near = MAX_dbl;
	for (AKraterMachine* Machine : Crew().GetMachines())
	{
		const double Far = FVector::DistSquared2D(Machine->GetHurt(), GetActorLocation());
		if (Machine->IsBroken() && Far < Near && Machine->IsInReach(GetActorLocation()))
		{
			Near = Far;
			Found.Machine = Machine;
		}
	}
	Found.bBelt = !Found.Machine && Crew().Belt.Damage.bBroken && Crew().Belt.IsInReach(GetActorLocation());
	return Found;
}

FKraterDamage* AKraterDigger::GetDamageOf(const FKraterBroken& Broken) const
{
	return Broken.bBelt ? &Crew().Belt.Damage : IsValid(Broken.Machine) ? &Broken.Machine->GetDamage() : nullptr;
}

void AKraterDigger::ServerMend_Implementation(AKraterMachine* Machine, bool bBelt)
{
	Mended = Machine;
	bMendsBelt = bBelt && !Machine;
	UntilWrench = 0;
}

void AKraterDigger::Mend(float DeltaSeconds)
{
	if (!HasAuthority() || (!Mended.IsValid() && !bMendsBelt))
	{
		return;
	}
	const FKraterBroken What = { Mended.Get(), bMendsBelt };
	FKraterDamage* Damage = GetDamageOf(What);
	const bool bHere = What.bBelt ? Crew().Belt.IsInReach(GetActorLocation()) : What.Machine->IsInReach(GetActorLocation());
	if (!Damage || !Damage->bBroken || !bHere || !CanMend() || Fuel.IsOut() || IsCarrying())
	{
		Mended = nullptr;
		bMendsBelt = false;
		return;
	}
	UntilWrench -= DeltaSeconds;
	if (UntilWrench <= 0)
	{
		UntilWrench = 0.8f;
		MulticastPlay(uint8(EKraterSound::Buy), 0.7f, 0.9f);
	}
	if (Damage->Mend(DeltaSeconds / GetDefault<UKraterTuning>()->MendSeconds))
	{
		ClientTell(FString::Printf(TEXT("%s onarıldı"), KraterMachineNames[What.bBelt ? int32(EKraterMachine::Belt) : What.Machine->GetKind()]), false);
		What.bBelt ? Crew().ForceNetUpdate() : What.Machine->ForceNetUpdate();
	}
}

AKraterGate* AKraterDigger::GetGateInSight() const
{
	const FVector Eye = Camera->GetComponentLocation();
	for (AKraterGate* Gate : Crew().Gates)
	{
		const int32 End = Gate->FindEnd(GetActorLocation());
		const FVector Way = End == INDEX_NONE ? FVector::ZeroVector : Gate->GetEnd(End).TransformPosition(FVector(0, 0, FKraterGateWork::Middle * 100)) - Eye;
		if (End != INDEX_NONE && (Way.Size2D() < 60 || (Way.GetSafeNormal() | Sight.Vector()) > 0.5))
		{
			return Gate;
		}
	}
	return nullptr;
}

AKraterMoonGate* AKraterDigger::GetRingInReach() const
{
	return MoonGate && MoonGate->IsInReach(GetActorLocation()) ? MoonGate : nullptr;
}

void AKraterDigger::ServerLight_Implementation()
{
	if (Fuel.IsOut())
	{
		return;
	}
	const double Now = Crew().GetServerWorldTimeSeconds();
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	if (GetRingInReach() ? Crew().Ring.Light(Now, Tune) : IsAtMoonHeart() && Crew().Veins.LightHeart(Now, Tune))
	{
		Crew().ForceNetUpdate();
	}
}

bool AKraterDigger::IsAtGift() const
{
	return !IsInMaze() && !IsOnMoon() && Crew().Giant.IsInReach(GetActorLocation() / 100, Crew().GetServerWorldTimeSeconds(), *GetDefault<UKraterTuning>());
}

void AKraterDigger::ServerDance_Implementation(int32 Style)
{
	const bool bStart = Style >= 0 && Style < KraterDance::Count && !IsCarrying() && !Fuel.IsOut() && !Crew().bInLobby;
	DanceStyle = bStart ? Style : 0;
	DanceStart = bStart ? Crew().GetServerWorldTimeSeconds() : -1;
	ForceNetUpdate();
}

void AKraterDigger::CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult)
{
	Super::CalcCamera(DeltaTime, OutResult);
	if (!bDanceView) { return; }
	const FVector Focus = GetActorLocation() + FVector(0, 0, 12);
	const FVector Ideal = Focus + DanceOrbit.Vector() * 310;
	FHitResult Hit;
	const FCollisionQueryParams Query(NAME_None, false, this);
	const double Clear = GetWorld()->SweepSingleByChannel(Hit, Focus, Ideal, FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(12), Query) ? Hit.Distance : 310.;
	DanceDistance = FMath::Min(Clear, FMath::FInterpTo(DanceDistance, Clear, double(DeltaTime), 8.));
	OutResult.Location = Focus + DanceOrbit.Vector() * DanceDistance;
	OutResult.Rotation = (-DanceOrbit.Vector()).Rotation();
	OutResult.FOV = 76;
}

void AKraterDigger::ServerSwarm_Implementation(FVector_NetQuantizeNormal Direction)
{
	if (!Ground || Fuel.IsOut() || IsCarrying() || IsInMaze() || IsOnMoon())
	{
		return;
	}
	AKraterGameState& State = Crew();
	const double Now = State.GetServerWorldTimeSeconds();
	FVector Hit;
	if (State.Relics.Total() < FKraterRelics::Count)
	{
		ClientTell(TEXT("Kazıcı sürü için vitrindeki 6 eseri tamamla"), true);
	}
	else if (State.Swarm.Wait(Now) > 0)
	{
		ClientTell(FString::Printf(TEXT("Sürü %d sn sonra hazır"), FMath::CeilToInt(State.Swarm.Wait(Now))), true);
	}
	else if (!Ground->Aim(GetPawnViewLocation(), Direction.GetSafeNormal(), 18, Hit)
		|| !State.Swarm.Place(Ground->GetField(),Hit,FMath::Rand(),Now))
	{
		ClientTell(TEXT("Kazı alanında geniş, açık bir yüzeye bak"), true);
	}
	else
	{
		State.ForceNetUpdate();
		ClientTell(TEXT("Kazıcı sürü iş başında!"), false);
	}
}

void AKraterDigger::ServerTakeGift_Implementation()
{
	if (!Fuel.IsOut() && IsAtGift() && Crew().Giant.Take(this, Crew().GetServerWorldTimeSeconds(), *GetDefault<UKraterTuning>()))
	{
		Crew().ForceNetUpdate();
	}
}

bool AKraterDigger::IsAtSmallWorld() const
{
	if (!Core || IsInMaze() || IsOnMoon() || IsCarrying() || !Crew().Giant.HasCrystal() || !Core->IsSmallWorldInReach(GetActorLocation()))
	{
		return false;
	}
	const FVector Way = Core->GetMiddle() - Camera->GetComponentLocation();
	return Way.Size2D() < 60 || (Way.GetSafeNormal() | Sight.Vector()) > 0.6;
}

bool AKraterDigger::IsGiving() const
{
	const AKraterGameState* State = GetWorld() ? GetWorld()->GetGameState<AKraterGameState>() : nullptr;
	return State && Core && State->Giant.Giver == this && Core->IsSmallWorldInReach(GetActorLocation(), 25) && State->Giant.GetGiving(State->GetServerWorldTimeSeconds()) > 0;
}

void AKraterDigger::ServerReadTheEnd_Implementation()
{
	ReadTheEnd = Crew().Giant.PassedOn;
}

bool AKraterDigger::HasReadTheEnd() const
{
	return ReadTheEnd == Crew().Giant.PassedOn;
}

void AKraterDigger::ServerPassOn_Implementation()
{
	// Not where they look: the host's game hears of that a little later
	if (!Fuel.IsOut() && !IsInMaze() && !IsOnMoon() && !IsCarrying() && Core && Core->IsSmallWorldInReach(GetActorLocation()) && Crew().Giant.PassOn(this, Crew().GetServerWorldTimeSeconds()))
	{
		Crew().ForceNetUpdate();
	}
}

bool AKraterDigger::IsAtMoonHeart() const
{
	return IsOnMoon() && Moon && Moon->GetVeins().IsHeartInReach(GetActorLocation());
}

void AKraterDigger::FillUp()
{
	Fuel = FKraterFuel();
	Battery.Full = 1;
}

void AKraterDigger::Dazzle(const FLinearColor& Colour)
{
	const APlayerController* Player = Cast<APlayerController>(GetController());
	if (Player && Player->PlayerCameraManager)
	{
		Player->PlayerCameraManager->SetGameCameraCutThisFrame(); // or the last place would shine through this one
		Player->PlayerCameraManager->OnAudioFadeChangeEvent.AddUniqueDynamic(this, &AKraterDigger::KeepVolume);
		Player->PlayerCameraManager->StartCameraFade(0.9f, 0, 0.4f, Colour);
	}
}

void AKraterDigger::ServerOpen_Implementation(AKraterGate* Gate)
{
	if (!CanReach(Gate) || Gate->IsBroken() || Gate->IsHalf() || Gate->IsOpen() || Gate->Open())
	{
		return;
	}
	ClientTell(FString::Printf(TEXT("Geçit doluyor: %d sn"), FMath::CeilToInt32(Gate->GetWait())), true);
}

AKraterHoist* AKraterDigger::GetHopperInReach() const
{
	const TObjectPtr<AKraterHoist>* Found = Crew().Hoists.FindByPredicate([this](const AKraterHoist* Hoist) { return Hoist->IsInReach(GetActorLocation()); });
	return Found ? Found->Get() : nullptr;
}

AKraterBridge* AKraterDigger::GetPostInReach() const
{
	for (AKraterHoist* Hoist : Crew().Hoists)
	{
		if (AKraterBridge* Bridge = Cast<AKraterBridge>(Hoist); Bridge && Bridge->IsAtPost(GetActorLocation()))
		{
			return Bridge;
		}
	}
	return nullptr;
}

void AKraterDigger::ServerMoveBridge_Implementation(AKraterBridge* Bridge, bool bTurn)
{
	if (!CanReach(Bridge) || Bridge->IsBroken())
	{
		return;
	}
	if (bTurn)
	{
		Bridge->Turn();
	}
	else if (!Bridge->Advance())
	{
		ClientTell(TEXT("Bu yönde durak kalmadı: anahtarı çevir"), true);
		return;
	}
	MulticastPlay(uint8(EKraterSound::BridgeStep), bTurn ? 0.7f : 1, bTurn ? 1.15f : 1);
}

AKraterMole* AKraterDigger::GetMoleInReach() const
{
	const TObjectPtr<AKraterMole>* Found = Crew().Moles.FindByPredicate([this](const AKraterMole* Mole) { return Mole->IsInReach(GetActorLocation()); });
	return Found ? Found->Get() : nullptr;
}

AKraterNest* AKraterDigger::GetNestInReach() const
{
	const TObjectPtr<AKraterNest>* Found = Crew().Nests.FindByPredicate([this](const AKraterNest* Nest) { return Nest->IsInReach(GetActorLocation()); });
	return Found ? Found->Get() : nullptr;
}

AKraterCatcher* AKraterDigger::GetCatcherInReach() const
{
	const TObjectPtr<AKraterCatcher>* Found = Crew().Catchers.FindByPredicate([this](const AKraterCatcher* Catcher) { return Catcher->IsInReach(GetActorLocation()); });
	return Found ? Found->Get() : nullptr;
}

AKraterLaser* AKraterDigger::GetLaserInReach() const
{
	const TObjectPtr<AKraterLaser>* Found = Crew().Lasers.FindByPredicate([this](const AKraterLaser* Laser) { return Laser->IsInReach(GetActorLocation()); });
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

bool AKraterDigger::Offer(int32 Thing, int32 From, bool bCan, EKraterSound Yes)
{
	const TPair<int32, int32> New(Thing, From);
	if (!HasAuthority() && Asked == New)
	{
		return false;
	}
	Ears->Play(bCan ? Yes : EKraterSound::No);
	Asked = bCan ? New : Asked;
	return bCan;
}

bool AKraterDigger::Buy(int32 Kind)
{
	const int32 From = Crew().Upgrades.Level[Kind];
	const EKraterShop Sells = FKraterUpgrades::IsForMachine(Kind) ? EKraterShop::Machines : EKraterShop::Bench;
	if (!Offer(Kind, From, Shop == Sells && Crew().Upgrades.CanBuy(Kind, Crew().Purse(), *GetDefault<UKraterTuning>()), EKraterSound::Buy))
	{
		return false;
	}
	ServerBuy(Kind, From);
	return true;
}

void AKraterDigger::Settle(const TCHAR* Problem)
{
	if (*Problem)
	{
		ClientTell(Problem, true);
	}
	Crew().ForceNetUpdate(); // the sooner a friend sees what they have, the less they ask for the same again
}

void AKraterDigger::ServerBuy_Implementation(int32 Kind, int32 From)
{
	if (Kind < 0 || Kind >= EKraterUpgrade::Count)
	{
		return;
	}
	const bool bHere = FKraterUpgrades::IsForMachine(Kind) ? GetVendorInReach() != nullptr : GetBenchInReach() != nullptr;
	Settle(!bHere ? TEXT("Daha yakına gel")
		: Crew().Upgrades.Level[Kind] != From ? TEXT("Bu az önce alındı")
		: !Crew().Upgrades.Buy(Kind, Crew().Purse(), *GetDefault<UKraterTuning>()) ? TEXT("Para az önce harcandı") : TEXT(""));
}

bool AKraterDigger::BuyMachine(int32 Machine)
{
	const FKraterStock& Stock = Crew().Stock;
	const int32 Steps = Stock.GetSteps(Machine);
	const bool bUseful = Machine != EKraterMachine::Belt || Crew().HasUseForBelt();
	if (!Offer(EKraterUpgrade::Count + Machine, Steps, Shop == EKraterShop::Machines && bUseful && Stock.CanBuy(Machine, Crew().Purse(), *GetDefault<UKraterTuning>()), EKraterSound::Sale))
	{
		return false;
	}
	BoughtMachine = Stock.bOpen[Machine] ? Machine : BoughtMachine; // its lock alone gives no machine
	ServerBuyMachine(Machine, Steps);
	return true;
}

void AKraterDigger::ServerBuyMachine_Implementation(int32 Machine, int32 Steps)
{
	if (Machine < 0 || Machine >= EKraterMachine::Count)
	{
		return;
	}
	Settle(!GetVendorInReach() ? TEXT("Daha yakına gel")
		: Crew().Stock.GetSteps(Machine) != Steps ? TEXT("Bu az önce alındı")
		: Machine == EKraterMachine::Belt && !Crew().HasUseForBelt() ? TEXT("Yeni bant artık gerekmiyor")
		: !Crew().Stock.Buy(Machine, Crew().Purse(), *GetDefault<UKraterTuning>()) ? TEXT("Para az önce harcandı") : TEXT(""));
}

bool AKraterDigger::BuyGear(int32 Gear)
{
	const int32 Owned = Crew().Gear.GetOwned(Gear);
	if (!Offer(EKraterUpgrade::Count + EKraterMachine::Count + Gear, Owned, Shop == EKraterShop::Gear && Crew().IsSold(Gear) && Crew().Gear.CanBuy(Gear, Crew().Purse(), *GetDefault<UKraterTuning>()), EKraterSound::Buy))
	{
		return false;
	}
	ServerBuyGear(Gear, Owned);
	return true;
}

void AKraterDigger::ServerBuyGear_Implementation(int32 Gear, int32 Owned)
{
	if (Gear < 0 || Gear >= EKraterGear::Count || !Crew().IsSold(Gear))
	{
		return;
	}
	Settle(!GetGearShopInReach() ? TEXT("Daha yakına gel")
		: Crew().Gear.GetOwned(Gear) != Owned ? TEXT("Bu az önce alındı")
		: !Crew().Gear.Buy(Gear, Crew().Purse(), *GetDefault<UKraterTuning>()) ? TEXT("Para az önce harcandı") : TEXT(""));
}

void AKraterDigger::Tap()
{
	Ears->PlayFlat(EKraterSound::Press);
}

void AKraterDigger::Pass()
{
	Ears->PlayFlat(EKraterSound::Pass);
}

AKraterGround* AKraterDigger::GetGroundHere() const
{
	return IsOnMoon() && Moon && Moon->GetField().IsMade() ? Moon.Get() : Ground.Get();
}

FVector AKraterDigger::GetFeet() const
{
	return Ground->ToField(GetActorLocation() - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight()));
}

float AKraterDigger::GetDepth() const
{
	const FVector Feet = GetActorLocation() - GetActorUpVector() * GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	return IsOnMoon() ? FMath::Max(0.0, FKraterMoonPlace::Radius - FVector::Dist(Feet, FKraterMoonPlace::GetMiddle()) / 100) : Ground ? FMath::Max(0.0, -GetFeet().Z) : 0;
}

int32 AKraterDigger::GetLayer() const
{
	const AKraterGround* Here = GetGroundHere();
	return Here ? Here->GetField().LayerAt(Here->ToField(GetActorLocation() - GetActorUpVector() * (GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 20))) : 0;
}
