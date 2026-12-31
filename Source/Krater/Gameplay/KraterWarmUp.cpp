#include "KraterWarmUp.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "Misc/FileHelper.h"
#include "Krater.h"
#include "KraterDigger.h"
#include "KraterHUD.h"
#include "KraterOpening.h"
#include "KraterStage.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Camera/CameraComponent.h"
#include "Components/DecalComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/Material.h"
#include "PipelineStateCache.h"
#include "ProceduralMeshComponent.h"
#include "UObject/UObjectIterator.h"
#include "Widgets/SWidget.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#endif

namespace
{
	/** The things stand in rows before the camera, high over the camp, where there is nothing else. In centimetres. */
	const FVector Stand(0, -2800, 30000);
	constexpr float Ahead = 1200, Apart = 64, Big = 52;
	constexpr int32 Across = 34, Rows = 19;
	/** How many things come up in one picture, and how many pictures each view gets: some of the light is only worked out some pictures later. */
	constexpr int32 PerPicture = 6, PicturesEach = 4;
	/** Seconds after which it goes on even if it is not done. */
	constexpr double MostLoading = 120, MostSettling = 60, MostOpening = 6;
	/** What share of the mould each stage fills. */
	constexpr float Shares[] = { 0.15f, 0.35f, 0.2f, 0.25f, 0.05f, 0 };
}


AKraterWarmUp::AKraterWarmUp()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true;
	GetCameraComponent()->SetFieldOfView(90);
	GetCameraComponent()->SetConstraintAspectRatio(false);
}

bool AKraterWarmUp::IsOn(const UObject& Context)
{
	return UGameplayStatics::GetActorOfClass(&Context, StaticClass()) != nullptr;
}

void AKraterWarmUp::Begin(const TSharedPtr<SWidget>& InScreen, TFunction<void()> InReady)
{
	Screen = InScreen;
	TArray<uint8> Data;
	FWaveModInfo Info;
	if (Screen && FFileHelper::LoadFileToArray(Data, *(FPaths::ProjectContentDir() / TEXT("Krater/Interface/Loading.wav")))
		&& Info.ReadWaveInfo(Data.GetData(), Data.Num()) && *Info.pBitsPerSample == 16 && Info.SampleDataSize > 0)
	{
		BootPCM.Append(Info.SampleDataStart, Info.SampleDataSize);
		BootWave = NewObject<USoundWaveProcedural>(this);
		BootWave->SetSampleRate(*Info.pSamplesPerSec);
		BootWave->NumChannels = *Info.pChannels;
		BootWave->Duration = INDEFINITELY_LOOPING_DURATION;
		BootWave->QueueAudio(BootPCM.GetData(), BootPCM.Num());
		BootSound = UGameplayStatics::CreateSound2D(this, BootWave, .65f);
		if (BootSound)
		{
			BootSound->FadeIn(.35f);
			UE_LOG(LogKrater, Display, TEXT("Warm-up: loading audio started (%d PCM bytes)"), BootPCM.Num());
		}
	}
	Ready = MoveTemp(InReady);
	StageStart = FPlatformTime::Seconds();
	bWords = GAreScreenMessagesEnabled;
	GAreScreenMessagesEnabled = false; // the engine's own notes would lie over the screen
	SetActorLocationAndRotation(Stand, FRotator::ZeroRotator);
	if (UGameViewportClient* View = GetWorld()->GetGameViewport(); View && Screen)
	{
		View->AddViewportWidgetContent(Screen.ToSharedRef(), 100); // over everything
	}
	IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
	Registry.ScanPathsSynchronous({ TEXT("/Game/Krater") });
	TArray<FAssetData> Found;
	Registry.GetAssetsByPath(TEXT("/Game/Krater"), Found, true);
	TArray<FSoftObjectPath> Paths;
	for (const FAssetData& Each : Found)
	{
		Paths.Add(Each.GetSoftObjectPath());
	}
	Load = GetGameInstance()->GetSubsystem<UKraterWelcome>()->Keep(Paths);
}

