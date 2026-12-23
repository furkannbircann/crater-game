#include "KraterDemo.h"
#include "Krater.h"
#include "KraterDigger.h"
#include "KraterField.h"
#include "KraterFurnace.h"
#include "KraterGround.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

AKraterDemo::AKraterDemo()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AKraterDemo::ShootAt(float Seconds, const TCHAR* Name)
{
	if (ShotTime < 0 && StepTime > Seconds)
	{
		ShotTime = StepTime;
		FString Folder;
		FParse::Value(FCommandLine::Get(), TEXT("KraterShots="), Folder);
		FScreenshotRequest::RequestScreenshot(FPaths::Combine(Folder, FString(Name) + TEXT(".png")), true, false);
	}
}

void AKraterDemo::Hold(const FKey& Key, bool bDown)
{
	APlayerController* Player = GetWorld()->GetFirstPlayerController();
	if (Player->IsInputKeyDown(Key) == bDown)
	{
		return;
	}
	UE_LOG(LogKrater, Display, TEXT("KraterDemo: %.2f s %s %s, window focused %d"), StepTime, *Key.ToString(), bDown ? TEXT("down") : TEXT("up"), FSlateApplication::Get().IsActive());
	Player->InputKey(FInputKeyEventArgs(nullptr, IPlatformInputDeviceMapper::Get().GetDefaultInputDevice(), Key, bDown ? IE_Pressed : IE_Released, 0));
}

void AKraterDemo::MoveMouse(float X, float Y) const
{
	const FInputDeviceId Mouse = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
	APlayerController* Player = GetWorld()->GetFirstPlayerController();
	Player->InputKey(FInputKeyEventArgs(nullptr, Mouse, EKeys::MouseX, X, GetWorld()->GetDeltaSeconds(), 1, 0));
	Player->InputKey(FInputKeyEventArgs(nullptr, Mouse, EKeys::MouseY, Y, GetWorld()->GetDeltaSeconds(), 1, 0));
}

void AKraterDemo::Look(float Yaw, float Pitch) const
{
	Digger->GetController()->SetControlRotation(FRotator(Pitch, Yaw, 0));
}

void AKraterDemo::Walk(const FVector& To) const
{
	Digger->AddMovementInput((To - Digger->GetActorLocation()).GetSafeNormal2D());
}

void AKraterDemo::Next(const TCHAR* Measured)
{
	const FVector Moved = (Digger->GetActorLocation() - StepStart) / 100;
	UE_LOG(LogKrater, Display, TEXT("KraterDemo: %s | %.1f s, sideways %.1f m, up %.1f m, depth %.1f m | %.0f fps, worst frame %.0f ms | most chunks at once %d, worst redraw %.1f ms | bag %.0f kg worth %.1f, money %.1f"),
		Measured, StepTime, Moved.Size2D(), Moved.Z, Digger->GetDepth(), Frames / FMath::Max(FrameSeconds, 0.01f), WorstFrame * 1000, MostChunks, WorstRedraw, Digger->GetBag().Kg, Digger->GetBag().Value, GetWorld()->GetGameStateChecked<AKraterGameState>()->Money);
	Step++;
	StepTime = FrameSeconds = WorstFrame = 0;
	ShotTime = -1;
	StepStart = Digger->GetActorLocation();
	Frames = MostChunks = 0;
	WorstRedraw = 0;
}

void AKraterDemo::Put(const FVector& Place) const
{
	Digger->GetCharacterMovement()->StopMovementImmediately();
	Digger->SetActorLocation(Place, false, nullptr, ETeleportType::TeleportPhysics);
}

/** A wide stepped pit through every layer, as late in the game. */
void AKraterDemo::DigBigPit() const
{
	const double Start = FPlatformTime::Seconds();
	int32 Bites = 0;
	for (double Z = -0.5; Z > -60; Z -= 2.6)
	{
		const double Wide = 19 + FMath::GridSnap(Z, 6.0) * 0.27;
		for (double Y = -Wide; Y <= Wide; Y += 2.6)
		{
			for (double X = -Wide; X <= Wide; X += 2.6)
			{
				if (X * X + Y * Y < Wide * Wide)
				{
					Digger->GetGround()->Dig({ FVector(X, Y, Z), 3.6f, EKraterLayer::VoidGlass });
					Bites++;
				}
			}
		}
	}
	UE_LOG(LogKrater, Display, TEXT("KraterDemo: %d bites in %.2f s"), Bites, FPlatformTime::Seconds() - Start);
}

