#include "KraterDemo.h"
#include "KraterWarmUp.h"
#include "Krater.h"
#include "KraterBuilder.h"
#include "KraterCatcher.h"
#include "KraterCheats.h"
#include "KraterDigger.h"
#include "KraterDance.h"
#include "KraterRobot.h"
#include "Components/SpotLightComponent.h"
#include "KraterField.h"
#include "KraterFurnace.h"
#include "KraterGameState.h"
#include "KraterKeeper.h"
#include "GameFramework/PlayerState.h"
#include "KraterGallery.h"
#include "KraterGate.h"
#include "KraterGround.h"
#include "KraterBore.h"
#include "KraterBridge.h"
#include "KraterHoist.h"
#include "KraterLaser.h"
#include "KraterCore.h"
#include "KraterMaze.h"
#include "KraterMoon.h"
#include "KraterBlast.h"
#include "KraterStar.h"
#include "KraterMirrors.h"
#include "KraterSeal.h"
#include "KraterLid.h"
#include "KraterGiantWork.h"
#include "KraterMoonGate.h"
#include "KraterMoonGround.h"
#include "KraterMoonPlace.h"
#include "KraterMole.h"
#include "KraterNest.h"
#include "KraterParty.h"
#include "KraterScanner.h"
#include "KraterMovement.h"
#include "KraterShaker.h"
#include "KraterSite.h"
#include "KraterTuning.h"
#include "AudioDevice.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/NetConnection.h"
#include "Engine/NetDriver.h"
#include "Engine/PointLight.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ProfilingDebugging/CsvProfiler.h"
#include "Slate/SceneViewport.h"
#include "UnrealClient.h"
#include "DynamicRHI.h"
#include "RHIStats.h"
#include "RenderTimer.h"
#include "Widgets/SViewport.h"
#include "KraterStage.h"
#include "KraterTrio.h"

AKraterDemo::AKraterDemo()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true;
}

void AKraterDemo::ShootAt(float Seconds, const TCHAR* Name, bool bUI)
{
	FString Folder;
	if (ShotTime < Seconds && StepTime > Seconds && FParse::Value(FCommandLine::Get(), TEXT("KraterShots="), Folder))
	{
		ShotTime = StepTime;
		FScreenshotRequest::RequestScreenshot(FPaths::Combine(Folder, FString(Name) + TEXT(".png")), bUI, false);
	}
}

void AKraterDemo::Record(const FString& Name) const
{
	FAudioDeviceHandle Device = GetWorld()->GetAudioDevice();
	if (!Device || !FParse::Param(FCommandLine::Get(), TEXT("KraterSound")))
	{
		return;
	}
	if (!Name.IsEmpty())
	{
		FString Folder;
		FParse::Value(FCommandLine::Get(), TEXT("KraterShots="), Folder);
		float Channels = 0, Rate = 0;
		const Audio::FAlignedFloatBuffer& Heard = Device->StopRecording(nullptr, Channels, Rate);
		FFileHelper::SaveArrayToFile(MakeArrayView(reinterpret_cast<const uint8*>(Heard.GetData()), Heard.Num() * sizeof(float)), *FPaths::Combine(Folder, FString::Printf(TEXT("%02d %s.%.0fx%.0f.f32"), Step, *Name, Rate, Channels)));
	}
	Device->StartRecording(nullptr, 30);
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

void AKraterDemo::Press(const TArray<FKey>& Keys, float From)
{
	const int32 Now = FMath::FloorToInt32((StepTime - From) / 0.25f);
	for (; Pressed <= Now && Pressed < Keys.Num(); Pressed++)
	{
		const uint32* Code = nullptr;
		const uint32* Letter = nullptr;
		FInputKeyManager::Get().GetCodesFromKey(Keys[Pressed], Code, Letter);
		const FKeyEvent Event(Keys[Pressed], FModifierKeysState(), 0u, false, Letter ? *Letter : 0, Code ? *Code : 0);
		FSlateApplication::Get().ProcessKeyDownEvent(Event);
		FSlateApplication::Get().ProcessKeyUpEvent(Event);
	}
}

void AKraterDemo::Click(float X, float Y, float From, int32 Nth)
{
	if (Pressed != Nth || StepTime < From)
	{
		return;
	}
	Pressed++;
	const TSharedPtr<SViewport> View = GetWorld()->GetGameViewport()->GetGameViewportWidget();
	const FGeometry& Area = View->GetCachedGeometry();
	const FVector2D Place = Area.LocalToAbsolute(Area.GetLocalSize() * FVector2D(X, Y));
	const FPointerEvent Event(0, FSlateApplication::CursorPointerIndex, Place, Place, { EKeys::LeftMouseButton }, EKeys::LeftMouseButton, 0, FModifierKeysState());
	FSlateApplication& Slate = FSlateApplication::Get();
	const FWidgetPath Path = Slate.LocateWindowUnderMouse(Place, Slate.GetInteractiveTopLevelWindows());
	UE_LOG(LogKrater, Display, TEXT("KraterDemo: click on %s"), Path.IsValid() ? *Path.GetLastWidget()->GetTypeAsString() : TEXT("nothing"));
	Slate.ProcessMouseMoveEvent(FPointerEvent(0, FSlateApplication::CursorPointerIndex, Place, Place - FVector2D(4, 0), {}, EKeys::Invalid, 0, FModifierKeysState()));
	Slate.ProcessMouseButtonDownEvent(nullptr, Event);
	Slate.ProcessMouseButtonUpEvent(Event);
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
	const FVector Way = To - Digger->GetActorLocation();
	if (Way.Size2D() > 30) // or it would run back and forth over the place
	{
		Digger->AddMovementInput(Way.GetSafeNormal2D());
	}
}

void AKraterDemo::Next(const TCHAR* Measured)
{
	const AKraterGameState* Crew = GetWorld()->GetGameStateChecked<AKraterGameState>();
	const FVector Moved = (Digger->GetActorLocation() - StepStart) / 100;
	UE_LOG(LogKrater, Display, TEXT("KraterDemo: %s | %.1f s, sideways %.1f m, up %.1f m, depth %.1f m | %.0f fps, worst frame %.0f ms at %.1f s | most chunks at once %d, worst redraw %.1f ms | bag %.0f kg worth %.1f, money %.1f, levels %d %d %d %d | hopper %.0f kg worth %.1f"),
		Measured, StepTime, Moved.Size2D(), Moved.Z, Digger->GetDepth(), Frames / FMath::Max(FrameSeconds, 0.01f), WorstFrame * 1000, WorstAt, MostChunks, WorstRedraw, Digger->GetBag().Kg, Digger->GetBag().Value, Crew->Money, Crew->Upgrades.Level[0], Crew->Upgrades.Level[1], Crew->Upgrades.Level[2], Crew->Upgrades.Level[3],
		Crew->Hoists.IsEmpty() ? 0 : Crew->Hoists[0]->GetHopper().Kg, Crew->Hoists.IsEmpty() ? 0 : Crew->Hoists[0]->GetHopper().Value);
	Record(Measured);
	Step++;
	Pressed = 0;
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
	for (double Z = -0.5; Z > -68; Z -= 3.2) // a friend gives up on a host who digs for more than ten seconds in one frame
	{
		const double Wide = 23 + FMath::GridSnap(Z, 6.0) * 0.27;
		for (double Y = -Wide; Y <= Wide; Y += 3.2)
		{
			for (double X = -Wide; X <= Wide; X += 3.2)
			{
				if (X * X + Y * Y < Wide * Wide)
				{
					Digger->GetGround()->Dig({ FVector(X, Y, Z), 4.4f, EKraterLayer::VoidGlass });
					Bites++;
				}
			}
		}
	}
	UE_LOG(LogKrater, Display, TEXT("KraterDemo: %d bites in %.2f s"), Bites, FPlatformTime::Seconds() - Start);
}

void AKraterDemo::Quit() const
{
#if CSV_PROFILER
	FCsvProfiler& Profile = *FCsvProfiler::Get();
	if (Profile.IsCapturing() && !Profile.IsEndCapturePending())
	{
		Profile.EndCapture();
	}
	if (Profile.IsEndCapturePending())
	{
		return;
	}
#endif
	FPlatformMisc::RequestExit(false);
}

void AKraterDemo::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (AKraterWarmUp::IsOn(*this))
	{
		return; // the player waits before the loading screen too
	}
	const bool bCoop = FParse::Param(FCommandLine::Get(), TEXT("KraterCoop"));
	if (bCoop && GetNetMode() == NM_Standalone && !FParse::Param(FCommandLine::Get(), TEXT("KraterReturn")))
	{
		return; // the dig that a friend's game shows until it has found the host's
	}
#if !UE_BUILD_SHIPPING
	int32 Seat = -1;
	if (FParse::Value(FCommandLine::Get(), TEXT("KraterLocalCrew="), Seat) && Seat >= 0 && Seat < 4)
	{
		PlayLocalCrew(Seat, DeltaSeconds);
		return;
	}
#endif
	if (!Digger)
	{
		const APlayerController* Player = GetWorld()->GetFirstPlayerController();
		Digger = Player ? Cast<AKraterDigger>(Player->GetPawn()) : nullptr;
		if (!Digger || !Digger->GetGround())
		{
			Digger = nullptr;
			StepTime += DeltaSeconds;
			if (bCoop) { ShootAt(2.5f, TEXT("waiting")); }
			return;
		}
		FParse::Value(FCommandLine::Get(), TEXT("KraterFirst="), Step);
		StepTime = 0;
		ShotTime = -1;
		StepStart = Digger->GetActorLocation();
		Digger->SetVolume(GetDefault<UKraterTuning>()->Volume, false); // not the one this player likes
		Record(FString());
	}
	StepTime += DeltaSeconds;
	const double Clock = FPlatformTime::Seconds();
	const float Took = LastClock > 0 ? float(Clock - LastClock) : DeltaSeconds;
	LastClock = Clock;
	int32 Last = Over - 1;
	FParse::Value(FCommandLine::Get(), TEXT("KraterLast="), Last);
	if (Step > Last)
	{
		Quit();
		return;
	}
	if (IsMeasured())
	{
		Frames++;
		FrameSeconds += Took;
		if (Took > WorstFrame)
		{
			WorstFrame = Took;
			WorstAt = StepTime;
		}
	}
	if (Step > 0)
	{
		MostChunks = FMath::Max(MostChunks, Digger->GetGround()->GetLastRedrawChunks());
		WorstRedraw = FMath::Max(WorstRedraw, Digger->GetGround()->GetLastRedrawMs());
	}
	Play();
	CSV_CUSTOM_STAT_GLOBAL(KraterStep, IsMeasured() ? Step : 0, ECsvCustomStatOp::Set); // after playing, which may have dug a whole pit and gone on to the next step
}

void AKraterDemo::PlaySwarm()
{
	AKraterGameState& State = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const auto Check = [](const TCHAR* What, bool bRight) { UE_LOG(LogKrater, Display, TEXT("KraterDemo: %s: %s"), What, bRight ? TEXT("right") : TEXT("WRONG")); };
	if (Step == 0)
	{
		State.Relics.Found = 63;
		if (FParse::Param(FCommandLine::Get(), TEXT("KraterSound")))
		{
			Digger->SetVolume(.24f,false);
		}
		Put(FVector(0,-2380,105));
		Look(90,-14);
		Hold(EKeys::G, StepTime > 3 && StepTime < 3.3);
		if (State.Swarm.Feet.Num() >= 10)
		{
			Hold(EKeys::G,false);
			Lens = GetWorld()->SpawnActor<ACameraActor>();
			Lens->GetCameraComponent()->bConstrainAspectRatio = false;
			GetWorld()->GetFirstPlayerController()->SetViewTarget(Lens);
			Next(TEXT("call"));
		}
		else if (StepTime > 6)
		{
			Check(TEXT("called by G"), false);
			Step = Over;
		}
		return;
	}
	const FKraterSwarmWork& Team = State.Swarm;
	const double Age = State.GetServerWorldTimeSeconds() - Team.Started;
	const FVector P = Team.Feet[0] * 100;
	const FVector Front = (Team.Goal-P).GetSafeNormal2D(), Side(-Front.Y,Front.X,0);
	const auto Film = [this](FVector At, FVector Target, float Fov)
	{
		Lens->GetCameraComponent()->SetFieldOfView(Fov);
		Lens->SetActorLocationAndRotation(At,(Target-At).Rotation());
	};
	if (Age < 1.6)
	{
		Film(FVector(340,-2260,510), FVector(0,-1740,0), 59);
	}
	else if (Age < 5.48)
	{
		Film(P + Front*101 + Side*(28 + Age*6) + FVector(0,0,38), P - Front*10 + FVector(0,0,14), 43);
	}
	else if (Age < 7.05)
	{
		Film(FVector(1580,-2100,465),FVector(0,-2380,363),68);
	}
	else if (Age < 9)
	{
		Film(Team.Goal + FVector(640,235,259),Team.Goal + FVector(0,85,85),54);
	}
	else
	{
		const FVector Last = Team.Feet.Last()*100;
		Film(Last + Front*78 - Side*46 + FVector(0,0,31),Last - Front*11 + FVector(0,0,22),44);
	}
	FString Folder;
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterFrames")) && FParse::Value(FCommandLine::Get(), TEXT("KraterShots="), Folder))
	{
		FScreenshotRequest::RequestScreenshot(FPaths::Combine(Folder,FString::Printf(TEXT("bug%04d.png"),Pressed++)),false,false);
	}
	else
	{
		ShootAt(1, TEXT("swarm-field"),false);
		ShootAt(2, TEXT("swarm-dig"),false);
		ShootAt(4.75, TEXT("swarm-ball"),false);
		ShootAt(5.75, TEXT("swarm-arc"),false);
		ShootAt(7.5, TEXT("swarm-basket"),false);
		ShootAt(10.3f, TEXT("swarm-cheer"),false);
	}
	if (Age > 11.6)
	{
		Check(TEXT("each scored"), FMath::CountBits(uint32(Team.Scored)) == Team.Feet.Num());
		Check(TEXT("paid for the sand"), State.Money > 0);
		Next(TEXT("swarm"));
		Step = Over;
	}
}

void AKraterDemo::PlayGallery()
{
	const auto Check = [](const TCHAR* What, bool bRight) { UE_LOG(LogKrater, Display, TEXT("KraterDemo: %s: %s"), What, bRight ? TEXT("right") : TEXT("WRONG")); };
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const FVector Stand = AKraterGallery::Place;
	const FKraterRelics& Finds = Crew.Relics;
	if (Step == 0)
	{
		if (!Pressed)
		{
			Put(Stand + FVector(0, 545, 105));
			Look(-90, 5);
		}
		ShootAt(4, TEXT("gallery-empty"));
		if (StepTime > 5)
		{
			if (!Pressed) { Check(TEXT("all relics buried"), Finds.Total() == 0); }
			const FVector* First = Finds.Places.FindByPredicate([](const FVector& P) { return P.Z >= -3; });
			if (!First) { Step = Over; return; }
			if (!Pressed)
			{
				Put(*First * 100 + FVector(0, 230, 100 - First->Z * 100));
				Look(-90, -57);
				Digger->Scan();
				Pressed++;
			}
			ShootAt(6.5f, TEXT("gallery-scan"));
			if (StepTime < 8.5f) { return; }
			for (double Z = 0; Z >= First->Z; Z -= .65)
			{
				Digger->GetGround()->Dig({ FVector(First->X, First->Y, Z), 1.65f, EKraterLayer::VoidGlass });
			}
			Look(-90, -57);
			Next(TEXT("gallery"));
		}
	}
	else if (Step == 1)
	{
		ShootAt(.85f, TEXT("gallery-found"));
		if (StepTime > 2.5f)
		{
			Check(TEXT("one discovery"), Finds.Total() == 1);
			for (const FVector& P : Finds.Places)
			{
				Digger->GetGround()->Dig({ P, 1.1f, EKraterLayer::VoidGlass });
			}
			Put(FVector(0, -2550, 110));
			Lens = GetWorld()->SpawnActor<ACameraActor>();
			Lens->GetCameraComponent()->SetFieldOfView(63);
			Lens->GetCameraComponent()->bConstrainAspectRatio = false;
			Lens->SetActorLocationAndRotation(Stand + FVector(92, 756, 203), FRotator(1, -97, 0));
			APlayerController* Player = GetWorld()->GetFirstPlayerController();
			Player->SetViewTarget(Lens);
			Next(TEXT("discoveries"));
		}
	}
	else if (Step == 2)
	{
		ShootAt(5, TEXT("gallery-full"), false);
		if (StepTime > 6)
		{
			Check(TEXT("six relics in the gallery"), Finds.Total() == Finds.Count);
			APlayerController* Player = GetWorld()->GetFirstPlayerController();
			Player->SetViewTarget(Digger);
			Put(Stand + FVector(110, 272, 105));
			Look(-103, -3);
			Next(TEXT("collection"));
		}
	}
	else
	{
		ShootAt(2, TEXT("gallery-close"));
		if (StepTime > 3) { Step = Over; }
	}
}

void AKraterDemo::Play()
{
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterSoilCheck")))
	{
		static const TCHAR* Soils[] = { TEXT("dust"), TEXT("clay"), TEXT("slate"), TEXT("basalt"), TEXT("iron"), TEXT("glass") };
		static const TCHAR* Lights[] = { TEXT("day"), TEXT("night"), TEXT("lamp") };
		const int32 Layer = Step / 3, Light = Step % 3;
		if (Layer >= UE_ARRAY_COUNT(Soils)) { Quit(); return; }
		const double Depths[] = { 2.5, 11, 20, 33, 46, 60 };
		const int32 Sites[] = { 0, 1, 3, 2, 4, 5 };
		const int32 Site = Sites[Layer];
		const FVector Centre(Site / 3 * 11, (Site % 3 - 1) * 10, -Depths[Layer]);
		auto& State = *GetWorld()->GetGameStateChecked<AKraterGameState>();
		State.DayStart = FKraterDay::Until(Light ? 1 : 13, *GetDefault<UKraterTuning>()) - State.GetServerWorldTimeSeconds();
		if (!Pressed)
		{
			if (!Light)
			{
				Digger->SetFuel(FKraterFuel{});
				for (double Z = 0; Z > Centre.Z; Z -= 2)
				{
					Digger->GetGround()->Dig({ FVector(Centre.X, Centre.Y, Z), 3.6f, EKraterLayer::VoidGlass });
				}
				Digger->GetGround()->Dig({ Centre, 3.6f, EKraterLayer::VoidGlass });
			}
			Put(Centre * 100 + FVector(125, 0, -135));
			if (Digger->GetBattery().bOn != (Light == 2)) { Digger->SwitchLamp(); }
			++Pressed;
		}
		Look(0, -24);
		const FString Name = FString::Printf(TEXT("%s-%s"), Soils[Layer], Lights[Light]);
		ShootAt(5, *Name);
		if (Light == 2 && Pressed == 1 && StepTime > 5.45f)
		{
			const FVector Sample = Centre + FVector(2.25, 0, -2.3);
			Digger->GetGround()->Scatter(Sample * 100, -FVector::ForwardVector, Sample, 1.f);
			++Pressed;
		}
		if (Light == 2) { ShootAt(5.6f, *(Name + TEXT("-chips"))); }
		if (StepTime > (Light == 2 ? 6.1f : 5.5f)) { Next(*Name); }
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterLimitCheck")))
	{
		if (Step == 0)
		{
			if (StepTime < 1) { return; }
			Digger->StepUp(EKraterShop::Front);
			Next(TEXT("front crop"));
		}
		else if (Step == 1)
		{
			ShootAt(.6f, TEXT("swing"), true);
			ShootAt(1.35f, TEXT("swing2"), true);
			Press({ EKeys::Down, EKeys::Enter }, 2);
			ShootAt(3, TEXT("settings"), true);
			Press({ EKeys::Down, EKeys::Enter, EKeys::Down, EKeys::Down, EKeys::Down, EKeys::Down, EKeys::Down, EKeys::Right }, 3);
			ShootAt(6, TEXT("resolution"), true);
			if (StepTime > 7)
			{
				Digger->LeaveShop();
				Digger->GetGround()->Dig({ FVector(0,0,-10), 2.5, EKraterLayer::VoidGlass });
				Put(FVector(0,0,-1000));
				Look(0,-65);
				Next(TEXT("clay"));
			}
		}
		else
		{
			Digger->SetDigging(true);
			ShootAt(1.8f,Step == 2 ? TEXT("shovel") : TEXT("cool"),true);
			ShootAt(4.6f,Step == 2 ? TEXT("shovel-late") : TEXT("hot"),true);
			if (Step == 3) { ShootAt(6.8f,TEXT("smoke"),true); }
			if (StepTime > (Step == 2 ? 6 : 7.5f))
			{
				Digger->SetDigging(false);
				if (Step == 3) { Next(TEXT("overload")); Quit(); return; }
				GetWorld()->GetGameStateChecked<AKraterGameState>()->Upgrades.Level[EKraterUpgrade::Tool] = 3;
				Digger->GetGround()->Dig({ FVector(0,0,-32), 2.5, EKraterLayer::VoidGlass });
				Put(FVector(0,0,-3200));
				Next(TEXT("shovel limit"));
			}
		}
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterDanceCheck")))
	{
		if (!Pressed && StepTime > 1)
		{
			if (!Digger->GetBattery().bOn) { Digger->SwitchLamp(); }
			Hold(EKeys::B,true);
			++Pressed;
		}
		const float Previous = StepTime - GetWorld()->GetDeltaSeconds();
		if ((Previous < 6 && StepTime >= 6) || (Previous < 9 && StepTime >= 9))
		{
			const auto* Lamp = Digger->FindComponentByClass<USpotLightComponent>();
			const FTransform Head = Digger->GetRobot().GetSocketTransform(KraterBoneNames[EKraterBone::Head]);
			const bool bTracks = Lamp && Lamp->IsVisible() && Lamp->GetComponentLocation().Equals(Head.TransformPosition(UKraterRobot::Lens), .1)
				&& Lamp->GetForwardVector().Equals(Head.GetUnitAxis(EAxis::X), .001);
			UE_LOG(LogKrater, Display, TEXT("KraterDemo: dance lamp: %s, head %s"), bTracks ? TEXT("right") : TEXT("WRONG"), *Head.Rotator().ToString());
		}
		if (Pressed == 1 && StepTime > 1.4f) { MoveMouse(0, 150); ++Pressed; }
		ShootAt(2, TEXT("wheel"), true);
		if (Pressed == 2 && StepTime > 2.4f) { Hold(EKeys::B,false); ++Pressed; }
		if (StepTime > 6 && StepTime < 8) { MoveMouse(2,0); }
		ShootAt(3, TEXT("dance-a"), true);
		ShootAt(6, TEXT("dance-b"), true);
		ShootAt(7, TEXT("dance-c"), true);
		ShootAt(9, TEXT("dance-loop"), true);
		if (Pressed == 3 && StepTime > 10)
		{
			UE_LOG(LogKrater, Display, TEXT("KraterDemo: dance loops: %s"), Digger->IsDancing() ? TEXT("right") : TEXT("WRONG"));
			Hold(EKeys::J, true);
			++Pressed;
		}
		if (Pressed == 4 && StepTime > 10.4f)
		{
			Hold(EKeys::J, false);
			const auto* Lamp = Digger->FindComponentByClass<USpotLightComponent>();
			const bool bRestored = Lamp && Lamp->IsVisible() && Lamp->GetAttachParent() == Digger->FindComponentByClass<UCameraComponent>();
			UE_LOG(LogKrater, Display, TEXT("KraterDemo: camera lamp restored: %s"), bRestored ? TEXT("right") : TEXT("WRONG"));
			UE_LOG(LogKrater, Display, TEXT("KraterDemo: unbound key stops dance: %s"), !Digger->IsDancing() ? TEXT("right") : TEXT("WRONG"));
			++Pressed;
		}
		ShootAt(11, TEXT("dance-end"), true);
		constexpr int32 Times[] = {0, 12, 27, 29, 31, 33, 51, 69};
		static_assert(UE_ARRAY_COUNT(Times) == KraterDance::Count + 1);
		const double End = Times[KraterDance::Count];
		if (StepTime >= Times[1] && StepTime < End)
		{
			int32 Slot = 1;
			while (StepTime >= Times[Slot + 1]) { ++Slot; }
			const double Begin = Times[Slot];
			if (Slot == 1)
			{
				ShootAt(18, TEXT("pose-low"), true);
				ShootAt(26, TEXT("pose-repeat"), true);
			}
			if (Slot == 5)
			{
				ShootAt(Begin + 8, TEXT("robot-hip-hop"), true);
				ShootAt(Begin + 17, TEXT("robot-hip-hop-repeat"), true);
			}
			if (Slot == 6)
			{
				ShootAt(Begin + 8, TEXT("hip-hop"), true);
				ShootAt(Begin + 17, TEXT("hip-hop-repeat"), true);
			}
			if (Pressed == Slot * 3 + 2) { Hold(EKeys::B,true); ++Pressed; }
			else if (Pressed == Slot * 3 + 3 && StepTime > Begin + .2)
			{
				const double Angle = Slot * KraterDance::Sector;
				MoveMouse(150*FMath::Sin(Angle),150*FMath::Cos(Angle));
				++Pressed;
			}
			else if (Pressed == Slot * 3 + 4 && StepTime > Begin + .65) { Hold(EKeys::B,false); ++Pressed; }
			ShootAt(Begin + .5, *FString::Printf(TEXT("wheel-%d"),Slot), true);
			ShootAt(Begin + 1.5, *FString::Printf(TEXT("pose-%d"),Slot), true);
		}
		if (StepTime >= End) { Quit(); }
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterExitCheck")))
	{
		if (Digger->GetShop() == EKraterShop::Front)
		{
			ShootAt(2, TEXT("returned"), true);
			if (StepTime > 3) { Quit(); }
			return;
		}
		if (Step == 0)
		{
			Put(FVector(600, -3345, 90));
			Look(-90, -25);
			if (StepTime > 1) { Digger->StepUp(EKraterShop::Bench); Next(TEXT("open tablet")); }
		}
		else if (Step == 1)
		{
			if (StepTime > 0.15f) { Digger->LeaveShop(); Next(TEXT("interrupt blend")); }
		}
		else
		{
			ShootAt(1, TEXT("after-bench"), true);
			Press({ EKeys::Escape, EKeys::Down, EKeys::Down, EKeys::Enter }, 2);
			ShootAt(4, TEXT("exit-options"), true);
			if (StepTime > 5 && Pressed == 4)
			{
				Press({ EKeys::Escape, EKeys::Down, EKeys::Down, EKeys::Enter, EKeys::Enter }, 2);
			}
			if (StepTime > 9) { Quit(); }
		}
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterAimCheck")))
	{
		if (Pressed == 0)
		{
			Put(FVector(0,-2820,100));
			FKraterFuel Tank;
			Tank.Full = 0.45f;
			Digger->SetFuel(Tank);
			if (!Digger->GetBattery().bOn) { Digger->SwitchLamp(); }
			Pressed++;
		}
		Look(-155, StepTime < 3 ? -10 : -78);
		ShootAt(2, TEXT("pump"), true);
		ShootAt(4, TEXT("floor"), true);
		if (StepTime > 4.5f && Pressed == 1)
		{
			Digger->Say(FString::Printf(TEXT("%s cevher"), KraterCrystalNames[0]), false, 2, 0);
			Pressed++;
		}
		ShootAt(5.5f, TEXT("ore"), true);
		if (StepTime > 6.2f) { Quit(); }
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterSwarm")))
	{
		PlaySwarm();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterGallery")))
	{
		PlayGallery();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterHoist")))
	{
		PlayHoist();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterBridge")))
	{
		PlayBridge();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterView")))
	{
		PlayView();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterBelt")))
	{
		PlayBelt();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterShaker")))
	{
		PlayShaker();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterBore")))
	{
		PlayBore();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterMole")))
	{
		PlayMole();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterCrowd")))
	{
		PlayCrowd();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterCamp")))
	{
		PlayCamp();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterReturn")))
	{
		PlayReturn();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterBlast")))
	{
		PlayBlast();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterStar")))
	{
		PlayStar();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterGift")))
	{
		PlayGift();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterSmallWorld")))
	{
		PlaySmallWorld();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterLid")))
	{
		PlayLid();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterSeal")))
	{
		PlaySeal();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterMirror")))
	{
		PlayMirrors();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterMoonDig")))
	{
		PlayMoonDig();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterMoonGate")))
	{
		PlayMoonGate();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterCoop")))
	{
		if (FParse::Param(FCommandLine::Get(), TEXT("KraterCore")))
		{
			PlayCoreTogether();
			return;
		}
		PlayCoop();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterKept")))
	{
		PlayKept();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterTaps")))
	{
		PlayTaps();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterFriends")))
	{
		PlayFriends();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterMenu")))
	{
		PlayMenu();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterCheats")))
	{
		PlayCheats();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterFuel")))
	{
		PlayFuel();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterGear")))
	{
		PlayGear();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterStation")))
	{
		PlayStation();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterGate")))
	{
		PlayGate();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterHaul")))
	{
		PlayHaul();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterNest")))
	{
		PlayNest();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterSky")))
	{
		PlaySky();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterMoon")))
	{
		PlayMoon();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterCore")))
	{
		PlayCore();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterMaze")))
	{
		PlayMaze();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterWork")))
	{
		PlayWork();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterRobot")))
	{
		PlayRobot();
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("KraterTools")))
	{
		PlayTools();
		return;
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
		Walk(FVector(0, -2700, 0));
		Hold(EKeys::SpaceBar, FMath::Fmod(StepTime, 5.f) < 4.6f);
		if (StepTime > 12 || (Digger->GetDepth() <= 0.3f && Digger->GetActorLocation().Y < Shaft.Y - 250))
		{
			Hold(EKeys::SpaceBar, false);
			Next(TEXT("climb out"));
			Put(FVector(520, -2630, 110));
		}
		break;
	case 3: // to the furnace
		Look(StepTime < 2 ? -136 : -90, 6);
		ShootAt(1.4f, TEXT("furnace"));
		if (StepTime > 2) { Walk(FVector(0, -2790, 0)); }
		if (StepTime > 4.5f) { Next(TEXT("at the furnace")); }
		break;
	case 4: // emptying the bag
		Look(-90, 6);
		Hold(EKeys::E, StepTime < 0.2f);
		ShootAt(0.5f, TEXT("selling"));
		if (StepTime > 4) { Next(TEXT("sell")); }
		break;
	case 5: // round the furnace to the workbench
		Look(-76, 2);
		Walk(StepTime > 1.6f ? FVector(600, -3300, 0) : FVector(450, -2850, 0));
		ShootAt(1.2f, TEXT("bench_far")); ShootAt(2.9f, TEXT("bench"));
		if (StepTime > 4) { Next(TEXT("at the workbench")); }
		break;
	case 6: // choosing with the keys alone: in and out of the first three pages, and twice on the last
		Hold(EKeys::E, StepTime < 0.2f);
		ShootAt(0.3f, TEXT("leaning")); ShootAt(1.2f, TEXT("shop"));
		Press({ EKeys::Enter, EKeys::Enter, EKeys::Enter, EKeys::Left, EKeys::Down, EKeys::Enter, EKeys::Enter, EKeys::Left, EKeys::Down, EKeys::Right, EKeys::Enter, EKeys::Left, EKeys::Down, EKeys::Right, EKeys::Enter, EKeys::Enter }, 1.6f);
		if (StepTime > 5.8f) { Next(TEXT("buy")); }
		break;
	case 7:
		Click(0.25f, 0.38f, 0.2f, 0); // the second line of the list, and what it opens
		ShootAt(0.5f, TEXT("chosen"));
		Click(0.6f, 0.52f, 0.8f, 1); // the card on it
		Click(0.02f, 0.5f, 1.2f, 2); // beside the tablet, which must keep the keys
		if (Pressed >= 3) { Press({ EKeys::E, EKeys::E, EKeys::E, EKeys::E }, 1.3f); } // only the last is left
		ShootAt(1, TEXT("bought"));
		if (StepTime > 3) { Next(Digger->GetShop() != EKraterShop::None ? TEXT("STILL AT THE BENCH") : TEXT("leave the bench")); }
		break;
	case 8: // walking over the hole must drop into it
		Look(90 + 20 * FMath::Sin(StepTime * 3), -65);
		Walk(StepTime < 1.4f ? FVector(450, -2750, 0) : Shaft);
		if (StepTime > 4) { Next(TEXT("walk into the hole")); }
		break;
	case 9: // a tunnel, walking on, with the new tool
		Look(90 + (StepTime < 2.5f ? 25 * FMath::Sin(StepTime * 5) : 8), StepTime < 2.5f ? -35 + 32 * FMath::Sin(StepTime * 3.1f) : -12);
		Walk(Shaft + FVector(0, 3400, 0));
		Hold(EKeys::LeftMouseButton, StepTime < 3); // the bag must not fill: the last step needs room in it
		ShootAt(2.7f, TEXT("tunnel"));
		if (StepTime > 3.5f) { DigBigPit(); Next(TEXT("tunnel")); Put(FVector(0, -2720, 110)); }
		break;
	case 10: // from the rim of a big pit
		Look(90, -27);
		ShootAt(3, TEXT("layers"));
		if (StepTime > 4.5f) { Next(TEXT("rim of the big pit")); Put(FVector(0, -200, -4000)); }
		break;
	case 11: // from its floor, by lamp light
		Look(90, 4);
		ShootAt(3, TEXT("deep"));
		if (StepTime > 4) { Next(TEXT("floor of the big pit")); }
		break;
	case 12: // a tool on ground that is too hard for it
		Look(90, -50);
		Hold(EKeys::LeftMouseButton, StepTime < 1.4f);
		ShootAt(1.2f, TEXT("refused"));
		if (StepTime > 2) { Next(TEXT("refused")); Put(FVector(0, -2790, 110)); }
		break;
	case 13: // the better furnace pays more for the same load
		Look(-90, 6);
		ShootAt(0.5f, TEXT("hearth"));
		Hold(EKeys::E, StepTime > 1.4f && StepTime < 1.6f); // the picture stalls the game for a moment
		if (StepTime > 3.6f) { Next(TEXT("sell at the better furnace")); }
		break;
	case 14: // quieter, silent, back again
		if (!FParse::Param(FCommandLine::Get(), TEXT("KraterSound"))) { Step = Over; return; }
		Hold(EKeys::PageDown, StepTime > 1 && StepTime < 1.2f);
		Hold(EKeys::M, (StepTime > 2 && StepTime < 2.2f) || (StepTime > 3 && StepTime < 3.2f));
		ShootAt(2.3f, TEXT("silent"));
		if (StepTime > 4) { Next(TEXT("volume keys")); }
		break;
	default:
		Step = Over;
	}
}

void AKraterDemo::Film(float From, int32 Count, const TCHAR* Name)
{
	if (StepTime > From && Pressed < Count)
	{
		ShotTime = -1;
		ShootAt(StepTime - 0.001f, *FString::Printf(TEXT("%s%02d"), Name, Pressed++));
	}
}

/** The strokes of three tools, a load burning in the furnace, and the crater round the clock. */
void AKraterDemo::PlayWork()
{
	AKraterGameState* Crew = GetWorld()->GetGameStateChecked<AKraterGameState>();
	constexpr struct { int32 Level; const TCHAR* Name; } Tools[] = { { 1, TEXT("shovel") }, { 5, TEXT("drill") }, { 8, TEXT("beam") } };
	constexpr struct { float Hour; const TCHAR* Name; } Hours[] = { { 6.8f, TEXT("dawn") }, { 13, TEXT("noon") }, { 18.6f, TEXT("evening") }, { 19.8f, TEXT("sunset") }, { 20.8f, TEXT("dusk") }, { 1, TEXT("night") } };
	if (Step == 0)
	{
		Look(90, -38);
		if (StepTime > 5) { Next(TEXT("start")); }
	}
	else if (Step <= 3)
	{
		const auto& Tool = Tools[Step - 1];
		Crew->Upgrades.Level[EKraterUpgrade::Tool] = Tool.Level;
		if (StepTime < 0.2f) { Put(FVector((Step - 2) * 500, -1500, 110)); }
		Look(90, -38);
		Hold(EKeys::LeftMouseButton, StepTime > 0.6f && StepTime < 2.4f);
		Film(0.6f, 30, Tool.Name);
		if (StepTime > 3.2f) { Next(Tool.Name); }
	}
	else if (Step == 4) // on the hardest thing it may meet: the dust shovel at the clay's end is not near, so the pit's bottom is brought up
	{
		Crew->Upgrades.Level[EKraterUpgrade::Tool] = 1;
		if (StepTime < 0.2f) { Digger->GetGround()->Dig({ FVector(10, -10, -8), 9.5f, EKraterLayer::BlueRock }); Put(FVector(1000, -1000, -1500)); }
		Look(90, -50);
		Hold(EKeys::LeftMouseButton, StepTime > 1.6f && StepTime < 2.6f);
		Film(1.6f, 16, TEXT("bounce"));
		if (StepTime > 3) { Next(TEXT("bounce")); }
	}
	else if (Step == 5) // from far enough to see the chimneys
	{
		if (StepTime < 0.2f) { Put(FVector(0, -2790, 110)); }
		if (StepTime > 2.2f) { Put(FVector(-420, -2250, 130)); }
		Look(StepTime < 2.2f ? -90 : -66, StepTime < 2.2f ? 6 : 14);
		ShootAt(0.4f, TEXT("coals"));
		Hold(EKeys::E, StepTime > 0.5f && StepTime < 0.7f);
		ShootAt(1.5f, TEXT("catching")); ShootAt(3.6f, TEXT("burning")); ShootAt(6, TEXT("smoking")); ShootAt(18, TEXT("burnt"));
		if (StepTime > 18.5f) { Next(TEXT("furnace")); }
	}
	else if (Step < 6 + 2 * UE_ARRAY_COUNT(Hours)) // over the claim, and back at the camp
	{
		const auto& Now = Hours[(Step - 6) / 2];
		const bool bCamp = Step % 2 == 1;
		if (StepTime < 0.1f) { Crew->DayStart = FKraterDay::Until(Now.Hour, *GetDefault<UKraterTuning>()) - Crew->GetServerWorldTimeSeconds(); }
		if (StepTime < 0.2f) { Put(bCamp ? FVector(650, -2100, 130) : FVector(0, -2700, 110)); }
		Look(bCamp ? -92 : 90, bCamp ? 6 : 4);
		ShootAt(2.2f, *(FString(Now.Name) + (bCamp ? TEXT("_camp") : TEXT("_pit"))));
		if (StepTime > 2.8f) { Next(Now.Name); }
	}
	else
	{
		Step = Over;
	}
}

/** A player without anybody at the keys does what players do, in front of a camera that goes along. */
void AKraterDemo::PlayRobot()
{
	enum { Run = 1, Jump = 2, Dig = 4, Look = 8, Own = 16, Free = 32 };
	const FVector Side(60, 420, 95), Ahead(330, 230, 120), Behind(-380, 160, 150), Near(250, 220, 135);
	const struct { const TCHAR* Name; FVector2D Go; int32 Does; double Turns, Pitch; int32 Tool; FVector From; } Scenes[] = {
		{ TEXT("walk"), { 1, 0 }, 0, 0, 0, 1, Side }, { TEXT("run"), { 1, 0 }, Run, 0, 0, 3, Side }, { TEXT("ahead"), { 1, 0 }, 0, 0, -10, 7, Ahead }, { TEXT("aside"), { 0, 1 }, 0, 0, 0, 3, Ahead },
		{ TEXT("back"), { -1, 0 }, 0, 0, 0, 1, Side }, { TEXT("turn"), { 0, 0 }, 0, 100, 0, 3, Ahead }, { TEXT("jet"), { 0.6, 0 }, Jump, 0, 10, 3, Behind }, { TEXT("land"), { 0, 0 }, Jump, 0, 0, 3, Side },
		{ TEXT("shovel"), { 0, 0 }, Dig, 0, -48, 1, Near }, { TEXT("drill"), { 0, 0 }, Dig, 0, -48, 4, Near }, { TEXT("beam"), { 0, 0 }, Dig, 0, -28, 8, Ahead },
		{ TEXT("lamp"), { 0, 0 }, Look, 0, 0, 8, Side }, { TEXT("own"), { 0, 0 }, Own, 0, 0, 1, Side },
		{ TEXT("free-walk"), { 1, 0 }, Free, 0, 0, 1, Side }, { TEXT("free-run"), { 1, 0 }, Free | Run, 0, 0, 1, Ahead }, { TEXT("free-stand"), { 0, 0 }, Free, 0, 0, 1, Ahead } };
	AKraterGameState* Crew = GetWorld()->GetGameStateChecked<AKraterGameState>();
	if (Step == 0)
	{
		if (!Actor)
		{
			float Hour = 11;
			FParse::Value(FCommandLine::Get(), TEXT("KraterHour="), Hour);
			Crew->DayStart = FKraterDay::Until(Hour, *GetDefault<UKraterTuning>()) - Crew->GetServerWorldTimeSeconds();
			Actor = GetWorld()->SpawnActor<AKraterDigger>(FVector(0, -1500, 110), FRotator::ZeroRotator);
			Actor->GetLegs().bRunPhysicsWithNoController = true;
			Actor->GetLegs().SetDefaultMovementMode();
			Crew->Upgrades.Level[EKraterUpgrade::Bag] = FKraterUpgrades::Top(EKraterUpgrade::Bag, *GetDefault<UKraterTuning>());
			int32 Design = 0;
			FParse::Value(FCommandLine::Get(), TEXT("KraterDesign="), Design);
			Actor->SetDesign(Design);
			Lens = GetWorld()->SpawnActor<ACameraActor>();
			Lens->GetCameraComponent()->SetFieldOfView(50);
			Lens->GetCameraComponent()->bConstrainAspectRatio = false;
			GetWorld()->GetFirstPlayerController()->SetViewTarget(Lens);
		}
		if (StepTime > 5) { Next(TEXT("start")); }
	}
	else if (Step > UE_ARRAY_COUNT(Scenes))
	{
		Step = Over;
		return;
	}
	const auto& Now = Scenes[FMath::Max(0, Step - 1)];
	FString Only;
	if (Step > 0 && FParse::Value(FCommandLine::Get(), TEXT("KraterScene="), Only) && !Only.Contains(Now.Name))
	{
		Next(Now.Name);
		return;
	}
	if (Step > 0)
	{
		if (StepTime < 0.1f && Pressed == 0)
		{
			Crew->Upgrades.Level[EKraterUpgrade::Tool] = Now.Tool;
			Actor->SetActorLocationAndRotation(FVector(700, Now.Does & Look ? -740 : -2100 + 170 * Step, 100), FRotator(0, 180, 0));
			Actor->GetLegs().StopMovementImmediately();
		}
		const bool bLand = Now.Does == Jump && Now.Go.IsZero();
		const float From = bLand ? 1.75f : Now.Does == Jump ? 0.3f : Now.Does == Dig ? 1.2f : 0.9f;
		Actor->SetRunning((Now.Does & Run) != 0);
		Actor->GetLegs().Set(EKraterDoing::Away, (Now.Does & Free) != 0); // as in the labyrinth
		const bool bJump = (Now.Does & Jump) && StepTime > 0.3f && StepTime < 1;
		if (bJump != Actor->GetLegs().Does(EKraterDoing::Jets)) { Actor->SetJumping(bJump); }
		if (StepTime > 0.4f) { Actor->AddMovementInput(FVector(-Now.Go, 0)); }
		const bool bDigs = (Now.Does & Dig) && StepTime > 1;
		if (StepTime > 0.6f) { Actor->SetActorRotation(FRotator(0, 180 + Now.Turns * (StepTime - 0.6f) + (bDigs ? 14 * FMath::Sin(StepTime * 5) : 0), 0)); }
		const bool bLooks = (Now.Does & Look) != 0; // a short look somewhere else, then still again, over and over
		if (bLooks) { Actor->SetActorRotation(FRotator(0, 180 + 2 * (FMath::FloorToInt(StepTime / 0.5f) % 3), 0)); }
		Actor->SetRemoteViewPitch(Now.Pitch - (bLooks ? FMath::FloorToInt(StepTime / 0.5f) % 2 : 0));
		Actor->SetDigging(bDigs);
		Hold(EKeys::W, (Now.Does & Own) != 0 && StepTime > 0.4f); // the player itself walks: heard, not seen
		if (bDigs) { Actor->ServerBite(Actor->GetActorLocation() + FVector(0, 0, 72), FRotator(Now.Pitch, Actor->GetActorRotation().Yaw, 0).Vector()); }
		const bool bLong = FParse::Param(FCommandLine::Get(), TEXT("KraterLong"));
		Film(From, FParse::Param(FCommandLine::Get(), TEXT("KraterSound")) ? 0 : bLong ? 90 : 16, Now.Name); // a picture holds the game up, which would be heard
		if (StepTime > From + (bLong ? 3.7f : 0.7f)) { Next(Now.Name); }
	}
	const FVector Body = Actor->GetActorLocation() - FVector(0, 0, 88);
	float Far = 1, Round = 0, Up = 0;
	FParse::Value(FCommandLine::Get(), TEXT("KraterFar="), Far);
	FParse::Value(FCommandLine::Get(), TEXT("KraterRound="), Round);
	FParse::Value(FCommandLine::Get(), TEXT("KraterUp="), Up);
	const FVector From = (Now.From * FVector(-1, -1, 1) * Far).RotateAngleAxis(Round, FVector::UpVector) + FVector(0, 0, Up); // it looks along -X there, with the sun behind the camera
	Lens->SetActorLocationAndRotation(Body + From, (FVector(0, 0, 95) - From).Rotation());
}

/** Goes to the workbench and back with E as a keyboard sends it: down, again and again while it is held, and up to whatever has the keys by then. */
void AKraterDemo::PlayTaps()
{
	// How long E is held in each step, and whether the tablet must be in front of the eyes at the end of it
	constexpr struct { float Held; bool bOpen; const TCHAR* Name; } Taps[] = {
		{ 0, false, TEXT("before") }, { 0.08f, true, TEXT("first tap") }, { 0.08f, false, TEXT("tap to close") }, { 0.08f, true, TEXT("tap to open again") }, { 0.08f, false, TEXT("tap to close again") },
		{ 0.7f, true, TEXT("slow press") }, { 0.08f, false, TEXT("tap to close once more") }, { 1.6f, false, TEXT("held, then let go") }, { 0.08f, true, TEXT("tap after that") } };
	if (Step >= UE_ARRAY_COUNT(Taps))
	{
		Step = Over;
		return;
	}
	if (Step == 0 && StepTime < 4)
	{
		Put(FVector(600, -3300, 90));
		Look(-90, 0);
	}
	const bool bDown = StepTime < Taps[Step].Held;
	if (bDown || Pressed > 0)
	{
		const FKeyEvent Event(EKeys::E, FModifierKeysState(), 0u, Pressed > 0, 'E', 'E');
		bDown ? FSlateApplication::Get().ProcessKeyDownEvent(Event) : FSlateApplication::Get().ProcessKeyUpEvent(Event);
		Pressed = bDown;
	}
	if (StepTime > (Step == 0 ? 5.f : Taps[Step].Held + 1.2f))
	{
		const bool bOpen = Digger->GetShop() != EKraterShop::None;
		UE_LOG(LogKrater, Display, TEXT("KraterDemo: %s: %s, %s"), Taps[Step].Name, bOpen ? TEXT("open") : TEXT("closed"), bOpen == Taps[Step].bOpen ? TEXT("right") : TEXT("WRONG"));
		Next(Taps[Step].Name);
	}
}

/** The friends' screen with friends who are made up: no real name gets into a picture, and nobody is invited. With Steam the dig really opens there. */
void AKraterDemo::PlayMenu()
{
	const auto Check = [](const TCHAR* What, bool bRight) { UE_LOG(LogKrater, Display, TEXT("KraterDemo: %s: %s"), What, bRight ? TEXT("right") : TEXT("WRONG")); };
	constexpr int32 Kinds = 6;
	constexpr struct { int32 Quality; float Hour; } Looks[] = { { 0, 9 }, { 1, 9 }, { 2, 9 }, { 3, 9 }, { 3, 13 }, { 3, 18 }, { 3, 22 } };
	constexpr float Each = 2.5f;
	const FVector Stands[Kinds] = { FVector(600, -3300, 90), FVector(1260, -3640, 110), FVector(-640, -3280, 110), FVector(-200, -2850, 110), FVector(-200, -2850, 110), FVector(-200, -2850, 110) };
	constexpr EKraterShop Screens[Kinds] = { EKraterShop::Bench, EKraterShop::Machines, EKraterShop::Gear, EKraterShop::Friends, EKraterShop::Cheats, EKraterShop::Menu };
	constexpr const TCHAR* Names[Kinds] = { TEXT("bench"), TEXT("vendor"), TEXT("gear"), TEXT("friends"), TEXT("cheats"), TEXT("escape") };
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	const EKraterShop Shop = Digger->GetShop();
	const bool bFirst = Pressed == 0;
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	UGameUserSettings& Settings = *GEngine->GetGameUserSettings();
	const auto Set = [&](int32 Quality) { Settings.SetOverallScalabilityLevel(Quality); Settings.ApplyNonResolutionSettings(); };
	switch (Step)
	{
	case 0:
		if (StepTime > 4)
		{
			Crew.Money = 12400;
			Crew.Deepest = 31.4f;
			Crew.Upgrades.Level[EKraterUpgrade::Tool] = 4;
			Digger->StepUp(EKraterShop::Front);
			Next(TEXT("the start menu"));
		}
		break;
	case 1: // how it looks at each quality, and round the clock
	{
		const int32 Nth = FMath::Min(int32(StepTime / Each), int32(UE_ARRAY_COUNT(Looks)) - 1);
		if (Pressed <= Nth)
		{
			Set(Looks[Nth].Quality);
			Crew.DayStart = FKraterDay::Until(Looks[Nth].Hour, *GetDefault<UKraterTuning>()) - Crew.GetServerWorldTimeSeconds();
			Pressed = Nth + 1;
		}
		ShootAt((Nth + 0.8f) * Each, *FString::Printf(TEXT("front-%d-%.0f"), Looks[Nth].Quality, Looks[Nth].Hour));
		if (StepTime > UE_ARRAY_COUNT(Looks) * Each)
		{
			Check(TEXT("the camera is not the player's"), Player->GetViewTarget() != Digger);
			Crew.DayStart = FKraterDay::Until(13, *GetDefault<UKraterTuning>()) - Crew.GetServerWorldTimeSeconds();
			Next(TEXT("the looks of the menu"));
		}
		break;
	}
	case 2: // the page of settings, with the keys
		Press({ EKeys::Down, EKeys::Enter, EKeys::Left, EKeys::Left, EKeys::S, EKeys::D }, 0.5f);
		ShootAt(2.6f, TEXT("settings"));
		if (StepTime > 3.5f)
		{
			Check(TEXT("two steps quieter"), FMath::IsNearlyEqual(Digger->GetOptions().Volume, FMath::Max(0.f, GetDefault<UKraterTuning>()->Volume - 0.1f), 0.01f));
			Check(TEXT("one step faster"), FMath::IsNearlyEqual(Digger->GetOptions().Look, 1.1f, 0.01f));
			Next(TEXT("keys"));
		}
		break;
	case 3: // and with the mouse: the view on its slider, and a word
		Click(0.4f, 0.386f, 0.5f, 0);
		Click(0.255f, 0.645f, 1, 1);
		ShootAt(2, TEXT("mouse"));
		if (StepTime > 3)
		{
			Check(TEXT("a wider view"), Digger->GetOptions().View > 100);
			Check(TEXT("the lowest quality"), Settings.GetOverallScalabilityLevel() == 0);
			Set(3);
			FKraterOptions Usual = Digger->GetOptions();
			Usual.View = GetDefault<UKraterTuning>()->ViewAngle;
			Usual.Look = 1;
			Digger->SetOptions(Usual);
			Next(TEXT("mouse"));
		}
		break;
	case 4: // back, and into the game
		Press({ EKeys::Escape, EKeys::Up, EKeys::Enter }, 0.5f);
		ShootAt(1.5f, TEXT("modes"));
		if (StepTime > 2)
		{
			Press({ EKeys::Escape, EKeys::Up, EKeys::Enter, EKeys::Down, EKeys::Enter }, 1.25f);
		}
#if !UE_BUILD_SHIPPING
		if (StepTime > 2.35f && StepTime < 4.25f && Digger->GetStage() && Digger->GetStage()->GetTrio())
		{
			auto* Trio = Digger->GetStage()->GetTrio();
			Trio->TourCursor = FVector2f(498, StepTime < 3.1f ? 16 : 842);
			if (ShotTime < 3 && StepTime > 3) { Check(TEXT("face points up for a high cursor"),Trio->TourPitch() > 5); }
			if (ShotTime < 3.8f && StepTime > 3.8f) { Check(TEXT("face points down for a low cursor"),Trio->TourPitch() < -15); }
		}
#endif
		ShootAt(3.f, TEXT("lobby"));
		if (StepTime > 3.3f)
		{
			Press({ EKeys::Escape, EKeys::Up, EKeys::Enter, EKeys::Down, EKeys::Enter, EKeys::Enter }, 2.05f);
		}
		ShootAt(3.8f, TEXT("ready"));
		if (StepTime > 4.3f && Pressed == 6)
		{
			Check(TEXT("waiting in the lobby"), Shop == EKraterShop::Front);
		}
		if (StepTime > 4.3f && FParse::Param(FCommandLine::Get(),TEXT("KraterChooseRobot")))
		{
			Press({ EKeys::Escape, EKeys::Up, EKeys::Enter, EKeys::Down, EKeys::Enter, EKeys::Enter,
				EKeys::Left,EKeys::Left,EKeys::Enter,EKeys::Right,EKeys::Escape,
				EKeys::Enter,EKeys::Left,EKeys::Enter,EKeys::Enter,EKeys::Enter },2.8f);
			if (ShotTime < 5.45f && StepTime > 5.45f) { Check(TEXT("cancel keeps the ready miner"),Digger->GetDesign()==0 && Digger->bLobbyReady); }
			ShootAt(5.45f,TEXT("cancel"));
			ShootAt(5.98f,TEXT("choose-blue"));
			if (ShotTime < 6.2f && StepTime > 6.2f) { Check(TEXT("blue must ready again"),Digger->GetDesign()==3 && !Digger->bLobbyReady); }
			ShootAt(6.2f,TEXT("confirmed"));
			if (StepTime > 7.4f)
			{
				Check(TEXT("blue in the dig"),Shop == EKraterShop::None && Digger->GetDesign()==3);
				Step = Over;
			}
			break;
		}
		if (StepTime > 4.3f)
		{
			Press({ EKeys::Escape, EKeys::Up, EKeys::Enter, EKeys::Down, EKeys::Enter, EKeys::Enter, EKeys::Escape, EKeys::Escape, EKeys::Enter, EKeys::Enter }, 2.8f);
		}
		ShootAt(5.6f, TEXT("begins"));
		if (StepTime > 6) { Check(TEXT("the game has begun"), Shop == EKraterShop::None && Player->GetViewTarget() == Digger); Next(TEXT("into the game")); Put(FVector(-250, -2550, 110)); }
		break;
	case 5: // something in the bag, then the look from the edge
		Look(-90, StepTime < 3 ? -50 : 0);
		Hold(EKeys::LeftMouseButton, StepTime > 0.5f && StepTime < 2.5f);
		if (StepTime > 3.2f) { Next(TEXT("a bag")); Put(FVector(-250, -2790, 110)); }
		break;
	case 6:
		Look(90, -12);
		ShootAt(2, TEXT("edge"));
		if (StepTime > 3) { Next(TEXT("the edge")); }
		break;
	case 7: // Escape, twice
	{
		Press({ EKeys::Escape }, 0.5f);
		if (Pressed == 1 && StepTime > 1.5f && LastPause <= 0) { LastPause = GetWorld()->GetTimeSeconds(); }
		ShootAt(2.5f, TEXT("pause"));
		if (StepTime > 3.5f)
		{
			Check(TEXT("the game waits"), Shop == EKraterShop::Menu && GetWorld()->IsPaused() && GetWorld()->GetTimeSeconds() == LastPause);
			Next(TEXT("Escape"));
		}
		break;
	}
	case 8:
		Press({ EKeys::Escape }, 0.5f);
		if (StepTime > 1.5f)
		{
			Check(TEXT("it goes on"), Shop == EKraterShop::None && !GetWorld()->IsPaused());
			DigBigPit();
			Next(TEXT("Escape again"));
			Put(FVector(0, -200, -4000));
		}
		break;
	case 9:
		Look(90, 4);
		ShootAt(3, TEXT("deep"));
		if (StepTime > 4)
		{
			Next(TEXT("far down"));
			Put(FVector(-250, -2790, 110));
			for (int32 Machine = 0; Machine < EKraterMachine::Count; Machine++) { Crew.Stock.bOpen[Machine] = true; Crew.Stock.Held[Machine] = Crew.Stock.Owned[Machine] = 1; }
			Crew.Gear.Held[EKraterGear::Lamp] = 3;
		}
		break;
	case 10:
		Look(90, -40);
		Press({ EKeys::Four }, 1);
		ShootAt(2.5f, TEXT("building"));
		if (StepTime > 3.5f) { Next(TEXT("building")); }
		break;
	case 11: // a long name and a long line, and the numbers of the engine
		Press({ EKeys::One }, 0.3f);
		Look(-60, -5);
		if (StepTime < 0.1f) { Put(FVector(-200, -2850, 110)); Digger->Say(TEXT("Çanta doldu: 240 kg, fırına götür"), true); }
		ShootAt(1, TEXT("notice"));
		if (StepTime > 2) { Next(TEXT("a notice")); }
		break;
	case 12: case 13: case 14: case 15: case 16: case 17: // each screen
	{
		const int32 Nth = Step - 12;
		Look(-90, 0);
		if (bFirst) { Pressed = 1; Put(Stands[Nth]); }
		if (Pressed == 1 && StepTime > 0.4f) { Pressed = 2; Digger->StepUp(Screens[Nth]); }
		ShootAt(2, Names[Nth]);
		if (StepTime > 3) { Check(Names[Nth], Shop == Screens[Nth]); Digger->LeaveShop(); Next(Names[Nth]); }
		break;
	}
	case 18: case 19: // the hands at the ends of the slider
	{
		const float Angle = Step == 18 ? GetDefault<UKraterTuning>()->ViewAngles.X : GetDefault<UKraterTuning>()->ViewAngles.Y;
		if (bFirst) { Pressed = 1; FKraterOptions Options = Digger->GetOptions(); Options.View = Angle; Digger->SetOptions(Options); }
		if (StepTime < 0.1f) { Put(FVector(-250, -2790, 110)); }
		if (Pressed == 1 && StepTime > 0.5f) { Pressed = 0; Press({ EKeys::One }, 0); Pressed = 2; }
		Look(90, -12);
		ShootAt(2, *FString::Printf(TEXT("view-%.0f"), Angle));
		if (StepTime > 3) { Next(TEXT("another view")); }
		break;
	}
	case 20: // the way out that players have, which keeps the dig
		Press({ EKeys::Escape, EKeys::Down, EKeys::Down, EKeys::Enter }, 0.5f);
		if (StepTime > 5) { Check(TEXT("the button ends the game"), false); Step = Over; }
		break;
	default:
		Step = Over;
	}
}

void AKraterDemo::PlayFriends()
{
	const auto Check = [](const TCHAR* What, bool bRight) { UE_LOG(LogKrater, Display, TEXT("KraterDemo: %s: %s"), What, bRight ? TEXT("right") : TEXT("WRONG")); };
	UKraterParty& Party = *GetGameInstance()->GetSubsystem<UKraterParty>();
	const UNetDriver* Door = GetWorld()->GetNetDriver();
	const bool bOpen = Digger->GetShop() == EKraterShop::Friends;
	Look(90, -26);
	switch (Step)
	{
	case 0:
		if (Party.IsOpen()) // the level started again
		{
			Next(TEXT("another dig"));
			Step = 8;
			break;
		}
		if (Party.HasService() && !Party.GetFriends() && StepTime < 5) // with Steam its answer comes first, and only their number is told
		{
			if (Pressed++ == 0) { Party.AskFriends(); }
			break;
		}
		Check(TEXT("alone there is no door to the network"), !Door);
		UE_LOG(LogKrater, Display, TEXT("KraterDemo: Steam %d, friends online %d"), Party.HasService(), Party.GetFriends() ? Party.GetFriends()->Num() : -1);
		if (!Party.HasService()) { Party.Use(TEXT("NULL")); }
		Party.Pretend({ { TEXT("Can"), TEXT("3") }, { TEXT("Ada"), TEXT("1"), true }, { TEXT("Zeynep"), TEXT("4") }, { TEXT("Ece"), TEXT("2"), true } });
		Next(TEXT("friends"));
		break;
	case 1:
		ShootAt(5, TEXT("the way in"));
		Press({ EKeys::Tab }, 6);
		ShootAt(8, TEXT("closed"));
		if (StepTime > 9) { Check(TEXT("Tab opens the screen"), bOpen); Next(TEXT("the screen")); }
		break;
	case 2: // the second one is invited
		Press({ EKeys::Down, EKeys::Enter }, 0.5f);
		ShootAt(4, TEXT("open"));
		if (StepTime > 5)
		{
			Check(TEXT("the dig is open"), Party.IsOpen() && Door);
			Check(TEXT("only she is invited"), Party.HasInvited((*Party.GetFriends())[1]) && !Party.HasInvited((*Party.GetFriends())[0]));
			UE_LOG(LogKrater, Display, TEXT("KraterDemo: the door is a %s"), *GetNameSafe(Door ? Door->GetClass() : nullptr));
			Next(TEXT("open"));
		}
		break;
	case 3: // down to the last button
		Press({ EKeys::Down, EKeys::Down, EKeys::Down, EKeys::Enter }, 0.5f);
		ShootAt(4, TEXT("closed again"));
		if (StepTime > 5) { Check(TEXT("the dig is closed"), !Party.IsOpen() && !Door && bOpen); Next(TEXT("closed")); }
		break;
	case 4: // the keys are back at the first one
		Press({ EKeys::Enter }, 0.5f);
		if (StepTime > 4) { Check(TEXT("it opens a second time"), Party.IsOpen() && Party.HasInvited((*Party.GetFriends())[0])); Next(TEXT("open again")); }
		break;
	case 5:
		Press({ EKeys::Tab }, 0.5f);
		ShootAt(2, TEXT("over the game"));
		if (StepTime > 3) { Check(TEXT("Tab closes the screen"), !bOpen); Next(TEXT("the game")); }
		break;
	case 6: // with the screen open, as from the cheats
		Press({ EKeys::Tab }, 0.5f);
		if (StepTime > 2)
		{
			Check(TEXT("the screen is open"), bOpen);
#if UE_WITH_CHEAT_MANAGER
			CastChecked<UKraterCheats>(GetWorld()->GetFirstPlayerController()->CheatManager)->Use(EKraterCheat::StartOver);
#endif
			Next(TEXT("start over"));
		}
		break;
	case 7:
		if (StepTime > 10) { Check(TEXT("the level started again"), false); Step = Over; }
		break;
	case 8:
		Press({ EKeys::Tab }, 5);
		ShootAt(7, TEXT("another dig"));
		if (StepTime > 8)
		{
			Check(TEXT("the next dig is open to friends too"), Party.IsOpen() && Door);
			Check(TEXT("the keys belong to the game in it"), bOpen);
			Step = Over;
		}
		break;
	default:
		Quit();
	}
}

void AKraterDemo::PlayCheats()
{
#if UE_WITH_CHEAT_MANAGER
	constexpr double Mark = 300; // the money by which the dig before the cheats is known
	constexpr float Once = 0.5f; // where that column is across the view
	const auto Row = [](int32 Nth) { return 0.2125f + 0.0796f * Nth; };
	const TArray<FKey> Word = { EKeys::H, EKeys::I, EKeys::L, EKeys::E };
	const auto Check = [](const TCHAR* What, bool bRight) { UE_LOG(LogKrater, Display, TEXT("KraterDemo: %s: %s"), What, bRight ? TEXT("right") : TEXT("WRONG")); };
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const TOptional<FDateTime> Aside = CastChecked<UKraterCheats>(GetWorld()->GetFirstPlayerController()->CheatManager)->GetAside();
	const bool bOpen = Digger->GetShop() == EKraterShop::Cheats;
	switch (Step)
	{
	case 0: // the tour begins again with every level: what it finds there says which one this is
		Step = Crew.Money == Mark ? 9 : Aside ? 12 : 1;
		break;
	case 1: // before the workbench, which E would open
		if (StepTime < 4)
		{
			Put(FVector(600, -3300, 90));
			Look(-90, 0);
			Crew.Money = Mark;
		}
		Press(Word, 5);
		ShootAt(7, TEXT("first"));
		if (StepTime > 8)
		{
			Check(TEXT("the word opens the cheats, not the workbench"), bOpen);
			Next(TEXT("the word"));
		}
		break;
	case 2: // all that stays on, with the keys, and the levels beside the last but one of them
		Press({ EKeys::Enter, EKeys::Down, EKeys::Enter, EKeys::Down, EKeys::Enter, EKeys::Down, EKeys::Enter, EKeys::Down, EKeys::Enter, EKeys::Up, EKeys::Right, EKeys::Enter }, 0.5f);
		ShootAt(4.5f, TEXT("on"));
		if (StepTime > 5.5f)
		{
			Check(TEXT("all five are on"), !MakeArrayView(Crew.bCheat).Contains(0));
			Check(TEXT("the levels are at the top"), Crew.Upgrades.Level[EKraterUpgrade::Tool] == FKraterUpgrades::Top(EKraterUpgrade::Tool, *GetDefault<UKraterTuning>()));
			Check(TEXT("the dig before that is kept"), Aside.IsSet());
			Next(TEXT("keys"));
		}
		break;
	case 3: // presents, with the mouse
		Click(Once, Row(0), 0.5f, 0);
		Click(Once, Row(2), 1, 1);
		Click(Once, Row(4), 1.5f, 2);
		if (StepTime > 2.5f)
		{
			Check(TEXT("money"), Crew.Money == Mark + GetDefault<UKraterTuning>()->CheatMoney);
			Check(TEXT("machines"), !MakeArrayView(Crew.Stock.Held).Contains(0));
			Next(TEXT("mouse"));
		}
		break;
	case 4: // one press on what asks, and away from it
		Click(Once, Row(5), 0.5f, 0);
		ShootAt(1.5f, TEXT("asks"));
		Press({ EKeys::Invalid, EKeys::Up, EKeys::Down, EKeys::Enter }, 3); // it has to ask anew: or the level starts again
		Click(0.02f, 0.5f, 4.5f, 4); // beside the panel
		if (StepTime > 5.5f)
		{
			Check(TEXT("one press is not enough"), bOpen && Crew.Money > Mark);
			Next(TEXT("asks first"));
		}
		break;
	case 5: // into the blue rock, with the keys that the screen has taken back
		Press({ EKeys::Right, EKeys::Up, EKeys::Up, EKeys::Up, EKeys::Enter }, 0.5f);
		Look(StepTime < 4 ? -90 : -90 + 40 * (StepTime - 4), -20);
		ShootAt(3, TEXT("jump"));
		Hold(EKeys::LeftMouseButton, StepTime > 4 && StepTime < 7);
		ShootAt(5.5f, TEXT("super tool"));
		if (StepTime > 8)
		{
			Check(TEXT("in the blue rock, and the screen is gone"), Digger->GetLayer() == EKraterLayer::BlueRock && Digger->GetShop() == EKraterShop::None);
			Check(TEXT("the super tool digs"), Digger->GetBag().Kg > 150);
			Next(TEXT("jump and dig"));
		}
		break;
	case 6: // down to the core, which opens
		Press({ EKeys::H, EKeys::I, EKeys::L, EKeys::E, EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Down, EKeys::Down, EKeys::Down, EKeys::Down, EKeys::Down, EKeys::Enter }, 0.5f);
		ShootAt(3.4f, TEXT("core button"));
		ShootAt(9, TEXT("core"));
		if (StepTime > 10)
		{
			Check(TEXT("the core is there, and opens"), Digger->GetCoreInSight() && Digger->GetCoreInSight()->GetOpen() == 1);
			Next(TEXT("core"));
		}
		break;
	case 7: // a big moon, and the seed that flies into it
		Press(Word, 0.5f);
		ShootAt(2.3f, TEXT("moon button"));
		Click(Once, Row(7), 2.8f, 4);
		if (Pressed == 5 && StepTime > 3.8f) { Pressed = 6; Check(TEXT("the core is in the hands"), Digger->IsCarrying() && Crew.Moon.GetKg() > 0.99 * GetDefault<UKraterTuning>()->CheatMoon); }
		Hold(EKeys::E, StepTime > 4.2f && StepTime < 4.4f);
		ShootAt(11, TEXT("seed flies"));
		ShootAt(18, TEXT("moon is lit"));
		if (StepTime > 19)
		{
			Check(TEXT("the seed is in the moon"), CastChecked<AKraterCore>(UGameplayStatics::GetActorOfClass(this, AKraterCore::StaticClass()))->GetFlight() == 1);
			Next(TEXT("moon"));
		}
		break;
	case 8: // back to the dig before all this
		Press(Word, 0.5f);
		Click(Once, Row(6), 2.5f, 4);
		ShootAt(3.5f, TEXT("asks to go back"));
		Click(Once, Row(6), 5, 5);
		if (StepTime > 8)
		{
			Check(TEXT("the level started again"), false);
			Step = Over;
		}
		break;
	case 9: // that dig
		Press(Word, 5);
		ShootAt(7, TEXT("back"));
		if (StepTime > 8)
		{
			Check(TEXT("no cheat is on"), !MakeArrayView(Crew.bCheat).Contains(1));
			Check(TEXT("the first tool, an empty bag, no machines"), Crew.Upgrades.Level[EKraterUpgrade::Tool] == 1 && Digger->GetBag().Kg == 0 && Crew.Stock.Owned[EKraterMachine::Hoist] == 0);
			Check(TEXT("in front of the workbench"), Digger->GetBenchInReach() != nullptr);
			Check(TEXT("the word is heard here too"), bOpen);
			Check(TEXT("this is the dig, not a copy"), !Aside);
			Next(TEXT("the dig before"));
		}
		break;
	case 10:
		Press({ EKeys::E }, 0.5f);
		if (StepTime > 1.5f)
		{
			Check(TEXT("E closes it"), Digger->GetShop() == EKraterShop::None);
			Next(TEXT("closed"));
		}
		break;
	case 11: // and a new one
		Press(Word, 0.5f);
		Click(Once, Row(5), 2, 4);
		Click(Once, Row(5), 3, 5);
		if (StepTime > 7)
		{
			Check(TEXT("the level started again"), false);
			Step = Over;
		}
		break;
	case 12:
		ShootAt(5, TEXT("new"));
		if (StepTime > 6)
		{
			Check(TEXT("a new dig"), Crew.Money == GetDefault<UKraterTuning>()->StartMoney && Digger->GetShop() == EKraterShop::None);
			Next(TEXT("a new dig"));
			Step = Over;
		}
		break;
	default:
		Step = Over;
	}
#endif
}

/** Digs with every tool in turn from the one in the hand, each on ground of its own. Needs a bag that does not fill. */
/** Goes down with little fuel, is warned, runs dry, wakes at the furnace, and buys a bigger tank. */
void AKraterDemo::PlayFuel()
{
	const auto Check = [](const TCHAR* What, bool bRight) { UE_LOG(LogKrater, Display, TEXT("KraterDemo: %s: %s"), What, bRight ? TEXT("right") : TEXT("WRONG")); };
	const auto Fill = [this](float Full)
	{
		FKraterFuel Fuel;
		Fuel.Full = Full;
		Digger->SetFuel(Fuel);
	};
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const FKraterFuel& Fuel = Digger->GetFuel();
	switch (Step)
	{
	case 0: // a shaft to stand in, thirty metres down
		Look(90, -20);
		ShootAt(6, TEXT("full"));
		if (StepTime > 7)
		{
			Check(TEXT("full at the start, and nothing to fly back"), Fuel.Full == 1 && Digger->GetWayHome() == 0);
			for (double Z = -1; Z > -30; Z -= 1.5)
			{
				Digger->GetGround()->Dig({ FVector(0, -12, Z), 2.6f, EKraterLayer::VoidGlass });
			}
			Crew.Upgrades.Level[EKraterUpgrade::Tool] = 6; // breaks what is down there
			Next(TEXT("start"));
			Put(FVector(0, -1200, -2900));
			Fill(0.9f);
		}
		break;
	case 1: // enough, with the way home marked
		Look(90, 10);
		ShootAt(2, TEXT("enough"));
		if (StepTime > 3.2f)
		{
			Check(TEXT("enough for the way home"), Fuel.Full > Digger->GetWayHome() && Digger->GetWayHome() > 0.2f && Digger->GetNotice().IsEmpty());
			Next(TEXT("enough"));
			Fill(Digger->GetWayHome() + 0.01f);
		}
		break;
	case 2: // the warning, some seconds of digging, and up from there in time
		Look(90, -40);
		Hold(EKeys::LeftMouseButton, StepTime > 0.3f && StepTime < 2.5f);
		ShootAt(2.2f, TEXT("warned"));
		if (StepTime > 2.6f)
		{
			Hold(EKeys::SpaceBar, Digger->GetDepth() > 0.5f);
			Look(90, 60);
		}
		if (StepTime > 3 && Digger->GetDepth() < 0.5f)
		{
			Hold(EKeys::SpaceBar, false);
			Check(TEXT("who turns back at the warning gets out"), !Fuel.IsOut() && Fuel.Full > 0);
			Next(*FString::Printf(TEXT("out with %.0f %% left"), Fuel.Full * 100));
			Put(FVector(-190, -2800, 110));
		}
		else if (StepTime > 25)
		{
			Check(TEXT("who turns back at the warning gets out"), false);
			Step = Over;
		}
		break;
	case 3: // nothing comes by itself, and then all of it
		Look(-129, -12);
		if (StepTime < 0.1f) { BagWas = Fuel.Full; }
		if (StepTime > 1.8f && StepTime < 2 && Fuel.Full != BagWas) { Check(TEXT("no fuel without a hose"), false); }
		ShootAt(1.5f, TEXT("low"));
		Press({ EKeys::E }, 2.2f);
		ShootAt(3.5f, TEXT("filling"));
		if (StepTime > 10)
		{
			Check(TEXT("full again at the pump"), Fuel.Full == 1);
			Next(TEXT("filled"));
			Put(FVector(0, -1200, -2900));
			Fill(0.03f);
		}
		break;
	case 4: // and dry, with the keys held down
	{
		Look(90, -40);
		Hold(EKeys::LeftMouseButton, !Fuel.IsOut());
		ShootAt(1, TEXT("almost-empty"));
		if (Fuel.IsOut())
		{
			BagWas = Digger->GetBag().Kg;
			Next(TEXT("dry"));
		}
		break;
	}
	case 5:
		Hold(EKeys::W, StepTime < 0.6f); // nothing comes of it
		ShootAt(0.35f, TEXT("lamp-out"));
		if (!Fuel.IsOut())
		{
			Check(TEXT("half of the bag is gone"), BagWas > 1 && FMath::IsNearlyEqual(Digger->GetBag().Kg, BagWas / 2, 0.1));
			Check(TEXT("at the pump, with an empty tank, and the furnace beside it"), Fuel.Full == 0 && Digger->GetStationInReach(EKraterStation::Fuel) && Digger->GetFurnaceInReach());
			Next(TEXT("woke"));
		}
		break;
	case 6: // the hands work again
		ShootAt(0.6f, TEXT("awake"));
		Press({ EKeys::E }, 2);
		if (StepTime > 2.4f)
		{
			Look(-61, 0);
			Press({ EKeys::Invalid, EKeys::E }, 2.75f);
		}
		if (StepTime > 5)
		{
			Check(TEXT("the rest is sold, and the tank fills up"), Digger->GetBag().Kg == 0 && Fuel.Full > 0.1f);
			Next(TEXT("sold"));
			Put(FVector(600, -3300, 90));
			Crew.Money = 200;
		}
		break;
	case 7:
		Look(-90, 0);
		Press({ EKeys::E }, 0.5f);
		if (StepTime > 2) { Press({ EKeys::Invalid, EKeys::Down, EKeys::Down, EKeys::Down, EKeys::Right }, 1.75f); } // the fourth of the list
		ShootAt(4, TEXT("bench"));
		if (StepTime > 5) { Press({ EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Enter }, 3.75f); }
		ShootAt(6, TEXT("bought"));
		if (StepTime > 7)
		{
			Check(TEXT("a bigger tank"), Crew.Upgrades.Level[EKraterUpgrade::Tank] == 2 && Crew.Money == 20);
			Next(TEXT("bench"));
			Step = Over;
		}
		break;
	default:
		Step = Over;
	}
}

void AKraterDemo::PlayGear()
{
	const auto Check = [](const TCHAR* What, bool bRight) { UE_LOG(LogKrater, Display, TEXT("KraterDemo: %s: %s"), What, bRight ? TEXT("right") : TEXT("WRONG")); };
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const FKraterGear& Gear = Crew.Gear;
	const int32 Held = Gear.Held[EKraterGear::Lamp], Hung = Gear.Lamps.Num();
	const auto ClickAt = [this](float From) { Hold(EKeys::LeftMouseButton, StepTime > From && StepTime < From + 0.1f); };
	switch (Step)
	{
	case 0: // the camp, with time for the shaders
		if (StepTime < 1) { Put(FVector(-420, -2820, 110)); }
		Look(-104, 2);
		ShootAt(6, TEXT("camp"));
		if (StepTime > 6.5f)
		{
			Next(TEXT("start"));
			Put(FVector(-640, -3250, 90));
		}
		break;
	case 1: // two lamps, and a click that the money is not enough for
		Look(-90, 4);
		ShootAt(1, TEXT("shop"));
		Press({ EKeys::E }, 1.4f);
		if (StepTime > 2.5f) { Press({ EKeys::Invalid, EKeys::Right, EKeys::Enter, EKeys::Enter }, 2.3f); }
		ShootAt(4, TEXT("shop-screen"));
		if (StepTime > 4.5f) { Press({ EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Enter, EKeys::Enter, EKeys::E }, 3.5f); }
		if (StepTime > 6.5f)
		{
			Check(TEXT("three lamps for thirty, and no fourth"), Held == 3 && Hung == 0 && Crew.Money == 0);
			Next(TEXT("bought"));
			for (double X = -9; X <= 9; X += 1.5)
			{
				Digger->GetGround()->Dig({ FVector(X, -12, -14), 2.6f, EKraterLayer::VoidGlass });
				Digger->GetGround()->Dig({ FVector(X, -5.5, -14), 2.6f, EKraterLayer::VoidGlass }); // with a thin wall between the two
			}
			Crew.Upgrades.Level[EKraterUpgrade::Tool] = 6; // breaks what is down there
			Put(FVector(-300, -1200, -1450));
		}
		break;
	case 2: // in a tunnel: on the wall, on the ceiling, on the floor
		Look(StepTime < 3.2f ? 40 : StepTime < 4.6f ? -20 : 0, StepTime < 3.2f ? 8 : StepTime < 4.6f ? 48 : -40);
		Press({ EKeys::Three }, 1.5f);
		ShootAt(1.2f, TEXT("dark"));
		ShootAt(2.4f, TEXT("in-hand"));
		ClickAt(StepTime < 3 ? 2.6f : StepTime < 4.4f ? 4.f : 5.4f);
		ShootAt(3, TEXT("hung"));
		if (StepTime > 6)
		{
			Check(TEXT("all three hang"), Held == 0 && Hung == 3);
			Next(TEXT("hung"));
		}
		break;
	case 3: // and how much of their light gets through to the tunnel beside it
		Look(StepTime < 0.8f ? 0 : 50, 0); // at the wall that faces them
		ShootAt(0.5f, TEXT("lit"));
		if (StepTime > 0.8f && StepTime < 1.8f) { Put(FVector(-300, -550, -1450)); }
		ShootAt(1.7f, TEXT("next-door"));
		if (StepTime > 1.8f) { Put(FVector(-300, -1200, -1450)); }
		if (StepTime > 2.3f)
		{
			Next(TEXT("lit"));
		}
		break;
	case 4: // off with the one on the floor, and it goes on again a little further on
		Look(0, StepTime < 1.6f ? -40 : -30);
		ShootAt(0.6f, TEXT("take-off"));
		Press({ EKeys::X }, 0.8f);
		if (StepTime > 1.2f && StepTime < 1.3f && Pressed == 1) { Check(TEXT("one is back"), Held == 1 && Hung == 2); Pressed++; }
		Press({ EKeys::Invalid, EKeys::Invalid, EKeys::Three }, 1.3f);
		ClickAt(2.4f);
		if (StepTime > 3)
		{
			Check(TEXT("it hangs again"), Held == 0 && Hung == 3);
			Next(TEXT("again"));
		}
		break;
	case 5: // and is dug loose
		Look(0, -30);
		Hold(EKeys::LeftMouseButton, StepTime > 0.3f && Held == 0 && StepTime < 8);
		if (Held == 1) { ShootAt(0, TEXT("fell")); }
		if (Held == 1 ? StepTime > ShotTime + 0.5f : StepTime > 9)
		{
			Check(TEXT("the one without ground is back, and the player is told"), Held == 1 && Hung == 2 && Digger->GetNotice().Contains(TEXT("zemini kazıldı")));
			Next(TEXT("fell"));
		}
		break;
	case 6: // ore through the ground, and too early for another look
		Look(120, -8);
		Press({ EKeys::Q }, 0.5f);
		ShootAt(0.85f, TEXT("scan-wave"));
		ShootAt(2.5f, TEXT("scan"));
		if (StepTime > 1) { Press({ EKeys::Invalid, EKeys::Two }, 2.75f); }
		ShootAt(3.5f, TEXT("scan-early"));
		ShootAt(6.9f, TEXT("scan-fades"));
		if (StepTime > 8)
		{
			Check(TEXT("it found ore"), Digger->GetScanner().GetLook().Found.Num() > 0);
			Check(TEXT("and waits"), Digger->GetScanner().GetWait() > 10 && Digger->GetScanner().GetWait() < 25);
			Next(TEXT("scan"));
			Put(FVector(600, -3300, 90));
			Crew.Money = 330;
		}
		break;
	case 7:
		Look(-90, 0);
		Press({ EKeys::E }, 0.5f);
		if (StepTime > 2) { Press({ EKeys::Invalid, EKeys::Down, EKeys::Down, EKeys::Down, EKeys::Down, EKeys::Right }, 1.75f); } // the fifth of the list
		ShootAt(4, TEXT("bench"));
		if (StepTime > 4.5f) { Press({ EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Enter, EKeys::Invalid, EKeys::Invalid, EKeys::E }, 3); }
		if (StepTime > 7)
		{
			Check(TEXT("a better scanner"), Crew.Upgrades.Level[EKraterUpgrade::Scanner] == 2 && Crew.Money == 10);
			Next(TEXT("bench"));
			Put(FVector(-420, -2820, 110));
			Crew.DayStart = (GetDefault<UKraterTuning>()->DayMinutes + GetDefault<UKraterTuning>()->NightMinutes * 0.4f) * 60 - Crew.GetServerWorldTimeSeconds();
			Crew.Gear.Held[EKraterGear::Lamp] = 4;
		}
		break;
	case 8: // the camp at night, with lamps on the ground
	{
		const float At[] = { -150, -128, -104, -80 }; // past the fuel pump
		const int32 Nth = FMath::Clamp(FMath::FloorToInt32((StepTime - 0.6f) / 0.4f), 0, 3);
		Look(StepTime < 2.3f ? At[Nth] : -104, StepTime < 2.3f ? -28 : -2);
		Press({ EKeys::Three }, 0.3f);
		Hold(EKeys::LeftMouseButton, StepTime > 0.6f && StepTime < 2.2f && FMath::Fmod(StepTime - 0.6f, 0.4f) > 0.2f);
		ShootAt(3.5f, TEXT("night"));
		if (StepTime > 4)
		{
			Check(TEXT("four lamps on the ground of the camp"), Held == 0 && Hung == 6);
			Next(TEXT("night"));
			Step = Over;
		}
		break;
	}
	default:
		Step = Over;
	}
}

void AKraterDemo::PlayHaul()
{
	const auto Check = [](const TCHAR* What, bool bRight) { UE_LOG(LogKrater, Display, TEXT("KraterDemo: %s: %s"), What, bRight ? TEXT("right") : TEXT("WRONG")); };
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	AKraterGround& Ground = *Digger->GetGround();
	const auto LookAt = [this](const FVector& Place)
	{
		const FRotator View = (Place - Digger->GetPawnViewLocation()).Rotation();
		Look(View.Yaw, View.Pitch);
	};
	const auto Film = [this](const FVector& From, const FVector& To) { Lens->SetActorLocationAndRotation(From, (To - From).Rotation()); };
	const auto Settle = [&](double X, double Y, double Below, const FKraterBulk& Bulk) { return FKraterStand::On(Ground.GetField(), FVector(X, Y, Ground.GetField().TopAt(X, Y, Below)), Bulk); };
	AKraterBore* Bore = Crew.Bores.IsEmpty() ? nullptr : Crew.Bores[0].Get();
	const uint8 Does = Crew.Nests.IsEmpty() ? uint8(FKraterDrone::Rests) : Crew.Nests[0]->GetWork().Drones[0].State;
	switch (Step)
	{
	case 0: // a drill with a shaker where the ground is too hard for both, down a shaft, and a nest
		if (!Bore)
		{
			for (double Z = 0; Z > -28; Z -= 1.5)
			{
				for (int32 Turn = 0; Turn < 360; Turn += 45) { Ground.Dig({ FVector(FVector2D(-10, 6) + FVector2D(2.6 - Z * 0.03, 0).GetRotated(Turn), Z), 2.8f, EKraterLayer::VoidGlass }); }
				Ground.Dig({ FVector(-10, 6, Z), 2.8f, EKraterLayer::VoidGlass });
			}
			Bore = GetWorld()->SpawnActor<AKraterBore>();
			Bore->Start(Settle(-10, 6, -20, FKraterBoreWork::Bulk()));
			Crew.Bores.Add(Bore);
			AKraterShaker* Shaker = GetWorld()->SpawnActor<AKraterShaker>();
			Shaker->Start(Bore->GetDeck());
			Crew.Shakers.Add(Shaker);
			AKraterNest* Nest = GetWorld()->SpawnActor<AKraterNest>();
			Nest->Start(FKraterSite().PlaceNest(FVector(-38, 8, 0), FVector(-38, 0, 0)).Stand);
			Crew.Nests.Add(Nest);
			Put((Bore->GetStand().Foot + FVector(2, 1.2, 1.2)) * 100);
		}
		LookAt(Bore->GetStand().Foot * 100 + FVector(0, 0, 130));
		if (Poured == 0 && Bore->IsStuck()) { Poured = StepTime; Put((Bore->GetStand().Foot + FVector(1.75, 0.6, 1.2)) * 100); }
		if (Poured > 0) { ShootAt(Poured + 1, TEXT("stopped")); }
		if (Poured > 0 && StepTime > Poured + 1.8f)
		{
			Check(TEXT("it has stopped, and they are told"), Digger->GetNotice().Contains(TEXT("matkap durdu")));
			Poured = 0;
			Next(TEXT("stopped"));
		}
		if (StepTime > 60) { Check(TEXT("it stops"), false); Step = Over; }
		break;
	case 1: // the key, and the new place
		if (StepTime < 0.5f) { LookAt(Bore->GetStand().Foot * 100 + FVector(0, 0, 130)); }
		Hold(EKeys::E, StepTime > 0.4f && StepTime < 0.6f);
		if (StepTime > 1 && StepTime < 1.1f) { Put(FVector(-1000, -500, 110)); }
		if (StepTime > 1.1f) { LookAt(FVector(-1000, -1000, 0)); }
		ShootAt(2.6f, TEXT("new-place"));
		Hold(EKeys::LeftMouseButton, StepTime > 3.2f && StepTime < 3.4f);
		if (StepTime > 4)
		{
			ShotTime = -1;
			ShootAt(3.9f, TEXT("comes"));
			Check(TEXT("a drone is asked for"), Bore->IsCalled());
			Next(TEXT("asked"));
			Lens = GetWorld()->SpawnActor<ACameraActor>();
			Lens->GetCameraComponent()->SetFieldOfView(70);
			Lens->GetCameraComponent()->bConstrainAspectRatio = false;
			GetWorld()->GetFirstPlayerController()->SetViewTarget(Lens);
		}
		break;
	case 2: // the light goes on over it
	{
		const FVector Foot = Bore->GetStand().Foot * 100;
		Film(Foot + FVector(330, 250, 420), Foot + FVector(0, 0, 260));
		if (Poured == 0) { Crew.DayStart = FKraterDay::Until(12.4f, *GetDefault<UKraterTuning>()) - Crew.GetServerWorldTimeSeconds(); } // the sun comes down the shaft
		if (Poured == 0 && Does == FKraterDrone::Lifts) { Poured = StepTime; }
		if (Poured > 0) { ShootAt(Poured + 1.2f, TEXT("beam")); }
		if (Does == FKraterDrone::Hauls || StepTime > 25)
		{
			Check(TEXT("it lifts it"), Does == FKraterDrone::Hauls);
			Poured = 0;
			Next(TEXT("lifted"));
		}
		break;
	}
	case 3: // out of the pit and over to the new place
		Film(FVector(300, -300, 700), Bore->GetActorLocation() + FVector(0, 0, 250));
		ShootAt(6, TEXT("flies"));
		if (StepTime > 6.6f) { ShootAt(8, TEXT("flies-on")); }
		if (Does == FKraterDrone::Sets || StepTime > 30)
		{
			Check(TEXT("it brings it"), Does == FKraterDrone::Sets && Crew.Shakers[0]->GetCarrier() == Bore);
			Next(TEXT("brought"));
		}
		break;
	case 4:
		Film(FVector(-500, -550, 330), FVector(-1000, -1000, 230));
		ShootAt(0.5f, TEXT("sets-down"));
		if (StepTime > 1.2f) { ShootAt(6, TEXT("works-again")); }
		if (StepTime > 7)
		{
			Check(TEXT("it works at its new place, with the shaker on top"), !Bore->IsHeld() && !Bore->IsStuck() && Bore->GetRider() && FVector::Dist2D(Bore->GetActorLocation(), FVector(-1000, -1000, 0)) < 200);
			Next(TEXT("works"));
		}
		break;
	case 5: // a shaker and an orbital laser in deep shafts, which the drones bring out by themselves
		if (Crew.Lasers.IsEmpty())
		{
			for (double Z = 0; Z > -65; Z -= 1.5)
			{
				if (Z > -28) { Ground.Dig({ FVector(8, 10, Z), 4, EKraterLayer::VoidGlass }); }
				Ground.Dig({ FVector(10, -8, Z), 4, EKraterLayer::VoidGlass });
			}
			AKraterShaker* Shaker = GetWorld()->SpawnActor<AKraterShaker>();
			Shaker->Start(Settle(8, 10, 1, FKraterShakerWork::Bulk()));
			Crew.Shakers.Add(Shaker);
			AKraterLaser* Laser = GetWorld()->SpawnActor<AKraterLaser>();
			Laser->Start(Settle(10, -8, 1, FKraterLaserWork::Bulk()));
			Crew.Lasers.Add(Laser);
		}
		Film(FVector(1400, 1500, 900), FVector(800, 1000, -300));
		if (Crew.Shakers[1]->IsHeld() || StepTime > 60)
		{
			Check(TEXT("a drone comes without being asked"), StepTime < 60);
			Next(TEXT("comes by itself"));
		}
		break;
	case 6:
	case 7: // each through the air, and at work on high ground
	{
		const AKraterRig* Rig = Step == 6 ? static_cast<AKraterRig*>(Crew.Shakers[1]) : static_cast<AKraterRig*>(Crew.Lasers[0]);
		if (Rig->IsHeld() && Rig->GetActorLocation().Z > 100) { Poured = Poured > 0 ? Poured : StepTime; }
		Film(Rig->GetActorLocation() + FVector(500, -520, 420), Rig->GetActorLocation() + FVector(0, 0, 250));
		if (Poured > 0) { ShootAt(Poured + 1.2f, Step == 6 ? TEXT("shaker-flies") : TEXT("laser-flies")); }
		if ((Poured > 0 && !Rig->IsHeld()) || StepTime > 60)
		{
			Check(TEXT("it is brought out of its shaft"), Poured > 0);
			Poured = 0;
			Next(TEXT("brought by itself"));
		}
		break;
	}
	case 8:
		Film(FVector(-300, -300, 1500), FVector(900, 200, 0));
		ShootAt(14, TEXT("both-work"));
		if (StepTime > 15)
		{
			Check(TEXT("both work on high ground"), !Crew.Shakers[1]->IsStuck() && !Crew.Lasers[0]->IsStuck() && Crew.Shakers[1]->GetStand().Foot.Z > -4 && Crew.Lasers[0]->GetStand().Foot.Z > -8);
			Next(TEXT("work"));
			Step = Over;
		}
		break;
	default:
		Step = Over;
	}
}

void AKraterDemo::PlayNest()
{
	const auto Check = [](const TCHAR* What, bool bRight) { UE_LOG(LogKrater, Display, TEXT("KraterDemo: %s: %s"), What, bRight ? TEXT("right") : TEXT("WRONG")); };
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	AKraterGround& Ground = *Digger->GetGround();
	AKraterNest* Nest = Crew.Nests.IsEmpty() ? nullptr : Crew.Nests[0].Get();
	const auto LookAt = [this](const FVector& Place)
	{
		const FRotator View = (Place - Digger->GetPawnViewLocation()).Rotation();
		Look(View.Yaw, View.Pitch);
	};
	const auto Film = [this](const FVector& From, const FVector& To) { Lens->SetActorLocationAndRotation(From, (To - From).Rotation()); };
	const auto Fill = [&Crew](int32 Nth) // so that a drone comes at once
	{
		Crew.Bores[Nth]->GetLoad().Kg = 110;
		Crew.Bores[Nth]->GetLoad().Value = 330;
	};
	const auto AddBore = [&](double X, double Y, double Below)
	{
		AKraterBore* Bore = GetWorld()->SpawnActor<AKraterBore>();
		Bore->Start(FKraterStand::On(Ground.GetField(), FVector(X, Y, Ground.GetField().TopAt(X, Y, Below)), {}));
		Crew.Bores.Add(Bore);
		Fill(Crew.Bores.Num() - 1);
	};
	const auto Does = [Nest] { return Nest ? Nest->GetWork().Drones[0].State : FKraterDrone::Rests; };
	const auto SetHour = [&Crew](float Hour) { Crew.DayStart = FKraterDay::Until(Hour, *GetDefault<UKraterTuning>()) - Crew.GetServerWorldTimeSeconds(); };
	const FVector At(-3800, 800, 0); // the nest
	switch (Step)
	{
	case 0: // the seller, with time for the shaders
		Put(FVector(1260, -3640, 110));
		Look(-90, 0);
		if (StepTime > 5) { Next(TEXT("at the seller")); }
		break;
	case 1: // the lock and the nest
		Hold(EKeys::E, StepTime > 0.4f && StepTime < 0.6f);
		Press({ EKeys::Invalid, EKeys::Down, EKeys::Down, EKeys::Down, EKeys::Down, EKeys::Down, EKeys::Down, EKeys::Enter, EKeys::Enter, EKeys::Enter }, 1.6f);
		ShootAt(3.4f, TEXT("listed"));
		ShootAt(4.1f, TEXT("bought"));
		if (StepTime > 4.8f) { Press({ EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::E }, 2.25f); }
		if (StepTime > 5.5f)
		{
			Check(TEXT("bought for 65 000, and in the hand"), Crew.Money == 0 && Digger->GetBuilder().GetInHand() == EKraterMachine::Nest);
			Next(TEXT("bought"));
			for (double Z = 0; Z > -9; Z -= 1.5) // a pit, and a hall with a roof beside it
			{
				for (int32 Turn = 0; Turn < 360; Turn += 30)
				{
					const FVector2D Place = FVector2D(-10, 6) + FVector2D(5 + Z * 0.2, 0).GetRotated(Turn);
					Ground.Dig({ FVector(Place, Z), 2.6f, EKraterLayer::VoidGlass });
					Ground.Dig({ FVector(-10 + (Place.X + 10) / 2, 6 + (Place.Y - 6) / 2, Z), 2.6f, EKraterLayer::VoidGlass });
				}
			}
			for (double X = 2; X <= 9; X += 1.2)
			{
				for (double Y = -4; Y <= 0; Y += 1.2) { Ground.Dig({ FVector(X, Y, -9), 2.4f, EKraterLayer::VoidGlass }); }
			}
			Put(FVector(-3800, 100, 110));
		}
		break;
	case 2:
		LookAt(At);
		ShootAt(2, TEXT("preview"));
		Hold(EKeys::LeftMouseButton, StepTime > 2.6f && StepTime < 2.8f);
		if (StepTime > 3.4f)
		{
			Check(TEXT("it stands"), Nest && Crew.Stock.Held[EKraterMachine::Nest] == 0);
			Next(TEXT("built"));
			if (!Nest) { Step = Over; return; }
			Lens = GetWorld()->SpawnActor<ACameraActor>();
			Lens->GetCameraComponent()->SetFieldOfView(70);
			Lens->GetCameraComponent()->bConstrainAspectRatio = false;
			Put(FVector(-3450, 330, 110));
		}
		break;
	case 3: // it rests, and sets off
		LookAt(Poured > 0 ? Nest->GetDronePlace(0) : Nest->GetActorLocation() + FVector(0, 0, 210));
		ShootAt(1.5f, TEXT("rests"));
		if (StepTime > 1.7f && Crew.Bores.IsEmpty()) { AddBore(-10, 6, -7); }
		if (Poured == 0 && Does() == FKraterDrone::Fetches) { Poured = StepTime; }
		if (Poured > 0) { ShootAt(Poured + 0.8f, TEXT("sets-off")); }
		if (Does() == FKraterDrone::Takes || StepTime > 15)
		{
			Check(TEXT("a drone goes to the drill"), Does() == FKraterDrone::Takes);
			Poured = 0;
			Next(TEXT("sets off"));
			GetWorld()->GetFirstPlayerController()->SetViewTarget(Lens);
		}
		break;
	case 4: // over the drill
	{
		const FVector Foot = Crew.Bores[0]->GetStand().Foot * 100;
		Film(Foot + FVector(-420, -300, 330), Foot + FVector(0, 0, 330));
		ShootAt(1.1f, TEXT("draws-up"));
		if (Poured == 0 && Does() == FKraterDrone::Brings) { Poured = StepTime; }
		if (Poured > 0 && StepTime > Poured + 1.3f)
		{
			Check(TEXT("it has the load"), Nest->GetWork().Drones[0].Load.Kg > 100 && Crew.Bores[0]->GetLoad().Kg < 30);
			Poured = 0;
			Next(TEXT("takes"));
		}
		if (StepTime > 9) { Check(TEXT("it leaves with the load"), false); Next(TEXT("stays")); }
		break;
	}
	case 5: // to the furnace
		Film(FVector(330, -2220, 230), FVector(-110, -3000, 330));
		if (Poured == 0 && Does() == FKraterDrone::Pours) { Poured = StepTime; }
		if (Poured > 0) { ShootAt(Poured + 1, TEXT("pours")); }
		if (Poured > 0 && StepTime > Poured + 3)
		{
			Check(TEXT("it is paid for"), Crew.Money >= 330);
			Poured = 0;
			Next(TEXT("pours"));
			GetWorld()->GetFirstPlayerController()->SetViewTarget(Digger);
			AddBore(4, -2, -8);
			Put((Crew.Bores[1]->GetStand().Foot + FVector(1.75, 0.6, 1.2)) * 100);
		}
		if (StepTime > 20) { Check(TEXT("it reaches the furnace"), false); Next(TEXT("lost")); }
		break;
	case 6: // the drill with a roof
		LookAt(Crew.Bores[1]->GetStand().Foot * 100 + FVector(0, 0, 120));
		if (StepTime > 1 && Crew.Bores[1]->GetLoad().Kg < 110) { Fill(1); }
		ShootAt(2, TEXT("roofed"));
		if (StepTime > 3)
		{
			Check(TEXT("nobody comes under a roof"), AKraterNest::IsRoofed(Crew, *Crew.Bores[1], Ground.GetField()) && !Nest->GetWork().Drones[0].IsBusyAt(Crew.Bores[1]->GetUniqueID()));
			Next(TEXT("roofed"));
			Put(FVector(-3800, 510, 110));
		}
		break;
	case 7: // what it says
		LookAt(Nest->GetActorLocation() + FVector(0, 0, 160));
		ShootAt(1.5f, TEXT("says"));
		if (StepTime > 2)
		{
			Next(TEXT("says"));
			Crew.Upgrades.Level[EKraterUpgrade::Nest] = 6;
			AddBore(-13, 17, 1);
			AddBore(-19, 0, 1);
			Fill(0);
			GetWorld()->GetFirstPlayerController()->SetViewTarget(Lens);
		}
		break;
	case 8: // three of them, by day
	case 9: // and by night
		if (Step == 9 && StepTime < 0.1f) { SetHour(1); }
		if (Step == 8 || StepTime < 6) { Film(FVector(-4350, 1250, 420), FVector(-1700, 500, 420)); }
		else { Film(FVector(-3250, 1500, 380), FVector(-3800, 750, 230)); }
		for (const int32 Nth : { 0, 2, 3 })
		{
			if (Crew.Bores[Nth]->GetLoad().Kg < 60) { Fill(Nth); }
		}
		Pressed = FMath::Max(Pressed, Nest->GetAway());
		ShootAt(2.3f, Step == 8 ? TEXT("three-set-off") : TEXT("night"));
		ShootAt(5, Step == 8 ? TEXT("three-fly") : TEXT("night-far"));
		ShootAt(7.5f, Step == 8 ? TEXT("three-later") : TEXT("night-nest"));
		if (StepTime > 8.5f)
		{
			Check(TEXT("three are away at once"), Pressed == 3);
			Next(Step == 8 ? TEXT("three") : TEXT("night"));
			if (Step == 10)
			{
				SetHour(13);
				GetWorld()->GetFirstPlayerController()->SetViewTarget(Digger);
				Put(FVector(-3800, 510, 110));
				BagWas = 0;
			}
		}
		break;
	case 10: // taken down with a load in the air
		if (Nest)
		{
			LookAt(Nest->GetActorLocation() + FVector(0, 0, 160));
			double Value = 0;
			for (const FKraterDrone& Drone : Nest->GetWork().Drones) { Value += Drone.Load.Value; }
			if (Poured == 0 && StepTime > 1 && Value > 300) { Poured = StepTime; BagWas = Crew.Money + Value; Press({ EKeys::X }, 0); }
			else if (Poured > 0) { Press({ EKeys::X }, 0); }
		}
		if (Poured > 0) { ShootAt(Poured + 1, TEXT("taken-down")); }
		if ((Poured > 0 && StepTime > Poured + 1.6f) || StepTime > 15)
		{
			Check(TEXT("taken down, and what was in the air is paid for"), !Nest && Crew.Stock.Held[EKraterMachine::Nest] == 1 && Crew.Money >= BagWas - 1);
			Next(TEXT("taken down"));
			Step = Over;
		}
		break;
	default:
		Step = Over;
	}
}

void AKraterDemo::PlaySky()
{
	const auto Check = [](const TCHAR* What, bool bRight) { UE_LOG(LogKrater, Display, TEXT("KraterDemo: %s: %s"), What, bRight ? TEXT("right") : TEXT("WRONG")); };
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	AKraterGround& Ground = *Digger->GetGround();
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	AKraterCatcher* Catcher = Crew.Catchers.IsEmpty() ? nullptr : Crew.Catchers[0].Get();
	AKraterLaser* Laser = Crew.Lasers.IsEmpty() ? nullptr : Crew.Lasers[0].Get();
	APlayerController& Player = *GetWorld()->GetFirstPlayerController();
	const auto LookAt = [this](const FVector& Place)
	{
		const FRotator View = (Place - Digger->GetPawnViewLocation()).Rotation();
		Look(View.Yaw, View.Pitch);
	};
	const auto Film = [this](const FVector& From, const FVector& To) { Lens->SetActorLocationAndRotation(From, (To - From).Rotation()); };
	const auto SetHour = [&Crew](float Hour) { Crew.DayStart = FKraterDay::Until(Hour, *GetDefault<UKraterTuning>()) - Crew.GetServerWorldTimeSeconds(); };
	const auto Hurry = [&](double Until) // the next stone falls in so many seconds
	{
		Catcher->Tick(0);
		Catcher->Tick(FMath::Max(0.0, Catcher->GetWait() - Tune.CatchFall - Until));
	};
	const auto Buy = [this](int32 Down) // from the list, with the lock before it
	{
		TArray<FKey> Keys;
		Keys.Init(EKeys::Down, Down);
		Keys.Append({ EKeys::Enter, EKeys::Enter, EKeys::Enter });
		Hold(EKeys::E, StepTime > 0.4f && StepTime < 0.6f);
		Press(Keys, 1.6f);
		if (StepTime > 5.6f)
		{
			Keys.Add(EKeys::E);
			Press(Keys, 5.6f - 0.25f * (Keys.Num() - 1));
		}
	};
	const FVector At(-3800, 800, 0), Hole(900, 300, 0);
	const FVector Bin = Catcher ? Catcher->GetBin() * 100 : At, Post = Laser ? Laser->GetActorLocation() : Hole;
	const uint8 Does = Laser ? Laser->GetWork().State : 0;
	switch (Step)
	{
	case 0: // the seller, with time for the shaders
		Put(FVector(1260, -3640, 110));
		Look(-90, 0);
		if (StepTime > 5) { Next(TEXT("at the seller")); }
		break;
	case 1:
		Buy(7);
		ShootAt(3.65f, TEXT("catcher-listed"));
		ShootAt(4.7f, TEXT("catcher-bought"));
		if (StepTime > 6.5f)
		{
			Check(TEXT("a catcher bought for 450 000, and in the hand"), Crew.Money == 2300000 && Digger->GetBuilder().GetInHand() == EKraterMachine::Catcher);
			Next(TEXT("bought"));
			Put(FVector(-3800, 50, 110));
		}
		break;
	case 2:
		LookAt(At + FVector(0, 0, 60));
		ShootAt(2, TEXT("catcher-preview"));
		Hold(EKeys::LeftMouseButton, StepTime > 2.6f && StepTime < 2.8f);
		if (StepTime > 3.4f)
		{
			Check(TEXT("it stands"), Catcher && Crew.Stock.Held[EKraterMachine::Catcher] == 0);
			Next(TEXT("built"));
			if (!Catcher) { Step = Over; return; }
			Lens = GetWorld()->SpawnActor<ACameraActor>();
			Lens->GetCameraComponent()->SetFieldOfView(70);
			Lens->GetCameraComponent()->bConstrainAspectRatio = false;
			Put(Bin + FVector(170, 60, 0));
		}
		break;
	case 3: // it waits, and says how long
		LookAt(Catcher->GetActorLocation() + FVector(0, 0, 200));
		ShootAt(1.5f, TEXT("catcher-waits"));
		if (StepTime > 2)
		{
			Next(TEXT("waits"));
			Hurry(1);
			Put(FVector(-3350, 250, 110));
		}
		break;
	case 4: // a stone, as the player sees it, and from beside
	case 5: // and by night
	{
		const double Wait = Catcher->GetWait();
		const uint8 Now = Catcher->GetWork().State;
		if (Step == 4) { LookAt(Now == FKraterCatcherWork::Falls ? Catcher->GetStonePlace() : Catcher->GetActorLocation() + FVector(0, 0, 330)); }
		else { Film(FVector(-3150, 150, 260), Catcher->GetActorLocation() + FVector(0, 0, 700)); }
		if (Now == FKraterCatcherWork::Falls && Wait < 4.2) { ShootAt(0.1f, Step == 4 ? TEXT("stone-far") : TEXT("night-far")); }
		if (Now == FKraterCatcherWork::Falls && Wait < 1.6 && Poured == 0) { Poured = StepTime; }
		if (Poured > 0 && BagWas == 0) { ShootAt(Poured + 0.01f, Step == 4 ? TEXT("stone-near") : TEXT("night-near")); }
		if (Now == FKraterCatcherWork::Grinds && BagWas == 0) { BagWas = StepTime; }
		if (BagWas > 0) { ShootAt(BagWas + 0.15f, Step == 4 ? TEXT("stone-caught") : TEXT("night-caught")); }
		if (BagWas > 0 && StepTime > BagWas + 1) { ShootAt(BagWas + 1.7f, Step == 4 ? TEXT("stone-ground") : TEXT("night-ground")); }
		if ((BagWas > 0 && StepTime > BagWas + Tune.CatchGrind + 0.5f) || StepTime > 20)
		{
			Check(TEXT("the stone is in the bin"), FMath::IsNearlyEqual(Catcher->GetWork().Hopper.Kg, Tune.CatchKg * (Step - 3), 1));
			BagWas = Poured = 0;
			const bool bDay = Step == 4;
			Next(bDay ? TEXT("a stone") : TEXT("a stone at night"));
			SetHour(bDay ? 1 : 13);
			Player.SetViewTarget(bDay ? static_cast<AActor*>(Lens) : Digger);
			Hurry(1);
			if (!bDay)
			{
				Hurry(-Tune.CatchFall + 0.1);
				Put(Bin + FVector(170, 60, 0));
			}
		}
		break;
	}
	case 6: // the third one fills it, and E empties it
		LookAt(Bin);
		if (Catcher->GetWork().State == FKraterCatcherWork::Full && BagWas == 0) { BagWas = StepTime; }
		if (BagWas > 0) { ShootAt(BagWas + 1, TEXT("catcher-full")); }
		if (BagWas > 0 && StepTime > BagWas + 1.6f) { Press({ EKeys::E }, BagWas + 1.7f); }
		if ((BagWas > 0 && StepTime > BagWas + 2.6f) || StepTime > 20)
		{
			Check(TEXT("it was full, and the bag has some of it"), BagWas > 0 && Digger->GetBag().Kg > 0 && Catcher->GetWork().State != FKraterCatcherWork::Full);
			BagWas = 0;
			Next(TEXT("emptied"));
			Put(FVector(1260, -3640, 110));
		}
		break;
	case 7:
		if (StepTime < 0.4f) { Look(-90, 0); }
		Buy(8);
		ShootAt(3.9f, TEXT("laser-listed"));
		if (StepTime > 6.5f)
		{
			Check(TEXT("a laser bought for 2 300 000, and in the hand"), Crew.Money == 0 && Digger->GetBuilder().GetInHand() == EKraterMachine::Laser);
			Next(TEXT("bought"));
			Put(Hole + FVector(-620, -100, 110));
		}
		break;
	case 8:
		LookAt(Hole);
		ShootAt(2, TEXT("laser-preview"));
		Hold(EKeys::LeftMouseButton, StepTime > 2.6f && StepTime < 2.8f);
		if (StepTime > 3.2f)
		{
			Check(TEXT("its post stands"), Laser && Crew.Stock.Held[EKraterMachine::Laser] == 0);
			Next(TEXT("built"));
			if (!Laser) { Step = Over; return; }
		}
		break;
	case 9: // the satellite comes, aims and burns
		if (Does == FKraterLaserWork::Comes) { LookAt(Laser->GetSatellitePlace()); }
		else if (BagWas > 0 && StepTime > BagWas + 4.6f) { LookAt(Laser->GetSatellitePlace()); }
		else { LookAt(Post + FVector(0, 0, 150)); }
		ShootAt(1.2f, TEXT("satellite"));
		ShootAt(3.7f, TEXT("satellite-up"));
		if (BagWas > 0 && StepTime > BagWas + 4.5f) { ShootAt(BagWas + 5.4f, TEXT("laser-sky")); }
		if (Does == FKraterLaserWork::Aims && BagWas == 0) { BagWas = StepTime; }
		if (BagWas > 0) { ShootAt(BagWas + 0.9f, TEXT("laser-aims")); }
		if (BagWas > 0 && StepTime > BagWas + 2) { ShootAt(BagWas + 4, TEXT("laser-burns")); }
		if ((BagWas > 0 && StepTime > BagWas + 6) || StepTime > 20)
		{
			Check(TEXT("it cuts, and is paid"), Does == FKraterLaserWork::Cuts && Crew.Money > 0);
			BagWas = 0;
			Next(TEXT("burns"));
			Player.SetViewTarget(Lens);
		}
		break;
	case 10: // the whole beam, by day
	case 11: // and by night
		Film(FVector(-1500, -1700, 420), Hole + FVector(0, 0, 900));
		ShootAt(1.5f, Step == 10 ? TEXT("laser-far") : TEXT("night-laser"));
		if (StepTime > 3)
		{
			Next(Step == 10 ? TEXT("far") : TEXT("night"));
			SetHour(Step == 11 ? 1 : 13);
			if (Step == 12)
			{
				for (int32 N = 0; N < 1500; N++) { Laser->Tick(0.1f); } // two and a half minutes in one moment
				Put(Hole + FVector(-430, -60, 110));
			}
		}
		break;
	case 12: // down its shaft
		Film(Hole + FVector(-420, 0, 480), FVector(Hole.X, Hole.Y, FMath::Max(Post.Z, -900)));
		ShootAt(2, TEXT("laser-shaft"));
		if (StepTime > 3)
		{
			Check(TEXT("the shaft is deep"), Post.Z < -1200);
			Next(TEXT("shaft"));
			Player.SetViewTarget(Digger);
		}
		break;
	case 13: // somebody in the circle
		if (StepTime < 1.4f) { Put(Hole + FVector(-330, 0, 200)); }
		LookAt(Hole + FVector(0, 0, 100));
		ShootAt(1.2f, TEXT("laser-waits"));
		if (StepTime > 1 && Does == FKraterLaserWork::Waits) { BagWas = 1; }
		if (StepTime > 1.4f && Poured == 0) { Put(Hole + FVector(-480, -60, 110)); Poured = 1; }
		if (StepTime > 5)
		{
			Check(TEXT("it has waited, and goes on"), BagWas > 0 && Does == FKraterLaserWork::Cuts);
			Next(TEXT("waited"));
		}
		break;
	case 14:
		if (StepTime < 0.6f) { LookAt(Hole); }
		Press({ EKeys::X }, 0.5f);
		ShootAt(1.4f, TEXT("laser-gone"));
		if (StepTime > 2)
		{
			Check(TEXT("taken down from the edge"), !Laser && Crew.Stock.Held[EKraterMachine::Laser] == 1);
			Next(TEXT("taken down"));
			Step = Over;
		}
		break;
	default:
		Step = Over;
	}
}

void AKraterDemo::PlayMaze()
{
	const auto Check = [](const TCHAR* What, bool bRight) { UE_LOG(LogKrater, Display, TEXT("KraterDemo: %s: %s"), What, bRight ? TEXT("right") : TEXT("WRONG")); };
	const FKraterMazeWork& Work = GetWorld()->GetGameStateChecked<AKraterGameState>()->Maze;
	const AKraterMaze& Maze = *Digger->GetMaze();
	const FKraterMazeShape& Shape = Maze.GetShape();
	const auto LookAt = [this](const FVector& Place)
	{
		const FRotator View = (FKraterMazeShape::ToWorld(Place) - Digger->GetPawnViewLocation()).Rotation();
		Look(View.Yaw, FMath::ClampAngle(View.Pitch, -40, 40));
	};
	const auto Film = [this](const FVector& From, const FVector& To)
	{
		Lens->SetActorLocationAndRotation(FKraterMazeShape::ToWorld(From), (To - From).Rotation());
	};
	constexpr int32 First = 3, Heart = First + FKraterMaze::Rings;
	const TOptional<FKraterMazeShape::FSpot> Spot = Maze.Find(Digger->GetActorLocation());
	if (Step >= First && Step < Heart) // a ring
	{
		const int32 Ring = Step - First;
		const FKraterMazeRing& Mine = Maze.GetMaze().Ring[Ring];
		const FString Name = FString::Printf(TEXT("ring-%d"), Ring + 1);
		if (StepTime < 1.6f)
		{
			LookAt(FVector(0, 0, 0));
			ShootAt(1.2f, *(Name + TEXT("-heart")));
			return;
		}
		if (!Spot || Spot->Ring > Ring)
		{
			Digger->SetRunning(false);
			Check(*FString::Printf(TEXT("through ring %d"), Ring + 1), Work.Done == Ring + 1);
			Poured = 0;
			Next(*Name);
			return;
		}
		const TOptional<FKraterMazeWay> Way = Mine.FindWay(Spot->Cell, Work.IsFlipped(Ring));
		if (!Way || StepTime > 90)
		{
			Check(TEXT("there is a way on"), false);
			Step = Over;
			return;
		}
		if (Way->Next.Num() == 1 && Spot->Cell != Mine.Door) // a switch
		{
			Digger->SetRunning(false);
			LookAt(Shape.GetSwitch(*Spot) + FVector(0, 0, 1.1));
			if (Poured == 0 && !Digger->GetSwitchInReach())
			{
				Walk(Maze.GetSwitch(*Spot));
				return;
			}
			Poured = Poured > 0 ? Poured : StepTime;
			ShootAt(Poured + 0.35f, *(Name + TEXT("-switch")));
			Hold(EKeys::E, StepTime > Poured + 0.6f && StepTime < Poured + 0.8f);
			if (StepTime > Poured + 3) { Check(TEXT("the switch is pressed"), false); Step = Over; }
			return;
		}
		Hold(EKeys::E, false);
		if (Poured > 0 && StepTime > Poured + 0.75f) { Poured = 0; }
		FVector To = Shape.GetCell({ Ring, Way->Next.Num() > 1 ? Way->Next[1] : Spot->Cell });
		if (Spot->Cell == Mine.Door)
		{
			const double Turn = Shape.GetDoorTurn(Ring), Edge = Shape.GetEdge(Ring, 2);
			const FVector Before = FKraterMazeShape::At(Turn, Edge + 0.8, Shape.GetFloor(Ring));
			const FVector Is = FKraterMazeShape::FromWorld(Digger->GetActorLocation());
			To = FMath::Abs(FMath::FindDeltaAngleRadians(Turn, FMath::Atan2(Is.Y, Is.X))) * Edge > 0.35 ? Before : FKraterMazeShape::At(Turn, Edge - 1.1, Shape.GetFloor(Ring + 1));
		}
		Digger->SetRunning(true);
		LookAt(To + FVector(0, 0, 1.1));
		Walk(FKraterMazeShape::ToWorld(To));
		ShootAt(3.4f, *(Name + TEXT("-lane")));
		return;
	}
	switch (Step)
	{
	case 0: // beside the pit, with time for the shaders
		Look(90, -10);
		if (StepTime > 5) { Next(TEXT("camp")); }
		break;
	case 1:
		if (Pressed == 0)
		{
			Pressed = 1;
			Shaft = Digger->GetActorLocation();
#if UE_WITH_CHEAT_MANAGER // not in a shipping build
			Check(TEXT("the cheat leads in"), CastChecked<UKraterCheats>(GetWorld()->GetFirstPlayerController()->CheatManager)->Use(EKraterCheat::Maze) && Digger->IsInMaze());
#endif
			Lens = GetWorld()->SpawnActor<ACameraActor>();
		}
		ShootAt(4, TEXT("start"));
		if (StepTime > 5) { Next(TEXT("in")); }
		break;
	case 2: // the way
		LookAt(Shape.GetCell({ 0, Maze.GetMaze().Ring[0].FindWay(Maze.GetMaze().Ring[0].Start, false)->Next[1] }));
		Hold(EKeys::Q, StepTime > 0.3f && StepTime < 0.5f);
		ShootAt(1.2f, TEXT("way"));
		if (StepTime > 2) { Check(TEXT("the way is shown"), Maze.GetWait() > 0); Next(TEXT("way")); }
		break;
	case Heart: // it comes down
		LookAt(Shape.GetFloor(FKraterMaze::Rings) * FVector::UpVector + FVector(0, 0, StepTime < 5 ? 9 - StepTime : 1.7));
		ShootAt(1, TEXT("seal"));
		ShootAt(6.5f, TEXT("heart"));
		if (StepTime > 7.5f) { Check(TEXT("the seal is broken"), Work.IsSealBroken() && Digger->IsAtMazeExit()); Next(TEXT("heart")); }
		break;
	case Heart + 1: // all of it, from outside
		GetWorld()->GetFirstPlayerController()->SetViewTarget(Lens);
		if (StepTime < 2) { Film(FVector(-41, -14, 21), FVector(0, 0, -4)); }
		else { Film(FVector(6, -7, 3), FVector(0, 0, -6)); }
		ShootAt(1.8f, TEXT("whole"));
		ShootAt(3.5f, TEXT("middle"));
		if (StepTime > 4) { GetWorld()->GetFirstPlayerController()->SetViewTarget(Digger); Next(TEXT("from outside")); }
		break;
	case Heart + 2: // and out
		Look(90, -10);
		Hold(EKeys::E, StepTime > 0.5f && StepTime < 0.7f);
		ShootAt(3, TEXT("out"));
		if (StepTime > 3.6f)
		{
			Check(TEXT("out where it went in"), !Digger->IsInMaze() && FVector::Dist2D(Digger->GetActorLocation(), Shaft) < 60);
			Next(TEXT("out"));
			Step = Over;
		}
		break;
	default:
		Step = Over;
	}
}

/** The moon as it grows, at all hours. */
void AKraterDemo::PlayMoon()
{
	struct FLook
	{
		const TCHAR* Name;
		float Tons, Hour;
		/** Where from: 0 in front of the furnace, 1 over the crater, 2 a long lens. */
		int32 From;
	};
	static const FLook Looks[] = { { TEXT("none"), 0, 13, 0 }, { TEXT("first-bag"), 0.1f, 13, 0 }, { TEXT("ten-tons"), 10, 13, 0 }, { TEXT("hundred-tons"), 100, 13, 1 }, { TEXT("full-noon"), 420, 13, 0 },
		{ TEXT("full-evening"), 420, 19, 1 }, { TEXT("full-night"), 420, 22, 1 }, { TEXT("full-late"), 420, 3, 1 }, { TEXT("full-dawn"), 420, 7, 1 }, { TEXT("near-noon"), 420, 13, 2 }, { TEXT("near-evening"), 420, 18, 2 }, { TEXT("near-night"), 420, 1, 2 }, { TEXT("near-mixed"), 420, 18, 2 },
		{ TEXT("sale-noon"), 30, 13, 3 }, { TEXT("sale-camp"), 30, 17, 4 }, { TEXT("sale-far"), 30, 17, 1 }, { TEXT("sale-night"), 30, 23, 4 },
		{ TEXT("seed-noon"), 100, 13, 5 }, { TEXT("seed-night"), 100, 22, 5 }, { TEXT("heart-far-night"), 420, 23, 1 }, { TEXT("heart-far-noon"), 420, 13, 1 }, { TEXT("heart-near-noon"), 420, 13, 2 }, { TEXT("heart-near-evening"), 420, 18, 2 }, { TEXT("heart-near-night"), 420, 1, 2 } };
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const FLook& Now = Looks[Step];
	const bool bSale = Step > 12 && Step < 17, bSeed = Now.From == 5; // a bag goes into the fire there, or the core is put on its stand
	const FVector Eye = bSeed ? FVector(-1520, -2020, 110) : Now.From == 4 ? FVector(-500, -1500, 110) : Now.From == 1 ? FVector(-900, 2900, 110) : FVector(0, -2700, 110);
	if (StepTime < 0.1f)
	{
		Crew.DayStart = FKraterDay::Until(Now.Hour, Tune) - Crew.GetServerWorldTimeSeconds();
		Crew.Moon.Bands.Reset();
		static const float Shares[] = { 0.12f, 0.16f, 0.08f, 0.2f, 0.06f, 0.18f, 0.12f, 0.08f }; // as a crew that goes back up now and then
		static const int32 Kinds[] = { EKraterLayer::Dust, EKraterLayer::Clay, EKraterLayer::Dust, EKraterLayer::BlueRock, EKraterLayer::Clay, EKraterLayer::Basalt, EKraterLayer::MeteorIron, EKraterLayer::VoidGlass };
		for (int32 N = 0; N < (Now.Tons < 1 ? 1 : UE_ARRAY_COUNT(Kinds)); N++)
		{
			FKraterLoad Load;
			Load.Ground[Kinds[N]] = Now.Tons * 1000 * (Now.Tons < 1 ? 1 : Shares[N]);
			Crew.Moon.Add(Load, Tune);
		}
		if (Step == 12) // and full bags of everything on top, emptied little by little
		{
			for (int32 N = 0; N < 3000; N++)
			{
				FKraterLoad Load;
				Load.Ground[EKraterLayer::Clay + N / 150 % 4] = 12;
				Load.Ground[EKraterLayer::BlueRock + N / 150 % 3] = 18;
				Crew.Moon.Add(Load, Tune);
			}
		}
		Put(Eye);
	}
	const FRotator Way = (AKraterMoon::GetMiddle() - Eye).Rotation();
	if (Now.From == 2)
	{
		if (!Lens)
		{
			Lens = GetWorld()->SpawnActor<ACameraActor>();
			Lens->GetCameraComponent()->bConstrainAspectRatio = false;
			Lens->GetCameraComponent()->SetFieldOfView(26);
			GetWorld()->GetFirstPlayerController()->SetViewTarget(Lens);
		}
		Lens->SetActorLocationAndRotation(FVector(0, 0, 600), (AKraterMoon::GetMiddle() - FVector(0, 0, 600)).Rotation());
	}
	else
	{
		Look(Now.From ? Way.Yaw : -90, Now.From ? 12 : 8);
	}
	if (bSale)
	{
		if (Lens)
		{
			GetWorld()->GetFirstPlayerController()->SetViewTarget(Digger);
			Lens->Destroy();
			Lens = nullptr;
		}
		Look(Now.From == 3 ? -90 : -68, Now.From == 1 ? 12 : 16);
		if (StepTime > 1 && StepTime < 2.3f)
		{
			FKraterLoad Load;
			Load.Kg = 6;
			Load.Ground[StepTime < 1.6f ? EKraterLayer::Clay : EKraterLayer::Basalt] = 6;
			CastChecked<AKraterFurnace>(UGameplayStatics::GetActorOfClass(this, AKraterFurnace::StaticClass()))->Burn(Load);
		}
		ShootAt(2.1f, *FString::Printf(TEXT("%s-1"), Now.Name));
		ShootAt(3.3f, *FString::Printf(TEXT("%s-2"), Now.Name));
		ShootAt(4.6f, *FString::Printf(TEXT("%s-3"), Now.Name));
	}
	if (bSeed)
	{
		Crew.Core.State = StepTime < 0.8f ? FKraterCoreWork::Hidden : FKraterCoreWork::Stands;
		Look(-72, 6);
		int32 Nth = 0;
		for (const float At : { 4.f, 7.f, 8.f, 9.f, 10.4f, 11.5f, 15.4f })
		{
			ShootAt(At, *FString::Printf(TEXT("%s-%d"), Now.Name, ++Nth));
		}
	}
	const float Long = bSeed ? 16 : Step == 0 ? 6 : bSale ? 6 : 4;
	if (!bSale && !bSeed) { ShootAt(Long - 0.5f, Now.Name); }
	if (StepTime > Long)
	{
		UE_LOG(LogKrater, Display, TEXT("KraterDemo: %s: %.2f degrees"), Now.Name, CastChecked<AKraterMoon>(UGameplayStatics::GetActorOfClass(this, AKraterMoon::StaticClass()))->GetWidth());
		Next(Now.Name);
		if (Step == UE_ARRAY_COUNT(Looks)) { Step = Over; }
	}
}

/** The ring to the moon: how it comes up, is lit and leads there and back. With a friend, it is the friend who lights it and goes first. */
void AKraterDemo::PlayMoonGate()
{
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const bool bHost = Crew.HasAuthority(), bCoop = FParse::Param(FCommandLine::Get(), TEXT("KraterCoop")), bLights = bHost != bCoop;
	const auto Check = [bHost](const TCHAR* What, bool bRight) { UE_LOG(LogKrater, Display, TEXT("KraterDemo: %s, %s: %s"), bHost ? TEXT("host") : TEXT("friend"), What, bRight ? TEXT("right") : TEXT("WRONG")); };
	const FTransform Ring = AKraterMoonGate::GetFoot(AKraterMoonGate::InCamp), Upper = AKraterMoonGate::GetFoot(AKraterMoonGate::OnMoon);
	const FVector Heart = Ring.TransformPosition(FVector(0, 0, 200)), Here = Digger->GetActorLocation(), Seat = AKraterCore::GetSeat();
	const bool bUp = FKraterMoonPlace::Holds(Here);
	const auto LookAt = [&](const FVector& Place) { const FRotator View = (Place - Digger->GetPawnViewLocation()).Rotation(); Look(View.Yaw, View.Pitch); };
	const auto Far = [&] { LookAt((Heart + Seat) / 2 + FVector(80, 0, 130)); };
	AKraterDigger* Other = nullptr;
	for (TActorIterator<AKraterDigger> It(GetWorld()); It; ++It) { Other = *It != Digger ? *It : Other; }
	const auto Late = [&](float Seconds) { if (StepTime > Seconds) { Check(TEXT("in time"), false); Step = Over; } };
	switch (Step)
	{
	case 0:
		if (bCoop && !Other) { StepTime = FMath::Min(StepTime, 1.f); return; }
		Far();
		if (bHost && Pressed == 0 && StepTime > 3)
		{
			Pressed = 1;
			FKraterLoad Sold;
			for (int32 Layer = EKraterLayer::Dust; Layer <= EKraterLayer::VoidGlass; Layer++) { Sold.Ground[Layer] = 40000; }
			Crew.Moon.Add(Sold, Tune);
			Crew.Maze.Break();
			Crew.Core.State = FKraterCoreWork::Stands;
			Crew.DayStart = FKraterDay::Until(22.5f, Tune) - Crew.GetServerWorldTimeSeconds();
			const FVector Eyes = (Heart + Seat) / 2;
			Digger->PutAt(FVector(Eyes.X - 60, Eyes.Y + 900, 92), FRotator(0, -90, 0));
			if (Other) { Other->PutAt(FVector(Eyes.X - 420, Eyes.Y + 760, 92), FRotator(0, -90, 0)); }
		}
		ShootAt(8, TEXT("before"));
		if (Crew.Ring.State != FKraterMoonGateWork::Away) { Next(TEXT("it comes")); }
		Late(90);
		break;
	case 1:
		Far();
		ShootAt(Tune.RingRises * 0.25f, TEXT("rise-1"));
		ShootAt(Tune.RingRises * 0.45f, TEXT("rise-2"));
		ShootAt(Tune.RingRises * 0.62f, TEXT("rise-3"));
		ShootAt(Tune.RingRises * 0.85f, TEXT("rise-4"));
		ShootAt(Tune.RingRises + 1.5f, TEXT("dull"));
		if (StepTime > Tune.RingRises + 2)
		{
			Check(TEXT("it hangs there dull"), Crew.Ring.IsDull(Crew.GetServerWorldTimeSeconds(), Tune));
			Next(TEXT("it is there"));
		}
		break;
	case 2:
		if (bLights)
		{
			LookAt(Heart);
			if (FVector::Dist2D(Here, Heart) > 420) { Walk(Heart); }
			ShootAt(5, TEXT("dull-near"));
			Hold(EKeys::E, StepTime > 5.6f && StepTime < 5.8f);
		}
		if (Crew.Ring.State == FKraterMoonGateWork::Lit) { Hold(EKeys::E, false); Next(TEXT("lit")); }
		Late(20);
		break;
	case 3:
		if (bLights && !bCoop) { LookAt(FMath::Lerp(Heart, Seat, 0.3)); if (StepTime < 1) { Put(Ring.TransformPosition(FVector(-260, 720, 92))); } }
		else if (!bLights) { Far(); }
		ShootAt(Tune.RingFills * 0.25f, TEXT("light-1"));
		ShootAt(Tune.RingFills * 0.5f, TEXT("light-2"));
		ShootAt(Tune.RingFills * 0.8f, TEXT("light-3"));
		ShootAt(Tune.RingFills + 0.9f, TEXT("light-4"));
		ShootAt(Tune.RingFills + 4, TEXT("open"));
		if (StepTime > Tune.RingFills + 4.6f)
		{
			Check(TEXT("it is open"), Crew.Ring.IsOpen(Crew.GetServerWorldTimeSeconds(), Tune));
			if (bHost)
			{
				FKraterFuel Little;
				Little.Full = 0.4f;
				Digger->SetFuel(Little);
				if (Other) { Other->SetFuel(Little); }
			}
			Next(TEXT("open"));
		}
		break;
	case 4:
		if (!bUp && (bLights || StepTime > 2.5f))
		{
			const FVector Through = Ring.TransformPosition(FVector(0, FVector::Dist2D(Here, Heart) > 260 && FMath::Abs(Ring.InverseTransformPosition(Here).X) > 40 ? 250 : -200, 0));
			LookAt(FVector(Through.X, Through.Y, 190));
			Walk(Through);
			if (FVector::Dist2D(Here, Heart) < 240) { ShootAt(0.1f, TEXT("open-near")); }
		}
		if (bUp && StepTime > 1)
		{
			Next(TEXT("through"));
		}
		Late(20);
		break;
	case 5:
	{
		const FRotator Straight = FRotator(StepTime < 2.2f ? -12 : 0, StepTime < 2.2f ? 90 : -90, 0);
		Digger->GetController()->SetControlRotation((FKraterMoonPlace::Stand(Here) * Straight.Quaternion()).Rotator());
		if (StepTime > 2.4f && StepTime < 3.4f) { Digger->AddMovementInput(Digger->GetActorRightVector(), 0.6f); }
		ShootAt(1.6f, TEXT("moon"));
		ShootAt(4.2f, TEXT("moon-ring"));
		if (StepTime > 5)
		{
			const double High = FVector::Dist(Here, FKraterMoonPlace::GetMiddle()) / 100 - FKraterMoonPlace::Radius;
			Check(TEXT("stands on the moon"), bUp && High > 0.8 && High < 1.1);
			Check(TEXT("the tank is full"), Digger->GetFuel().Full > 0.95f);
			Next(TEXT("on the moon"));
		}
		break;
	}
	case 6:
		if (bUp)
		{
			const FVector Local = Upper.InverseTransformPosition(Here), Through = Upper.TransformPosition(FVector(0, FMath::Abs(Local.X) > 40 ? 250 : -200, 100));
			const FVector Up = FKraterMoonPlace::Up(Here), Way = FVector::VectorPlaneProject(Through - Here, Up).GetSafeNormal();
			Digger->GetController()->SetControlRotation(FRotationMatrix::MakeFromXZ(Way, Up).Rotator());
			Digger->AddMovementInput(Way);
		}
		else if (StepTime > 0.5f) { Next(TEXT("back")); }
		Late(20);
		break;
	case 7:
		ShootAt(1, TEXT("camp"));
		if (StepTime > 1.2f)
		{
			LookAt(StepTime < 3 ? FVector(0, -2400, 150) : Heart);
			if (StepTime < 3) { Walk(FVector(0, -2400, 0)); }
		}
		if (bHost && Pressed == 0 && StepTime > 3) { Pressed = 1; Crew.DayStart = FKraterDay::Until(12, Tune) - Crew.GetServerWorldTimeSeconds(); Crew.ForceNetUpdate(); }
		ShootAt(5.5f, TEXT("day"));
		if (StepTime > 6)
		{
			Check(TEXT("stands in the camp"), !bUp && FMath::Abs(Here.Z - 90) < 12 && Digger->GetActorUpVector().Z > 0.999 && FMath::Abs(Digger->GetControlRotation().GetNormalized().Roll) < 0.1);
			Next(TEXT("in the camp"));
			if (!bHost || !bCoop) { Step = Over; }
		}
		break;
	default:
		if (StepTime > 4) { Step = Over; } // the friend leaves first
	}
}

void AKraterDemo::PlayCore()
{
	const auto Check = [](const TCHAR* What, bool bRight) { UE_LOG(LogKrater, Display, TEXT("KraterDemo: %s: %s"), What, bRight ? TEXT("right") : TEXT("WRONG")); };
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const FKraterCoreWork& Work = Crew.Core;
	const AKraterCore& Core = *CastChecked<AKraterCore>(UGameplayStatics::GetActorOfClass(this, AKraterCore::StaticClass()));
	const auto LookAt = [this](const FVector& Place)
	{
		const FRotator View = (Place - Digger->GetPawnViewLocation()).Rotation();
		Look(View.Yaw, View.Pitch);
	};
	const FVector Seat = AKraterCore::GetSeat();
	switch (Step)
	{
	case 0: // the empty stand, with time for the shaders
		Put(FVector(Seat.X - 60, Seat.Y + 620, 110));
		LookAt(Seat + FVector(0, 0, 60));
		ShootAt(5, TEXT("stand"));
		if (StepTime > 5.5f)
		{
			Crew.Upgrades.Level[EKraterUpgrade::Tool] = FKraterUpgrades::Top(EKraterUpgrade::Tool, *GetDefault<UKraterTuning>());
			Crew.Upgrades.Level[EKraterUpgrade::Tank] = FKraterUpgrades::Top(EKraterUpgrade::Tank, *GetDefault<UKraterTuning>());
			Crew.Upgrades.Level[EKraterUpgrade::Bag] = FKraterUpgrades::Top(EKraterUpgrade::Bag, *GetDefault<UKraterTuning>());
			Next(TEXT("camp"));
			Digger->GetGround()->Dig({ FVector(9, 0, -65), 4, EKraterLayer::VoidGlass }, true);
			for (int32 N = 0; N < 26; N++) // a pit as players leave one: a wide one with a shaft in it, and two beside it
			{
				const double Turn = N * 2.4, Far = 2.2 * FMath::Sqrt(double(N));
				Digger->GetGround()->Dig({ FVector(-5 + Far * FMath::Cos(Turn), 3 + Far * FMath::Sin(Turn), -0.32 * (26 - N)), 4, EKraterLayer::VoidGlass });
				Digger->GetGround()->Dig({ FVector(-5 + Far * FMath::Cos(Turn), 3 + Far * FMath::Sin(Turn), -0.14 * (26 - N)), 4, EKraterLayer::VoidGlass });
				Digger->GetGround()->Dig({ FVector(-6, 4, -1.5 * N), 3.2f, EKraterLayer::VoidGlass });
				if (N < 14)
				{
					Digger->GetGround()->Dig({ FVector(13, -10 + 0.4 * N, -1.4 * N), 3.5f, EKraterLayer::VoidGlass });
				}
			}
			Put(FVector(900, 0, -6500));
		}
		break;
	case 1: // through the last glass, with the tool
		if (Pressed == 0 && StepTime > 1.5f) { Pressed = 1; Check(TEXT("the room is there"), Work.State == FKraterCoreWork::Waits); }
		{
			const bool bDigs = StepTime > 2 && !Core.IsInReach(Digger->GetActorLocation());
			const FRotator View = (Core.GetMiddle() - Digger->GetPawnViewLocation()).Rotation();
			Look(View.Yaw + (bDigs ? 28 * FMath::Sin(StepTime * 5) : 0), View.Pitch + (bDigs ? 50 * FMath::Sin(StepTime * 9) : 0)); // wide and high enough to walk through
		}
		ShootAt(1.2f, TEXT("goal"));
		Hold(EKeys::LeftMouseButton, StepTime > 2 && StepTime < 13 && !Core.IsInReach(Digger->GetActorLocation()));
		if (StepTime > 2.5f && !Core.IsInReach(Digger->GetActorLocation())) { Walk(Core.GetMiddle()); }
		ShootAt(4.2f, TEXT("glass"));
		if ((StepTime > 7 && Core.IsInReach(Digger->GetActorLocation())) || StepTime > 14)
		{
			Hold(EKeys::LeftMouseButton, false);
			Check(TEXT("dug to it"), Core.IsInReach(Digger->GetActorLocation()));
			Next(TEXT("dug"));
		}
		break;
	case 2: // sealed, and in
		if (StepTime < 0.2f) { Put(Core.GetMiddle() + FVector(170, 50, 110)); } // over the floor, which rises to the sides
		LookAt(Core.GetMiddle());
		ShootAt(1.5f, TEXT("sealed"));
		Hold(EKeys::E, StepTime > 2 && StepTime < 2.2f);
		if (StepTime > 4)
		{
			Check(TEXT("E leads into the labyrinth"), Digger->IsInMaze());
			Crew.Maze.Break();
			Digger->GoToRing(FKraterMaze::Rings);
			Next(TEXT("in"));
		}
		break;
	case 3: // out, and it opens
		Hold(EKeys::E, StepTime > 1 && StepTime < 1.2f);
		if (StepTime > 1.3f) { LookAt(Core.GetMiddle()); }
		ShootAt(4, TEXT("opens"));
		ShootAt(6.5f, TEXT("open"));
		if (StepTime > 7.5f) { Check(TEXT("it is open"), !Digger->IsInMaze() && Core.GetOpen() == 1); Next(TEXT("open")); }
		break;
	case 4: // into the hands, down and up again
		if (StepTime < 1.5f || (StepTime > 4 && StepTime < 7)) { LookAt(Core.GetMiddle()); }
		else { Look(20, -8); }
		Hold(EKeys::E, (StepTime > 0.5f && StepTime < 0.7f) || (StepTime > 3.5f && StepTime < 3.7f) || (StepTime > 6 && StepTime < 6.2f));
		ShootAt(3, TEXT("carried"));
		ShootAt(5.5f, TEXT("lies"));
		if (Pressed == 0 && StepTime > 3.3f) { Pressed = 1; Check(TEXT("taken"), Digger->IsCarrying()); }
		if (Pressed == 1 && StepTime > 5.8f) { Pressed = 2; Check(TEXT("put down"), Work.State == FKraterCoreWork::Lies); }
		if (StepTime > 7.5f)
		{
			Check(TEXT("taken again"), Digger->IsCarrying());
			Next(TEXT("in the hands"));
			Put(Seat + FVector(-120, 520, 0));
		}
		break;
	case 5: // to the stand
		LookAt(Seat);
		ShootAt(1.2f, TEXT("camp"));
		if (StepTime > 1.6f && FVector::Dist2D(Digger->GetActorLocation(), Seat) > 170) { Walk(Seat); }
		ShootAt(4.6f, TEXT("before-the-stand"));
		Hold(EKeys::E, StepTime > 5 && StepTime < 5.2f);
		ShootAt(8.5f, TEXT("on-the-stand"));
		if (StepTime > 9)
		{
			Check(TEXT("it stands"), Work.State == FKraterCoreWork::Stands && Core.GetOpen() == 1);
			Next(TEXT("stands"));
		}
		break;
	case 6: // the small world, from nearer than a player's eye
		if (!Lens)
		{
			Lens = GetWorld()->SpawnActor<ACameraActor>();
			Lens->GetCameraComponent()->bConstrainAspectRatio = false;
			GetWorld()->GetFirstPlayerController()->SetViewTarget(Lens);
		}
		{
			const bool bNear = StepTime > 2.6f;
			Lens->GetCameraComponent()->SetFieldOfView(bNear ? 30 : 50);
			const FVector From = Seat + (bNear ? FVector(-45, 60, 62) : FVector(25, 62, 62));
			Lens->SetActorLocationAndRotation(From, (Seat + FVector(0, 0, -8) - From).Rotation());
		}
		ShootAt(1.8f, TEXT("small-world"));
		ShootAt(3.6f, TEXT("small-robot"));
		ShootAt(4.2f, TEXT("small-robot-2"));
		if (StepTime > 5) { Check(TEXT("a small robot digs"), Core.GetTiny().IsThere() && Core.CountTinyRobots() == 1); Next(TEXT("small world")); }
		break;
	case 7: // as the others see somebody who carries it
		if (!Actor)
		{
			Put(FVector(-900, -1400, 110));
			Actor = GetWorld()->SpawnActor<AKraterDigger>(FVector(900, -2000, 110), FRotator(0, 180, 0));
			Actor->GetLegs().bRunPhysicsWithNoController = true;
			Actor->GetLegs().SetDefaultMovementMode();
			Crew.Core.Take(Actor);
			Lens->GetCameraComponent()->SetFieldOfView(50);
			Lens->GetCameraComponent()->bConstrainAspectRatio = false;
			GetWorld()->GetFirstPlayerController()->SetViewTarget(Lens);
		}
		if (StepTime > 2.5f && StepTime < 4.5f) { Actor->AddMovementInput(FVector(-1, 0, 0)); }
		{
			const FVector Body = Actor->GetActorLocation();
			const FVector From = Body + (StepTime < 1.8f ? FVector(-330, 190, 60) : StepTime < 4.6f ? FVector(-60, 380, 40) : FVector(-250, -260, 110));
			Lens->SetActorLocationAndRotation(From, (Body - From).Rotation());
		}
		ShootAt(1.6f, TEXT("robot-front"));
		ShootAt(3.8f, TEXT("robot-walks"));
		ShootAt(5.4f, TEXT("robot-side"));
		if (StepTime > 6) { Check(TEXT("the other robot carries it"), Actor->IsCarrying()); Next(TEXT("robot")); Step = Over; }
		break;
	default:
		Step = Over;
	}
}

void AKraterDemo::PlayGate()
{
	const auto Check = [](const TCHAR* What, bool bRight) { UE_LOG(LogKrater, Display, TEXT("KraterDemo: %s: %s"), What, bRight ? TEXT("right") : TEXT("WRONG")); };
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	AKraterGate* Gate = Crew.Gates.IsEmpty() ? nullptr : Crew.Gates[0].Get();
	const auto LookAt = [this](const FVector& Place)
	{
		const FRotator View = (Place - Digger->GetPawnViewLocation()).Rotation();
		Look(View.Yaw, View.Pitch);
	};
	const auto Before = [Gate](int32 End, double Side, double Out, double Up) { return Gate->GetEnd(End).TransformPosition(FVector(Side, Out, Up)); };
	const auto IsAt = [this, Gate](int32 End) { return Gate->FindEnd(Digger->GetActorLocation()) == End; };
	const auto Film = [this](const FVector& From, const FVector& To) { Lens->SetActorLocationAndRotation(From, (To - From).Rotation()); };
	const FVector Hall(0, 0, -2200); // its floor, more or less
	switch (Step)
	{
	case 0: // the seller, with time for the shaders
		Put(FVector(1260, -3640, 110));
		Look(-90, 0);
		if (StepTime > 5) { Next(TEXT("at the seller")); }
		break;
	case 1: // the lock and the gate
		Hold(EKeys::E, StepTime > 0.4f && StepTime < 0.6f);
		Press({ EKeys::Invalid, EKeys::Down, EKeys::Down, EKeys::Down, EKeys::Down, EKeys::Down, EKeys::Enter, EKeys::Enter, EKeys::Enter }, 1.6f);
		ShootAt(3.2f, TEXT("listed"));
		ShootAt(3.9f, TEXT("bought"));
		if (StepTime > 4.5f) { Press({ EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::E }, 2.15f); }
		if (StepTime > 5.2f)
		{
			Check(TEXT("bought for 40 000, and in the hand"), Crew.Money == 0 && Digger->GetBuilder().GetInHand() == EKraterMachine::Gate);
			Next(TEXT("bought"));
			Put(FVector(-1050, -3100, 110));
			FKraterLoad Bag;
			Bag.Kg = 60;
			Bag.Value = 90;
			Digger->SetBag(Bag);
		}
		break;
	case 2: // its end in the camp: refused before the bench, then beside the way between the shops
		LookAt(StepTime < 2.6f ? FVector(-640, -3300, 0) : FVector(-1000, -3550, 0));
		ShootAt(2, TEXT("camp-refused"));
		if (StepTime > 2.6f) { ShootAt(4.2f, TEXT("camp-preview")); }
		Hold(EKeys::LeftMouseButton, StepTime > 4.8f && StepTime < 5);
		ShootAt(5.6f, TEXT("camp-built"));
		if (StepTime > 6)
		{
			Check(TEXT("the first ring stands, the second comes next"), Gate && Gate->IsHalf() && Digger->GetBuilder().GetInHand() == EKraterMachine::Gate && !Digger->GetBuilder().WantsCamp());
			Next(TEXT("camp chosen"));
			for (double Z = -17; Z > -21; Z -= 1.5)
			{
				for (double X = -6; X <= 6; X += 1.5)
				{
					for (double Y = -4.5; Y <= 4.5; Y += 1.5)
					{
						Digger->GetGround()->Dig({ FVector(X, Y, Z), 1.8f, EKraterLayer::VoidGlass });
					}
				}
			}
			Put(FVector(420, 0, Hall.Z + 160));
		}
		break;
	case 3:
		LookAt(Hall);
		ShootAt(2, TEXT("preview"));
		Hold(EKeys::LeftMouseButton, StepTime > 2.6f && StepTime < 2.8f);
		if (StepTime > 3.4f)
		{
			Check(TEXT("it stands"), Gate && !Gate->IsHalf() && Crew.Stock.Held[EKraterMachine::Gate] == 0);
			Next(TEXT("built"));
			if (!Gate) { Step = Over; return; }
			Put(Before(AKraterGate::InPit, 60, 380, 110));
		}
		break;
	case 4: // opens it, and up
		if (StepTime < 3.6f) { LookAt(Before(AKraterGate::InPit, 0, 0, 115)); }
		ShootAt(1.2f, TEXT("ready"));
		if (StepTime > 1.3f && StepTime < 1.75f) { Put(Before(AKraterGate::InPit, 0, 260, 110)); } // long enough to outlast the stall of the picture
		Press({ EKeys::E }, 1.8f);
		ShootAt(2.05f, TEXT("unfolds"));
		ShootAt(2.9f, TEXT("open"));
		Hold(EKeys::W, StepTime > 3.6f && IsAt(AKraterGate::InPit));
		if (Poured == 0 && IsAt(AKraterGate::InCamp)) { Poured = StepTime; UE_LOG(LogKrater, Display, TEXT("KraterDemo: through after %.2f s"), StepTime); }
		if (Poured > 0) { ShootAt(Poured + 0.03f, TEXT("through")); }
		if (Poured > 0 && StepTime > Poured + 1.2f)
		{
			Check(TEXT("in the camp with the bag"), IsAt(AKraterGate::InCamp) && Digger->GetBag().Kg == 60 && Digger->GetDepth() < 1);
			ShotTime = 0;
			ShootAt(StepTime - 0.01f, TEXT("arrived"));
			Poured = 0;
			Next(TEXT("up"));
		}
		if (StepTime > 9) { Check(TEXT("it lets the player through"), false); Next(TEXT("not through")); }
		break;
	case 5: // the end in the camp, still open, then shut, and down again
		if (StepTime < 0.2f) { Put(Before(AKraterGate::InCamp, 90, 330, 110)); }
		LookAt(Before(AKraterGate::InCamp, 0, 0, 125));
		ShootAt(0.8f, TEXT("camp-open"));
		if (StepTime > 5 && StepTime < 5.2f) { Put(Before(AKraterGate::InCamp, 0, 250, 110)); }
		ShootAt(5.5f, TEXT("camp-shut"));
		Press({ EKeys::E }, 5.8f);
		Hold(EKeys::W, StepTime > 6.6f && IsAt(AKraterGate::InCamp));
		if (StepTime > 9)
		{
			Check(TEXT("back in the hall"), IsAt(AKraterGate::InPit) && Digger->GetDepth() > 15);
			Next(TEXT("down"));
		}
		break;
	case 6: // where one comes out, and nothing left
		ShootAt(0.5f, TEXT("hall"));
		if (StepTime > 3.6f && StepTime < 3.8f) { Put(Before(AKraterGate::InPit, 0, 260, 110)); }
		if (StepTime > 3.6f) { LookAt(Before(AKraterGate::InPit, 0, 0, 115)); }
		Press({ EKeys::E }, 5);
		ShootAt(5.6f, TEXT("empty"));
		if (StepTime > 6)
		{
			Check(TEXT("it says how long it takes"), !Gate->IsOpen() && Digger->GetNotice().Contains(TEXT("Geçit doluyor")));
			Next(TEXT("empty"));
		}
		break;
	case 7: // as the others see it
		if (!Actor)
		{
			Crew.Gate.Stored = 2;
			Put(FVector(0, -1400, 110));
			Actor = GetWorld()->SpawnActor<AKraterDigger>(Before(AKraterGate::InCamp, 0, 200, 110), (Before(AKraterGate::InCamp, 0, 0, 0) - Before(AKraterGate::InCamp, 0, 200, 0)).Rotation());
			Actor->GetLegs().bRunPhysicsWithNoController = true;
			Actor->GetLegs().SetDefaultMovementMode();
			Lens = GetWorld()->SpawnActor<ACameraActor>();
			Lens->GetCameraComponent()->SetFieldOfView(60);
			Lens->GetCameraComponent()->bConstrainAspectRatio = false;
			GetWorld()->GetFirstPlayerController()->SetViewTarget(Lens);
		}
		Film(Before(AKraterGate::InCamp, 380, 330, 190), Before(AKraterGate::InCamp, 0, 40, 120));
		if (StepTime > 2 && Pressed == 0) { Gate->Open(); Pressed++; }
		ShootAt(2.8f, TEXT("robot-before"));
		if (StepTime > 3.2f && Gate->FindEnd(Actor->GetActorLocation()) == AKraterGate::InCamp) { Actor->AddMovementInput(-Gate->GetEnd(AKraterGate::InCamp).GetUnitAxis(EAxis::Y)); }
		ShootAt(3.7f, TEXT("robot-goes"));
		if (StepTime > 6)
		{
			Check(TEXT("the other robot is down there"), Gate->FindEnd(Actor->GetActorLocation()) == AKraterGate::InPit);
			Next(TEXT("robot"));
			Actor->Destroy();
			Crew.DayStart = (GetDefault<UKraterTuning>()->DayMinutes + GetDefault<UKraterTuning>()->NightMinutes * 0.4f) * 60 - Crew.GetServerWorldTimeSeconds();
		}
		break;
	case 8: // the camp at night
		Film(Before(AKraterGate::InCamp, 260, 620, 210), Before(AKraterGate::InCamp, 0, 0, 130));
		if (StepTime > 2 && Pressed == 0) { Gate->Open(); Pressed++; }
		ShootAt(3.2f, TEXT("night"));
		if (StepTime > 3.8f)
		{
			Next(TEXT("night"));
			GetWorld()->GetFirstPlayerController()->SetViewTarget(Digger);
			Put(Before(AKraterGate::InCamp, 0, 280, 110));
		}
		break;
	case 9: // and gone
		if (Gate) { LookAt(Before(AKraterGate::InCamp, 0, 0, 115)); }
		Press({ EKeys::X }, 1);
		ShootAt(1.8f, TEXT("taken-down"));
		if (StepTime > 2.2f)
		{
			Check(TEXT("taken down at the camp's end"), !Gate && Crew.Stock.Held[EKraterMachine::Gate] == 1);
			Next(TEXT("taken down"));
			Step = Over;
		}
		break;
	default:
		Step = Over;
	}
}

void AKraterDemo::PlayStation()
{
	const auto Check = [](const TCHAR* What, bool bRight) { UE_LOG(LogKrater, Display, TEXT("KraterDemo: %s: %s"), What, bRight ? TEXT("right") : TEXT("WRONG")); };
	const auto Use = [](AKraterDigger& Of, float Tank, float Charge) // leaves this much
	{
		FKraterFuel Fuel;
		Fuel.Full = Tank;
		Of.SetFuel(Fuel);
		FKraterBattery Battery;
		Battery.Full = Charge;
		Of.SetBattery(Battery);
	};
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const FKraterFuel& Fuel = Digger->GetFuel();
	const FKraterBattery& Battery = Digger->GetBattery();
	const FVector Middle(0, -2820, 110);
	const auto Filling = [this](int32 Kind) { return Digger->IsFilling(Kind); };
	switch (Step)
	{
	case 0: // the camp, with time for the shaders
		if (StepTime < 1) { Put(FVector(0, -2450, 110)); }
		Look(-90, 3);
		ShootAt(6, TEXT("camp"));
		if (StepTime > 6.5f)
		{
			Next(TEXT("start"));
			Put(Middle);
			Use(*Digger, 0.1f, 0.05f);
			FKraterLoad Bag;
			Bag.Kg = 20;
			Bag.Value = 30;
			Digger->SetBag(Bag);
		}
		break;
	case 1: // the key is for the one that is looked at, and the screen says so
		Look(StepTime < 3 ? -90 : StepTime < 5 ? -155 : -25, StepTime < 3 ? -2 : -14);
		ShootAt(1, TEXT("prompt"));
		Press({ EKeys::E }, 1.5f);
		if (StepTime > 2.6f && StepTime < 2.7f && (Filling(EKraterStation::Fuel) || Filling(EKraterStation::Charge) || Digger->GetBag().Kg > 19)) { Check(TEXT("at the furnace it only sells"), false); }
		ShootAt(3.5f, TEXT("pump-prompt"));
		if (StepTime > 3.9f) { Press({ EKeys::Invalid, EKeys::E }, 3.7f); }
		ShootAt(4.7f, TEXT("pump"));
		ShootAt(5.5f, TEXT("charger-prompt"));
		if (StepTime > 5.9f) { Press({ EKeys::Invalid, EKeys::Invalid, EKeys::E }, 5.4f); }
		ShootAt(6.6f, TEXT("charger"));
		if (StepTime > 16)
		{
			Check(TEXT("sold, filled and charged one after another"), Digger->GetBag().Kg == 0 && Fuel.Full == 1 && Battery.Full == 1 && !Filling(EKraterStation::Fuel) && !Filling(EKraterStation::Charge));
			Next(TEXT("filled"));
			Use(*Digger, 0.2f, 0.2f);
		}
		break;
	case 2: // away from there with the hose still in
		Press({ EKeys::E }, 0.5f);
		Look(StepTime < 1 ? -155 : 90, 0);
		Hold(EKeys::W, StepTime > 1.6f && StepTime < 3);
		if (StepTime > 3.2f) { Look(-90, 0); }
		ShootAt(4, TEXT("walked-away"));
		if (StepTime > 4.5f)
		{
			Check(TEXT("who walks away keeps what they have, and no more"), Fuel.Full > 0.25f && Fuel.Full < 0.7f && !Filling(EKraterStation::Fuel) && !Filling(EKraterStation::Charge));
			Next(TEXT("walked away"));
		}
		break;
	case 3: // as the others see it
		if (!Actor)
		{
			Put(FVector(0, -1400, 110));
			Actor = GetWorld()->SpawnActor<AKraterDigger>(Middle, FRotator(0, -155, 0)); // towards the pump
			Actor->GetLegs().bRunPhysicsWithNoController = true;
			Actor->GetLegs().SetDefaultMovementMode();
			Lens = GetWorld()->SpawnActor<ACameraActor>();
			Lens->GetCameraComponent()->SetFieldOfView(60);
			Lens->GetCameraComponent()->bConstrainAspectRatio = false;
			GetWorld()->GetFirstPlayerController()->SetViewTarget(Lens);
			Crew.Upgrades.Level[EKraterUpgrade::Tank] = 8;
			Use(*Actor, 0, 0);
		}
		if (StepTime > 1 && Pressed == 0) { Actor->Use(); Pressed++; }
		{
			const FVector From = StepTime < 3 ? FVector(260, -2460, 210) : StepTime < 4 ? FVector(-60, -2690, 175) : StepTime < 5 ? FVector(150, -2730, 60) : Actor->GetActorLocation() + FVector(75, -95, 110), To = StepTime < 3 ? FVector(-60, -2900, 95) : Actor->GetActorLocation() + FVector(0, 0, StepTime < 4 ? 15 : StepTime < 5 ? 0 : 85);
			Lens->SetActorLocationAndRotation(From, (To - From).Rotation());
		}
		ShootAt(1.25f, TEXT("plug-on-its-way"));
		ShootAt(2.7f, TEXT("robot"));
		ShootAt(3.8f, TEXT("robot-near"));
		ShootAt(4.8f, TEXT("robot-low"));
		ShootAt(5.6f, TEXT("glass-lit"));
		if (StepTime > 6 && Pressed == 1) { Actor->SwitchLamp(); Pressed++; }
		ShootAt(6.6f, TEXT("glass-dark"));
		if (StepTime > 7)
		{
			Check(TEXT("the other robot fills up"), Actor->IsFilling(EKraterStation::Fuel) && Actor->GetFuel().Full > 0);
			Next(TEXT("robot"));
			Actor->Destroy();
			GetWorld()->GetFirstPlayerController()->SetViewTarget(Digger);
			Crew.Upgrades.Level[EKraterUpgrade::Tank] = 1;
			for (double Z = -1; Z > -16; Z -= 1.5)
			{
				Digger->GetGround()->Dig({ FVector(0, -12, Z), 2.6f, EKraterLayer::VoidGlass });
			}
			Put(FVector(0, -1200, -1500));
			Use(*Digger, 1, 0.108f);
		}
		break;
	case 4: // far down: it fades, goes out, comes back on, and is almost empty
		Look(90, -10);
		ShootAt(1, TEXT("lamp-on"));
		if (StepTime > 1.8f && StepTime < 2.4f && Battery.Full < 0.1f && Digger->GetNotice().IsEmpty()) { Check(TEXT("the player is told that it fades"), false); }
		ShootAt(2.6f, TEXT("lamp-fades"));
		Press({ EKeys::T }, 3);
		if (StepTime > 3.3f && StepTime < 3.5f && Battery.bOn) { Check(TEXT("one key turns it off"), false); }
		ShootAt(3.9f, TEXT("lamp-off"));
		if (StepTime > 4) { Press({ EKeys::Invalid, EKeys::T }, 4); }
		if (StepTime > 4.8f && StepTime < 4.9f) { Use(*Digger, 1, 0.001f); }
		ShootAt(6, TEXT("lamp-empty"));
		if (StepTime > 6.5f)
		{
			Check(TEXT("on again, and empty"), Battery.bOn && Battery.Full == 0 && Digger->GetNotice().Contains(TEXT("pili bitti")));
			Next(TEXT("lamp"));
			Put(FVector(600, -3300, 90));
			Crew.Money = 360;
		}
		break;
	case 5: // the last two of the workbench's list
		Look(-90, 0);
		Press({ EKeys::E }, 0.5f);
		if (StepTime > 2) { Press({ EKeys::Invalid, EKeys::Down, EKeys::Down, EKeys::Down, EKeys::Down, EKeys::Down, EKeys::Down, EKeys::Right }, 1.75f); }
		ShootAt(4.3f, TEXT("bench-pump"));
		if (StepTime > 4.8f) { Press({ EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Enter, EKeys::Left, EKeys::Down, EKeys::Right }, 2.8f); }
		ShootAt(6.4f, TEXT("bench-charger"));
		if (StepTime > 6.9f) { Press({ EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Enter, EKeys::Invalid, EKeys::Invalid, EKeys::E }, 3.9f); }
		if (StepTime > 9)
		{
			Check(TEXT("both improved"), Crew.Upgrades.Level[EKraterUpgrade::Pump] == 2 && Crew.Upgrades.Level[EKraterUpgrade::Charger] == 2 && Crew.Money == 10);
			Next(TEXT("bench"));
			Put(FVector(-60, -2630, 110));
			Crew.DayStart = (GetDefault<UKraterTuning>()->DayMinutes + GetDefault<UKraterTuning>()->NightMinutes * 0.4f) * 60 - Crew.GetServerWorldTimeSeconds();
		}
		break;
	case 6: // at night
		Look(-90, -4);
		ShootAt(2, TEXT("night"));
		if (StepTime > 2.5f)
		{
			Next(TEXT("night"));
			Step = Over;
		}
		break;
	default:
		Step = Over;
	}
}

void AKraterDemo::PlayTools()
{
	int32& Tool = GetWorld()->GetGameStateChecked<AKraterGameState>()->Upgrades.Level[EKraterUpgrade::Tool];
	const FString Name = FString::Printf(TEXT("tool%02d"), Tool);
	Look(90, -44);
	Hold(EKeys::LeftMouseButton, Step > 0 && StepTime > 0.5f);
	if (Step > 0) { ShootAt(0.64f, *Name); } // before the hole is deeper than the tool reaches
	if (StepTime > (Step == 0 ? 5.f : 2.2f)) // the first one leaves time for the shaders
	{
		const bool bFirst = Step == 0;
		Next(*Name);
		if (!bFirst && Tool >= FKraterUpgrades::Top(EKraterUpgrade::Tool, *GetDefault<UKraterTuning>()))
		{
			Step = Over;
			return;
		}
		Tool += bFirst ? 0 : 1;
		Put(FVector((Tool - 5.5) * 260, -500, 110));
	}
}

/** Buys a hoist with exactly its price, builds it, digs beside it, sells what it lifted and takes it down. */
void AKraterDemo::PlayHoist()
{
	const AKraterGameState* Crew = GetWorld()->GetGameStateChecked<AKraterGameState>();
	switch (Step)
	{
	case 0: // the seller, with time for the shaders
		if (StepTime < 3) { Put(FVector(980, -3360, 90)); }
		Look(-63, 3);
		ShootAt(4.5f, TEXT("seller"));
		if (StepTime > 5) { Next(TEXT("at the seller")); Put(FVector(1260, -3640, 110)); }
		break;
	case 1:
		Look(-90, 0);
		Hold(EKeys::E, StepTime > 0.4f && StepTime < 0.6f);
		ShootAt(1.3f, TEXT("locked"));
		Press({ EKeys::Enter, EKeys::Enter, EKeys::Enter, EKeys::Enter }, 1.6f); // the page, the lock, the hoist, and one more with no money left
		if (StepTime > 3) { Next(TEXT("unlock and buy")); }
		break;
	case 2:
		ShootAt(0.3f, TEXT("unlocked"));
		Press({ EKeys::E }, 0.8f);
		if (StepTime > 1.4f && StepTime < 1.5f) { Put(FVector(1290, -3460, 90)); } // back a little, to see the grille go up
		ShootAt(2.3f, TEXT("winding"));
		ShootAt(4.2f, TEXT("open"));
		if (StepTime > 4.6f) { Next(Digger->GetBuilder().IsBuilding() ? TEXT("hoist in hand") : TEXT("NO HOIST IN HAND")); Put(FVector(1200, -3480, 110)); }
		break;
	case 3: // a place on the rim
		Look(90, -13);
		ShootAt(1, TEXT("preview"));
		Hold(EKeys::LeftMouseButton, StepTime > 1.6f && StepTime < 1.8f);
		if (StepTime > 2.2f) { Next(Digger->GetBuilder().IsBuilding() ? TEXT("NOT BUILT") : TEXT("built")); Put(FVector(1360, -2050, 110)); }
		break;
	case 4: // digging beside the bucket
		if (StepTime > 10.2f) // held up in the air beside the tower, to see the bucket tip into the chute
		{
			Put(FVector(1610, -2610, 430));
			Look(-154, -14);
			const double Kg = Crew->Hoists[0]->GetHopper().Kg;
			if (Kg > HopperWas && StepTime > 10.4f && Poured == 0) { Poured = StepTime; }
			HopperWas = Kg;
			if (Poured > 0) { ShootAt(Poured + 0.05f, TEXT("tipping")); ShootAt(Poured + 0.3f, TEXT("pouring")); }
		}
		else if (StepTime < 9) { Look(117 + 70 * FMath::Sin(StepTime * 1.7f), -66); }
		else
		{
			const FRotator View = (GetWorld()->GetGameStateChecked<AKraterGameState>()->Hoists[0]->GetBucketPlace() + FVector(0, 0, 60) - Digger->GetPawnViewLocation()).Rotation();
			Look(View.Yaw, View.Pitch);
		}
		Hold(EKeys::LeftMouseButton, StepTime > 0.5f && StepTime < 9);
		ShootAt(9.4f, TEXT("bucket"));
		if (StepTime > 18) { Next(TEXT("dig beside the bucket")); Put(FVector(1720, -2460, 110)); }
		break;
	case 5: // the hoist from the side
		Look(-125, 10);
		ShootAt(1, TEXT("hoist"));
		if (StepTime > 1.5f) { Next(TEXT("look at the hoist")); Put(FVector(1200, -3290, 110)); }
		break;
	case 6: // out of the hopper into the bag
		Look(90, 2);
		ShootAt(0.8f, TEXT("hopper"));
		Hold(EKeys::E, StepTime > 1.2f && StepTime < 1.4f);
		if (StepTime > 1.8f) { Next(TEXT("take from the hopper")); }
		break;
	case 7: // its boom swings while it stands
		Hold(EKeys::R, StepTime > 0.3f && StepTime < 0.5f);
		ShootAt(0.2f, TEXT("before-the-swing"));
		if (StepTime > 0.8f && StepTime < 0.9f) { Put(FVector(1720, -2460, 110)); }
		if (StepTime > 0.8f) { Look(-125, 10); }
		ShootAt(2.6f, TEXT("swings"));
		ShootAt(6, TEXT("swung"));
		if (StepTime > 6.5f) { Next(Crew->Hoists[0]->GetSpot().BoomTurn > 1 ? TEXT("the boom swung") : TEXT("THE BOOM DID NOT SWING")); Put(FVector(1200, -3290, 110)); }
		break;
	case 8: // the rest is sold as it comes down
		Hold(EKeys::X, StepTime < 0.2f);
		if (StepTime > 0.6f) { Next(TEXT("take it down")); Put(FVector(0, -2790, 110)); }
		break;
	case 9: // back in the hand, first where it cannot stand, then turned where it can
		Hold(EKeys::Four, StepTime < 0.2f);
		ShootAt(1, TEXT("refused"));
		Hold(EKeys::LeftMouseButton, StepTime > 1.2f && StepTime < 1.4f);
		if (StepTime > 1.6f && StepTime < 1.7f) { Put(FVector(1500, -2560, 110)); }
		Look(StepTime < 1.6f ? -90 : -60, -12);
		Hold(EKeys::R, StepTime > 1.9f && StepTime < 2.1f);
		if (StepTime > 2.8f) { Next(Crew->Hoists.IsEmpty() && Digger->GetBuilder().IsBuilding() ? TEXT("refused beside the furnace") : TEXT("BUILT WHERE IT CANNOT STAND")); }
		break;
	case 10:
		ShootAt(0.1f, TEXT("turned"));
		Hold(EKeys::RightMouseButton, StepTime > 0.4f && StepTime < 0.6f);
		if (StepTime > 0.8f) { Next(Digger->GetBuilder().IsBuilding() ? TEXT("NOT PUT AWAY") : TEXT("put away")); Put(FVector(0, -2790, 110)); }
		break;
	case 11:
		Look(-90, 6);
		Hold(EKeys::E, StepTime > 0.5f && StepTime < 0.7f);
		ShootAt(0.9f, TEXT("selling"));
		if (StepTime > 2.5f) { Next(TEXT("sell")); }
		break;
	default:
		Step = Over;
	}
}

/** Buys a bridge crane, builds it across the pit, sends its bucket on and back from the control post, and walks over it. */
void AKraterDemo::PlayBridge()
{
	const auto Check = [](const TCHAR* What, bool bRight) { UE_LOG(LogKrater, Display, TEXT("KraterDemo: %s: %s"), What, bRight ? TEXT("right") : TEXT("WRONG")); };
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	APlayerController& Player = *GetWorld()->GetFirstPlayerController();
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	AKraterBridge* Bridge = Crew.Hoists.IsEmpty() ? nullptr : Cast<AKraterBridge>(Crew.Hoists[0]);
	const auto LookAt = [this](const FVector& Place)
	{
		const FRotator View = (Place - Digger->GetPawnViewLocation()).Rotation();
		Look(View.Yaw, View.Pitch);
	};
	const auto Film = [&](const FVector& From, const FVector& To)
	{
		Lens->SetActorLocationAndRotation(From, (To - From).Rotation());
		Player.SetViewTarget(Lens);
	};
	const auto SetHour = [&](float Hour) { Crew.DayStart = FKraterDay::Until(Hour, Tune) - Crew.GetServerWorldTimeSeconds(); };
	const FVector Post = Bridge ? FVector(FKraterBridgeWork::GetPost(Bridge->GetSpot()) * 100, 112) : FVector::ZeroVector;
	// The post is read from the rim, so what is on its right there is on the left of the bridge
	const FVector Switch = Bridge ? Post + Bridge->GetActorRotation().RotateVector(FVector(15, 0, 0)) : Post, Button = Post * 2 - Switch;
	const FVector Behind = Bridge ? FVector(Post.X, Post.Y, 110) + Bridge->GetActorRotation().RotateVector(FVector(0, -85, 0)) : Post;
	switch (Step)
	{
	case 0: // the seller, with time for the shaders
		Put(FVector(1260, -3640, 110));
		Look(-90, 0);
		if (StepTime > 5) { Next(TEXT("at the seller")); }
		break;
	case 1:
		Hold(EKeys::E, StepTime > 0.4f && StepTime < 0.6f);
		Press({ EKeys::Invalid, EKeys::Down, EKeys::Down, EKeys::Down, EKeys::Down, EKeys::Enter, EKeys::Enter, EKeys::Enter, EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::Invalid, EKeys::E }, 1.6f);
		ShootAt(2.95f, TEXT("listed"));
		ShootAt(4, TEXT("bought"));
		if (StepTime > 5.6f)
		{
			Check(TEXT("bought for 20 000, and in the hand"), Crew.Money == 0 && Digger->GetBuilder().GetInHand() == EKraterMachine::Bridge);
			Next(TEXT("bought"));
			Put(FVector(0, -2850, 110));
		}
		break;
	case 2: // where it cannot stand, and where it can
		if (StepTime < 1.5f) { Look(-90, -12); }
		else
		{
			if (StepTime < 1.7f) { Put(FVector(3700, -500, 110)); }
			LookAt(FVector(3100, -500, 60));
		}
		ShootAt(1, TEXT("refused"));
		ShootAt(2.8f, TEXT("preview"));
		Hold(EKeys::LeftMouseButton, StepTime > 3.8f && StepTime < 4);
		if (StepTime > 4.4f)
		{
			Check(TEXT("built"), Bridge && !Digger->GetBuilder().IsBuilding());
			Next(TEXT("built"));
			if (!Bridge) { Step = Over; return; }
			Lens = GetWorld()->SpawnActor<ACameraActor>();
			Lens->GetCameraComponent()->SetFieldOfView(75);
			Lens->GetCameraComponent()->bConstrainAspectRatio = false;
		}
		break;
	case 3: // all of it
		Film(FVector(3000, -3100, 1500), FVector(0, -400, 100));
		ShootAt(2, TEXT("whole"));
		if (StepTime > 2.5f)
		{
			Next(TEXT("all of it"));
			Player.SetViewTarget(Digger);
			Put(Behind);
			BagWas = Bridge->GetStop();
		}
		break;
	case 4: // three steps on
		LookAt(Button);
		ShootAt(1.2f, TEXT("button"));
		Press({ EKeys::E, EKeys::E, EKeys::E }, 1.8f);
		ShootAt(2.32f, TEXT("pushed"));
		if (StepTime > 3.2f)
		{
			Check(TEXT("three presses, three steps on"), FMath::IsNearlyEqual(Bridge->GetStop(), BagWas + 3 * Tune.BridgeStep, 0.01));
			Next(TEXT("on"));
		}
		break;
	case 5: // the switch, and one back
		LookAt(StepTime < 2.6f ? Switch : Button);
		ShootAt(0.7f, TEXT("switch"));
		Hold(EKeys::E, (StepTime > 1.2f && StepTime < 1.4f) || (StepTime > 3.4f && StepTime < 3.6f));
		ShootAt(2.1f, TEXT("switched"));
		ShootAt(3, TEXT("button-back"));
		if (StepTime > 4)
		{
			Check(TEXT("the switch is over, and the bucket one step back"), Bridge->IsTurned() && FMath::IsNearlyEqual(Bridge->GetStop(), BagWas + 2 * Tune.BridgeStep, 0.01));
			Next(TEXT("back"));
			const FVector2D Bucket = Bridge->GetSpot().Bucket;
			Put(FVector(Bucket.X * 100 - 230, Bucket.Y * 100, 110));
		}
		break;
	case 6: // dig in the middle of the pit, beside the bucket
		if (StepTime < 9) { Look(20 + 60 * FMath::Sin(StepTime * 1.7f), -66); }
		else { LookAt(Bridge->GetBucketPlace() + FVector(0, 0, 60)); }
		Hold(EKeys::LeftMouseButton, StepTime > 0.5f && StepTime < 9);
		ShootAt(9.6f, TEXT("bucket"));
		if (StepTime > 12)
		{
			Next(TEXT("dug in the middle"));
			HopperWas = Bridge->GetHopper().Kg;
		}
		break;
	case 7: // the trolley from below, on its way to the rim
		Film(FVector(2050, -1100, 260), Bridge->GetBucketPlace() + FVector(0, 0, 150));
		if (Bridge->GetHopper().Kg > HopperWas + 1 && Poured == 0) { Poured = StepTime; }
		ShootAt(4, TEXT("trolley"));
		if (Poured > 0) { ShootAt(FMath::Max(Poured + 0.2f, 6.f), TEXT("pouring")); }
		if (StepTime > 25 || (Poured > 0 && StepTime > FMath::Max(Poured + 1, 7.f)))
		{
			Check(TEXT("the ground of the middle is in the hopper at the rim"), Poured > 0);
			Poured = 0;
			Next(TEXT("at the rim"));
			HopperWas = Crew.Money;
			const double Along = Bridge->GetSpot().Along;
			Crew.Belt.Lines[FKraterBelts::SideOf(Along)].Lay(FKraterBelts::WayOf(Along));
		}
		break;
	case 8: // with a belt the furnace gets it
		Film(FVector(3700, -1350, 420), FVector(3150, -450, 180));
		ShootAt(4, TEXT("belt"));
		if (StepTime > 60 || Crew.Money > HopperWas)
		{
			Check(TEXT("the belt takes it to the furnace, which pays"), Crew.Money > HopperWas);
			Next(TEXT("sold"));
			Player.SetViewTarget(Digger);
			Put(FVector(2300, Bridge->GetActorLocation().Y, 760));
		}
		break;
	case 9: // over the pit on foot
		Look(180, -14);
		Hold(EKeys::W, StepTime > 1 && StepTime < 7);
		ShootAt(4, TEXT("deck"));
		if (StepTime > 7.2f)
		{
			Check(TEXT("walked far over the pit on it"), Digger->GetActorLocation().Z > 700 && Digger->GetActorLocation().X < 600);
			Next(TEXT("walked over it"));
			SetHour(1);
		}
		break;
	case 10:
		Film(FVector(2900, -2700, 900), FVector(400, -400, 250));
		ShootAt(3, TEXT("night"));
		if (StepTime > 3.6f)
		{
			Next(TEXT("by night"));
			SetHour(13);
			Player.SetViewTarget(Digger);
			Put(Behind);
		}
		break;
	case 11: // X at the post
		LookAt(Button);
		Hold(EKeys::X, StepTime > 1 && StepTime < 1.2f);
		if (StepTime > 1.8f)
		{
			Check(TEXT("taken down whole"), Crew.Hoists.IsEmpty() && Crew.Stock.Held[EKraterMachine::Bridge] == 1);
			Next(TEXT("down"));
		}
		break;
	default:
		Step = Over;
	}
}

/** The moon is dug: a shaft beside the ring down to the heart, and out of it again. With a friend, each digs a shaft of their own, and both see the same moon. */
void AKraterDemo::PlayMoonDig()
{
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const bool bHost = Crew.HasAuthority(), bCoop = FParse::Param(FCommandLine::Get(), TEXT("KraterCoop"));
	const auto Check = [bHost](const TCHAR* What, bool bRight) { UE_LOG(LogKrater, Display, TEXT("KraterDemo: %s, %s: %s"), bHost ? TEXT("host") : TEXT("friend"), What, bRight ? TEXT("right") : TEXT("WRONG")); };
	const AKraterMoonGround& Moon = *AKraterMoonGround::Of(*this);
	const FVector Here = Digger->GetActorLocation(), Up = FKraterMoonPlace::Up(Here);
	const bool bUp = FKraterMoonPlace::Holds(Here);
	const auto Turn = [&](double Pitch, double Yaw) { Digger->GetController()->SetControlRotation((FKraterMoonPlace::Stand(Here) * FRotator(Pitch, Yaw, 0).Quaternion()).Rotator()); };
	const auto Tell = [&](const TCHAR* What)
	{
		UE_LOG(LogKrater, Display, TEXT("KraterDemo: %s %s after %.1f s: %.1f m deep in %s, bag %.1f kg, last redraw %d chunks %.1f ms, moon %016llx"), bHost ? TEXT("host") : TEXT("friend"), What, StepTime, Digger->GetDepth(),
			KraterLayerNames[Digger->GetLayer()], Digger->GetBag().Kg, Moon.GetLastRedrawChunks(), Moon.GetLastRedrawMs(), Moon.GetField().IsMade() ? Moon.GetField().Hash() : 0);
		Next(What);
	};
	/** Looks at a place in metres from the moon's middle. */
	const auto LookAt = [this](const FVector& Metres) { Digger->GetController()->SetControlRotation((FKraterMoonPlace::GetMiddle() + Metres * 100 - Digger->GetPawnViewLocation()).Rotation()); };
	/** Puts somebody on the ground so many metres beside the tip of a vein. */
	const auto PutOver = [](AKraterDigger& Who, int32 Vein, double Beside)
	{
		const FVector Way = FKraterVeinWork::GetWay(Vein), Side = (Way + (FVector::UpVector ^ Way).GetSafeNormal() * Beside / FKraterField::Ball).GetSafeNormal();
		Who.PutAt(FKraterMoonPlace::GetMiddle() + Side * 2130, FKraterMoonPlace::Stand(FKraterMoonPlace::GetMiddle() + Side).Rotator());
		Who.FillUp();
	};
	AKraterDigger* Other = nullptr;
	for (TActorIterator<AKraterDigger> It(GetWorld()); It; ++It) { Other = *It != Digger ? *It : Other; }
	switch (Step)
	{
	case 0:
		if (bCoop && !Other) { StepTime = FMath::Min(StepTime, 1.f); return; }
		if (bHost && Pressed == 0 && StepTime > 3)
		{
			Pressed = 1;
			if (float Hour = 0; FParse::Value(FCommandLine::Get(), TEXT("KraterHour="), Hour)) { Crew.DayStart = FKraterDay::Until(Hour, Tune) - Crew.GetServerWorldTimeSeconds(); }
			for (const int32 Layer : { 0, 1, 0, 2, 1, 3, 4, 5, 2, 0 }) // as a crew sells
			{
				FKraterLoad Sold;
				Sold.Ground[Layer] = 24000;
				Crew.Moon.Add(Sold, Tune);
			}
			Crew.Maze.Break();
			Crew.Core.State = FKraterCoreWork::Stands;
			Crew.Upgrades.Level[EKraterUpgrade::Tool] = FKraterUpgrades::Top(EKraterUpgrade::Tool, Tune);
			Crew.Upgrades.Level[EKraterUpgrade::Tank] = FKraterUpgrades::Top(EKraterUpgrade::Tank, Tune);
			Crew.Upgrades.Level[EKraterUpgrade::Jet] = FKraterUpgrades::Top(EKraterUpgrade::Jet, Tune);
			Crew.Ring.Rise(Crew.GetServerWorldTimeSeconds());
			Crew.ForceNetUpdate();
		}
		if (Pressed == 1 && StepTime > Tune.RingRises + 4)
		{
			Pressed = 2;
			Crew.Ring.Light(Crew.GetServerWorldTimeSeconds(), Tune);
		}
		if (Pressed == 2 && Crew.Ring.IsOpen(Crew.GetServerWorldTimeSeconds(), Tune))
		{
			Pressed = 3;
			const auto PutUp = [](AKraterDigger& Who, double Yaw)
			{
				const FVector Side = FRotator(64, Yaw, 0).Vector();
				Who.PutAt(FKraterMoonPlace::GetMiddle() + Side * (FKraterMoonPlace::Radius * 100 + 130), FKraterMoonPlace::Stand(FKraterMoonPlace::GetMiddle() + Side).Rotator());
				Who.FillUp();
			};
			PutUp(*Digger, 90);
			if (Other) { PutUp(*Other, 150); }
		}
		if (bUp && StepTime > 1) { Tell(TEXT("on the moon")); }
		break;
	case 1:
		Turn(StepTime < 4 ? -14 : -35, StepTime < 4 ? 40 : 150);
		ShootAt(3, TEXT("ground"));
		ShootAt(5.4f, TEXT("ground-ring"));
		if (StepTime > 6) // all of it, from above
		{
			const FVector High = FRotator(12, 40, 0).Vector() * 52;
			if (Pressed == 0 && !bCoop) { Pressed = 1; Digger->PutAt(FKraterMoonPlace::GetMiddle() + High * 100, FKraterMoonPlace::Stand(FKraterMoonPlace::GetMiddle() + High).Rotator()); }
			Digger->GetController()->SetControlRotation((FKraterMoonPlace::GetMiddle() - Digger->GetPawnViewLocation()).Rotation());
			ShootAt(6.8f, TEXT("moon"));
		}
		if (StepTime > 7.2f) { Tell(TEXT("stands there")); }
		break;
	case 2: // over the first vein, as a player finds it: its cracks, the scanner, and down
	{
		const int32 Vein = bHost ? 0 : 1;
		if (Pressed == 0)
		{
			Pressed = 1;
			if (bHost) { PutOver(*Digger, 0, 4); if (Other) { PutOver(*Other, 1, 4); } }
		}
		if (StepTime < 5)
		{
			LookAt(StepTime < 2 ? FKraterVeinWork::GetWay(Vein) * FKraterField::Ball : FKraterVeinWork::GetPlace(Vein, 0.2, Tune));
			ShootAt(1.5f, TEXT("cracks"));
			if (Pressed == 1 && StepTime > 2) { Pressed = 2; Digger->Scan(); }
			ShootAt(3.5f, TEXT("scanned"));
			return;
		}
		if (Pressed == 2) { Pressed = 3; if (bHost) { PutOver(*Digger, 0, 0); if (Other) { PutOver(*Other, 1, 0); } } }
		Turn(-88, 0);
		Digger->SetDigging(StepTime > 6);
		ShootAt(8, TEXT("dig"));
		if (Crew.Veins.IsAwake(Vein) || StepTime > 60)
		{
			Digger->SetDigging(false);
			UE_LOG(LogKrater, Display, TEXT("KraterDemo: a vein %.1f m deep took %.1f s to dig free"), Tune.VeinDeep, StepTime - 6);
			Check(TEXT("dug a vein free"), Crew.Veins.IsAwake(Vein));
			Tell(TEXT("woke a vein"));
		}
		break;
	}
	case 3: // its light runs down, and the others are woken
		LookAt(FKraterVeinWork::GetPlace(bHost ? 0 : 1, 0.3, Tune));
		ShootAt(0.8f, TEXT("flow"));
		ShootAt(2.2f, TEXT("flow-down"));
		if (bHost && Pressed == 0 && StepTime > (bCoop ? 9 : 5)) // the friend is through by then as well
		{
			Pressed = 1;
			for (int32 N = 0; N < FKraterVeinWork::Count; N++) { Crew.Veins.Wake(N, Crew.GetServerWorldTimeSeconds()); }
			Crew.ForceNetUpdate();
		}
		if (Crew.Veins.GetCrack(Crew.GetServerWorldTimeSeconds(), Tune) == 1) { Tell(TEXT("the shell has cracked")); }
		break;
	case 4: // down to the heart
		Turn(-88, 0);
		Digger->SetDigging(true);
		if (Digger->GetDepth() > 11) { ShootAt(0, TEXT("shaft-down")); }
		if (Digger->GetDepth() > FKraterField::Ball - FKraterField::Heart - 0.8 || StepTime > 90)
		{
			UE_LOG(LogKrater, Display, TEXT("KraterDemo: from the vein to the heart took %.1f s"), StepTime);
			Check(TEXT("dug down to the heart"), Digger->GetDepth() > FKraterField::Ball - FKraterField::Heart - 0.8);
			Check(TEXT("the bag is empty"), Digger->GetBag().Kg == 0);
			Tell(TEXT("at the heart"));
		}
		break;
	case 5:
		Turn(StepTime < 9 ? -80 : 80, 0);
		Digger->SetDigging(StepTime < (bCoop ? 0 : 1.5f));
		ShootAt(2, TEXT("heart-cracked"));
		if (Pressed == 0 && StepTime > (bCoop ? 6 : 2.5f))
		{
			Pressed = 1;
			Check(TEXT("the heart can be lit"), Digger->IsAtMoonHeart() || Crew.Veins.bHeart);
			if (!bCoop || !bHost) { Digger->Use(); } // with two it is the friend who does it
		}
		ShootAt(8.5f, TEXT("heart-lit"));
		ShootAt(11, TEXT("shaft-up"));
		if (StepTime > (bCoop ? 16 : 12))
		{
			Check(TEXT("the heart burns"), Crew.Veins.bHeart);
			Check(TEXT("the heart holds"), Digger->GetDepth() < FKraterField::Ball - FKraterField::Heart + 0.2);
			Tell(TEXT("looked up"));
		}
		break;
	case 6:
		Turn(0, 0);
		if (bHost && Pressed == 0) { Pressed = 1; Digger->FillUp(); if (Other) { Other->FillUp(); } }
		Hold(EKeys::SpaceBar, StepTime < 0.1f || StepTime > 0.2f);
		if (Digger->GetDepth() <= 0 || StepTime > 40)
		{
			Hold(EKeys::SpaceBar, false);
			Check(TEXT("flew out"), Digger->GetDepth() <= 0);
			Tell(TEXT("out"));
		}
		break;
	case 7:
	{
		if (bHost && Pressed == 0) // the ring up there, with its lit stones
		{
			Pressed = 1;
			const FVector Side = FRotator(74, 90, 0).Vector();
			Digger->PutAt(FKraterMoonPlace::GetMiddle() + Side * 2130, FKraterMoonPlace::Stand(FKraterMoonPlace::GetMiddle() + Side).Rotator());
		}
		if (bHost) { LookAt(FVector(0, 0, FKraterField::Ball + 2)); }
		ShootAt(2.5f, TEXT("ring-lit"));
		if (static bool bProfiled = false; !bProfiled && StepTime > 1.5f && FParse::Param(FCommandLine::Get(), TEXT("KraterProfile")))
		{
			bProfiled = true;
			GEngine->Exec(GetWorld(), TEXT("r.ProfileGPU.ShowUI 0"));
			GEngine->Exec(GetWorld(), TEXT("ProfileGPU"));
		}
		if (bHost && Pressed == 1 && StepTime > 3.5f) // a third of the way round, where one still sees the light over the ring
		{
			Pressed = 2;
			Check(TEXT("the moon quakes"), Crew.Star.State == FKraterStarWork::Quakes);
			const FVector Side = FRotator(35, 90, 0).Vector();
			Digger->PutAt(FKraterMoonPlace::GetMiddle() + Side * 2130, FKraterMoonPlace::Stand(FKraterMoonPlace::GetMiddle() + Side).Rotator());
		}
		if (bHost && StepTime > 3.5f) { LookAt(FVector(0, 0, FKraterField::Ball + (StepTime > 6.5f ? -2 : 9))); }
		ShootAt(4.6f, TEXT("quake-1"));
		ShootAt(5.5f, TEXT("quake"));
		if (bHost && Crew.Star.State == FKraterStarWork::Quakes && StepTime > 5.6f && Crew.Star.GetLeft(Crew.GetServerWorldTimeSeconds(), Tune) > 20) { Crew.Star.Since = Crew.GetServerWorldTimeSeconds() - Tune.QuakeLasts + 18; } // near its end
		ShootAt(6.3f, TEXT("quake-2"));
		ShootAt(6.9f, TEXT("quake-3"));
		const FTransform Upper = AKraterMoonGate::GetFoot(AKraterMoonGate::OnMoon);
		if (bHost && (Pressed == 2 || Pressed == 3) && StepTime > (Pressed == 2 ? 7 : 9)) // both walk home, one after the other
		{
			if (AKraterDigger* Who = Pressed == 2 ? Digger.Get() : Other) { Who->PutAt(Upper.TransformPosition(FVector(0, 260, 95)), FRotator(0, -90, 0)); }
			Pressed++;
		}
		const bool bBefore = Digger->IsOnMoon() && StepTime > 7 && FVector::Dist(Digger->GetActorLocation(), Upper.GetLocation()) < 450;
		if (bBefore) { LookAt(FVector(0, 0, FKraterField::Ball + 1.6)); }
		Hold(EKeys::W, bBefore);
		if (StepTime > (bCoop ? 15 : 10) && Pressed < 9) { Pressed = 9; Check(TEXT("everybody is home, and the ring is out"), !Digger->IsOnMoon() && Crew.Star.State == FKraterStarWork::Empty); }
		const float Burst = Crew.Star.GetBurst(Crew.GetServerWorldTimeSeconds(), Tune);
		if (Burst > -3 && !Digger->IsOnMoon()) { Digger->GetController()->SetControlRotation((AKraterMoon::GetMiddle(1) - Digger->GetPawnViewLocation()).Rotation() + FRotator(5, 0, 0)); }
		else if (StepTime > 9 && !Digger->IsOnMoon()) { Digger->GetController()->SetControlRotation((AKraterMoonGate::GetFoot(AKraterMoonGate::InCamp).GetLocation() + FVector(0, 0, 200) - Digger->GetPawnViewLocation()).Rotation()); }
		if (bCoop) { ShootAt(10.5f, TEXT("home")); }
		if (IsMeasured() && StepTime > 1 && GetWorld()->GetDeltaSeconds() > 0.03f) { UE_LOG(LogKrater, Display, TEXT("KraterDemo: at %.2f s, %.2f s into the burst, a frame took %.0f ms: game %.0f, draw %.0f, card %.0f"), StepTime, Burst, GetWorld()->GetDeltaSeconds() * 1000, FPlatformTime::ToMilliseconds(GGameThreadTime), FPlatformTime::ToMilliseconds(GRenderThreadTime), FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles())); }
		if (bHost && Burst > -3 && Pressed == 9) // to where most of the camp is seen as well
		{
			Pressed = 10;
			Digger->PutAt(FVector(420, -2550, 110), FRotator(8, -55, 0));
		}
		if (Burst > 4) // the rest is in the star's own tour
		{
			Check(TEXT("a crescent is left"), CastChecked<AKraterMoon>(UGameplayStatics::GetActorOfClass(this, AKraterMoon::StaticClass()))->IsBroken());
			Tell(TEXT("at last"));
			if (!bHost || !bCoop) { Step = Over; }
		}
		break;
	}
	default:
		if (StepTime > 4) { Step = Over; } // the friend leaves first
	}
}

/** The burst of the moon and the birth of the star, by the cheat. With a friend, both see it from their own places. */
void AKraterDemo::PlayStar()
{
#if UE_WITH_CHEAT_MANAGER
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const bool bHost = Crew.HasAuthority(), bCoop = FParse::Param(FCommandLine::Get(), TEXT("KraterCoop"));
	const auto Check = [bHost](const TCHAR* What, bool bRight) { UE_LOG(LogKrater, Display, TEXT("KraterDemo: %s, %s: %s"), bHost ? TEXT("host") : TEXT("friend"), What, bRight ? TEXT("right") : TEXT("WRONG")); };
	const double Now = Crew.GetServerWorldTimeSeconds();
	const float Age = Crew.Star.GetBurst(Now, Tune) - FKraterStarWork::Still, Whole = Tune.StarWaits + Tune.StarJoins;
	int32 People = 0;
	for (TActorIterator<AKraterDigger> It(GetWorld()); It; ++It) { People++; }
	switch (Step)
	{
	case 0:
		if (bCoop && People < 2) { StepTime = 0; return; }
		if (bHost && Pressed == 0 && StepTime > 3)
		{
			Pressed = 1;
			if (float Hour = 0; FParse::Value(FCommandLine::Get(), TEXT("KraterHour="), Hour)) { Crew.DayStart = FKraterDay::Until(Hour, Tune) - Now; }
			for (const int32 Layer : { 0, 1, 0, 2, 1, 3, 4, 5, 2, 0 }) // as a crew sells
			{
				FKraterLoad Sold;
				Sold.Ground[Layer] = 40000;
				Crew.Moon.Add(Sold, Tune);
			}
			CastChecked<UKraterCheats>(GetWorld()->GetFirstPlayerController()->CheatManager)->Use(EKraterCheat::Burst);
		}
		if (Crew.Star.State == FKraterStarWork::Empty) { Next(TEXT("lit")); }
		break;
	case 1:
	{
		if (!Lens) { Digger->GetController()->SetControlRotation((AKraterMoon::GetMiddle(Crew) - Digger->GetPawnViewLocation()).Rotation() + FRotator(2, 12, 0)); }
		if (IsMeasured() && StepTime > 1 && GetWorld()->GetDeltaSeconds() > 0.03f) { UE_LOG(LogKrater, Display, TEXT("KraterDemo: %.2f s after the flash a frame took %.0f ms"), Age, GetWorld()->GetDeltaSeconds() * 1000); }
		if (Age > Whole + 4 && !Lens) // from nearby
		{
			Lens = GetWorld()->SpawnActor<ACameraActor>();
			Lens->GetCameraComponent()->bConstrainAspectRatio = false;
			Lens->GetCameraComponent()->SetFieldOfView(34);
			Lens->SetActorLocationAndRotation(FVector(0, 0, 2500), (AKraterMoon::GetMiddle(Crew) - FVector(0, 0, 2500)).Rotation());
			GetWorld()->GetFirstPlayerController()->SetViewTarget(Lens);
		}
		int32 Nth = 0;
		for (const float At : { -2.f, -0.3f, 0.12f, 1.5f, 3.5f, 7.f, 11.f, 25.f, 35.f, 43.f, Whole + 0.4f, Whole + 5 }) // the stillness, the flash, the pieces, what hangs there, how it joins, and the star
		{
			ShootAt(StepTime - Age + At, *FString::Printf(TEXT("star-%d"), ++Nth));
		}
		if (Age > Whole + 6)
		{
			Check(TEXT("a crescent is left, and a star"), Crew.Star.GetJoin(Now, Tune) == 1 && CastChecked<AKraterMoon>(UGameplayStatics::GetActorOfClass(this, AKraterMoon::StaticClass()))->IsBroken() && CastChecked<AKraterStar>(UGameplayStatics::GetActorOfClass(this, AKraterStar::StaticClass()))->IsSeen());
			Next(TEXT("the star"));
		}
		break;
	}
	default:
		if (StepTime > (bHost && bCoop ? 4 : 0)) { Step = Over; } // the friend leaves first
	}
#endif
}

/** Buys mirrors, puts three of them up and sends the star's light over them round two corners into the ground. */
void AKraterDemo::PlayMirrors()
{
#if UE_WITH_CHEAT_MANAGER
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	AKraterGround& Ground = *Digger->GetGround();
	const auto Check = [](const TCHAR* What, bool bRight) { UE_LOG(LogKrater, Display, TEXT("KraterDemo: %s: %s"), What, bRight ? TEXT("right") : TEXT("WRONG")); };
	const auto World = [&Ground](const FVector& Place) { return Ground.GetActorTransform().TransformPosition(Place * 100); };
	const auto LookAt = [&](const FVector& Place) { Digger->GetController()->SetControlRotation((World(Place) - Digger->GetPawnViewLocation()).Rotation()); };
	const TArray<FKraterMirror>& Mirrors = Crew.Gear.Mirrors;
	const AKraterMirrors& Light = *AKraterMirrors::Of(*this);
	// where one stands, where the mirror goes, and where its light goes when there is no other mirror after it
	const struct { FVector Stand, Foot; } Spots[] = { { FVector(7.6, -13.6, 1.2), FVector(6, -12, 0) }, { FVector(4, 6, -12.4), FVector(6, 6, -13.6) }, { FVector(-5, 5, -12.4), FVector(-6, 6, -13.6) } };
	const FVector End(-6, 16, -20);
	constexpr int32 Count = UE_ARRAY_COUNT(Spots);
	const int32 Which = (Step - 2) % Count;
	switch (Step)
	{
	case 0:
		if (Pressed == 0 && StepTime > 3)
		{
			Pressed = 1;
			CastChecked<UKraterCheats>(GetWorld()->GetFirstPlayerController()->CheatManager)->Use(EKraterCheat::Burst);
			Crew.Star.Since -= 200;
			float Hour = 13;
			FParse::Value(FCommandLine::Get(), TEXT("KraterHour="), Hour);
			Crew.DayStart = FKraterDay::Until(Hour, Tune) - Crew.GetServerWorldTimeSeconds();
			Crew.Money = 1e6;
			Crew.Gear.Held[EKraterGear::Mirror] = 0;
			const FVector Line[] = { FVector(6, -9.6, -0.9), FVector(6, 6, -12), FVector(-6, 6, -12), FVector(-6, 8, -13), End };
			for (int32 N = 0; N < UE_ARRAY_COUNT(Line) - 1; N++)
			{
				for (double At = 0; At <= 1; At += 0.7 / FVector::Dist(Line[N], Line[N + 1])) { Ground.Dig({ FMath::Lerp(Line[N], Line[N + 1], At), 1.6f, EKraterLayer::VoidGlass }); }
			}
		}
		if (StepTime > 6) { ShootAt(6, TEXT("goal")); }
		if (StepTime > 7) { Next(TEXT("born")); }
		break;
	case 1:
		if (Pressed == 0) { Pressed = 1; Put(FVector(-640, -3300, 90)); Look(-90, 0); }
		if (Pressed == 1 && StepTime > 1.5f) { Pressed = 2; Digger->Use(); }
		ShootAt(3, TEXT("shop"));
		if (Pressed < 5 && StepTime > 3 + 0.5f * Pressed) { Pressed++; Check(TEXT("one is bought"), Digger->BuyGear(EKraterGear::Mirror)); }
		if (StepTime > 6.5f) { Digger->LeaveShop(); Check(TEXT("three mirrors are held"), Crew.Gear.Held[EKraterGear::Mirror] == 3); Next(TEXT("bought")); }
		break;
	case 2: case 3: case 4:
		if (Pressed == 0) { Pressed = 1; Put(World(Spots[Which].Stand)); }
		LookAt(Spots[Which].Foot);
		if (Pressed == 1 && StepTime > 1.5f) { Pressed = 2; Digger->TakeGear(EKraterGear::Mirror); }
		ShootAt(2.5f, *FString::Printf(TEXT("preview-%d"), Which + 1));
		if (Pressed == 2 && StepTime > 3)
		{
			Pressed = 3;
			UE_LOG(LogKrater, Display, TEXT("KraterDemo: the plan says '%s'"), *Digger->GetBuilder().GetProblem());
			Digger->Build();
		}
		if (StepTime > 3.5f) { Check(TEXT("it stands"), Mirrors.Num() == Which + 1); Next(TEXT("hung")); }
		break;
	case 5: case 6: case 7:
	{
		if (Mirrors.Num() < Count) { Step = Over; return; }
		if (Pressed == 0) { Pressed = 1; Put(World(Spots[Which].Stand)); }
		if (Pressed == 1) { LookAt(Mirrors[Which].GetGlass()); }
		ShootAt(1.5f, *FString::Printf(TEXT("mirror-%d"), Which + 1));
		if (Pressed == 1 && StepTime > 2) { Pressed = 2; Digger->Use(); Check(TEXT("it is in the hands"), Digger->GetTurned() == Which); }
		if (Pressed == 2) { LookAt(Which + 1 < Count ? Mirrors[Which + 1].GetGlass() + FVector(0.2, 0, 0.2) : End); }
		ShootAt(3, *FString::Printf(TEXT("turned-%d"), Which + 1));
		if (Pressed == 2 && StepTime > 3.5f)
		{
			Check(TEXT("the light has settled"), Digger->GetTurnTo() == (Which + 1 < Count ? Which + 1 : INDEX_NONE));
			Pressed = 3;
			Digger->Use();
		}
		if (Pressed == 3) { LookAt(Mirrors[Which].GetGlass()); }
		ShootAt(4.5f, *FString::Printf(TEXT("lit-%d"), Which + 1));
		if (StepTime > 5) { Check(TEXT("it is lit, and let go"), Light.GetLight().IsLit(Which) && Digger->GetTurned() == INDEX_NONE); Next(TEXT("turned")); }
		break;
	}
	case 8: // from further away
		if (Pressed == 0) { Pressed = 1; Put(FVector(1500, -2000, 110)); }
		LookAt(FVector(6, -12, 2));
		ShootAt(2, TEXT("from-camp"));
		if (StepTime > 2.5f && Pressed == 1) { Pressed = 2; Put(World(FVector(3, 6, -12.4))); }
		if (Pressed == 2 && StepTime > 3.5f) { LookAt(FVector(-6, 6, -13)); }
		ShootAt(5, TEXT("in-the-tunnel"));
		if (StepTime > 5.5f)
		{
			UE_LOG(LogKrater, Display, TEXT("KraterDemo: the light comes %.1f m deep in %d pieces"), Light.GetLight().GetDepth(), Light.GetLight().Rays.Num());
			Check(TEXT("round two corners"), Light.GetLight().GetDepth() > 18);
			Step = Over;
		}
		break;
	}
#endif
}

void AKraterDemo::PlayLid()
{
#if UE_WITH_CHEAT_MANAGER
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const auto Check = [](const TCHAR* What, bool bRight) { UE_LOG(LogKrater, Display, TEXT("KraterDemo: %s: %s"), What, bRight ? TEXT("right") : TEXT("WRONG")); };
	const double Now = Crew.GetServerWorldTimeSeconds(), Opens = Crew.Seal.GetOpening(Now, Tune);
	const float Away = AKraterLid::GetHinge(Tune).Rotation().Yaw + 180; // where the giant is
	const FVector Seen(3400, -1400, 110);
	const auto ShootWhen = [&](double Seconds, const TCHAR* Name) { if (Opens > Seconds) { ShootAt(StepTime - 0.01f, Name); } };
	switch (Step)
	{
	case 0:
		if (Pressed == 0 && StepTime > 3)
		{
			Pressed = 1;
			float Hour = 11;
			FParse::Value(FCommandLine::Get(), TEXT("KraterHour="), Hour);
			CastChecked<UKraterCheats>(GetWorld()->GetFirstPlayerController()->CheatManager)->Use(EKraterCheat::Sky);
			Crew.DayStart = FKraterDay::Until(Hour, Tune) - Crew.GetServerWorldTimeSeconds();
			Crew.Seal.Since += 9; // the lines have only just begun to run over the land
		}
		if (Pressed == 1 && StepTime > 4) { Check(TEXT("the seal is awake"), Crew.Seal.State == FKraterSealWork::Lit); Next(TEXT("cheat")); }
		break;
	case 1: // over the land
		if (Pressed == 0) { Pressed = 1; Digger->GetCharacterMovement()->SetMovementMode(MOVE_Flying); }
		Put(FVector(4000, -3000, 1500));
		Look(130, -22);
		if (Opens > -10) { ShootAt(0, TEXT("land-1")); }
		if (Opens > -6.3) { Next(TEXT("land")); }
		break;
	case 2: // up the sky
		if (Pressed == 0) { Pressed = 1; Put(Seen); Digger->GetCharacterMovement()->SetMovementMode(MOVE_Walking); }
		Look(Away, 22);
		if (Opens > -2.5) { ShootAt(0, TEXT("rises")); }
		if (Opens > -0.3) { Next(TEXT("rises")); }
		break;
	case 3: case 4: case 5: case 6: case 7: // it opens
	{
		const double Shares[] = { 0.18, 0.42, 0.54, 0.68, 1.12 };
		Look(Away, Step < 7 ? 26 : 34);
		if (Opens > Shares[Step - 3] * Tune.SkyOpens - 0.4) { ShootAt(0, *FString::Printf(TEXT("opens-%d"), Step - 2)); }
		if (Opens > Shares[Step - 3] * Tune.SkyOpens) { Next(TEXT("opens")); }
		break;
	}
	case 8: // all round, from the camp and from the pit
		if (StepTime < 2) { Put(FVector(0, -900, 110)); Look(-90, 8); }
		else if (StepTime < 4) { Look(Tune.MoonHeading, 20); }
		else if (StepTime < 11) { Look(Away, 44); }
		else { Put(FVector(4300, 100, 110)); Look(170, 2); }
		ShootAt(1.5f, TEXT("camp"));
		ShootAt(3.5f, TEXT("star"));
		ShootAt(5.5f, TEXT("up-1")); // four moments of one bite
		ShootAt(7, TEXT("up-2"));
		ShootAt(8.5f, TEXT("up-3"));
		ShootAt(10, TEXT("up-4"));
		ShootAt(12.5f, TEXT("land-2"));
		if (StepTime > 13)
		{
			const AKraterLid* Lid = Cast<AKraterLid>(UGameplayStatics::GetActorOfClass(this, AKraterLid::StaticClass()));
			Check(TEXT("the giant is there"), Lid && Lid->IsGiantSeen());
			Next(TEXT("round"));
		}
		break;
	case 9: // from the bottom, over the seal
		if (Pressed == 0) { Pressed = 1; Digger->PutAt(Digger->GetGround()->GetActorTransform().TransformPosition((Crew.Seal.Way[0] + FVector(0, -1, 1.4)) * 100), FRotator(80, Away, 0)); }
		Look(Away, 80);
		ShootAt(2, TEXT("from-the-seal"));
		if (StepTime > 2.5f) { Step = Over; }
		break;
	}
#endif
}

void AKraterDemo::PlaySmallWorld()
{
#if UE_WITH_CHEAT_MANAGER
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const bool bHost = Crew.HasAuthority(), bCoop = FParse::Param(FCommandLine::Get(), TEXT("KraterCoop")), bGives = bHost != bCoop; // with two, the friend gives it and the host looks on
	const auto Check = [bHost](const TCHAR* What, bool bRight) { UE_LOG(LogKrater, Display, TEXT("KraterDemo: %s, %s: %s"), bHost ? TEXT("host") : TEXT("friend"), What, bRight ? TEXT("right") : TEXT("WRONG")); };
	const double Now = Crew.GetServerWorldTimeSeconds(), Passed = Crew.Giant.GetPassed(Now);
	TArray<AKraterDigger*> People;
	for (TActorIterator<AKraterDigger> It(GetWorld()); It; ++It) { People.Add(*It); }
	const FVector Seat = AKraterCore::GetSeat();
	const auto LookTo = [&](const FVector& Target) { const FRotator Way = (Target - Digger->GetPawnViewLocation()).Rotation(); Look(Way.Yaw, Way.Pitch); };
	const auto Watch = [&](const FVector& From, const FVector& At, float Wide)
	{
		Lens = Lens ? Lens.Get() : GetWorld()->SpawnActor<ACameraActor>();
		Lens->GetCameraComponent()->bConstrainAspectRatio = false;
		Lens->GetCameraComponent()->SetFieldOfView(Wide);
		Lens->SetActorLocationAndRotation(From, (At - From).Rotation());
		GetWorld()->GetFirstPlayerController()->SetViewTarget(Lens);
	};
	const FVector Landing = Digger->GetCore() ? Digger->GetCore()->GetSmallLanding() : Seat;
	switch (Step)
	{
	case 0:
		if (bHost && Pressed == 0 && StepTime > 2 && (!bCoop || People.Num() > 1))
		{
			Pressed = 1;
			float Hour = 13;
			FParse::Value(FCommandLine::Get(), TEXT("KraterHour="), Hour);
			Crew.DayStart = FKraterDay::Until(Hour, Tune) - Now;
			for (int32 N = 0; N < 6; N++) // something to see in the small world
			{
				Digger->GetGround()->Dig({ FVector(-3 + N * 1.5, 2 - N, -1.5 * N), 6, EKraterLayer::VoidGlass }, true);
			}
			CastChecked<UKraterCheats>(GetWorld()->GetFirstPlayerController()->CheatManager)->Use(EKraterCheat::SmallWorld);
			for (AKraterDigger* One : People)
			{
				double Turn = 0, Far = 105; // where the giver stands: degrees from the front, and centimetres
				FParse::Value(FCommandLine::Get(), TEXT("KraterTurn="), Turn);
				FParse::Value(FCommandLine::Get(), TEXT("KraterFar="), Far);
				if ((One == Digger) == bGives) { One->PutAt(Seat + FRotator(0, 90 + Turn, 0).Vector() * Far, FRotator(-40, Turn - 90, 0)); }
				else { One->PutAt(Seat + FVector(190, 150, 0), FRotator(-20, -130, 0)); }
			}
		}
		if (Crew.Giant.HasCrystal() && Crew.Core.State == FKraterCoreWork::Stands) { Next(TEXT("before it")); }
		break;
	case 1:
		LookTo(bGives ? Seat + FVector(0, 6, -6) : Seat + FVector(0, 30, 20));
		ShootAt(5, TEXT("before"));
		if (bGives && StepTime > 5.5f)
		{
			Check(TEXT("the crystal can be given"), Digger->IsAtSmallWorld());
			Digger->Use();
			Next(TEXT("gives"));
		}
		else if (!bGives && Passed >= 0) { Next(TEXT("sees it given")); }
		break;
	case 2:
	{
		if (Passed < 0) { if (StepTime > 4) { Check(TEXT("it is given"), false); Step = Over; } break; }
		const struct { double At; const TCHAR* Name; } Shots[] = { { 0.45, TEXT("hand-1") }, { 0.95, TEXT("hand-2") }, { 1.38, TEXT("falls") }, { 1.75, TEXT("lands") }, { 2.3, TEXT("hand-3") }, { 3.3, TEXT("fire") }, { 4.3, TEXT("near") }, { 5.55, TEXT("nods") } };
		LookTo(bGives ? Seat + FVector(0, 6, -6) : Seat + FVector(0, 30, 20));
		if (Pressed < UE_ARRAY_COUNT(Shots) && Passed > Shots[Pressed].At) { ShotTime = -1; ShootAt(StepTime - 0.001f, Shots[Pressed++].Name); }
		if (bGives && Passed > 3.6 && Passed < 6.1) { Watch(Digger->GetPawnViewLocation(), Seat + FVector(0, 6, -6), 42); }
		if (!bGives && Passed > 0.05 && Passed < 6.1) { Watch(Seat + (Passed < 1.2 ? FVector(95, 50, 45) : FVector(-95, 60, 50)), Seat + FVector(0, 40, 22), 60); } // the giver's hand, from both sides
		if (Passed > 6.2)
		{
			Check(TEXT("the small furnace burns"), Crew.Giant.GetSmallFire(Now) == 1);
			Next(TEXT("given"));
		}
		break;
	}
	case 3: // the giant, with the player's own eyes, who turn round to it
		if (StepTime < 10)
		{
			GetWorld()->GetFirstPlayerController()->SetViewTarget(Digger);
			LookTo(Crew.Giant.GetPose(Now, Tune).Head * 100 - FVector(0, 0, 12000));
		}
		ShootAt(2, TEXT("giant-1"));
		ShootAt(5.9f, TEXT("giant-2"));
		ShootAt(9.4f, TEXT("giant-3"));
		if (Pressed != -1 && StepTime > 9.2f)
		{
			Pressed = -1;
			Check(TEXT("the giant looks up"), Crew.Giant.GetPose(Now, Tune).Wonders > 0.9 && Crew.Giant.GetPose(Now, Tune).Stuck == 1 && Crew.Giant.GetSmallGaze(Now) == 0);
		}
		if (StepTime > 10) { Watch(Seat + FVector(4, 52, 44), Seat + FVector(0, 4, -4), 60); }
		ShootAt(10.6f, TEXT("after"));
		if (StepTime > 11) { Watch(Seat + FVector(10, 20, 22), Seat + FVector(0, -24, 0), 30); }
		ShootAt(11.6f, TEXT("furnace"));
		if (StepTime > 12)
		{
			GetWorld()->GetFirstPlayerController()->SetViewTarget(Digger);
			Next(TEXT("looks up"));
		}
		break;
	case 4: // the end of the story while the giant looks up, and then it comes to watch
	{
		const double Told = Crew.Giant.GetOver(Now, Tune);
		LookTo(Crew.Giant.GetPose(Now, Tune).Head * 100 - FVector(0, 0, 12000));
		const struct { double At; const TCHAR* Name; } Ends[] = { { 2, TEXT("end-1") }, { 4.6, TEXT("end-2") }, { 8, TEXT("end-3") }, { 13.5, TEXT("end-4") }, { 19.5, TEXT("end-5") }, { 26, TEXT("end-6") } };
		if (Pressed < UE_ARRAY_COUNT(Ends) && Told > Ends[Pressed].At)
		{
			if (Pressed == 2) { Check(TEXT("it waits for the card"), Crew.Giant.GetPose(Now, Tune).Wonders == 1); }
			ShotTime = -1;
			ShootAt(StepTime - 0.001f, Ends[Pressed++].Name);
		}
		Hold(EKeys::Enter, Told > 9.5 && Told < 9.8);
		if (Told > (bGives ? 27 : 32)) // the friend leaves first
		{
			Check(TEXT("the giant watches from near"), Crew.Giant.State == FKraterGiantWork::Watches && Crew.Giant.GetPose(Now, Tune).Near == 1);
			Next(TEXT("the end"));
			Step = Over;
		}
		break;
	}
	}
#endif
}

void AKraterDemo::PlayGift()
{
#if UE_WITH_CHEAT_MANAGER
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const bool bHost = Crew.HasAuthority(), bCoop = FParse::Param(FCommandLine::Get(), TEXT("KraterCoop")), bTakes = bHost != bCoop; // with two, the host holds the mirror and the friend takes the crystal
	const auto Check = [bHost](const TCHAR* What, bool bRight) { UE_LOG(LogKrater, Display, TEXT("KraterDemo: %s, %s: %s"), bHost ? TEXT("host") : TEXT("friend"), What, bRight ? TEXT("right") : TEXT("WRONG")); };
	TArray<AKraterDigger*> People;
	for (TActorIterator<AKraterDigger> It(GetWorld()); It; ++It) { People.Add(*It); }
	const auto PutAll = [&](const FVector& Place) // side by side
	{
		for (int32 N = 0; bHost && N < People.Num(); N++) { People[N]->PutAt(Place + FVector(0, People[N] == Digger ? 0 : 150, 0), People[N]->GetActorRotation()); }
	};
	const double Now = Crew.GetServerWorldTimeSeconds(), Gone = Now - Crew.Giant.Since, Fall = Crew.Giant.GetFall(Now, Tune);
	const float Away = AKraterLid::GetHinge(Tune).Rotation().Yaw + 180;
	const FVector Landing = Crew.Giant.GetLanding(Tune) * 100, Eye(1800, -800, 110);
	const auto Turned = [&] { return Crew.Gear.Mirrors.IndexOfByPredicate([this](const FKraterMirror& One) { return One.Hand == Digger; }); };
	const auto Once = [&](int32 Bit, bool bWhen, const TCHAR* Name) { if (bWhen && !(Pressed & Bit)) { Pressed |= Bit; ShootAt(StepTime - 0.001f, Name); } };
	const auto LookTo = [&](const FVector& Target) { const FRotator Way = (Target - Digger->GetPawnViewLocation()).Rotation(); Look(Way.Yaw, Way.Pitch); };
	switch (Step)
	{
	case 0: // the sky is open, and a mirror stands in the crater
		if (!bHost) // sees what the host does
		{
			LookTo(Crew.Giant.GetTarget(Now, Tune).Get(FVector(-400, 500, 400)) * 100);
			if (Crew.Giant.State == FKraterGiantWork::Turns) { Step = 1; Next(TEXT("turns")); }
			break;
		}
		if (bCoop && People.Num() < 2) { StepTime = 0; break; }
		if (Pressed == 0 && StepTime > 3)
		{
			Pressed = 1;
			float Hour = 11;
			FParse::Value(FCommandLine::Get(), TEXT("KraterHour="), Hour);
			CastChecked<UKraterCheats>(GetWorld()->GetFirstPlayerController()->CheatManager)->Use(EKraterCheat::Sky);
			Crew.DayStart = FKraterDay::Until(Hour, Tune) - Now;
			Crew.Seal.Since -= 60;
			FKraterMirror& Mirror = Crew.Gear.Mirrors.AddDefaulted_GetRef();
			Mirror.Place = FVector(16.4, -7.2, Digger->GetGround()->GetField().TopAt(16.4, -7.2, 3));
			Mirror.Out = FVector::UpVector;
			Mirror.Way = FVector(-0.4, 0.4, 0.8).GetSafeNormal();
			if (FParse::Param(FCommandLine::Get(), TEXT("KraterInTheWay"))) // machines where the crystal would come down
			{
				for (int32 N = 0; N < 2; N++)
				{
					const FVector There = Crew.Giant.GetLanding(Tune);
					AKraterNest* Nest = GetWorld()->SpawnActor<AKraterNest>();
					Nest->Start(FKraterSite().PlaceNest(There, FVector::ZeroVector).Stand);
					Crew.Nests.Add(Nest);
					Crew.Giant.FindLanding(Crew.GetFloorFeet(), Tune);
				}
				Crew.Giant.Aside = FKraterGiantWork().Aside;
			}
			PutAll(Eye);
		}
		if (Pressed == 1 && FParse::Param(FCommandLine::Get(), TEXT("KraterBent"))) // only what comes when it has seen us
		{
			CastChecked<UKraterCheats>(GetWorld()->GetFirstPlayerController()->CheatManager)->Use(EKraterCheat::Giant);
			Step = 3;
			Pressed = 0;
			break;
		}
		LookTo(FVector(1640, -720, 60));
		if (Pressed == 1 && StepTime > 6) { Digger->Use(); Next(TEXT("mirror")); }
		break;
	case 1: case 2: // the light on its shovel, and then on its face
	{
		const TOptional<FVector> Target = Crew.Giant.GetTarget(Now, Tune);
		if (Step == 1 && Pressed == 0) { Pressed = 1; Check(TEXT("the mirror is in the hand"), Turned() != INDEX_NONE); }
		LookTo((Target ? *Target : Crew.Giant.GetPose(Now, Tune).Head - FVector(0, 0, Gone < 5 ? 330 : 0)) * 100);
		if (Step == 1)
		{
			ShootAt(0.6f, TEXT("shovel"));
			Once(2, Crew.Giant.State == FKraterGiantWork::Turns, TEXT("glint"));
			if (Crew.Giant.State == FKraterGiantWork::Turns && Gone > 0.5) { Next(TEXT("turns")); }
			else if (StepTime > 12) { Check(TEXT("the light on the shovel turns it"), false); Step = Over; }
			break;
		}
		ShootAt(1, TEXT("sticks-1"));
		ShootAt(2, TEXT("sticks-2"));
		ShootAt(3.6f, TEXT("turns-1"));
		ShootAt(6, TEXT("turns-2"));
		ShootAt(8.9f, TEXT("face"));
		if (Crew.Giant.State == FKraterGiantWork::Comes) { Once(2, true, TEXT("sees")); if (Gone > 0.6) { if (bHost) { Digger->Use(); } Check(TEXT("the light on its face shows us"), true); Next(TEXT("sees")); } }
		else if (StepTime > 20) { Check(TEXT("the light on its face shows us"), false); Step = Over; }
		break;
	}
	case 3: // it bends down over the mountains
		if (Pressed == 0) { Pressed = 1; PutAll(FVector(3400, -1400, 110)); }
		Look(Away + 12, 28);
		Once(2, Gone > 3.5, TEXT("comes-1"));
		Once(4, Gone > 5.5, TEXT("comes-2"));
		Once(8, Fall > -2, TEXT("gives"));
		for (int32 N = 0; N < 6; N++) // how the fingers let go
		{
			Once(16 << N, Fall > N * 0.2 - 0.2, *FString::Printf(TEXT("lets-%d"), N));
		}
		if (Fall > 1.1) { Next(TEXT("bent")); }
		break;
	case 4: case 5: // the crystal falls
	{
		const double Shares[] = { 0.4, 0.8 };
		Look(Away + 6, Step == 4 ? 26 : 14);
		if (Fall > Shares[Step - 4] * Tune.CrystalFalls) { ShootAt(0, Step == 4 ? TEXT("falls-1") : TEXT("falls-2")); }
		if (Fall > Shares[Step - 4] * Tune.CrystalFalls + 0.3) { Next(TEXT("falls")); }
		break;
	}
	case 6:
		Look(Away + 6, 8);
		Once(2, Fall > Tune.CrystalFalls + 0.25, TEXT("lands-1"));
		Once(4, Fall > Tune.CrystalFalls + 1.2, TEXT("lands-2"));
		if (Fall > Tune.CrystalFalls + 3) { UE_LOG(LogKrater, Display, TEXT("KraterDemo: %s, the crystal lies at %s"), bHost ? TEXT("host") : TEXT("friend"), *Landing.ToCompactString()); Next(TEXT("lands")); }
		break;
	case 7: // beside it
	{
		const FVector Way = Landing.GetSafeNormal2D();
		if (Pressed == 0) { Pressed = 1; PutAll(Landing - Way * 1900 + FVector(0, 0, 110)); }
		if (Pressed == 3 && StepTime > 3) { Pressed = 2; PutAll(Landing - Way * 620 + FVector(0, 0, 110)); }
		Look(Way.Rotation().Yaw, Pressed == 1 ? 22 : 12);
		if (Pressed == 1 && StepTime > 1) { Check(TEXT("no machine stands where it came down"), !Crew.GetFloorFeet().ContainsByPredicate([&](const FVector& Foot) { return Crew.Giant.Needs(FVector2D(Foot), Foot.Z, Tune); })); Pressed = 3; }
		if (Pressed == 3) { Look(Way.Rotation().Yaw, 22); }
		ShootAt(1.5f, TEXT("stands"));
		ShootAt(4.5f, TEXT("near"));
		if (bTakes && StepTime > 5) { Check(TEXT("it lies in reach"), Digger->IsAtGift()); Digger->Use(); Next(TEXT("take")); }
		if (!bTakes && Crew.Giant.State == FKraterGiantWork::Given) { Check(TEXT("the other one took it"), Crew.Giant.Taker && Crew.Giant.Taker != Digger); Next(TEXT("taken")); }
		if (StepTime > 20) { Check(TEXT("somebody takes it"), false); Step = Over; }
		break;
	}
	case 8:
		Look(Away, 12);
		ShootAt(0.45f, TEXT("takes-1"));
		ShootAt(0.95f, TEXT("takes-2"));
		ShootAt(2, TEXT("has"));
		if (StepTime > 2.5f) { Check(TEXT("the crew has the crystal"), Crew.Giant.State == FKraterGiantWork::Given); PutAll(FVector(3400, -1400, 110)); Next(TEXT("has")); }
		break;
	case 9: // it goes back to its work
		Look(Away, 30);
		ShootAt(2.5f, TEXT("back-1"));
		ShootAt(8, TEXT("back-2"));
		ShootAt(12.4f, TEXT("back-3"));
		ShootAt(13.7f, TEXT("pulls-1"));
		ShootAt(14.5f, TEXT("pulls-2"));
		ShootAt(16.5f, TEXT("digs"));
		if (StepTime > 17) { Check(TEXT("it digs again"), Crew.Giant.GetPose(Now, Tune).bDigs); Step = Over; }
		break;
	}
#endif
}

void AKraterDemo::PlaySeal()
{
#if UE_WITH_CHEAT_MANAGER
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const AKraterGround& Ground = *Digger->GetGround();
	const auto Check = [](const TCHAR* What, bool bRight) { UE_LOG(LogKrater, Display, TEXT("KraterDemo: %s: %s"), What, bRight ? TEXT("right") : TEXT("WRONG")); };
	const auto World = [&Ground](const FVector& Place) { return Ground.GetActorTransform().TransformPosition(Place * 100); };
	const auto LookAt = [&](const FVector& Place) { Digger->GetController()->SetControlRotation((World(Place) - Digger->GetPawnViewLocation()).Rotation()); };
	const auto Cheat = [&](int32 Which) { CastChecked<UKraterCheats>(GetWorld()->GetFirstPlayerController()->CheatManager)->Use(Which); };
	FKraterSealWork& Work = Crew.Seal;
	const FVector Seal = Work.State != FKraterSealWork::Away ? Work.GetPlace(Ground.GetField()) : FVector::ZeroVector;
	switch (Step)
	{
	case 0:
		if (Pressed == 0 && StepTime > 3)
		{
			Pressed = 1;
			Cheat(EKraterCheat::Burst);
			Crew.Star.Since -= 200;
			float Hour = 13;
			FParse::Value(FCommandLine::Get(), TEXT("KraterHour="), Hour);
			Crew.DayStart = FKraterDay::Until(Hour, Tune) - Crew.GetServerWorldTimeSeconds();
		}
		if (StepTime > 6) { Check(TEXT("the seal came with the star"), Work.State == FKraterSealWork::Waits); Next(TEXT("born")); }
		break;
	case 1: // it waits in the dark
		if (Pressed == 0) { Pressed = 1; Digger->PutAt(World(Seal + FVector(0, -2.2, 1.2)), FRotator(-24, 90, 0)); }
		LookAt(Seal + FVector(0, 0.3, 0));
		ShootAt(2.5f, TEXT("waits"));
		if (StepTime > 3) { Next(TEXT("waits")); }
		break;
	case 2: // it wakes
		if (Pressed == 0) { Pressed = 1; Cheat(EKraterCheat::Seal); }
		LookAt(Seal + (StepTime < 7 ? FVector(0, 0.5, 0) : FVector(0, 1.6, 4)));
		ShootAt(1.2f, TEXT("wakes-1"));
		ShootAt(2.2f, TEXT("wakes-2"));
		ShootAt(3.5f, TEXT("wakes-3"));
		ShootAt(5.5f, TEXT("awake"));
		ShootAt(8, TEXT("up"));
		if (StepTime > 8.5f) { Check(TEXT("it woke"), Work.State == FKraterSealWork::Lit); Next(TEXT("wakes")); }
		break;
	case 3: case 4: case 5: // the head of the light, at three places of its way
	{
		const double At = Work.GetLong() * (Step == 3 ? 0.25 : Step == 4 ? 0.55 : 0.85);
		if (Pressed == 0) { Pressed = 1; Digger->GetCharacterMovement()->SetMovementMode(MOVE_Flying); }
		Put(World(Work.GetOnWay(At - 5) + FVector(0, 0.5, -0.8)));
		LookAt(Work.GetOnWay(At + 1));
		if (StepTime < 2) { while (Work.GetFront(Crew.GetServerWorldTimeSeconds(), Tune) > At + 4) { Work.Since += 0.05; } while (Work.GetFront(Crew.GetServerWorldTimeSeconds(), Tune) < At) { Work.Since -= 0.05; } }
		ShootAt(2.2f, *FString::Printf(TEXT("climbs-%d"), Step - 2));
		if (StepTime > 2.7f) { UE_LOG(LogKrater, Display, TEXT("KraterDemo: the eye is %.2f in the ground, the light %.2f"), Ground.GetField().Sample(Ground.ToField(Digger->GetPawnViewLocation())), Ground.GetField().Sample(Work.GetOnWay(At - 5))); Next(TEXT("climbs")); }
		break;
	}
	case 6: // all of it, from above the seal, and where the lines come out
		if (Pressed == 0) { Pressed = 1; Work.Since -= 60; }
		if (StepTime < 3) { Put(World(Seal + FVector(0.6, -0.6, 5))); LookAt(Seal); }
		else { Put(World(Work.Way.Last() + FVector(-1, -5, 1.6))); LookAt(Work.Way.Last() + FVector(-4, 1, -1.2)); }
		ShootAt(2, TEXT("from-over-it"));
		ShootAt(5, TEXT("crater-floor"));
		if (StepTime > 5.5f)
		{
			const AKraterSeal* Shown = Cast<AKraterSeal>(UGameplayStatics::GetActorOfClass(this, AKraterSeal::StaticClass()));
			UE_LOG(LogKrater, Display, TEXT("KraterDemo: the light came %.1f m, its lines have %d points up to %.1f m"), Work.GetLong(), Shown->CountKnots(), Shown->GetTop());
			Check(TEXT("the lines reach the crater floor"), Shown->GetTop() > -1);
			Step = Over;
		}
		break;
	}
#endif
}

/** The place itself from the same spots each time: the camp, the sky and the horizon at several hours, and the ground while it is dug, with the head lamp and without it. */
void AKraterDemo::PlayView()
{
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const struct { const TCHAR* Name; FVector From; double Yaw, Pitch; float Hour; } Views[] = {
		{ TEXT("shelves-locked"), FVector(1378, -3530, 110), -90, 2, 11 }, { TEXT("shelves-winding"), FVector(1378, -3530, 110), -90, 2, 11 }, { TEXT("shelves-some"), FVector(1330, -3590, 110), -78, 0, 11 }, { TEXT("shelves-all-winding"), FVector(1260, -3350, 110), -90, 6, 11 }, { TEXT("shelves-open"), FVector(1378, -3530, 110), -90, 2, 11 }, { TEXT("shelves-near"), FVector(1378, -3630, 110), -90, -8, 11 },
		{ TEXT("camp"), FVector(0, -1100, 160), -90, 4, 11 }, { TEXT("camp-side"), FVector(-1700, -2100, 260), -40, 2, 11 }, { TEXT("behind-furnace"), FVector(700, -2700, 700), -115, -12, 11 },
		{ TEXT("core-stand"), FVector(-1320, -3200, 110), -90, 6, 11 }, { TEXT("mountain"), FVector(-3700, 1500, 110), 155, 8, 11 }, { TEXT("mountain-near"), FVector(3400, 3500, 110), 45, 6, 13 }, { TEXT("start"), FVector(0, -2580, 110), 90, 2, 11 }, { TEXT("sky-east"), FVector(0, 0, 110), 0, 22, 9 }, { TEXT("sky-west"), FVector(0, 0, 110), 180, 22, 13 },
		{ TEXT("sky-noon"), FVector(0, 0, 110), 60, 45, 13 }, { TEXT("edge"), FVector(1500, 1500, 110), 45, -6, 13 }, { TEXT("high"), FVector(-3000, 3000, 1500), -45, -18, 13 }, { TEXT("yard"), FVector(-560, -4220, 130), 40, -4, 11 }, { TEXT("evening"), FVector(1200, -1200, 110), 165, 10, 19 }, { TEXT("altar-night"), FVector(-1510, -3150, 110), -72, 8, 1 }, { TEXT("night"), FVector(1200, -1200, 160), 165, 6, 1 },
		{ TEXT("signs-day"), FVector(300, -2100, 110), -90, 6, 13 }, { TEXT("signs-night"), FVector(300, -2100, 110), -90, 6, 0 }, { TEXT("signs-left"), FVector(-450, -2800, 110), -100, 14, 0 }, { TEXT("signs-right"), FVector(800, -2750, 110), -72, 14, 0 }, { TEXT("signs-seller"), FVector(1550, -3200, 110), -100, 22, 0 }, { TEXT("signs-seller-day"), FVector(1550, -3200, 110), -100, 22, 11 },
		{ TEXT("aurora-camp"), FVector(0, -900, 110), -90, 16, 25 }, { TEXT("aurora-east"), FVector(0, 0, 110), 0, 24, 25 }, { TEXT("aurora-north"), FVector(0, 0, 110), 90, 24, 25 }, { TEXT("aurora-up"), FVector(0, 0, 110), 200, 60, 25 } }; // an hour over 24 is in the first night with northern lights
	constexpr int32 Count = UE_ARRAY_COUNT(Views);
	FString Only; // -KraterOnly=signs shows only the places with that in their names
	if (FParse::Value(FCommandLine::Get(), TEXT("KraterOnly="), Only))
	{
		while (Step < Count && !FString(Views[Step].Name).Contains(Only)) { Step++; }
		if (Step >= Count) { Step = Over; return; }
	}
	if (Step < Count)
	{
		const auto& View = Views[Step];
		const int32 Night = View.Hour < 24 ? 0 : FKraterDay::IsColourful(1) ? 1 : 2;
		Crew.DayStart = Night * (Tune.DayMinutes + Tune.NightMinutes) * 60 + FKraterDay::Until(View.Hour, Tune) - Crew.GetServerWorldTimeSeconds(); // the clock stands still
		Put(View.From);
		Look(View.Yaw, View.Pitch);
		const float Wait = Step == 0 || !Only.IsEmpty() ? 6 : 2;
		if (Step == 1) { for (const int32 Machine : { EKraterMachine::Hoist, EKraterMachine::Bore, EKraterMachine::Gate }) { Crew.Stock.bOpen[Machine] = true; } }
		if (Step == 3) { for (uint8& bOpen : Crew.Stock.bOpen) { bOpen = true; } }
		ShootAt(Wait, View.Name);
		if (StepTime > Wait + 0.8f) { Next(View.Name); }
		return;
	}
	const int32 Deep = (Step - Count) / 2;
	constexpr double Depths[] = { 1.5, 9, 21, 33 };
	if (Deep >= UE_ARRAY_COUNT(Depths)) // up as far as the jetpack lifts, and out as far as anybody walks
	{
		const FVector Here = Digger->GetActorLocation();
		if (Pressed == 0) { Pressed = 1; Put(FVector(3400, 1500, 110)); }
		const bool bFlies = StepTime < 9;
		Hold(EKeys::SpaceBar, bFlies && FMath::Fmod(StepTime, 4.5f) > 0.3f);
		Look(27, bFlies ? 4 : -4);
		if (!bFlies || StepTime > 5) { Walk(FVector(9400, 4900, 0)); }
		ShootAt(4.8f, TEXT("ceiling"));
		if (StepTime > 6) { ShootAt(8.8f, TEXT("border-in-the-air")); }
		if (StepTime > 10) { ShootAt(14, TEXT("border")); }
		if (StepTime > 14.5f)
		{
			UE_LOG(LogKrater, Display, TEXT("KraterDemo: nobody gets out, %.1f m from the middle and %.1f m high: %s"), Here.Size2D() / 100, Highest / 100, Here.Size2D() / 100 < Tune.BorderRadius && Highest / 100 < Tune.JetCeiling + 0.3 && Highest / 100 > Tune.JetCeiling - 1.5 ? TEXT("right") : TEXT("WRONG"));
			Step = Over;
		}
		Highest = FMath::Max(Highest, Here.Z);
		return;
	}
	const bool bDark = (Step - Count) % 2 == 1;
	const FString Name = FString::Printf(TEXT("dug-%.0f-%s"), Depths[Deep], bDark ? TEXT("lamp-off") : TEXT("lamp-on"));
	if (StepTime < 0.1f && Step == Count) { Crew.DayStart = FKraterDay::Until(13, Tune) - Crew.GetServerWorldTimeSeconds(); }
	if (Pressed == 0 && !bDark)
	{
		Pressed = 1;
		FRandomStream Random(Deep);
		for (double Z = 0; Z > -Depths[Deep]; Z -= 0.5) // a shaft with a cave at its end, bitten out as a player would
		{
			for (int32 N = 0; N < (Z < -Depths[Deep] + 2.5 ? 14 : 4); N++)
			{
				const double Wide = Z < -Depths[Deep] + 2.5 ? 3 : 0.8;
				Digger->GetGround()->Dig({ FVector(-6 + 7 * Deep + Random.FRandRange(-Wide, Wide), 4 + Random.FRandRange(-Wide, Wide), Z), 0.9f, EKraterLayer::VoidGlass });
			}
		}
		Put(FVector(-600 + 700 * Deep, 400, -Depths[Deep] * 100 + 120));
	}
	Look(35, StepTime < 3.2f ? -28 : -70);
	Hold(EKeys::T, StepTime < 0.2f && bDark);
	ShootAt(2.5f, *(Name + TEXT("-wall")));
	if (StepTime > 3.3f) { ShootAt(4.4f, *(Name + TEXT("-floor"))); }
	if (StepTime > 5)
	{
		Hold(EKeys::T, bDark && StepTime < 5.2f); // on again
		if (StepTime > 5.4f)
		{
			Pressed = bDark ? 0 : Pressed;
			Next(*Name);
		}
	}
}

/** Lays a belt to a hoist round the corner, builds another hoist over it and one where there is no belt, and takes them down again. */
void AKraterDemo::PlayBelt()
{
	AKraterGameState* Crew = GetWorld()->GetGameStateChecked<AKraterGameState>();
	const FKraterBeltLine& Line = Crew->Belt.Lines[0];
	const auto LookAt = [this](const FVector& Place)
	{
		const FRotator View = (Place - Digger->GetPawnViewLocation()).Rotation();
		Look(View.Yaw, View.Pitch);
	};
	const auto Fill = [Crew](int32 Hoist, float Soil, float Sand, float Crystals)
	{
		FKraterLoad Load = { Soil + Sand, (Soil + Sand) * 0.2 };
		Load.Ground[EKraterLayer::Dust] = Soil;
		Load.Ground[EKraterLayer::Clay] = Sand;
		Load.Crystals[0] = Load.Crystals[2] = Crystals / 2;
		Crew->Hoists[Hoist]->GetHopper().Add(Load);
	};
	switch (Step)
	{
	case 0:
		Put(FVector(1260, -3640, 110));
		Look(-90, 0);
		if (StepTime > 5) { Next(TEXT("at the seller")); }
		break;
	case 1: // a hoist, and the belt that shows up below it: the last press finds no use for another
		Hold(EKeys::E, StepTime > 0.4f && StepTime < 0.6f);
		Press({ EKeys::Down, EKeys::Enter, EKeys::Enter, EKeys::Left, EKeys::Up, EKeys::Enter, EKeys::Enter, EKeys::Enter, EKeys::Left, EKeys::Down, EKeys::Enter, EKeys::Enter, EKeys::Enter }, 1.6f); // no belt before there is a hoist
		ShootAt(2.2f, TEXT("hoist-first"));
		ShootAt(3.55f, TEXT("hoist"));
		ShootAt(5.2f, TEXT("bought"));
		if (StepTime > 5.6f) { Next(TEXT("buy a hoist and a belt")); }
		break;
	case 2:
		Press({ EKeys::Enter, EKeys::E }, 0.3f);
		if (StepTime > 1.6f) { Next(Digger->GetBuilder().GetInHand() == EKraterMachine::Hoist && Crew->Stock.Held[EKraterMachine::Belt] == 1 ? TEXT("one of each, the hoist in hand") : TEXT("WRONG THINGS IN HAND")); Put(FVector(3520, -900, 110)); }
		break;
	case 3:
		LookAt(FVector(3100, -900, 0));
		ShootAt(1, TEXT("far-hoist"));
		Hold(EKeys::LeftMouseButton, StepTime > 1.6f && StepTime < 1.8f);
		if (StepTime > 2.2f) { Next(Crew->GetHoppersWithoutBelt() == 1 ? TEXT("a hoist without a belt") : TEXT("NOT BUILT")); Put(FVector(1500, -3650, 110)); }
		break;
	case 4:
		LookAt(StepTime < 3 ? FVector(2700, -3000, 60) : FVector(3100, -800, 40));
		if (StepTime > 3) { Put(FVector(3360, -560, 110)); }
		Hold(EKeys::Four, StepTime > 0.2f && StepTime < 0.4f);
		ShootAt(1.4f, TEXT("preview"));
		Hold(EKeys::LeftMouseButton, StepTime > 2 && StepTime < 2.2f);
		ShootAt(2.8f, TEXT("laid"));
		ShootAt(4, TEXT("end"));
		if (StepTime > 4.4f) { Next(Crew->GetHoppersWithoutBelt() == 0 && Line.Ends.Num() == 1 ? TEXT("belt laid") : TEXT("NO BELT")); Fill(0, 500, 220, 14); Put(FVector(2780, -1230, 110)); }
		break;
	case 5: // the piles from the hopper to the fire
		if (StepTime < 5) { LookAt(FVector(3100, -930, 60)); }
		else if (StepTime < 13) { Put(FVector(2840, -2650, 110)); LookAt(FVector(3080, -3060, 40)); }
		else if (StepTime < 21) { Put(FVector(2060, -2910, 110)); LookAt(FVector(1700, -3100, 40)); }
		else if (StepTime < 33) { Put(FVector(560, -2730, 110)); LookAt(FVector(330, -3100, 70)); }
		else { Put(FVector(380, -3400, 110)); LookAt(FVector(250, -3100, 70)); }
		ShootAt(4, TEXT("under-the-hopper"));
		ShootAt(12.4f, TEXT("corner"));
		ShootAt(20.5f, TEXT("close"));
		ShootAt(32, TEXT("into-the-fire"));
		ShootAt(34, TEXT("behind"));
		if (StepTime > 34.5f) { Next(TEXT("the belt runs")); Put(FVector(1500, -3480, 110)); Crew->Stock.Held[EKraterMachine::Hoist] = 2; Crew->Stock.Owned[EKraterMachine::Hoist] = 3; }
		break;
	case 6: // over the belt
		LookAt(FVector(1500, -3100, 0));
		Hold(EKeys::Four, StepTime > 0.2f && StepTime < 0.4f);
		ShootAt(1.2f, TEXT("second-hoist"));
		Hold(EKeys::LeftMouseButton, StepTime > 1.8f && StepTime < 2);
		if (StepTime > 2.4f) { Next(Crew->Hoists.Num() == 2 && Crew->GetHoppersWithoutBelt() == 0 && Line.Ends.Num() == 1 ? TEXT("a second hoist on the same belt") : TEXT("THE SECOND HOIST HAS NO BELT")); Fill(0, 100, 260, 6); Fill(1, 300, 0, 0); Put(FVector(1250, -3410, 110)); }
		break;
	case 7:
		LookAt(FVector(1560, -3100, 50));
		if (StepTime > 9) { Put(FVector(1060, -3305, 110)); LookAt(FVector(1080, -3100, 40)); }
		ShootAt(8.5f, TEXT("two-hoists"));
		ShootAt(12, TEXT("piles"));
		if (StepTime > 12.4f) { Next(TEXT("both on one belt")); Put(FVector(-1200, -3480, 110)); }
		break;
	case 8: // where there is none
		LookAt(FVector(-1200, -3100, 0));
		Hold(EKeys::Four, StepTime > 0.2f && StepTime < 0.4f);
		ShootAt(1.2f, TEXT("third-hoist"));
		Hold(EKeys::LeftMouseButton, StepTime > 1.8f && StepTime < 2);
		if (StepTime > 2.4f) { Next(Crew->Hoists.Num() == 3 && Crew->GetHoppersWithoutBelt() == 1 && Crew->HasUseForBelt() ? TEXT("the third one needs a belt") : TEXT("THE THIRD ONE NEEDS NONE")); Put(FVector(-1200, -3290, 110)); }
		break;
	case 9:
		LookAt(FVector(-1200, -3100, 60));
		ShootAt(1, TEXT("no-belt"));
		if (StepTime > 1.4f) { Next(TEXT("look at its hopper")); Put(FVector(800, -3350, 110)); }
		break;
	case 10: // over the belt on foot
		Look(90, -20);
		Walk(FVector(800, -2780, 0));
		ShootAt(0.45f, TEXT("across"));
		if (StepTime > 2.5f) { Next(Digger->GetActorLocation().Y > -2560 ? TEXT("walked across the belt") : TEXT("CAUGHT ON THE BELT")); Put(FVector(-1200, -3290, 110)); }
		break;
	case 11: // down again: the one without a belt, the one that is served with the other, and the last
		LookAt(StepTime < 1 ? FVector(-1200, -3100, 60) : StepTime < 2 ? FVector(1500, -3100, 60) : FVector(3100, -900, 60));
		if (StepTime > 1 && StepTime < 2) { Put(FVector(1500, -3290, 110)); }
		if (StepTime > 2) { Put(FVector(3290, -900, 110)); }
		Hold(EKeys::X, FMath::Fmod(StepTime, 1.f) > 0.4f && FMath::Fmod(StepTime, 1.f) < 0.6f && StepTime < 3);
		ShootAt(1.9f, TEXT("still-laid"));
		if (StepTime > 3.4f) { Next(Crew->Hoists.IsEmpty() && Line.Ends.IsEmpty() && Crew->Stock.Held[EKraterMachine::Belt] == 1 ? TEXT("all down, the belt is back") : TEXT("NOT ALL DOWN")); Put(FVector(1260, -3640, 110)); }
		break;
	case 12:
		Look(-90, 0);
		Hold(EKeys::E, StepTime > 0.4f && StepTime < 0.6f);
		ShootAt(1.8f, TEXT("shop"));
		if (StepTime > 2.2f) { Next(TEXT("the shop")); }
		break;
	default:
		Step = Over;
	}
}

/** Buys a shaker, stands it in a pit, digs beside it before and after it strikes, digs it down a step and takes it away. */
void AKraterDemo::PlayShaker()
{
	AKraterGameState* Crew = GetWorld()->GetGameStateChecked<AKraterGameState>();
	const AKraterShaker* Shaker = Crew->Shakers.IsEmpty() ? nullptr : Crew->Shakers[0].Get();
	AKraterGround* Ground = Digger->GetGround();
	const auto LookAt = [this](const FVector& Place)
	{
		const FRotator View = (Place - Digger->GetPawnViewLocation()).Rotation();
		Look(View.Yaw, View.Pitch);
	};
	const auto Floor = [Ground](double X, double Y) { return FVector(X, Y, Ground->GetField().TopAt(X, Y)) * 100; };
	switch (Step)
	{
	case 0:
		Put(FVector(1260, -3640, 110));
		Look(-90, 0);
		if (StepTime > 5) { Next(TEXT("at the seller")); }
		break;
	case 1: // its page, the lock, and one of them
		Hold(EKeys::E, StepTime > 0.4f && StepTime < 0.6f);
		Press({ EKeys::Down, EKeys::Down, EKeys::Enter, EKeys::Enter, EKeys::Enter, EKeys::E }, 1.6f);
		ShootAt(2.05f, TEXT("listed"));
		ShootAt(2.8f, TEXT("bought"));
		if (StepTime > 4)
		{
			Next(Digger->GetBuilder().GetInHand() == EKraterMachine::Shaker && Crew->Stock.Held[EKraterMachine::Shaker] == 1 ? TEXT("a shaker in hand") : TEXT("NO SHAKER IN HAND"));
			for (double Y = -6; Y <= 6; Y += 1.5) // a wide shallow pit down to the clay
			{
				for (double X = -6; X <= 6; X += 1.5)
				{
					Ground->Dig({ FVector(X, Y, -0.4), 2.2f, EKraterLayer::Clay });
				}
			}
			Put(Floor(0, -4.6) + FVector(0, 0, 110));
		}
		break;
	case 2: // where it can stand and where it cannot
		LookAt(StepTime < 1.6f ? Floor(0, 0) : Floor(8.2, 0) + FVector(0, 0, -120));
		ShootAt(1.4f, TEXT("preview"));
		ShootAt(2.6f, TEXT("steep"));
		if (StepTime > 2.8f) { LookAt(Floor(0, 0)); }
		Hold(EKeys::LeftMouseButton, StepTime > 3.2f && StepTime < 3.4f);
		if (StepTime > 3.8f) { Next(Crew->Shakers.Num() == 1 && Crew->Stock.Held[EKraterMachine::Shaker] == 0 ? TEXT("it stands") : TEXT("NOT BUILT")); }
		break;
	case 3: // digging firm ground beside it while it winds up
		LookAt(Floor(1.7, -3.4));
		Hold(EKeys::LeftMouseButton, StepTime > 0.5f && StepTime < 3.5f);
		if (StepTime > 4) { Next(TEXT("three seconds in firm ground")); Put(Floor(-1.4, -5) + FVector(0, 0, 110)); }
		break;
	case 4: // up to the strike, and what it leaves
		LookAt(Shaker->GetActorLocation() + FVector(0, 0, 110));
		if (!Shaker->GetWork().bWaits && Shaker->GetWork().Weight > 0.55 && Pressed == 0) { Pressed = 1; ShotTime = -1; ShootAt(0, TEXT("winds")); }
		if (Shaker->GetWork().bFalls && Pressed == 1) { Pressed = 2; Poured = StepTime; }
		if (Pressed == 2) { ShootAt(Poured + 0.45f, TEXT("strikes")); ShootAt(Poured + 4, TEXT("struck")); }
		if (Pressed == 2 && StepTime > Poured + 5) { Next(Ground->GetField().IsLoose(FVector(-1.4, 0, Shaker->GetStand().Foot.Z - 0.6)) ? TEXT("it struck") : TEXT("STILL FIRM")); Put(Floor(-2.4, -3.5) + FVector(0, 0, 110)); }
		break;
	case 5: // as far away as the firm ground was
		LookAt(Floor(-0.7, -2.3));
		ShootAt(0.4f, TEXT("cracks"));
		Hold(EKeys::LeftMouseButton, StepTime > 0.5f && StepTime < 3.5f);
		ShootAt(3.7f, TEXT("dug-loose"));
		if (StepTime > 4) { Next(TEXT("three seconds in loose ground")); Put(Floor(-1.4, -5) + FVector(0, 0, 110)); }
		break;
	case 6: // the ground under it goes, and it comes down
		LookAt(Shaker->GetActorLocation() + FVector(0, 0, 110));
		if (Pressed == 0 && StepTime > 1)
		{
			Pressed = 1;
			Poured = Shaker->GetActorLocation().Z;
			for (int32 N = 0; N < 9; N++)
			{
				Ground->Dig({ Shaker->GetStand().Foot + FVector(N % 3 - 1, N / 3 - 1, -0.1), 1.3f, EKraterLayer::Clay });
			}
		}
		ShootAt(4, TEXT("lower"));
		if (StepTime > 4.4f) { Next(Shaker->GetActorLocation().Z < Poured - 60 ? TEXT("it came down with the ground") : TEXT("IT HANGS IN THE AIR")); }
		break;
	case 7: // into it on foot, which must not lift or trap the digger
		Walk(Shaker->GetActorLocation());
		if (StepTime > 2.5f) { Next(FVector::Dist2D(Digger->GetActorLocation(), Shaker->GetActorLocation()) > 80 ? TEXT("walked against it") : TEXT("INSIDE THE SHAKER")); }
		break;
	case 8:
		LookAt(Shaker ? Shaker->GetActorLocation() + FVector(0, 0, 120) : Digger->GetActorLocation() + FVector(0, 300, 0));
		ShootAt(0.8f, TEXT("prompt"));
		Hold(EKeys::X, StepTime > 1.2f && StepTime < 1.4f);
		if (StepTime > 1.8f) { Next(!Shaker && Crew->Stock.Held[EKraterMachine::Shaker] == 1 ? TEXT("taken down") : TEXT("NOT TAKEN DOWN")); }
		break;
	default:
		Step = Over;
	}
}

/** A drill alone, with a shaker on its deck, and under a hoist's bucket. Play it with -ini:...StartMoney=5000 and a short ShakerWind. */
void AKraterDemo::PlayBore()
{
	AKraterGameState* Crew = GetWorld()->GetGameStateChecked<AKraterGameState>();
	AKraterBore* Bore = Crew->Bores.IsEmpty() ? nullptr : Crew->Bores[0].Get();
	const AKraterShaker* Shaker = Crew->Shakers.IsEmpty() ? nullptr : Crew->Shakers[0].Get();
	AKraterGround* Ground = Digger->GetGround();
	const auto LookAt = [this](const FVector& Place)
	{
		const FRotator View = (Place - Digger->GetPawnViewLocation()).Rotation();
		Look(View.Yaw, View.Pitch);
	};
	const auto Floor = [Ground](double X, double Y) { return FVector(X, Y, Ground->GetField().TopAt(X, Y)) * 100; };
	const auto Dug = [&](float From, float To, const TCHAR* Where) // the kilos it cuts between two moments, and how far it sinks
	{
		if (StepTime > From && Pressed == 0) { Pressed = 1; Bore->GetLoad() = FKraterLoad(); Poured = Bore->GetStand().Foot.Z; }
		if (StepTime > To && Pressed == 1)
		{
			Pressed = 2;
			UE_LOG(LogKrater, Display, TEXT("KraterDemo: %.1f kg a second in %s ground, %.2f m deeper in %.0f s"), Bore->GetLoad().Kg / (To - From), Where, Poured - Bore->GetStand().Foot.Z, To - From);
		}
	};
	switch (Step)
	{
	case 0:
		Put(FVector(1260, -3640, 110));
		Look(-90, 0);
		if (StepTime > 5) { Next(TEXT("at the seller")); }
		break;
	case 1: // its page, the lock, and one of them
		Hold(EKeys::E, StepTime > 0.4f && StepTime < 0.6f);
		Press({ EKeys::Down, EKeys::Down, EKeys::Down, EKeys::Enter, EKeys::Enter, EKeys::Enter, EKeys::E }, 1.6f);
		ShootAt(2.3f, TEXT("listed"));
		ShootAt(3.05f, TEXT("bought"));
		if (StepTime > 4.2f)
		{
			Next(Digger->GetBuilder().GetInHand() == EKraterMachine::Bore && Crew->Stock.Held[EKraterMachine::Bore] == 1 ? TEXT("a drill in hand") : TEXT("NO DRILL IN HAND"));
			for (double Y = -6; Y <= 6; Y += 1.5) // a wide shallow pit down to the clay
			{
				for (double X = -6; X <= 6; X += 1.5)
				{
					Ground->Dig({ FVector(X, Y, -0.4), 2.2f, EKraterLayer::Clay });
				}
			}
			Put(Floor(0, -4.8) + FVector(0, 0, 110));
		}
		break;
	case 2:
		LookAt(Floor(0, 0));
		ShootAt(1.4f, TEXT("preview"));
		Hold(EKeys::LeftMouseButton, StepTime > 2.2f && StepTime < 2.4f);
		if (StepTime > 3) { Next(Bore && Crew->Stock.Held[EKraterMachine::Bore] == 0 ? TEXT("it stands") : TEXT("NOT BUILT")); }
		break;
	case 3: // by itself in firm ground
		LookAt(Bore->GetActorLocation() + FVector(0, 0, 90));
		Dug(2, 27, TEXT("firm"));
		ShootAt(13.4f, TEXT("cuts")); ShootAt(17, TEXT("cuts-on")); ShootAt(26, TEXT("sinks"));
		if (StepTime > 28) { Next(Bore->GetLoad().Kg > 15 ? TEXT("it digs by itself") : TEXT("IT DOES NOT DIG")); }
		break;
	case 4: // its load into the bag
		if (StepTime < 0.2f) { Put(Bore->GetActorLocation() + FVector(-30, -160, 100)); }
		LookAt(Bore->GetActorLocation() + FVector(0, 0, 150));
		ShootAt(1, TEXT("prompt"));
		Hold(EKeys::E, StepTime > 1.4f && StepTime < 1.6f);
		if (StepTime > 2.2f) { Next(Digger->GetBag().Kg > 15 ? TEXT("its load is in the bag") : TEXT("NOTHING IN THE BAG")); Crew->Stock.bOpen[EKraterMachine::Shaker] = true; Crew->Stock.Owned[EKraterMachine::Shaker] = Crew->Stock.Held[EKraterMachine::Shaker] = 1; }
		break;
	case 5: // into it on foot, which must not lift or trap the digger
		Walk(Bore->GetActorLocation());
		if (Pressed == 0) { Pressed = 1; Bore->GetLoad().Add({ 200, 60 }); }
		ShootAt(1.6f, TEXT("full"));
		if (StepTime > 2.5f) { Next(FVector::Dist2D(Digger->GetActorLocation(), Bore->GetActorLocation()) > 90 ? TEXT("walked against it") : TEXT("INSIDE THE DRILL")); Put(Floor(0, -4.8) + FVector(0, 0, 110)); }
		break;
	case 6: // a shaker onto its deck
		Hold(EKeys::Four, StepTime > 0.3f && StepTime < 0.5f);
		LookAt(Bore->GetActorLocation() + FVector(0, 0, 160));
		ShootAt(1.6f, TEXT("deck"));
		Hold(EKeys::LeftMouseButton, StepTime > 2.4f && StepTime < 2.6f);
		if (StepTime > 3.2f) { Next(Shaker && Shaker->GetCarrier() == Bore ? TEXT("a shaker on its deck") : TEXT("NO SHAKER ON THE DECK")); }
		break;
	case 7: // after the strike it digs much more
		LookAt(Bore->GetActorLocation() + FVector(0, 0, 200));
		if (Pressed == 0 && StepTime < 60 && !Ground->GetField().IsLoose(Bore->GetStand().Foot - FVector(0, 0, 0.6))) { Bore->GetLoad() = FKraterLoad(); StepTime = FMath::Min(StepTime, 1.f); break; }
		Dug(2, 22, TEXT("loose"));
		ShootAt(3, TEXT("together")); ShootAt(20, TEXT("together-lower"));
		if (StepTime > 23) { Next(Bore->GetLoad().Kg > 40 && Shaker->GetCarrier() == Bore ? TEXT("they dig together") : TEXT("NO FASTER")); }
		break;
	case 8: // the shaker first, then the drill
		if (StepTime < 0.2f) { Put(Bore->GetActorLocation() + FVector(-30, -160, 100)); } // it has not always sunk as deep
		Hold(EKeys::X, (StepTime > 0.6f && StepTime < 0.8f) || (StepTime > 1.6f && StepTime < 1.8f));
		if (StepTime > 1.2f && StepTime < 1.4f && (Shaker || !Bore)) { Pressed = 1; }
		if (StepTime > 2.4f)
		{
			Next(!Bore && Pressed == 0 && Crew->Stock.Held[EKraterMachine::Bore] == 1 ? TEXT("both taken down") : TEXT("NOT TAKEN DOWN"));
			Put(Floor(-6, -5) + FVector(0, 0, 110));
		}
		break;
	case 9: // the other way round: a shaker on the ground, and then a drill under it
		LookAt(StepTime < 4 ? Floor(-6, -0.5) : (Shaker ? Shaker->GetActorLocation() : Floor(-6, -0.5)) + FVector(0, 0, 150));
		Hold(EKeys::Four, (StepTime > 0.3f && StepTime < 0.5f) || (StepTime > 3 && StepTime < 3.2f));
		Hold(EKeys::LeftMouseButton, (StepTime > 2 && StepTime < 2.2f) || (StepTime > 5.4f && StepTime < 5.6f));
		ShootAt(4.6f, TEXT("under-shaker"));
		if (StepTime > 6.4f)
		{
			Next(Bore && Shaker && Shaker->GetCarrier() == Bore ? TEXT("a drill under a shaker") : TEXT("NO DRILL UNDER THE SHAKER"));
			for (AActor* Old : { static_cast<AActor*>(Crew->Shakers.IsEmpty() ? nullptr : Crew->Shakers[0].Get()), static_cast<AActor*>(Bore) })
			{
				if (Old) { Old->Destroy(); }
			}
			Crew->Shakers.Empty();
			Crew->Bores.Empty();
			Crew->Stock.Held[EKraterMachine::Bore] = 1;
			AKraterHoist* Hoist = GetWorld()->SpawnActor<AKraterHoist>();
			Hoist->Start(FKraterHoistSpot::Plan(FVector2D(0, -KraterRing::Half), 0, *GetDefault<UKraterTuning>()));
			Crew->Hoists.Add(Hoist);
			Crew->Stock.Held[EKraterMachine::Shaker] = 0;
			Put(Floor(-1, -9) + FVector(0, 0, 110));
		}
		break;
	case 10: // under the bucket of a hoist
		Hold(EKeys::Four, StepTime > 0.3f && StepTime < 0.5f);
		LookAt(Floor(0.9, -13.6));
		ShootAt(1.6f, TEXT("under-hoist"));
		Hold(EKeys::LeftMouseButton, StepTime > 2.4f && StepTime < 2.6f);
		if (StepTime > 3.2f) { Next(Bore && FVector2D::Distance(FVector2D(Bore->GetStand().Foot), Crew->Hoists[0]->GetSpot().Bucket) < 0.1 ? TEXT("right under the bucket") : TEXT("NOT UNDER THE BUCKET")); }
		break;
	case 11:
		LookAt(Bore->GetActorLocation() + FVector(0, 0, 220));
		if (StepTime < 0.2f) { Bore->GetLoad().Add({ 60, 20 }); Put(Floor(-2.6, -8.6) + FVector(0, 0, 110)); }
		if (Crew->Hoists[0]->GetBucketPlace().Z < Bore->GetActorLocation().Z + 240) { ShootAt(StepTime - 0.01f, TEXT("bucket-on-deck")); }
		if (StepTime > 14) { Next(Crew->Hoists[0]->GetHopper().Kg > 50 ? TEXT("the hoist empties it") : TEXT("NOTHING IN THE HOPPER")); }
		break;
	default:
		Step = Over;
	}
}

void AKraterDemo::PlayMole()
{
	AKraterGameState* Crew = GetWorld()->GetGameStateChecked<AKraterGameState>();
	AKraterMole* Mole = Crew->Moles.IsEmpty() ? nullptr : Crew->Moles[0].Get();
	AKraterGround* Ground = Digger->GetGround();
	const FKraterMoleWork* Work = Mole ? &Mole->GetWork() : nullptr;
	const auto LookAt = [this](const FVector& Place)
	{
		const FRotator View = (Place - Digger->GetPawnViewLocation()).Rotation();
		Look(View.Yaw, View.Pitch);
	};
	const auto Floor = [Ground](double X, double Y) { return FVector(X, Y, Ground->GetField().TopAt(X, Y)) * 100; };
	const auto Inside = [Work](double Behind) { return (Work->At(Behind) + FVector(0, 0, 0.1 - FKraterMoleWork::Half)) * 100 + FVector(0, 0, 100); }; // on foot in its tunnel
	switch (Step)
	{
	case 0:
		Put(FVector(1260, -3640, 110));
		Look(-90, 0);
		if (StepTime > 5) { Next(TEXT("at the seller")); }
		break;
	case 1: // its page, the lock, and one of them
		Hold(EKeys::E, StepTime > 0.4f && StepTime < 0.6f);
		Press({ EKeys::Down, EKeys::Down, EKeys::Down, EKeys::Down, EKeys::Enter, EKeys::Enter, EKeys::Enter, EKeys::E }, 1.6f);
		ShootAt(2.55f, TEXT("listed"));
		ShootAt(3.3f, TEXT("bought"));
		if (StepTime > 4.4f) { Next(Digger->GetBuilder().GetInHand() == EKraterMachine::Mole && Crew->Stock.Held[EKraterMachine::Mole] == 1 ? TEXT("a mole in hand") : TEXT("NO MOLE IN HAND")); Put(FVector(1250, -3520, 110)); }
		break;
	case 2:
		LookAt(FVector(1500, -3100, 0));
		ShootAt(1.4f, TEXT("preview"));
		Hold(EKeys::LeftMouseButton, StepTime > 2 && StepTime < 2.2f);
		if (StepTime > 2.8f) { Next(Mole && Crew->Stock.Held[EKraterMachine::Mole] == 0 && Crew->GetHoppersWithoutBelt() == 1 ? TEXT("it stands") : TEXT("NOT BUILT")); }
		break;
	case 3: // from the pit, and at its hopper
		if (StepTime < 1.8f) { Put(FVector(1130, -2180, 110)); LookAt(FVector(1500, -2880, 130)); }
		else { Put(FVector(1500, -3300, 110)); LookAt(FVector(1500, -3100, 160)); }
		ShootAt(1.4f, TEXT("station"));
		ShootAt(3, TEXT("prompt"));
		if (StepTime > 3.4f) { Next(Work->bIdle ? TEXT("it waits for a place") : TEXT("IT DOES NOT WAIT")); Put(FVector(600, -2680, 110)); }
		break;
	case 4: // where to: deeper by two notches of the wheel
		LookAt(Floor(8, -12));
		Hold(EKeys::F, StepTime > 0.3f && StepTime < 0.5f);
		ShootAt(1.4f, TEXT("map"));
		Hold(EKeys::MouseScrollDown, (StepTime > 1.8f && StepTime < 1.9f) || (StepTime > 2.1f && StepTime < 2.2f));
		ShootAt(2.8f, TEXT("deeper"));
		Hold(EKeys::LeftMouseButton, StepTime > 3.2f && StepTime < 3.4f);
		if (StepTime > 3.8f)
		{
			Next(Work->Mark && !Digger->GetBuilder().IsBuilding() && FMath::Abs(Work->Mark->Z + GetDefault<UKraterTuning>()->MoleDepth + 2) < 0.6 ? TEXT("sent off") : TEXT("NOT SENT"));
			Put(FVector(1010, -2230, 110));
		}
		break;
	case 5: // out of the station and into the ground
		LookAt(Work->At() * 100);
		ShootAt(1.2f, TEXT("leaves")); ShootAt(6, TEXT("digs")); ShootAt(16, TEXT("goes-under"));
		Hold(EKeys::LeftControl, StepTime > 7 && StepTime < 12); // with Control F is not the mole's: it shows how fast the game runs, and hides it
		Hold(EKeys::F, (StepTime > 8 && StepTime < 8.2f) || (StepTime > 11 && StepTime < 11.2f));
		ShootAt(10.5f, TEXT("pace"));
		if (StepTime > 18) { Next(Work->State == FKraterMoleWork::Digs && Work->Load.Kg > 10 && !Digger->GetBuilder().IsBuilding() ? TEXT("it digs") : TEXT("IT DOES NOT DIG")); Put(Inside(6)); }
		break;
	case 6: // after it on foot
		LookAt(Work->At(1) * 100);
		ShootAt(1.4f, TEXT("in-the-tunnel"));
		if (StepTime > 2 && StepTime < 6) { Walk(Work->At() * 100); }
		ShootAt(5.8f, TEXT("behind-it"));
		if (StepTime > 6.4f) { Next(FVector::Distance(Digger->GetActorLocation() / 100, Work->At(FKraterMoleWork::Tail)) > 0.7 ? TEXT("walked up to its tail") : TEXT("INSIDE THE MOLE")); }
		break;
	case 7: // it wants out while somebody stands behind it
		LookAt(Work->At(1) * 100);
		if (Pressed == 0 && Work->State != FKraterMoleWork::Back && StepTime < 90) { break; }
		if (Pressed == 0) { Pressed = 1; Poured = StepTime; Put(Inside(5)); UE_LOG(LogKrater, Display, TEXT("KraterDemo: full with %.0f kg after %.0f s, %.1f m of tunnel"), Work->Load.Kg, StepTime, Work->Nodes.Last().Way); }
		ShootAt(Poured + 3, TEXT("in-its-way"));
		if (StepTime > Poured + 4) { Next(Work->bBlocked ? TEXT("it waits behind its digger") : TEXT("IT DOES NOT WAIT")); Put(FVector(1190, -2300, 110)); }
		break;
	case 8:
		if (StepTime < 0.5f || Work->State == FKraterMoleWork::Back) { LookAt(Work->At() * 100); if (Pressed == 0 && Work->At().Z > -1.2) { Pressed = 1; ShootAt(StepTime - 0.01f, TEXT("comes-home")); } HopperWas = StepTime; break; }
		Put(FVector(1680, -3360, 330)); // over the rim of the hopper
		LookAt(FVector(1500, -3060, 200));
		ShootAt(HopperWas + 1.5f, TEXT("pours"));
		if (StepTime > HopperWas + 3.4f) { Next(Work->Hopper.Kg > 50 ? TEXT("its load is in the hopper") : TEXT("NOTHING IN THE HOPPER")); Put(FVector(1500, -3300, 110)); }
		break;
	case 9: // by hand
		LookAt(FVector(1500, -3100, 160));
		Hold(EKeys::E, StepTime > 0.6f && StepTime < 0.8f);
		if (StepTime > 1.4f) { Next(Digger->GetBag().Kg > 10 ? TEXT("some of it is in the bag") : TEXT("NOTHING IN THE BAG")); Crew->Stock.bOpen[EKraterMachine::Belt] = true; Crew->Stock.Owned[EKraterMachine::Belt] = Crew->Stock.Held[EKraterMachine::Belt] = 1; Put(FVector(1000, -3400, 110)); }
		break;
	case 10: // and on a belt
		LookAt(FVector(1450, -3100, 60));
		Hold(EKeys::Four, StepTime > 0.3f && StepTime < 0.5f);
		Hold(EKeys::LeftMouseButton, StepTime > 1.4f && StepTime < 1.6f);
		ShootAt(4.5f, TEXT("belt"));
		if (StepTime > 9) { Next(Crew->GetHoppersWithoutBelt() == 0 && Work->Hopper.Kg < 30 ? TEXT("the belt takes it") : TEXT("THE BELT TAKES NOTHING")); }
		break;
	case 11: // on its back while it drives into the ground
		if (Pressed == 0 && (Work->State != FKraterMoleWork::Goes || Work->At(2.1).Y < -22.4 || Work->At(2.1).Y > -21.4) && StepTime < 60) { StepTime = FMath::Min(StepTime, 50.f); LookAt(Work->At() * 100); break; }
		if (Pressed == 0) { Pressed = 1; Poured = StepTime; Put(Work->At(2.1) * 100 + FVector(0, 0, 200)); }
		LookAt(Work->At() * 100);
		ShootAt(Poured + 0.4f, TEXT("on-its-back"));
		if (StepTime > Poured + 5)
		{
			FCollisionQueryParams Others;
			Others.AddIgnoredActor(Digger);
			const bool bStuck = GetWorld()->OverlapBlockingTestByChannel(Digger->GetActorLocation(), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(28, 80), Others);
			Next(bStuck ? TEXT("STUCK IN SOMETHING") : TEXT("wiped off its back"));
		}
		break;
	case 12: // and out of the tunnel again
		Look(-90, 0);
		Walk(FVector(1500, -2400, 0));
		Hold(EKeys::SpaceBar, FMath::Fmod(StepTime, 3.f) < 2.4f);
		if (StepTime > 6 || Digger->GetActorLocation().Z > 150) { Hold(EKeys::SpaceBar, false); Next(Digger->GetActorLocation().Z > 150 ? TEXT("up in the air again") : TEXT("IT DOES NOT GET OUT")); }
		break;
	case 13: // a pit through its tunnel, dug while it is away
	{
		const int32 Middle = Work->Nodes.IndexOfByPredicate([](const FKraterMoleNode& Node) { return Node.Way > 7.5; });
		const FVector Pit = Work->Nodes[Middle].Place;
		if (Pressed == 0 && (FVector::Distance(Work->At(), Pit) < 6 || FVector::Distance(Work->At(FKraterMoleWork::Tail), Pit) < 6) && StepTime < 60) { StepTime = FMath::Min(StepTime, 50.f); LookAt(Work->At() * 100); break; }
		if (Pressed == 0)
		{
			Pressed = 1;
			Poured = StepTime;
			for (double Z = 0; Z > Pit.Z - 2.2; Z -= 1.2) { Ground->Dig({ FVector(Pit.X, Pit.Y, Z), 3.f, EKraterLayer::Clay }); }
			UE_LOG(LogKrater, Display, TEXT("KraterDemo: the pit is %.1f m deeper than the floor of the tunnel"), Pit.Z - FKraterMoleWork::Half - Ground->GetField().TopAt(Pit.X, Pit.Y));
		}
		Put(Floor(Pit.X - 3.7, Pit.Y + 0.5) + FVector(0, 0, 110));
		LookAt(Pit * 100 - FVector(0, 0, 300));
		if (Pressed == 1 && FVector::Dist2D(Work->At(1.2), Pit) < 0.5)
		{
			Pressed = 2;
			Poured = StepTime;
			ShootAt(StepTime - 0.01f, TEXT("across-a-pit"));
		}
		if ((Pressed == 2 && StepTime > Poured + 1) || StepTime > 160) { Next(Pressed == 2 ? TEXT("across the floor of a pit") : TEXT("IT NEVER CROSSED THE PIT")); }
		break;
	}
	case 14: // the map with the tunnels there are, and a place that is too hard
		Put(FVector(600, -2680, 110));
		LookAt(Floor(8, -15));
		Hold(EKeys::F, StepTime > 0.3f && StepTime < 0.5f);
		ShootAt(1.4f, TEXT("tunnels"));
		Hold(EKeys::MouseScrollDown, StepTime > 1.8f && StepTime < 5 && FMath::Fmod(StepTime, 0.2f) < 0.1f);
		ShootAt(5.4f, TEXT("too-hard"));
		Hold(EKeys::LeftMouseButton, StepTime > 5.8f && StepTime < 6);
		if (StepTime > 6.4f) { Next(!Digger->GetBuilder().GetProblem().IsEmpty() && Digger->GetBuilder().GetGuided() ? TEXT("it cannot go there") : TEXT("SENT WHERE IT CANNOT GO")); }
		break;
	case 15:
		Hold(EKeys::One, StepTime < 0.2f);
		Put(FVector(1500, -3300, 110));
		Hold(EKeys::X, StepTime > 0.8f && StepTime < 1);
		if (StepTime > 1.6f) { Next(Crew->Moles.IsEmpty() && Crew->Stock.Held[EKraterMachine::Mole] == 1 && Crew->Stock.Held[EKraterMachine::Belt] == 1 ? TEXT("taken down with its belt") : TEXT("NOT TAKEN DOWN")); }
		break;
	default:
		Step = Over;
	}
}

namespace
{
	/** The first shaker and the first laser among the parts of the crowd, and how many parts there are. */
	constexpr int32 CrowdShakers = 14, CrowdLasers = CrowdShakers + 4, CrowdParts = CrowdLasers + 2;
	/** In the pit, in metres: a drill with a shaker on it, another shaker, and between them the place to dig from. The same is there a quarter of the way round. */
	/** Half of the crowd's belts are left out, so that its drones have to fly. Not a constant: a packaged game would ask for its command line before there is one, and stop. */
	bool HasDrones() { return FParse::Param(FCommandLine::Get(), TEXT("KraterDrones")); }
	const FVector2D FreeDrill(-2, 19), NearDig(-12.3, 12.6), DigFrom(-9.2, 15.8);
}

/** Everything the crew may own, at its last level and at work, seen from over the rim, while digging and in the camp, by day and then by night. */
void AKraterDemo::PlayCrowd()
{
	AKraterGameState* Crew = GetWorld()->GetGameStateChecked<AKraterGameState>();
	const FKraterField& Field = Digger->GetGround()->GetField();
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	constexpr const TCHAR* Names[] = { TEXT("the crowd is up"), TEXT("rim-by-day"), TEXT("digging-by-day"), TEXT("camp-by-day"), TEXT("rim-by-night"), TEXT("digging-by-night"), TEXT("camp-by-night") };
	if (Step >= UE_ARRAY_COUNT(Names))
	{
		Step = Over;
		return;
	}
	const bool bNight = Step > 3;
	if (StepTime < 0.1f) { Crew->DayStart = FKraterDay::Until(bNight ? 1 : 13, Tune) - Crew->GetServerWorldTimeSeconds(); }
	if (StepTime < 0.1f && !Crew->Gates.IsEmpty()) { Crew->Gates[0]->Open(); }
	if (Step == 0 && !Pressed && Crew->Hoists.IsEmpty() && FParse::Param(FCommandLine::Get(), TEXT("KraterSpan"))) // both bridge cranes on top of that, whatever they cross
	{
		for (const double Y : { -8, 14 })
		{
			AKraterBridge* Bridge = GetWorld()->SpawnActor<AKraterBridge>();
			Bridge->Start(FKraterBridgeWork::Plan(FVector2D(31, Y), Tune, [](const FVector2D&) { return false; }));
			Crew->Hoists.Add(Bridge);
		}
	}
#if UE_WITH_CHEAT_MANAGER
	if (Step == 0 && !Pressed && Crew->Seal.State != FKraterSealWork::Lit && FParse::Param(FCommandLine::Get(), TEXT("KraterOpen"))) // under an open sky, with the giant in it
	{
		CastChecked<UKraterCheats>(GetWorld()->GetFirstPlayerController()->CheatManager)->Use(EKraterCheat::Sky);
		Crew->Seal.Since -= 60;
		if (FParse::Param(FCommandLine::Get(), TEXT("KraterNear"))) // with the giant over the mountains, and its crystal in the ground
		{
			Crew->Giant.State = FKraterGiantWork::Comes;
		}
	}
#endif
	if (Step == 0 && !Actor && FParse::Param(FCommandLine::Get(), TEXT("KraterCrew")))
	{
		for (int32 N = 0; N < 3; N++)
		{
			Actor = GetWorld()->SpawnActor<AKraterDigger>(FVector(380 + 150 * N, -2700, 110), FRotator(0, -90, 0));
			Actor->GetLegs().bRunPhysicsWithNoController = true;
			Actor->GetLegs().SetDefaultMovementMode();
		}
	}
	switch (Step == 0 && StepTime > 8 ? 1 : Step % 3) // the first look at all of them does not count
	{
	case 1: // over a corner of the pit, as by the jetpack, with all of it in view
		if (FParse::Param(FCommandLine::Get(), TEXT("KraterUp"))) // or from the other corner, with as much of the sky as of the pit
		{
			Put(FVector(2750, -2750, 500));
			Look(130 + 18 * FMath::Sin(StepTime), 12);
			break;
		}
		Put(FVector(-2750, -2750, 500));
		Look(45 + 18 * FMath::Sin(StepTime), -20);
		break;
	case 2: // beside a drill with a shaker on it. By night a quarter of the way round, where it is just the same and not dug yet
		if (StepTime < 0.2f)
		{
			const FVector2D Place = bNight ? DigFrom.GetRotated(90) : DigFrom;
			Put(FVector(Place, Field.TopAt(Place.X, Place.Y)) * 100 + FVector(0, 0, 110));
		}
		Look((bNight ? 80 : -10) + 100 * FMath::Sin(StepTime * 2), -72); // straight down and all around, or the ground is soon out of reach
		Hold(EKeys::LeftMouseButton, StepTime > 0.4f && StepTime < 6.9f);
		Pressed += Digger->GetBag().Kg > BagWas; // here it counts the bites
		BagWas = Digger->GetBag().Kg;
		break;
	default: // the camp, from over the pit
		Put(FVector(650, -2100, 200));
		Look(-92 + 20 * FMath::Sin(StepTime), 0);
	}
	if (Step == 0) // one after the other, as a player would, or they would all bite and strike in the same frame
	{
		if (Pressed < CrowdParts && StepTime > (Pressed < CrowdShakers ? 2 + Pressed * 0.17f : 4.6f + (Pressed - CrowdShakers) * 1.6f)) { AddToCrowd(Pressed++); }
		if (StepTime > 14) { Next(Names[Step]); }
		return;
	}
	ShootAt(4, Names[Step]);
	if (StepTime > 7)
	{
		int32 Cut = 0, Struck = 0, Dig = 0;
		FString Feet;
		for (const AKraterBore* Bore : Crew->Bores)
		{
			Cut += Bore->GetWork().State == FKraterBoreWork::Cuts;
			Feet += FString::Printf(TEXT(" %.1f"), Bore->GetStand().Foot.Z);
		}
		for (const AKraterShaker* Shaker : Crew->Shakers) { Struck += Field.IsLoose(Shaker->GetWorkPlace() - FVector(0, 0, 0.6)); }
		int32 Away = 0, Alone = 0, Burn = 0;
		for (const AKraterLaser* Laser : Crew->Lasers) { Burn += Laser->GetWork().State == FKraterLaserWork::Cuts; }
		for (const AKraterNest* Nest : Crew->Nests) { Away += Nest->GetAway(); }
		for (const AKraterBore* Bore : Crew->Bores) { Alone += AKraterNest::SeesTo(*Crew, *Bore); }
		for (const AKraterMole* Mole : Crew->Moles) { Dig += Mole->GetWork().State == FKraterMoleWork::Digs || Mole->GetWork().State == FKraterMoleWork::Goes; }
		UE_LOG(LogKrater, Display, TEXT("KraterDemo: %d hoists, %d of %d drills cut and are down at%s, %d of %d shakers have struck, %d of %d moles dig, %d piles on the belts, %d hoppers without one, %d drones away, %d drills for them, %d bites by the player"),
			Crew->Hoists.Num(), Cut, Crew->Bores.Num(), *Feet, Struck, Crew->Shakers.Num(), Dig, Crew->Moles.Num(), Crew->Belt.Lines[0].Piles.Num() + Crew->Belt.Lines[1].Piles.Num(), Crew->GetHoppersWithoutBelt(), Away, Alone, Pressed);
		const auto IsAll = [&Tune](int32 Machine, int32 Count) { return Count == Tune.MachinePrice[Machine].Top; };
		const bool bCarried = HasDrones() ? Away >= 6 : Crew->GetHoppersWithoutBelt() == 0;
		const bool bAll = IsAll(EKraterMachine::Hoist, Crew->Hoists.Num()) && bCarried
			&& IsAll(EKraterMachine::Shaker, Struck) && IsAll(EKraterMachine::Bore, Cut) && IsAll(EKraterMachine::Mole, Dig) && IsAll(EKraterMachine::Gate, Crew->Gates.Num()) && IsAll(EKraterMachine::Nest, Crew->Nests.Num()) && IsAll(EKraterMachine::Catcher, Crew->Catchers.Num()) && IsAll(EKraterMachine::Laser, Burn) && (Step % 3 != 2 || Pressed >= 20); // half of what the best tool can do in that time
		Next(bAll ? Names[Step] : TEXT("NOT ALL OF THEM WORK"));
	}
}

/** The moon bursts over a camp with all the machines in it: the wave of air breaks them, hands mend one, and then all of them work again. Alone, or for the host and a friend at once. */
void AKraterDemo::PlayBlast()
{
#if UE_WITH_CHEAT_MANAGER
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const bool bHost = Crew.HasAuthority(), bCoop = FParse::Param(FCommandLine::Get(), TEXT("KraterCoop"));
	const auto Check = [bHost](const TCHAR* What, bool bRight) { UE_LOG(LogKrater, Display, TEXT("KraterDemo: %s, %s: %s"), bHost ? TEXT("host") : TEXT("friend"), What, bRight ? TEXT("right") : TEXT("WRONG")); };
	const double Now = Crew.GetServerWorldTimeSeconds();
	const float Age = Crew.Star.GetBurst(Now, Tune) - FKraterStarWork::Still, Front = Crew.Star.GetFront(Now, Tune);
	TArray<AKraterDigger*> People;
	for (TActorIterator<AKraterDigger> It(GetWorld()); It; ++It) { People.Add(*It); }
	const auto Watch = [this](const FVector& From, const FVector& At)
	{
		Lens = Lens ? Lens.Get() : GetWorld()->SpawnActor<ACameraActor>();
		Lens->GetCameraComponent()->bConstrainAspectRatio = false;
		Lens->SetActorLocationAndRotation(From, (At - From).Rotation());
		GetWorld()->GetFirstPlayerController()->SetViewTarget(Lens);
	};
	AKraterHoist* Hoist = nullptr; // the first along the rim: a friend's game may have them in another order
	for (AKraterHoist* Each : Crew.Hoists) { Hoist = Each->GetKind() == EKraterMachine::Hoist && (!Hoist || Each->GetSpot().Along < Hoist->GetSpot().Along) ? Each : Hoist; }
	const int32 All = Crew.GetMachines().Num() + Crew.Belt.IsLaid();
	switch (Step)
	{
	case 0:
		if (bHost && Highest == 0) // not by the time: the first frame can be a long one
		{
			Highest = 1;
			float Hour = 13;
			FParse::Value(FCommandLine::Get(), TEXT("KraterHour="), Hour);
			Crew.DayStart = FKraterDay::Until(Hour, Tune) - Now;
			for (const int32 Layer : { 0, 1, 0, 2, 1, 3, 4, 5, 2, 0 }) // as a crew sells
			{
				FKraterLoad Sold;
				Sold.Ground[Layer] = 40000;
				Crew.Moon.Add(Sold, Tune);
			}
			for (const double Y : { -8, 14 })
			{
				AKraterBridge* Bridge = GetWorld()->SpawnActor<AKraterBridge>();
				Bridge->Start(FKraterBridgeWork::Plan(FVector2D(31, Y), Tune, [](const FVector2D&) { return false; }));
				Crew.Hoists.Add(Bridge);
			}
		}
		if (bHost && Pressed < CrowdParts && StepTime > 1 + Pressed * 0.4f) { AddToCrowd(Pressed++); }
		if (bHost && Pressed == CrowdParts && StepTime > 18 && (!bCoop || People.Num() > 1))
		{
			Pressed++;
			CastChecked<UKraterCheats>(GetWorld()->GetFirstPlayerController()->CheatManager)->Use(EKraterCheat::Burst);
		}
		if (Crew.Star.State == FKraterStarWork::Empty) { Highest = 0; Next(TEXT("lit")); }
		break;
	case 1: // from where the player stands
	{
		int32 Nth = 0;
		const float Past = Front - float(Digger->GetActorLocation() / 100 | AKraterBlast::GetWay());
		for (const float At : { -60.f, -25.f, -5.f, 6.f, 25.f, 100.f }) // where the front is, seen from the player
		{
			ShootAt(StepTime + (At - Past) / Tune.BlastSpeed, *FString::Printf(TEXT("wave-%d"), ++Nth));
		}
		if (Front > 100)
		{
			UE_LOG(LogKrater, Display, TEXT("KraterDemo: %s, %d of %d machines are broken, %d were struck, and the push took the player %.1f m"), bHost ? TEXT("host") : TEXT("friend"), Crew.CountBroken(), All, Crew.Star.Struck, FVector::Dist2D(StepStart, Digger->GetActorLocation()) / 100);
			Check(TEXT("all machines are broken"), All > 25 && Crew.CountBroken() == All && Crew.Star.Struck == All);
			Next(TEXT("the wave"));
		}
		break;
	}
	case 2: // what is broken
	{
		const struct { const TCHAR* Name; FVector From, At; } Views[] = {
			{ TEXT("broken-rim"), FVector(-2750, -2750, 500), FVector(0, 0, -300) }, { TEXT("broken-camp"), FVector(650, -2100, 200), FVector(615, -3100, 200) }, { TEXT("broken-nest"), FVector(-4250, 1350, 480), FVector(-1700, 0, 420) },
			{ TEXT("broken-hoist"), Hoist->GetActorTransform().TransformPosition(FVector(420, -640, 190)), Hoist->GetActorTransform().TransformPosition(FVector(0, -150, 230)) } };
		const int32 View = FMath::FloorToInt32(StepTime / 2.5f);
		if (View < UE_ARRAY_COUNT(Views))
		{
			Watch(Views[View].From, Views[View].At);
			ShootAt(View * 2.5f + 2, Views[View].Name);
			break;
		}
		GetWorld()->GetFirstPlayerController()->SetViewTarget(Digger);
		Next(TEXT("broken"));
		break;
	}
	case 3: // the hands of all of them, on the first plain hoist
	{
		const FKraterHoistSpot& Spot = Hoist->GetSpot();
		const FVector Hopper = FVector(Spot.Hopper, 0) * 100, Out = FVector(Spot.Hopper - Spot.Stand, 0).GetSafeNormal2D().IsNearlyZero() ? FVector::ForwardVector : FVector(Spot.Hopper - Spot.Stand, 0).GetSafeNormal2D();
		if (bHost && Pressed == 0)
		{
			Pressed = 1;
			for (int32 N = 0; N < People.Num(); N++)
			{
				const FVector Place = Hopper + Out * 190 + FVector::CrossProduct(FVector::UpVector, Out) * (N * 130 - 60) + FVector(0, 0, 110);
				People[N]->PutAt(Place, (Hopper + FVector(0, 0, 130) - Place).Rotation());
			}
		}
		ShootAt(1.2f, TEXT("mend-1"));
		Hold(EKeys::E, StepTime > 1.5f && Hoist->IsBroken());
		ShootAt(2.8f, TEXT("mend-2"));
		if (!Hoist->IsBroken() && Highest == 0)
		{
			Highest = StepTime;
			UE_LOG(LogKrater, Display, TEXT("KraterDemo: %s, %d pairs of hands have mended it %.1f s after they began"), bHost ? TEXT("host") : TEXT("friend"), People.Num(), StepTime - 1.5f);
		}
		ShootAt(6.5f, TEXT("mend-3"));
		if (StepTime > 7.5f)
		{
			Check(TEXT("one is mended"), !Hoist->IsBroken() && Crew.CountBroken() == All - 1);
			Next(TEXT("mended"));
		}
		break;
	}
	case 4: // all work again, and the star joins over them
		if (bHost && Pressed == 0)
		{
			Pressed = 1;
			for (AKraterMachine* Machine : Crew.GetMachines()) { Machine->GetDamage().Mend(1); }
			Crew.Belt.Damage.Mend(1);
			Crew.ForceNetUpdate();
		}
		Watch(FVector(-2750, -2750, 500), FVector(0, 0, -300));
		ShootAt(6, TEXT("works"));
		if (StepTime > 8)
		{
			Check(TEXT("nothing is broken"), Crew.CountBroken() == 0);
			GetWorld()->GetFirstPlayerController()->SetViewTarget(Digger);
			Next(TEXT("all work again"));
		}
		break;
	case 5:
		Digger->GetController()->SetControlRotation((AKraterMoon::GetMiddle(Crew) - Digger->GetPawnViewLocation()).Rotation() + FRotator(2, 12, 0));
		if (bCoop || Age > Tune.StarWaits + Tune.StarJoins + 3) { Next(TEXT("the star")); }
		break;
	default:
		if (StepTime > (bHost && bCoop ? 4 : 0)) { Step = Over; } // the friend leaves first
	}
#endif
}

/** The host puts the crowd up and a friend joins while it works. Then both look at it from the same places at the same time. */
#if !UE_BUILD_SHIPPING
void AKraterDemo::PlayLocalCrew(int32 Seat, float Delta)
{
	const auto* Player = GetWorld()->GetFirstPlayerController();
	auto* Miner = Player ? Player->GetPawn<AKraterDigger>() : nullptr;
	if (!Miner || !Miner->GetGround() || !Miner->GetPlayerState()) { return; }
	auto& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const bool bHost = Crew.HasAuthority();
	const bool bAuto = FParse::Param(FCommandLine::Get(), TEXT("KraterAutoCrew"));
	constexpr uint8 Colours[] = {0,3,2,1};
	if (!Digger)
	{
		if (bHost)
		{
			Miner->SetLobby(true);
			Miner->StepUp(EKraterShop::Front);
		}
		if (!Crew.bInLobby || !Miner->IsLocallyControlled() || Miner->GetPlayerState()->GetPawn() != Miner) { return; }
		Digger = Miner;
		Miner->ServerLobbyChoice(Colours[Seat], false);
		UE_LOG(LogKrater, Display, TEXT("LocalCrew seat=%d lobby"), Seat);
	}
	if (!bAuto) { return; }
	if (Crew.bInLobby)
	{
		// As in the menu, wait for the server's colour before marking ready.
		const double Now = FPlatformTime::Seconds();
		if (Now - LastClock > 2)
		{
			LastClock = Now;
			UE_LOG(LogKrater, Display, TEXT("LocalCrew seat=%d paint=%d ready=%d players=%d"), Seat, Miner->LobbyPaint, Miner->bLobbyReady, Crew.PlayerArray.Num());
			if (Miner->LobbyPaint != Colours[Seat] || !Miner->bLobbyReady)
			{
				Miner->ServerLobbyChoice(Colours[Seat], Miner->LobbyPaint == Colours[Seat]);
			}
		}
		if (const auto* Stage = Miner->GetStage(); Stage && Stage->GetTrio())
		{
			Stage->GetTrio()->TourCursor = FVector2f(Seat % 2 ? 1700 : 230, Seat < 2 ? 80 : 720);
		}
		int32 ColourMask = 0;
		for (int32 I = 0; I < 4; ++I)
		{
			const auto* Member = Crew.LobbyMember(I);
			const auto* Other = Member ? Member->GetPawn<AKraterDigger>() : nullptr;
			if (!Other || !Other->bLobbyReady) { return; }
			ColourMask |= 1 << Other->LobbyPaint;
		}
		if (ColourMask != 15) { return; }
		StepTime += Delta;
		ShootAt(2, TEXT("lobby"), true);
		if (bHost && StepTime > 8) { AKraterKeeper::In(*this)->LaunchLobby(false); }
		return;
	}
	if (Miner->GetShop() != EKraterShop::None) { return; }
	if (!Pressed)
	{
		UE_LOG(LogKrater, Display, TEXT("LocalCrew seat=%d dig paint=%d players=%d"), Seat, Miner->GetDesign(), Crew.PlayerArray.Num());
		Pressed = 1;
		StepTime = 0;
		ShotTime = -1;
	}
	StepTime += Delta;
	ShootAt(2, TEXT("dig"), true);
	if (StepTime > (bHost ? 12 : 6)) { Quit(); }
}
#endif

void AKraterDemo::PlayCoop()
{
	AKraterGameState* Crew = GetWorld()->GetGameStateChecked<AKraterGameState>();
	const bool bHost = Crew->HasAuthority();
	constexpr double AllAreIn = 38, Each = 6; // on the crew's clock, which is the same in both
	const FKraterField& Field = Digger->GetGround()->GetField();
	const auto At = [&Field](const FVector2D& Place, double Up) { return FVector(Place, Field.TopAt(Place.X, Place.Y) + Up) * 100; };
	const FVector ShakerAt = At(NearDig, 1), DrillAt = At(FreeDrill, 1);
	const AKraterDigger* Other = nullptr;
	for (TActorIterator<AKraterDigger> It(GetWorld()); It; ++It) { Other = *It != Digger ? *It : Other; }
	const FVector Friend = Other ? Other->GetActorLocation() : FVector::ZeroVector, Beside = Friend + (Digger->GetActorLocation() - Friend).GetSafeNormal2D() * 330 + FVector(0, 0, 40); // with the player's own tool behind it
	const struct { const TCHAR* Name; FVector Place, At; } Views[] = {
		{ TEXT("robot"), Beside, Friend }, { TEXT("flight"), Beside, Friend }, { TEXT("rim"), FVector(-2750, -2750, 500), FVector(0, 0, -700) }, { TEXT("camp"), FVector(650, -2100, 200), FVector(615, -3100, 200) },
		{ TEXT("shaker"), ShakerAt + FVector(450, -250, 170), ShakerAt }, { TEXT("drill"), DrillAt + FVector(110, -170, 750), DrillAt }, { TEXT("nest"), FVector(-4250, 1350, 480), FVector(-1700, 0, 420) } };
	if (Step == 0)
	{
		if (bHost && StepTime < 0.1f) { Crew->DayStart = FKraterDay::Until(13, *GetDefault<UKraterTuning>()) - Crew->GetServerWorldTimeSeconds(); }
		if (bHost && Pressed < CrowdParts && StepTime > 2 + Pressed * 0.17f) { AddToCrowd(Pressed++); }
		if (!bHost)
		{
			Look(90, -50);
			Hold(EKeys::LeftMouseButton, StepTime > 1 && StepTime < 2);
			ShootAt(2, TEXT("visiting"));
		}
		if (Crew->GetServerWorldTimeSeconds() > AllAreIn) { Next(TEXT("all are in")); }
		return;
	}
	const int32 View = Step - 1;
	StepTime = Crew->GetServerWorldTimeSeconds() - AllAreIn - View * Each;
	if (View < UE_ARRAY_COUNT(Views))
	{
		if (Pressed == 0)
		{
			Pressed = 1;
			Lens = Lens ? Lens.Get() : GetWorld()->SpawnActor<ACameraActor>();
			GetWorld()->GetFirstPlayerController()->SetViewTarget(Lens);
			if (View > 3) // it is dark down there
			{
				ULightComponent& Lamp = *GetWorld()->SpawnActor<APointLight>(Views[View].Place, FRotator::ZeroRotator)->GetLightComponent();
				Lamp.SetMobility(EComponentMobility::Movable);
				Lamp.SetIntensity(60000);
			}
		}
		Lens->SetActorLocationAndRotation(Views[View].Place, (Views[View].At - Views[View].Place).Rotation());
		Look(90 + 20 * FMath::Sin(StepTime * 3), -65);
		Hold(EKeys::LeftMouseButton, View == 0);
		Hold(EKeys::SpaceBar, View == 1 && StepTime > 1 && StepTime < 4.5f); // the clocks of the two games are not quite the same
		ShootAt(3, Views[View].Name);
	}
	if (StepTime > Each)
	{
		int32 Bodies = 0;
		for (TActorIterator<AKraterDigger> It(GetWorld()); It; ++It) { Bodies++; }
		const UNetDriver* Net = GetWorld()->GetNetDriver();
		const UNetConnection* Line = !Net ? nullptr : bHost ? (Net->ClientConnections.IsEmpty() ? nullptr : ToRawPtr(Net->ClientConnections[0])) : ToRawPtr(Net->ServerConnection);
		UE_LOG(LogKrater, Display, TEXT("KraterDemo: %d players, %d hoists, %d shakers, %d drills, %d moles, %d and %d piles on the belts, ground %016llx, %d bytes a second"), Bodies, Crew->Hoists.Num(), Crew->Shakers.Num(), Crew->Bores.Num(), Crew->Moles.Num(),
			Crew->Belt.Lines[0].Piles.Num(), Crew->Belt.Lines[1].Piles.Num(), Digger->GetGround()->GetField().Hash(), Line ? (bHost ? Line->OutBytesPerSecond : Line->InBytesPerSecond) : 0);
		Next(View < UE_ARRAY_COUNT(Views) ? Views[View].Name : TEXT("alone again"));
		if (View == UE_ARRAY_COUNT(Views) - (bHost ? 0 : 1)) { Step = Over; } // the friend leaves first
	}
}

/** A friend shops in the host's dig, builds, sends a mole and takes a hoist down again. The host looks on, and once is a moment faster at the bench. */
/** Every level that comes begins this anew, so it goes by what it finds there. */
void AKraterDemo::PlayReturn()
{
	AKraterGameState* Crew = GetWorld()->GetGameStateChecked<AKraterGameState>();
	const auto Tell = [this, Crew](const TCHAR* What)
	{
		const FVector At = Digger->GetActorLocation(), Way = Digger->GetControlRotation().Euler();
		UE_LOG(LogKrater, Display, TEXT("KraterDemo: %s | %d machines, bag %.1f kg at %.0f %.0f %.0f, looking %.0f %.0f, ground %016llx, told '%s'"), What, Crew->Hoists.Num() + Crew->Shakers.Num() + Crew->Bores.Num() + Crew->Moles.Num(), Digger->GetBag().Kg, At.X, At.Y, At.Z, FRotator::NormalizeAxis(Way.Z), FRotator::NormalizeAxis(Way.Y), Digger->GetGround()->GetField().Hash(), *Digger->GetNotice());
	};
	const FString Clock = FDateTime::Now().ToString(TEXT("%H.%M.%S")); // for the pictures: the same thing is seen more than once
	if (GetNetMode() == NM_Standalone) // the friend's own dig, before and after
	{
		if (Digger->GetNotice().IsEmpty() && Pressed == 0) { return; }
		if (Pressed == 0) { Pressed = 1; StepTime = 0; Tell(TEXT("own dig")); }
		ShootAt(2, *(Clock + TEXT(" own dig")));
		if (StepTime > 4) { Quit(); }
		return;
	}
	if (GetNetMode() == NM_Client)
	{
		if (!FParse::Param(FCommandLine::Get(), TEXT("KraterCut")))
		{
			if (StepTime > 2 && Pressed == 0) { Pressed = 1; Tell(TEXT("friend is there")); }
			ShootAt(3, *(Clock + TEXT(" friend")));
			return;
		}
		if (StepTime < 8) { Look(90, -50); Hold(EKeys::LeftMouseButton, StepTime > 1 && StepTime < 7); }
		else if (StepTime < 12) { Look(0, -12); Walk(FVector(700, -2700, 0)); }
		else { Look(125, -12); }
		ShootAt(13, *(Clock + TEXT(" friend before")));
		if (StepTime > 15 && Pressed == 0)
		{
			Pressed = 1;
			Tell(TEXT("friend's line is cut"));
#if DO_ENABLE_NET_TEST // not in a shipping build
			FPacketSimulationSettings Cut;
			Cut.PktLoss = Cut.PktIncomingLoss = 100;
			GetWorld()->GetNetDriver()->SetPacketSimulationSettings(Cut);
#endif
		}
		return;
	}
#if UE_WITH_CHEAT_MANAGER // not in a shipping build
	constexpr double Mark = 1e12; // the crew has at least this in the dig that is left and comes back: its belts go on earning
	const AKraterDigger* Friend = nullptr;
	for (TActorIterator<AKraterDigger> It(GetWorld()); It; ++It) { Friend = *It != Digger ? *It : Friend; }
	UKraterCheats& Cheats = *CastChecked<UKraterCheats>(CastChecked<APlayerController>(Digger->GetController())->CheatManager);
	const FVector To = Friend ? Friend->GetActorLocation() - Digger->GetActorLocation() : FVector(1, 1, 0);
	Look(To.Rotation().Yaw, To.Rotation().Pitch);
	if (!!Friend != (Pressed % 2 == 1)) // comes and goes
	{
		Pressed++;
		StepTime = 0;
		ShotTime = -1;
		Tell(Friend ? TEXT("host sees the friend come") : TEXT("host sees the friend go"));
	}
	ShootAt(3, *(Clock + (Friend ? TEXT(" host, with the friend") : TEXT(" host, alone"))));
	const bool bNew = Cheats.GetAside().IsSet(), bOld = Crew->Money >= Mark;
	if (!bNew && !bOld && Crew->Moles.IsEmpty() && StepTime > 1) // before the friend is there: they leave with machines at work, and come back to them
	{
		for (int32 Nth = 0; Nth < CrowdParts; Nth++) { AddToCrowd(Nth); }
	}
	if (Friend && StepTime > 6 && Step == 0 && (bNew || bOld || Pressed == 3))
	{
		Step = 1;
		if (bOld) { Quit(); return; }
		Crew->Money = bNew ? Crew->Money : Mark;
		UE_LOG(LogKrater, Display, TEXT("KraterDemo: host leaves for %s: %d"), bNew ? TEXT("the dig before") : TEXT("a new dig"), Cheats.Use(bNew ? EKraterCheat::GoBack : EKraterCheat::StartOver));
		ShotTime = -1;
		StepTime = 0;
	}
	if (Step == 1) { ShootAt(1, *(Clock + TEXT(" host leaves"))); }
#endif
}

void AKraterDemo::PlayCamp()
{
	AKraterGameState* Crew = GetWorld()->GetGameStateChecked<AKraterGameState>();
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const bool bHost = Crew->HasAuthority();
	constexpr double AllAreIn = 24; // on the crew's clock, which is the same in both
	constexpr float Lag = 0.6f, HostBuys = 2.3f;
	const struct { const TCHAR* Name; float Long; FVector Friend, FriendSees, Host, HostSees; } Stops[] = {
		{ TEXT("a bag"), 5, FVector(600, -3300, 90), FVector(600, -3460, 100), FVector(230, -2960, 230), FVector(820, -3400, 60) },
		{ TEXT("a hoist and a belt"), 6, FVector(1260, -3640, 110), FVector(1260, -3900, 100), FVector(1660, -3260, 230), FVector(1080, -3800, 80) },
		{ TEXT("both are built"), 9, FVector(1200, -3460, 110), FVector(1200, -3100, 0), FVector(720, -3280, 230), FVector(1200, -3250, 170) },
		{ TEXT("a mole is built"), 5, FVector(3450, 500, 110), FVector(3100, 500, 0), FVector(2150, 0, 230), FVector(3050, 500, 110) },
		{ TEXT("it is sent off"), 7, FVector(0, 0, 100), FVector(1400, 500, 0), FVector(2050, 0, 230), FVector(2850, 500, 60) },
		{ TEXT("money for one"), 6, FVector(720, -3300, 90), FVector(600, -3460, 100), FVector(480, -3300, 90), FVector(600, -3460, 100) },
		{ TEXT("a hoist is taken down"), 5, FVector(1200, -3290, 110), FVector(1200, -3100, 150), FVector(720, -3280, 230), FVector(1200, -3250, 110) },
		{ TEXT("through the gate"), 9, FVector(-382, -2937, 110), FVector(-610, -2905, 115), FVector(-330, -2590, 170), FVector(-560, -2910, 120) } };
	if (Step == 0)
	{
		if (bHost && StepTime < 0.1f) { Crew->DayStart = FKraterDay::Until(13, Tune) - Crew->GetServerWorldTimeSeconds(); }
		Look(90, -20);
	}
	double From = AllAreIn;
	for (int32 N = 0; N < FMath::Min(Step - 1, int32(UE_ARRAY_COUNT(Stops))); N++) { From += Stops[N].Long; }
	const float Clock = Crew->GetServerWorldTimeSeconds() - From; // a friend's makes jumps: only good for going on to the next stop together
	const int32 Now = Step - 1;
	const bool bOver = Now == UE_ARRAY_COUNT(Stops); // the friend has left
	if (Step > 0 && !bOver)
	{
		const FVector Way = (bHost ? Stops[Now].HostSees : Stops[Now].FriendSees) - (bHost ? Stops[Now].Host : Stops[Now].Friend) - FVector(0, 0, 72);
		Look(Way.Rotation().Yaw, Way.Rotation().Pitch);
		if (bHost && Now != 5) { Put(Stops[Now].Host); }
	}
	const auto LagBy = [this](int32 Milliseconds)
	{
#if DO_ENABLE_NET_TEST // not in a shipping build
		FPacketSimulationSettings Slow;
		Slow.PktLag = Milliseconds;
		GetWorld()->GetNetDriver()->SetPacketSimulationSettings(Slow);
#endif
	};
	const auto Left = [this](float Since, float Until) { Hold(EKeys::LeftMouseButton, StepTime > Since && StepTime < Until); };
	if (!bHost)
	{
		switch (Now)
		{
		case 0:
			Hold(EKeys::E, StepTime > 0.6f && StepTime < 0.8f);
			Press({ EKeys::Down, EKeys::Enter, EKeys::Enter }, 1.8f);
			ShootAt(3.2f, TEXT("bench"));
			break;
		case 1: // both locks and one of each. The screen closes as the host's game puts them somewhere else
			Hold(EKeys::E, StepTime > 0.6f && StepTime < 0.8f);
			Press({ EKeys::Enter, EKeys::Enter, EKeys::Enter, EKeys::Left, EKeys::Down, EKeys::Enter, EKeys::Enter, EKeys::Enter }, 1.8f);
			ShootAt(4.4f, TEXT("seller"));
			break;
		case 2:
			ShootAt(1.6f, TEXT("hoist-in-hand"));
			Hold(EKeys::Four, StepTime > 3 && StepTime < 3.2f);
			ShootAt(4, TEXT("belt-in-hand"));
			StepTime < 3 ? Left(2, 2.2f) : Left(4.6f, 4.8f);
			ShootAt(8, TEXT("belt-runs"));
			break;
		case 3:
			Hold(EKeys::Four, StepTime > 0.8f && StepTime < 1);
			ShootAt(1.8f, TEXT("mole-in-hand"));
			Left(2.4f, 2.6f);
			break;
		case 4:
			Hold(EKeys::F, StepTime > 0.8f && StepTime < 1);
			ShootAt(2.4f, TEXT("mole-map"));
			Left(3, 3.2f);
			ShootAt(3.8f, TEXT("mole-sent"));
			break;
		case 5: // they click first, but the host's game hears of it later than of its own player
			if (Pressed == 0 && StepTime < 0.5f) { LagBy(Lag * 1000); }
			Hold(EKeys::E, StepTime > 0.6f && StepTime < 0.8f);
			Press({ EKeys::Down, EKeys::Enter, EKeys::Enter }, HostBuys + 0.25f - 0.5f - Lag / 3); // from the bag's page, which is still open
			ShootAt(HostBuys + 1.2f, TEXT("too-late"));
			if (StepTime > 5) { LagBy(0); }
			break;
		case 6:
			Hold(EKeys::X, StepTime > 1.5f && StepTime < 1.7f);
			ShootAt(2.3f, TEXT("taken-down"));
			break;
		case 7:
		{
			const bool bUp = Crew->Gates.IsEmpty() || Crew->Gates[0]->FindEnd(Digger->GetActorLocation()) == AKraterGate::InCamp;
			Hold(EKeys::E, StepTime > 2 && StepTime < 2.2f);
			ShootAt(2.8f, TEXT("gate-open"));
			Hold(EKeys::W, StepTime > 3.6f && bUp);
			if (!bUp && Pressed == 0) { Pressed = 1; UE_LOG(LogKrater, Display, TEXT("KraterDemo: down in the hall after %.2f s, %.1f m deep"), StepTime, Digger->GetDepth()); }
			ShootAt(6.5f, bUp ? TEXT("NOT THROUGH THE GATE") : TEXT("in-the-hall"));
		}
		default:;
		}
	}
	else if (Now == 5)
	{
		if (Pressed == 0 && StepTime < 0.5f)
		{
			Digger->SetActorLocation(Stops[Now].Host);
			Crew->Money = FMath::Max(FKraterUpgrades::Price(EKraterUpgrade::Tool, 1, Tune).Get(0), FKraterUpgrades::Price(EKraterUpgrade::Jet, 1, Tune).Get(0));
		}
		Hold(EKeys::E, StepTime > 0.6f && StepTime < 0.8f);
		Press({ EKeys::Enter, EKeys::Enter }, HostBuys);
		ShootAt(HostBuys + 1.2f, TEXT("faster"));
	}
	else if (Now >= 0 && !bOver)
	{
		if (Now == 2 && StepTime > 5.4f && Pressed == 0 && !Crew->Hoists.IsEmpty()) // something for the belt
		{
			Pressed = 1;
			FKraterLoad Load = { 260, 60 };
			Load.Ground[EKraterLayer::Dust] = 260;
			Load.Crystals[0] = Load.Crystals[2] = 6;
			Crew->Hoists[0]->GetHopper().Add(Load);
		}
		if (Now == 3 && Pressed == 0) { Pressed = 1; Crew->Stock.bOpen[EKraterMachine::Mole] = Crew->Stock.Owned[EKraterMachine::Mole] = Crew->Stock.Held[EKraterMachine::Mole] = 1; }
		if (Now == 6) { Press({ EKeys::E }, 0.4f); } // the screen of the stop before
		if (Now == 7 && Pressed == 0) // a gate in a hall
		{
			Pressed = 1;
			for (int32 N = 0; N < 98; N++) { Digger->GetGround()->Dig({ FVector(-13 + N % 7, 5 + N / 7 % 7, N < 49 ? -5 : -6.5), 1.8f, EKraterLayer::VoidGlass }); }
			AKraterGate* Gate = GetWorld()->SpawnActor<AKraterGate>();
			Gate->Start(FKraterStand::On(Digger->GetGround()->GetField(), FVector(-11, 8, Digger->GetGround()->GetField().TopAt(-11, 8, -5)), FKraterGateWork::Bulk()));
			Crew->Gates.Add(Gate);
		}
		static constexpr const TCHAR* Shots[] = { TEXT("friend-at-the-bench"), TEXT("friend-at-the-seller"), TEXT("friend-has-built"), TEXT("friend-has-a-mole"), TEXT("mole-leaves"), nullptr, TEXT("hoist-is-gone"), TEXT("friend-opens-the-gate") };
		ShootAt(Now == 2 || Now == 4 ? 6.2f : Now == 1 ? 5.2f : 3.4f, Shots[Now]); // a picture holds up this game, so not while they click
	}
	if (Clock > (Step == 0 ? 0.f : bOver ? 3.f : Stops[Now].Long))
	{
		FString Seen;
		for (const int32 Level : Crew->Upgrades.Level) { Seen += FString::Printf(TEXT(" %d"), Level); }
		for (int32 Machine = 0; Machine < EKraterMachine::Count; Machine++) { Seen += FString::Printf(TEXT(" | %d paid, %d held"), Crew->Stock.GetSteps(Machine), Crew->Stock.Held[Machine]); }
		UE_LOG(LogKrater, Display, TEXT("KraterDemo: camp after %d: money %.0f, levels%s, %d hoists, %d without a belt, %d moles, %d idle, told \"%s\""), Step, Crew->Money, *Seen, Crew->Hoists.Num(), Crew->GetHoppersWithoutBelt(), Crew->Moles.Num(),
			Crew->Moles.IsEmpty() ? 0 : int32(Crew->Moles[0]->GetWork().bIdle), *Digger->GetNotice());
		Next(Step == 0 ? TEXT("all are in") : bOver ? TEXT("alone again") : Stops[Now].Name);
		for (TActorIterator<AKraterDigger> It(GetWorld()); It && Step <= UE_ARRAY_COUNT(Stops); ++It) // in both games, or one would draw it back
		{
			if ((*It != Digger) == bHost) { It->SetActorLocation(Stops[Step - 1].Friend, false, nullptr, ETeleportType::TeleportPhysics); }
		}
		if (bOver || (!bHost && Step > UE_ARRAY_COUNT(Stops))) { Step = Over; }
	}
}

/** Both are put where the next thing happens by the host's game, as the labyrinth does it, and then use their own keys. */
void AKraterDemo::PlayCoreTogether()
{
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const bool bHost = Crew.HasAuthority();
	const FKraterCoreWork& Work = Crew.Core;
	const AKraterCore& Core = *CastChecked<AKraterCore>(UGameplayStatics::GetActorOfClass(this, AKraterCore::StaticClass()));
	const AKraterMaze& Maze = *Digger->GetMaze();
	const auto Check = [bHost](const TCHAR* What, bool bRight) { UE_LOG(LogKrater, Display, TEXT("KraterDemo: %s, %s: %s"), bHost ? TEXT("host") : TEXT("friend"), What, bRight ? TEXT("right") : TEXT("WRONG")); };
	constexpr double AllAreIn = 26; // on the crew's clock, which is the same in both
	static constexpr const TCHAR* Names[] = { TEXT("before-the-core"), TEXT("first-ring"), TEXT("switch"), TEXT("it-opens"), TEXT("friend-takes-it"), TEXT("to-the-stand"), TEXT("small-world"), TEXT("moon-is-lit"), TEXT("friend-sells") };
	static constexpr float Longs[] = { 7, 7, 7, 14, 5, 9, 7, 6, 8 };
	AKraterDigger* Other = nullptr;
	for (TActorIterator<AKraterDigger> It(GetWorld()); It; ++It) { Other = *It != Digger ? *It : Other; }
	const FVector Seat = AKraterCore::GetSeat();
	const auto LookAt = [this](const FVector& Place)
	{
		const FRotator View = (Place - Digger->GetPawnViewLocation()).Rotation();
		Look(View.Yaw, View.Pitch);
	};
	if (Step == 0)
	{
		Look(90, -20);
		if (bHost && Pressed == 0 && StepTime > 2) // its room, and a pit to see in it
		{
			Pressed = 1;
			Crew.DayStart = FKraterDay::Until(13, *GetDefault<UKraterTuning>()) - Crew.GetServerWorldTimeSeconds();
			Crew.Upgrades.Level[EKraterUpgrade::Tank] = FKraterUpgrades::Top(EKraterUpgrade::Tank, *GetDefault<UKraterTuning>()); // or one of them runs dry down there
			for (int32 N = 0; N < 26; N++)
			{
				const double Turn = N * 2.4, Far = 2.2 * FMath::Sqrt(double(N));
				Digger->GetGround()->Dig({ FVector(-5 + Far * FMath::Cos(Turn), 3 + Far * FMath::Sin(Turn), -0.32 * (26 - N)), 4, EKraterLayer::VoidGlass });
			}
			FKraterLoad Sold;
			for (int32 Layer = EKraterLayer::Dust; Layer <= EKraterLayer::VoidGlass; Layer++) { Sold.Ground[Layer] = 20000; }
			Crew.Moon.Add(Sold, *GetDefault<UKraterTuning>());
			Put(FVector(170, 0, -6600));
		}
		if (Crew.GetServerWorldTimeSeconds() > AllAreIn) { Next(TEXT("all are in")); }
		return;
	}
	const int32 Now = Step - 1;
	if (Now >= UE_ARRAY_COUNT(Names)) // the friend leaves first
	{
		if (!bHost || StepTime > 3) { Step = Over; }
		return;
	}
	if (!Other)
	{
		Check(TEXT("the other is there"), false);
		Step = Over;
		return;
	}
	if (bHost && Pressed == 0)
	{
		Pressed = 1;
		const FVector Middle = Core.GetMiddle();
		switch (Now)
		{
		case 0:
			Digger->PutAt(Middle + FVector(140, 0, 30), FRotator(0, 180, 0));
			Other->PutAt(Middle + FVector(-60, 130, 30), FRotator::ZeroRotator);
			break;
		case 2:
			Crew.Maze.Done = 1;
			Digger->GoToRing(1);
			Other->PutAt(FKraterMazeShape::ToWorld(Maze.GetShape().GetCell({ 1, Maze.GetMaze().Ring[1].Switches[0] }) + FVector(0, 0, 0.95)), FRotator::ZeroRotator);
			break;
		case 3:
			Crew.Maze.Done = FKraterMaze::Rings;
			Digger->GoToRing(FKraterMaze::Rings);
			break;
		case 5:
			Digger->PutAt(Seat + FVector(260, 330, 0), FRotator(0, -90, 0));
			Other->PutAt(Seat + FVector(-60, 620, 0), FRotator(0, -90, 0));
			break;
		case 6:
			Digger->PutAt(Seat + FVector(70, 105, 0), FRotator(0, -90, 0));
			Other->PutAt(Seat + FVector(-70, 105, 0), FRotator(0, -90, 0));
			break;
		case 8:
		{
			FKraterLoad Bag;
			Bag.Kg = 100;
			Bag.Ground[EKraterLayer::Clay] = Bag.Ground[EKraterLayer::Basalt] = 50;
			Other->SetBag(Bag);
			Other->PutAt(FVector(0, -2790, 110), FRotator(16, -68, 0));
			Digger->PutAt(FVector(-500, -1500, 110), FRotator(16, -68, 0));
			break;
		}
		default:;
		}
	}
	const auto Uses = [this](float At) { Hold(EKeys::E, StepTime > At && StepTime < At + 0.2f); };
	bool bRight = true;
	switch (Now)
	{
	case 0: // first the friend goes in, then the host
		if (!Digger->IsInMaze()) { LookAt(StepTime < 2.6f && bHost ? Other->GetActorLocation() : Core.GetMiddle()); }
		ShootAt(2, Names[Now]);
		Uses(bHost ? 4.6f : 3.4f);
		bRight = Digger->IsInMaze() && Other->IsInMaze();
		break;
	case 1: // the friend walks ahead, the host looks after them
		if (bHost) { LookAt(Other->GetActorLocation()); }
		else if (const TOptional<FKraterMazeShape::FSpot> Spot = Maze.Find(Digger->GetActorLocation()); Spot && StepTime > 1)
		{
			const TOptional<FKraterMazeWay> Way = Maze.GetMaze().Ring[Spot->Ring].FindWay(Spot->Cell, Crew.Maze.IsFlipped(Spot->Ring));
			if (Way && Way->Next.Num() > 1 && StepTime < 3.5f)
			{
				const FVector To = FKraterMazeShape::ToWorld(Maze.GetShape().GetCell({ Spot->Ring, Way->Next[1] }));
				LookAt(To + FVector(0, 0, 110));
				Walk(To);
			}
			else { LookAt(Other->GetActorLocation()); }
		}
		ShootAt(bHost ? 2.6f : 5, Names[Now]);
		bRight = FVector::Dist(Digger->GetActorLocation(), Other->GetActorLocation()) > 300;
		break;
	case 2:
		LookAt(bHost ? Other->GetActorLocation() : Maze.GetSwitch({ 1, Maze.GetMaze().Ring[1].Switches[0] }));
		ShootAt(1.6f, TEXT("switch-before"));
		if (!bHost) { Uses(3.2f); }
		ShootAt(5, TEXT("switch-after"));
		bRight = Crew.Maze.IsFlipped(1) && Crew.Maze.Done == 1;
		break;
	case 3: // the host waits at the heart for the friend. Then out, and it opens before both
		if (StepTime < 4) { LookAt(Other->GetActorLocation()); }
		if (StepTime > 6.4f) { LookAt(Core.GetMiddle()); }
		ShootAt(2.6f, TEXT("waits"));
		if (bHost && Pressed == 1 && StepTime > 3.2f)
		{
			Pressed = 2;
			Check(TEXT("the seal waits for the friend"), !Crew.Maze.IsSealBroken() && Maze.CountAtHeart() == FIntPoint(1, 2));
			Other->GoToRing(FKraterMaze::Rings);
		}
		ShootAt(4.6f, TEXT("breaks"));
		Uses(bHost ? 6 : 5.6f);
		ShootAt(12.4f, Names[Now]);
		bRight = !Digger->IsInMaze() && !Other->IsInMaze() && Core.GetOpen() == 1;
		break;
	case 4:
		LookAt(!bHost ? Core.GetMiddle() + FVector(0, 0, StepTime > 2 ? 60 : 0) : Other->GetActorLocation());
		if (!bHost) { Uses(1); }
		ShootAt(3, Names[Now]);
		bRight = (bHost ? Other : Digger.Get())->IsCarrying();
		break;
	case 5:
		if (bHost) { LookAt(Other->GetActorLocation()); }
		else
		{
			LookAt(Seat);
			if (StepTime > 1 && FVector::Dist2D(Digger->GetActorLocation(), Seat) > 170) { Walk(Seat); }
			Uses(5.5f);
		}
		ShootAt(bHost ? 2.2f : 4.9f, Names[Now]);
		bRight = Work.State == FKraterCoreWork::Stands;
		break;
	case 7: // the seed is there
		Look(-60, 12);
		ShootAt(5, Names[Now]);
		bRight = Core.GetFlight() == 1 && CastChecked<AKraterMoon>(UGameplayStatics::GetActorOfClass(this, AKraterMoon::StaticClass()))->GetHeart() == 1;
		break;
	case 8: // and the dust of what the friend sells goes the same way
		Look(-68, 16);
		if (!bHost) { Uses(1.5f); }
		ShootAt(4.4f, Names[Now]);
		bRight = (bHost ? Other : Digger.Get())->GetBag().Kg == 0;
		break;
	default:
		if (StepTime < 3.2f) { LookAt(Seat); }
		else { Look(-60, 12); }
		ShootAt(3, Names[Now]);
		ShootAt(5.2f, TEXT("seed-flies"));
		bRight = Core.GetOpen() == 1 && Core.GetTiny().IsThere() && Core.CountTinyRobots() == 2;
	}
	double Until = AllAreIn;
	for (int32 N = 0; N <= Now; N++) { Until += Longs[N]; }
	if (Crew.GetServerWorldTimeSeconds() > Until)
	{
		Check(Names[Now], bRight);
		Next(Names[Now]);
	}
}

/** Leaves a dig in the middle of its work, or shows how it goes on. */
void AKraterDemo::PlayKept()
{
	AKraterGameState* Crew = GetWorld()->GetGameStateChecked<AKraterGameState>();
	const FKraterField& Field = Digger->GetGround()->GetField();
	constexpr int32 Back = 10;
	const auto Count = [&](const TCHAR* When)
	{
		FString Tunnels;
		int32 Away = 0;
		double InTheAir = 0;
		for (const AKraterNest* Nest : Crew->Nests)
		{
			Away += Nest->GetAway();
			for (const FKraterDrone& Drone : Nest->GetWork().Drones) { InTheAir += Drone.Load.Kg; }
		}
		for (const AKraterMole* Mole : Crew->Moles) { Tunnels += FString::Printf(TEXT(" %d"), Mole->GetWork().Nodes.Num()); }
		FString Sky;
		for (const AKraterCatcher* Catcher : Crew->Catchers) { Sky += FString::Printf(TEXT(" a catcher with %.0f kg,"), Catcher->GetWork().Hopper.Kg); }
		for (const AKraterLaser* Laser : Crew->Lasers) { Sky += FString::Printf(TEXT(" a laser at %.1f m,"), Laser->GetStand().Foot.Z); }
		int32 Dug = 0;
		for (const FKraterCrystal& Crystal : Field.GetCrystals()) { Dug += Crystal.bDug; }
		const TArray<uint8> Ground = Field.Pack();
		UE_LOG(LogKrater, Display, TEXT("KraterDemo: %s | money %.0f, %.2f o'clock, at %s looking %s, bag %.1f kg, %d hoists, %d shakers, %d drills, %d moles with tunnels of%s steps, %d and %d piles on the belts, %d crystals dug, gate %s with %.1f openings, %d nests with %d drones away and %.0f kg in the air,%s ground %d bytes %08x"),
			When, Crew->Money, Crew->GetDay().Hour, *Digger->GetActorLocation().ToCompactString(), *Digger->GetControlRotation().ToCompactString(), Digger->GetBag().Kg,
			Crew->Hoists.Num(), Crew->Shakers.Num(), Crew->Bores.Num(), Crew->Moles.Num(), *Tunnels, Crew->Belt.Lines[0].Piles.Num(), Crew->Belt.Lines[1].Piles.Num(), Dug, Crew->Stock.bOpen[EKraterMachine::Gate] ? TEXT("bought") : TEXT("locked"), Crew->Gate.Stored, Crew->Nests.Num(), Away, InTheAir, *Sky, Ground.Num(), FCrc::MemCrc32(Ground.GetData(), Ground.Num()));
	};
	if (Step == 0 && !Pressed && !Crew->Hoists.IsEmpty())
	{
		Count(TEXT("back"));
		Step = Back;
	}
	switch (Step)
	{
	case 0:
		if (Pressed < CrowdParts && StepTime > 1 + Pressed * 0.17f) { AddToCrowd(Pressed++); }
		if (StepTime > 6) { Next(TEXT("the crowd is up")); }
		break;
	case 1: // something into the bag, where no hoist takes it
		if (StepTime < 0.1f) { Put(FVector(-250, -2550, 110)); }
		Look(-90, -50);
		Hold(EKeys::LeftMouseButton, StepTime > 1 && StepTime < 2);
		if (StepTime > 3) { Next(TEXT("a bag")); }
		break;
	case 2: // then the player stands and looks a way that no new game begins with
		Look(76.5f, -21.5f);
		ShootAt(5, TEXT("kept-before"));
		if (StepTime > 7)
		{
			Count(TEXT("leaves"));
			Next(TEXT("left"));
			Step = Over;
		}
		break;
	case Back:
		ShootAt(5, TEXT("kept-after"));
		if (StepTime > 12) { Next(TEXT("it goes on")); }
		break;
	default:
		Step = Over;
	}
}

void AKraterDemo::AddToCrowd(int32 Nth) const
{
	AKraterGameState* Crew = GetWorld()->GetGameStateChecked<AKraterGameState>();
	AKraterGround* Ground = Digger->GetGround();
	const FKraterField& Field = Ground->GetField();
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const FVector Feet = Ground->ToField(Digger->GetActorLocation());
	TArray<double> Others;
	for (const FKraterRimHopper& Hopper : Crew->GetHoppers()) { Others.Add(Hopper.Along); }
	FKraterSite Site;
	for (const AKraterShaker* Shaker : Crew->Shakers) { Site.Shakers.Add(Shaker->GetStand().Foot); }
	for (const AKraterBore* Bore : Crew->Bores) { Site.Bores.Add(Bore->GetStand().Foot); }
	for (const AKraterHoist* Hoist : Crew->Hoists) { Site.Buckets.Add(Hoist->GetSpot().Bucket); }

	const TCHAR* Problem = nullptr;
	const auto Shelf = [&](const FVector2D& Place) // the pit's walls are too steep to stand on: level with the lowest ground a step away, and open above
	{
		const double Top = Field.TopAt(Place.X, Place.Y);
		double Low = Top;
		for (int32 Turn = 0; Turn < 360; Turn += 45)
		{
			const FVector2D Beside = Place + FVector2D(1.3, 0).GetRotated(Turn);
			Low = FMath::Min(Low, Field.TopAt(Beside.X, Beside.Y));
		}
		for (double Up = Low + 2; Up < Top + 8; Up++) { Ground->Dig({ FVector(Place, Up), 3, EKraterLayer::VoidGlass }); }
		return FVector(Place, Field.TopAt(Place.X, Place.Y));
	};
	const auto AddBore = [&](const FVector2D& Place)
	{
		const FKraterPlan Plan = Site.PlaceBore(Field, Shelf(Place), Feet);
		AKraterBore* Bore = GetWorld()->SpawnActor<AKraterBore>();
		Bore->Start(Plan.Stand);
		Crew->Bores.Add(Bore);
		Problem = Plan.Problem;
	};
	const auto AddShaker = [&](const FVector& Place)
	{
		const FKraterPlan Plan = Site.PlaceShaker(Field, Place, Feet);
		AKraterShaker* Shaker = GetWorld()->SpawnActor<AKraterShaker>();
		Shaker->Start(Plan.Stand);
		Crew->Shakers.Add(Shaker);
		Problem = Plan.Problem;
	};
	FVector2D Inward;
	switch (Nth)
	{
	case 0:
		for (int32 Kind = 0; Kind < EKraterUpgrade::Count; Kind++) { Crew->Upgrades.Level[Kind] = FKraterUpgrades::Top(Kind, Tune); }
		for (int32 Machine = 0; Machine < EKraterMachine::Count; Machine++) { Crew->Stock.bOpen[Machine] = true; Crew->Stock.Owned[Machine] = Machine == EKraterMachine::Belt ? 6 : Tune.MachinePrice[Machine].Top; }
		DigBigPit();
		break;
	case 1: case 2: case 3: case 4: case 5: case 6: // a hoist, and a drill right under its bucket
	{
		constexpr double Along[] = { 16, 42, 84, 100, 150, 212 };
		const FKraterHoistSpot Spot = FKraterHoistSpot::Plan(KraterRing::At(Along[Nth - 1], Inward), 0, Tune);
		AKraterHoist* Hoist = GetWorld()->SpawnActor<AKraterHoist>();
		Hoist->Start(Spot);
		Crew->Hoists.Add(Hoist);
		Site.Buckets.Add(Spot.Bucket);
		AddBore(Spot.Bucket);
		Problem = Problem ? Problem : Spot.Problem(Feet, Others);
		break;
	}
	case 7: // two more drills, where a bucket still reaches them
		AddBore(FreeDrill);
		break;
	case 8:
		AddBore(FreeDrill.GetRotated(90));
		break;
	case 9: case 10: case 11: case 12: // each mole down along one edge of the claim, where the ground is still whole
	{
		const FVector2D Place = KraterRing::At(51 + (Nth - 9) * KraterRing::Side, Inward);
		const FKraterMoleSpot Spot = FKraterMoleSpot::Plan(Place);
		AKraterMole* Mole = GetWorld()->SpawnActor<AKraterMole>();
		Mole->Start(Spot);
		Crew->Moles.Add(Mole);
		const FKraterMoleWay Way = Mole->Plan(FVector(Place + Inward * 42, -30));
		Mole->Send(Way);
		Problem = Way.Problem == FKraterMoleWay::None ? Spot.Problem(Feet, Others) : TEXT("no way for the mole");
		break;
	}
	case 13: // the core on its stand, the gate, the nests, the belts, and enough in the moles' hoppers to keep them full to the end
	{
		Crew->Maze.Break();
		Crew->Core.State = FKraterCoreWork::Stands;
		const FKraterPlan Plan = Site.PlaceGate(Field, Shelf(FreeDrill.GetRotated(180)), Feet, Tune);
		AKraterGate* Gate = GetWorld()->SpawnActor<AKraterGate>();
		Gate->Start(Plan.Stand);
		Crew->Gates.Add(Gate);
		Problem = Plan.Problem;
		for (const FVector& Place : { FVector(-38, 8, 0), FVector(-38, -4, 0), FVector(38, 10, 0) })
		{
			const FKraterPlan Pad = Site.PlaceNest(Place, Feet);
			AKraterNest* Nest = GetWorld()->SpawnActor<AKraterNest>();
			Nest->Start(Pad.Stand);
			Crew->Nests.Add(Nest);
			Site.Nests.Add(Pad.Stand.Foot);
			Problem = Problem ? Problem : Pad.Problem;
		}
		for (const FVector& Place : { FVector(-38, -14, 0), FVector(38, 1, 0), FVector(38, -8, 0) })
		{
			const FKraterPlan Pad = Site.PlaceCatcher(Place, Feet);
			AKraterCatcher* Catcher = GetWorld()->SpawnActor<AKraterCatcher>();
			Catcher->Start(Pad.Stand);
			Crew->Catchers.Add(Catcher);
			Site.Catchers.Add(Pad.Stand.Foot);
			Problem = Problem ? Problem : Pad.Problem;
		}
		for (const double Along : { 51, 100, 150, 237, 212, 175 })
		{
			if (HasDrones() && FKraterBelts::SideOf(Along) == 1) { continue; }
			Crew->Belt.Lines[FKraterBelts::SideOf(Along)].Lay(FKraterBelts::WayOf(Along));
		}
		for (AKraterMole* Mole : Crew->Moles)
		{
			FKraterLoad Load = { 400000, 80000 };
			for (float& Kilos : Load.Ground) { Kilos = Load.Kg / UE_ARRAY_COUNT(Load.Ground); }
			for (float& Count : Load.Crystals) { Count = 2000; }
			Mole->GetHopper().Add(Load);
		}
		break;
	}
	case CrowdShakers: case CrowdShakers + 1: // on the decks of those two
		AddShaker(Site.Bores[Nth - CrowdShakers + 6]);
		break;
	case CrowdLasers: case CrowdLasers + 1: // where the ground is highest among the places that the others leave free
	{
		for (const AKraterGate* Gate : Crew->Gates) { Site.Gates.Add(Gate->GetStand().Foot); }
		for (const AKraterLaser* Laser : Crew->Lasers) { Site.Lasers.Add(Laser->GetStand().Foot); }
		FKraterPlan Best;
		Best.Problem = TEXT("no room for a laser");
		for (double X = -23; X <= 23; X++)
		{
			for (double Y = -23; Y <= 23; Y++)
			{
				const FVector2D Place(X, Y);
				if (FVector2D::Distance(Place, DigFrom) < 7 || FVector2D::Distance(Place, DigFrom.GetRotated(90)) < 7) { continue; }
				const FKraterPlan Plan = Site.PlaceLaser(Field, FVector(Place, Field.TopAt(X, Y)), Feet);
				if (!Plan.Problem && (Best.Problem || Plan.Stand.Foot.Z > Best.Stand.Foot.Z)) { Best = Plan; }
			}
		}
		Problem = Best.Problem;
		if (Problem) { break; }
		AKraterLaser* Laser = GetWorld()->SpawnActor<AKraterLaser>();
		Laser->Start(Best.Stand);
		Crew->Lasers.Add(Laser);
		break;
	}
	default: // and near where the digging will be
		AddShaker(Shelf(Nth == CrowdShakers + 2 ? NearDig : NearDig.GetRotated(90)));
	}
	if (Problem)
	{
		UE_LOG(LogKrater, Display, TEXT("KraterDemo: IT CANNOT STAND THERE, part %d: %s"), Nth, Problem);
	}
}