void AKraterWarmUp::EndPlay(const EEndPlayReason::Type Reason)
{
	if (IsValid(BootSound) && BootSound->IsPlaying()) { BootSound->FadeOut(.25f, 0); }
	GAreScreenMessagesEnabled = bWords;
	if (UGameViewportClient* View = GetWorld()->GetGameViewport(); View && Screen)
	{
		View->RemoveViewportWidgetContent(Screen.ToSharedRef());
	}
	Super::EndPlay(Reason);
}

void AKraterWarmUp::Next(EStage To)
{
	UE_LOG(LogKrater, Display, TEXT("Warm-up: stage %d took %.1f s, %d pictures"), int32(Stage), FPlatformTime::Seconds() - StageStart, Times.Num());
	Stage = To;
	StageStart = FPlatformTime::Seconds();
	Times.Reset();
	Pictures = 0;
}

void AKraterWarmUp::Take(const UPrimitiveComponent& Like)
{
	const UStaticMeshComponent* Model = Cast<UStaticMeshComponent>(&Like);
	const UInstancedStaticMeshComponent* Many = Cast<UInstancedStaticMeshComponent>(&Like);
	if (!Model || !Model->GetStaticMesh() || Model->bVisibleInSceneCaptureOnly)
	{
		return;
	}
	uint32 Key = HashCombine(GetTypeHash(Model->GetStaticMesh()), GetTypeHash(Many ? Many->NumCustomDataFloats + 1 : 0));
	Key = HashCombine(Key, (Model->CastShadow ? 1 : 0) + (Model->bVisibleInRayTracing ? 2 : 0) + (Model->bAffectDistanceFieldLighting ? 4 : 0) + 8 * int32(Model->FirstPersonPrimitiveType));
	for (int32 N = 0; N < Model->GetNumMaterials(); N++)
	{
		const UMaterialInterface* Paint = Model->GetMaterial(N);
		Key = HashCombine(Key, GetTypeHash(Paint ? Paint->GetMaterial() : nullptr)); // copies of a paint with other colours are drawn the same way
	}
	bool bKnown = false;
	Known.Add(Key, &bKnown);
	if (bKnown)
	{
		return;
	}
	UStaticMeshComponent* Piece = Many ? NewObject<UInstancedStaticMeshComponent>(this) : NewObject<UStaticMeshComponent>(this);
	Piece->SetStaticMesh(Model->GetStaticMesh());
	for (int32 N = 0; N < Model->GetNumMaterials(); N++)
	{
		Piece->SetMaterial(N, Model->GetMaterial(N));
	}
	Piece->SetCastShadow(Model->CastShadow);
	Piece->SetVisibleInRayTracing(Model->bVisibleInRayTracing);
	Piece->SetAffectDistanceFieldLighting(Model->bAffectDistanceFieldLighting);
	Piece->SetFirstPersonPrimitiveType(Model->FirstPersonPrimitiveType);
	if (UInstancedStaticMeshComponent* Pool = Cast<UInstancedStaticMeshComponent>(Piece))
	{
		Pool->SetNumCustomDataFloats(Many->NumCustomDataFloats);
	}
	Pieces.Add(Piece);
}