void AKraterDemo::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Digger)
	{
		const APlayerController* Player = GetWorld()->GetFirstPlayerController();
		Digger = Player ? Cast<AKraterDigger>(Player->GetPawn()) : nullptr;
		if (!Digger || !Digger->GetGround())
		{
			Digger = nullptr;
			return;
		}
		StepStart = Digger->GetActorLocation();
	}
	StepTime += DeltaSeconds;
	// Saving a picture stalls the game, and so does the first moment after a jump to another place
	int32 Last = MAX_int32;
	FParse::Value(FCommandLine::Get(), TEXT("KraterLast="), Last);
	if (Step > Last)
	{
		Step = MAX_int32;
	}
	if (StepTime > (Step == 0 ? 3.f : 0.5f) && (ShotTime < 0 || StepTime > ShotTime + 1))
	{
		Frames++;
		FrameSeconds += DeltaSeconds;
		WorstFrame = FMath::Max(WorstFrame, DeltaSeconds);
	}
	if (Step > 0)
	{
		MostChunks = FMath::Max(MostChunks, Digger->GetGround()->GetLastRedrawChunks());
		WorstRedraw = FMath::Max(WorstRedraw, Digger->GetGround()->GetLastRedrawMs());
	}

	switch (Step)
	{
	case 0: // the start, with time for the shaders
		if (StepTime < 7) { Look(90, -26); }
		else { MoveMouse(3, 2); }
		ShootAt(6, TEXT("start"));
		if (StepTime > 7.5f)
		{
			const FRotator View = Digger->GetControlRotation();
			UE_LOG(LogKrater, Display, TEXT("KraterDemo: mouse right and up turned the view by %.1f and %.1f degrees"), View.Yaw - 90, FRotator::NormalizeAxis(View.Pitch) + 26);
			Next(TEXT("start"));
		}
		break;
	case 1: // onto the claim, and straight down
		Look(90 + (StepTime < 1 ? 0 : StepTime < 6 ? 100 * FMath::Sin(StepTime * 2) : 40), StepTime < 1 ? -10 : -72);
		Hold(EKeys::W, StepTime < 1);
		Hold(EKeys::LeftMouseButton, StepTime > 1);
		ShootAt(6.6f, TEXT("digging"));
		if (StepTime > 11)
		{
			Shaft = Digger->GetActorLocation();
			Next(TEXT("dig down"));
		}
		break;
	case 2: // out with the jetpack, the bag full
		Hold(EKeys::LeftMouseButton, false);
		Look(-90, 10);
		Walk(FVector(0, -2300, 0));
		Hold(EKeys::SpaceBar, FMath::Fmod(StepTime, 5.f) < 4.6f);
		if (StepTime > 12 || (Digger->GetDepth() <= 0.3f && Digger->GetActorLocation().Y < Shaft.Y - 250))
		{
			Hold(EKeys::SpaceBar, false);
			Next(TEXT("climb out"));
			Put(FVector(520, -2230, 110));
		}
		break;
	case 3: // to the furnace
		Look(StepTime < 2 ? -136 : -90, 6);
		ShootAt(1.4f, TEXT("furnace"));
		if (StepTime > 2 && FVector::Dist2D(Digger->GetActorLocation(), FVector(0, -2390, 0)) > 30) { Walk(FVector(0, -2390, 0)); }
		if (StepTime > 4.5f) { Next(TEXT("at the furnace")); }
		break;
	case 4: // emptying the bag
		Look(-90, 6);
		Hold(EKeys::E, StepTime < 0.2f);
		ShootAt(0.5f, TEXT("selling"));
		if (StepTime > 3) { Next(TEXT("sell")); }
		break;
	case 5: // walking over the hole must drop into it
		Look(90, -40);
		Walk(Shaft);
		if (StepTime > 4) { Next(TEXT("walk into the hole")); }
		break;
	case 6: // a tunnel, walking on
		Look(90 + (StepTime < 4.5f ? 25 * FMath::Sin(StepTime * 5) : 8), StepTime < 4.5f ? -35 + 32 * FMath::Sin(StepTime * 3.1f) : -12);
		Walk(Shaft + FVector(0, 3000, 0));
		Hold(EKeys::LeftMouseButton, StepTime < 5); // the bag must not fill: the last step needs room in it
		ShootAt(4.6f, TEXT("tunnel"));
		if (StepTime > 5.5f) { DigBigPit(); Next(TEXT("tunnel")); Put(FVector(0, -2320, 110)); }
		break;
	case 7: // from the rim of a big pit
		Look(90, -27);
		ShootAt(4, TEXT("layers"));
		if (StepTime > 6.5f) { Next(TEXT("rim of the big pit")); Put(FVector(0, -200, -4000)); }
		break;
	case 8: // from its floor, by lamp light
		Look(90, 4);
		ShootAt(4, TEXT("deep"));
		if (StepTime > 5) { Next(TEXT("floor of the big pit")); }
		break;
	case 9: // a shovel on ground that is too hard for it
		Look(90, -50);
		Hold(EKeys::LeftMouseButton, StepTime < 1.4f);
		ShootAt(1.2f, TEXT("refused"));
		if (StepTime > 2) { Next(TEXT("refused")); }
		break;
	default:
		FPlatformMisc::RequestExit(false);
	}
}
