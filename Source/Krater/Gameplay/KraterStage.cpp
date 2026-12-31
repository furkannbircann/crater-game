#include "KraterStage.h"
#include "KraterDigger.h"
#include "KraterField.h"
#include "KraterGround.h"
#include "KraterTrio.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/Engine.h"
#include "Engine/AssetManager.h"
#include "Engine/GameInstance.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"

AKraterStage::AKraterStage()
{
	Lamp = CreateDefaultSubobject<USpotLightComponent>(TEXT("Lamp"));
	Lamp->SetupAttachment(RootComponent);
	Lamp->SetIntensityUnits(ELightUnits::Candelas);
	Lamp->SetIntensity(60);
	Lamp->SetLightColor(FLinearColor(1, 0.82f, 0.6f));
	Lamp->SetInnerConeAngle(10);
	Lamp->SetOuterConeAngle(30);
	Lamp->SetAttenuationRadius(1500);
	Lamp->SetCastShadows(false);
}

void AKraterStage::Set(const AKraterGround& Ground, int32 Design)
{
	// Before the furnace, on the strip that nobody can dig, half turned to the camera
	const FVector2D Spot(0.6, -28);
	const FVector Feet = Ground.GetActorTransform().TransformPosition(FVector(Spot, FKraterField::CraterHeight(Spot.X, Spot.Y)) * 100);
	FActorSpawnParameters Always;
	Always.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn; // the player may stand right there
	const double Half = GetDefault<AKraterDigger>()->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	Robot = GetWorld()->SpawnActor<AKraterDigger>(Feet + FVector(0, 0, Half), FRotator(0, 74, 0), Always);
	Robot->SetActorEnableCollision(false);
	Robot->GetCharacterMovement()->DisableMovement();
	Robot->SetDesign(Design);

	Trio = GetWorld()->SpawnActor<AKraterTrio>();

	// From over the pit. The robot stands on the right, so the menu has the left
	const FVector Eye = Feet + FVector(549.5, 842.2, 370);
	FRotator Way = (Feet + FVector(0, 0, 95) - Eye).Rotation();
	Way.Yaw -= 13;
	SetActorLocationAndRotation(Eye, Way);
	GetCameraComponent()->SetFieldOfView(50);
	GetCameraComponent()->SetConstraintAspectRatio(false);
	const FVector Pole = Feet + FVector(180, 520, 330);
	Lamp->SetWorldLocationAndRotation(Pole, (Feet + FVector(0, 0, 100) - Pole).Rotation());
}

void AKraterStage::EndPlay(const EEndPlayReason::Type Reason)
{
	for (AActor* Shown : { static_cast<AActor*>(Robot), static_cast<AActor*>(Trio) })
	{
		if (Shown && Reason == EEndPlayReason::Destroyed) // or they go with the level
		{
			Shown->Destroy();
		}
	}
	Super::EndPlay(Reason);
}

bool UKraterWelcome::TakeTurn(bool bNobodyThere)
{
	UWorld* World = GetGameInstance()->GetWorld();
	const bool bShow = bReturning || (!bOver && !bNobodyThere);
	bReturning = false;
	bOver = true;
	return bShow && World && World->IsNetMode(NM_Standalone) && !GEngine->PendingNetGameFromWorld(World);
}

TSharedPtr<FStreamableHandle> UKraterWelcome::Keep(const TArray<FSoftObjectPath>& Paths)
{
	Kept = UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths, FStreamableDelegate(), FStreamableManager::DefaultAsyncLoadPriority, true);
	return Kept;
}