void AKraterWarmUp::Gather()
{
	// Every part that is in this world, or that a class of the game brings along
	const UPackage* Game = AKraterWarmUp::StaticClass()->GetOutermost();
	TArray<const UActorComponent*> Parts;
	for (TObjectIterator<UActorComponent> It; It; ++It)
	{
		const bool bOfClass = It->IsTemplate() && It->GetOuter()->GetClass()->GetOutermost() == Game;
		if (bOfClass || (!It->IsTemplate() && It->GetWorld() == GetWorld()))
		{
			Parts.Add(*It);
		}
	}
	const auto Stay = [this](USceneComponent* Piece) { Pieces.Add(Piece); };
	const auto IsNew = [this](uint32 Key) { bool bKnown = false; Known.Add(Key, &bKnown); return !bKnown; };
	for (const UActorComponent* Part : Parts)
	{
		if (const UPrimitiveComponent* Drawn = Cast<UPrimitiveComponent>(Part))
		{
			Take(*Drawn);
			if (const UProceduralMeshComponent* Shaped = Cast<UProceduralMeshComponent>(Drawn))
			{
				for (int32 N = 0; N < Shaped->GetNumMaterials(); N++)
				{
					UMaterialInterface* Paint = Shaped->GetMaterial(N);
					if (Paint && IsNew(HashCombine(GetTypeHash(Paint->GetMaterial()), 77 + (Shaped->CastShadow ? 1 : 0))))
					{
						UProceduralMeshComponent* Piece = NewObject<UProceduralMeshComponent>(this);
						const TArray<FVector> Square = { FVector(0, -50, -50), FVector(0, 50, -50), FVector(0, 50, 50), FVector(0, -50, 50) }, Ways = { -FVector::XAxisVector, -FVector::XAxisVector, -FVector::XAxisVector, -FVector::XAxisVector };
						Piece->CreateMeshSection_LinearColor(0, Square, { 0, 1, 2, 0, 2, 3, 0, 2, 1, 0, 3, 2 }, Ways, { FVector2D(0, 0), FVector2D(1, 0), FVector2D(1, 1), FVector2D(0, 1) }, {}, {}, false);
						Piece->SetMaterial(0, Paint);
						Piece->SetCastShadow(Shaped->CastShadow);
						Stay(Piece);
					}
				}
			}
		}
		else if (const UPointLightComponent* Lamp = Cast<UPointLightComponent>(Part)) // cones are of that kind too
		{
			const USpotLightComponent* Cone = Cast<USpotLightComponent>(Lamp);
			if (IsNew(HashCombine(GetTypeHash(Lamp->GetClass()), (Lamp->CastShadows ? 1 : 0) + (Lamp->SourceRadius > 0 ? 2 : 0) + (Lamp->SourceLength > 0 ? 4 : 0) + (Lamp->LightFunctionMaterial ? 8 : 0) + (Lamp->VolumetricScatteringIntensity > 0 ? 16 : 0) + (Lamp->SpecularScale > 0 ? 32 : 0))))
			{
				UPointLightComponent* Piece = Cone ? NewObject<USpotLightComponent>(this) : NewObject<UPointLightComponent>(this);
				Piece->SetIntensity(3000);
				Piece->SetAttenuationRadius(700);
				Piece->SetSourceRadius(Lamp->SourceRadius);
				Piece->SetSourceLength(Lamp->SourceLength);
				Piece->SetCastShadows(Lamp->CastShadows);
				Piece->SetSpecularScale(Lamp->SpecularScale);
				Piece->SetVolumetricScatteringIntensity(Lamp->VolumetricScatteringIntensity);
				Piece->SetLightFunctionMaterial(Lamp->LightFunctionMaterial);
				Stay(Piece);
			}
		}
		else if (const UPostProcessComponent* Tint = Cast<UPostProcessComponent>(Part); Tint && !Tint->IsTemplate())
		{
			Tints.Add(Tint->Settings);
		}
		else if (const UDecalComponent* Mark = Cast<UDecalComponent>(Part))
		{
			if (UMaterialInterface* Paint = Mark->GetDecalMaterial(); Paint && IsNew(HashCombine(GetTypeHash(Paint->GetMaterial()), 99)))
			{
				UDecalComponent* Piece = NewObject<UDecalComponent>(this);
				Piece->SetDecalMaterial(Paint);
				Stay(Piece);
			}
		}
	}

	// And every model and paint there is, for what is only put together during the game
	UStaticMesh* Ball = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	TArray<UObject*> All;
	Load->GetLoadedAssets(All);
	UStaticMeshComponent* Try = NewObject<UStaticMeshComponent>(this);
	UInstancedStaticMeshComponent* TryMany = NewObject<UInstancedStaticMeshComponent>(this);
	for (UObject* Each : All)
	{
		if (UStaticMesh* Mesh = Cast<UStaticMesh>(Each))
		{
			Try->EmptyOverrideMaterials();
			Try->SetStaticMesh(Mesh);
			Take(*Try);
		}
		else if (USkeletalMesh* Body = Cast<USkeletalMesh>(Each))
		{
			USkeletalMeshComponent* Piece = NewObject<USkeletalMeshComponent>(this);
			Piece->SetSkeletalMeshAsset(Body);
			Stay(Piece);
		}
		else if (UMaterialInterface* Paint = Cast<UMaterialInterface>(Each); Paint && Paint->GetMaterial()->MaterialDomain == MD_Surface)
		{
			Try->SetStaticMesh(Ball);
			Try->SetMaterial(0, Paint);
			Take(*Try);
			if (Paint->GetMaterial()->GetUsageByFlag(MATUSAGE_InstancedStaticMeshes))
			{
				TryMany->SetStaticMesh(Ball);
				TryMany->SetMaterial(0, Paint);
				Take(*TryMany);
			}
		}
	}
	UE_LOG(LogKrater, Display, TEXT("Warm-up: %d assets, %d things to draw, %d tints"), All.Num(), Pieces.Num(), Tints.Num());
}

void AKraterWarmUp::Put(int32 Nth)
{
	USceneComponent* Piece = Pieces[Nth];
	const int32 Cell = Nth % (Across * Rows);
	const FVector Place = Stand + FVector(Ahead, (Cell % Across - (Across - 1) / 2.f) * Apart, (Cell / Across - (Rows - 1) / 2.f) * Apart);
	if (UPrimitiveComponent* Drawn = Cast<UPrimitiveComponent>(Piece))
	{
		Drawn->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Drawn->SetUsingAbsoluteLocation(true);
		Drawn->SetUsingAbsoluteScale(true);
		float Size = 50;
		if (const UStaticMeshComponent* Model = Cast<UStaticMeshComponent>(Piece))
		{
			Size = Model->GetStaticMesh()->GetBounds().SphereRadius;
		}
		else if (const USkeletalMeshComponent* Body = Cast<USkeletalMeshComponent>(Piece))
		{
			Size = Body->GetSkeletalMeshAsset()->GetBounds().SphereRadius;
		}
		Drawn->SetWorldScale3D(FVector(Big / 2 / FMath::Max(Size, 1.f)));
		Drawn->SetWorldLocation(Place);
		Drawn->RegisterComponent();
		if (UInstancedStaticMeshComponent* Pool = Cast<UInstancedStaticMeshComponent>(Drawn))
		{
			const int32 One = Pool->AddInstance(FTransform::Identity);
			for (int32 N = 0; N < Pool->NumCustomDataFloats; N++)
			{
				Pool->SetCustomDataValue(One, N, 0.5f, true);
			}
		}
		return;
	}
	Piece->SetUsingAbsoluteLocation(true);
	Piece->SetWorldLocationAndRotation(Place - FVector(120, 0, 0), FRotator::ZeroRotator); // a lamp shines on the things behind it, and a mark lies on them
	Piece->RegisterComponent();
}

void AKraterWarmUp::FindViews()
{
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (*It == this || It->GetClass()->GetOutermost() != GetClass()->GetOutermost())
		{
			continue;
		}
		if (const UCameraComponent* Eyes = It->FindComponentByClass<UCameraComponent>()) // the player's own, and those that look at the tablets
		{
			Views.Add(FTransform(Eyes->GetComponentRotation(), Eyes->GetComponentLocation()));
		}
		FVector Middle, Half;
		It->GetActorBounds(false, Middle, Half);
		if (Half.Size() > 10)
		{
			const FVector Eye = Middle + FVector(0.55, 0.75, 0.45) * FMath::Clamp(Half.Size() * 1.6, 250., 6000.);
			Views.Add(FTransform((Middle - Eye).Rotation(), Eye));
		}
	}
}

bool AKraterWarmUp::IsSteady() const
{
	int32 Waiting = PipelineStateCache::NumActivePrecacheRequests();
#if WITH_EDITOR
	Waiting += FAssetCompilingManager::Get().GetNumRemainingAssets();
#endif
	constexpr int32 Last = 24;
	if (Waiting > 0 || Times.Num() < Last)
	{
		return false;
	}
	float Sum = 0, Most = 0;
	for (const float Time : TConstArrayView<float>(Times).Right(Last))
	{
		Sum += Time;
		Most = FMath::Max(Most, Time);
	}
	return Most < 2 * Sum / Last;
}

void AKraterWarmUp::Tick(float Seconds)
{
	Super::Tick(Seconds);
	if (BootWave && BootWave->GetAvailableAudioByteCount() < BootPCM.Num() / 2)
	{
		BootWave->QueueAudio(BootPCM.GetData(), BootPCM.Num());
	}
	Times.Add(FApp::GetDeltaTime());
	APlayerController* Player = GetWorld()->GetFirstPlayerController();
	AKraterHUD* Gauges = Player ? Player->GetHUD<AKraterHUD>() : nullptr;
	float Done = 0;
	const EStage Now = Stage; // it may go on below, and what is done is of this one
	switch (Stage)
	{
	case Loads:
		if (Player && Player->GetViewTarget() != this)
		{
			Player->SetViewTarget(this);
			FInputModeUIOnly Keys;
			if (Screen)
			{
				Keys.SetWidgetToFocus(Screen);
			}
			Player->SetInputMode(Keys);
		}
		Done = Load->GetProgress();
		if (Player && ((Load->HasLoadCompleted() && Times.Num() > 3) || IsLate(MostLoading)))
		{
			Gather();
			Next(Draws);
		}
		break;
	case Draws:
		for (int32 N = 0; N < PerPicture && Shown < Pieces.Num(); N++)
		{
			Put(Shown++);
		}
		Done = float(Shown) / FMath::Max(1, Pieces.Num());
		if (Shown == Pieces.Num() && ++Pictures > 12)
		{
			FindViews();
			if (Gauges)
			{
				Gauges->Rehearse(true);
			}
			Next(LooksAround);
		}
		break;
	case LooksAround:
	{
		// The things stay up behind the camera's back, and the tints of the places come one by one
		const int32 Nth = Pictures++ / PicturesEach;
		Done = float(Nth) / FMath::Max(1, Views.Num() + Tints.Num());
		if (Views.IsValidIndex(Nth))
		{
			SetActorLocationAndRotation(Views[Nth].GetLocation(), Views[Nth].GetRotation());
		}
		else if (Tints.IsValidIndex(Nth - Views.Num()))
		{
			GetCameraComponent()->PostProcessSettings = Tints[Nth - Views.Num()];
			GetCameraComponent()->PostProcessBlendWeight = 1;
		}
		else
		{
			GetCameraComponent()->PostProcessBlendWeight = 0;
			SetActorLocationAndRotation(Stand, FRotator::ZeroRotator);
			if (Gauges)
			{
				Gauges->Rehearse(false);
			}
			Next(Settles);
		}
		break;
	}
	case Settles:
		Done = 1 - FMath::Exp(-(FPlatformTime::Seconds() - StageStart) / 7); // how long the driver needs is not known, but the metal must not stand still
		if (IsSteady() || IsLate(MostSettling))
		{
			if (BootSound) { UE_LOG(LogKrater, Display, TEXT("Warm-up: loading audio playing %d, queued %d"), BootSound->IsPlaying(), BootWave->GetAvailableAudioByteCount()); }
			for (USceneComponent* Piece : Pieces)
			{
				Piece->DestroyComponent();
			}
			if (Player)
			{
				Player->SetViewTarget(Player->GetPawn());
				Player->SetInputMode(FInputModeGameOnly()); // the start menu asks for the mouse itself
			}
			Ready();
			Next(Opens);
		}
		break;
	case Opens:
		Done = 1;
		if ((IsSteady() && (!Screen || FKraterOpening::IsFull())) || IsLate(MostOpening))
		{
			FKraterOpening::Leave();
			if (BootSound) { BootSound->FadeOut(.4f, 0); }
			Next(Melts);
		}
		break;
	case Melts:
		if (FKraterOpening::HasLeft())
		{
			if (AKraterDigger* Pawn = Player ? Cast<AKraterDigger>(Player->GetPawn()) : nullptr)
			{
				if (Pawn->GetShop() == EKraterShop::Front) { Pawn->PlayMenuSong(); }
			}
			Destroy();
		}
		return;
	}
	float Before = 0;
	for (int32 N = 0; N < Now; N++)
	{
		Before += Shares[N];
	}
	FKraterOpening::Reach(Before + Shares[Now] * Done);
}
