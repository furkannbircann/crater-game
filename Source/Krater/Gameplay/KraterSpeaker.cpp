#include "KraterSpeaker.h"
#include "KraterOpening.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** Real ones are cut from recordings, Made ones were generated, the others are made out of numbers. The files are all equally loud, so these volumes are the whole mix. Sway is how far the pitch may differ from one time to the next. */
	struct FTakes
	{
		const TCHAR* Name;
		int32 Count;
		float Volume, Sway;
	};
	constexpr FTakes KraterSounds[] = {
		{ TEXT("RealDig"), 6, 1.3f, 0.06f }, { TEXT("MadeClank"), 5, 1.f, 0.04f }, { TEXT("MadeSandStep"), 8, 0.75f, 0.05f }, { TEXT("MadeLand"), 1, 0.75f, 0.05f },
		{ TEXT("MadeOre"), 1, 1.1f, 0 }, { TEXT("MadeCoin"), 1, 2.1f, 0 }, { TEXT("RealWrench"), 4, 1.4f, 0.05f }, { TEXT("MadeSale"), 1, 1.5f, 0 }, { TEXT("MadeNo"), 1, 0.8f, 0 }, { TEXT("MadeClick"), 1, 0.7f, 0 },
		{ TEXT("MadePour"), 3, 0.9f, 0.04f }, { TEXT("MadeDump"), 1, 2.2f, 0.04f }, { TEXT("RealShutter"), 1, 1.8f, 0 }, { TEXT("MadeBuild"), 1, 1.5f, 0 }, { TEXT("MadeStrike"), 1, 4.f, 0.05f }, { TEXT("RealFlare"), 1, 1.6f, 0.04f }, { TEXT("MadeDepart"), 1, 1.3f, 0.02f },
		{ TEXT("MadeReserve"), 1, 1.2f, 0 }, { TEXT("MadePowerDown"), 1, 1.5f, 0 }, { TEXT("MadeRefuel"), 1, 0.9f, 0.03f }, { TEXT("MadeScan"), 1, 1.4f, 0 }, { TEXT("MadeLampOn"), 1, 1.f, 0.05f }, { TEXT("MadeLampOff"), 1, 1.f, 0.05f },
		{ TEXT("MadePlug"), 1, 1.2f, 0.04f }, { TEXT("MadeSwitch"), 1, 0.65f, 0.03f }, { TEXT("MadeLampLow"), 1, 1.1f, 0 }, { TEXT("MadeGateOpen"), 1, 1.4f, 0.02f }, { TEXT("MadeGatePass"), 1, 1.6f, 0 }, { TEXT("MadeDroneDraw"), 1, 1.1f, 0.04f }, { TEXT("MadeDroneDrop"), 1, 1.2f, 0.05f },
		{ TEXT("RealStoneFall"), 1, 2.2f, 0.04f }, { TEXT("MadeStoneCatch"), 1, 2.4f, 0.04f }, { TEXT("MadeStoneCrush"), 1, 1.6f, 0.04f }, { TEXT("MadeOrbitAim"), 1, 2.2f, 0 },
		{ TEXT("MadeGlassStep"), 8, 0.55f, 0.05f }, { TEXT("MadeMazeTile"), 1, 0.5f, 0.12f }, { TEXT("MadeMazeSwitch"), 1, 1.3f, 0.02f }, { TEXT("MadeMazeDoor"), 1, 1.5f, 0 }, { TEXT("MadeMazeSeal"), 1, 2.f, 0 }, { TEXT("MadeCoreOpen"), 1, 1.8f, 0 }, { TEXT("MadeCoreLift"), 1, 1.4f, 0.03f }, { TEXT("MadeCoreDown"), 1, 1.6f, 0.03f }, { TEXT("MadeDustRise"), 1, 1.2f, 0.06f }, { TEXT("MadeSeedFly"), 1, 1.6f, 0 }, { TEXT("MadeMoonKindle"), 1, 2.4f, 0 }, { TEXT("MadeBridgeStep"), 1, 1.2f, 0.03f }, { TEXT("MadeMoonStones"), 1, 2.4f, 0 }, { TEXT("MadeMoonGateFill"), 1, 1.6f, 0 },
		{ TEXT("MadeVeinLight"), 1, 2.f, 0.03f }, { TEXT("MadeHeartCrack"), 1, 2.4f, 0 }, { TEXT("MadeHeartLight"), 1, 2.2f, 0 }, { TEXT("MadeMoonBurst"), 1, 2.6f, 0 }, { TEXT("MadeStarBorn"), 1, 1.8f, 0 },
		{ TEXT("MadeBlastWave"), 1, 3.2f, 0 }, { TEXT("MadeMachineBreak"), 1, 2.2f, 0.06f }, { TEXT("MadeMachineMend"), 1, 1.8f, 0.03f }, { TEXT("MadeMirrorCatch"), 1, 1.8f, 0.04f }, { TEXT("MadeSealWake"), 1, 2.4f, 0 }, { TEXT("MadeLidOpen"), 1, 2.6f, 0 }, { TEXT("MadeGiantDig"), 1, 1.6f, 0.05f }, { TEXT("MadeGiantVoice"), 1, 2.4f, 0 }, { TEXT("MadeGiantTurn"), 1, 2.2f, 0.03f }, { TEXT("MadeCrystalLand"), 1, 3.f, 0 }, { TEXT("MadeCrystalTake"), 1, 1.6f, 0 }, { TEXT("MadeSmallLand"), 1, 1.1f, 0 }, { TEXT("MadeSmallFire"), 1, 1.3f, 0 }, { TEXT("MadeSmallVoice"), 1, 1.1f, 0 }, { TEXT("MadePress"), 1, 0.9f, 0 }, { TEXT("MadePass"), 1, 0.4f, 0 }, { TEXT("MadeSwarmCheer"), 1, 0.52f, 0 },
		{ TEXT("MadeDrill"), 1, 2.f }, { TEXT("MadeGateLight"), 1, 1.8f }, { TEXT("MadeDroneFly"), 1, 1.7f }, { TEXT("RealOrbitBeam"), 1, 2.4f }, { TEXT("MadeGrind"), 1, 2.2f }, { TEXT("MadeBore"), 1, 2.6f }, { TEXT("MadeLaser"), 1, 1.8f }, { TEXT("MadeIon"), 1, 2.6f }, { TEXT("MadeGravity"), 1, 2.6f }, { TEXT("MadeSingularity"), 1, 2.9f },
		{ TEXT("MadeJet"), 1, 2.6f }, { TEXT("MadeWinch"), 1, 2.f }, { TEXT("MadeBelt"), 1, 1.4f }, { TEXT("MadeFuelPump"), 1, 1.5f }, { TEXT("MadeCharger"), 1, 1.8f }, { TEXT("RealMole"), 1, 2.4f }, { TEXT("MadeFire"), 1, 0.9f }, { TEXT("Wind"), 1, 0.45f }, { TEXT("MadeDeep"), 1, 0.9f }, { TEXT("RealNight"), 1, 0.4f }, { TEXT("MadeMazeAir"), 1, 0.3f }, { TEXT("MadeMazeHeart"), 1, 1.4f }, { TEXT("MadeTinyPick"), 1, 0.8f }, { TEXT("MadeBridgeRun"), 1, 1.8f }, { TEXT("MadeQuake"), 1, 2.6f }, { TEXT("MadeMirrorTurn"), 1, 1.2f }, { TEXT("MadeSealClimb"), 1, 1.8f }, { TEXT("MadeMenuSong"), 1, 0.6f },
	};
	static_assert(UE_ARRAY_COUNT(KraterSounds) == int32(EKraterSound::Count));
}

FKraterAir FKraterAir::At(float Metres)
{
	const float Under = FMath::Max(0.f, Metres);
	return { FMath::Max(0.06f, FMath::Exp(-Under / 5)), FMath::SmoothStep(3.f, 24.f, Under), FMath::SmoothStep(1.f, 22.f, Under) };
}

UKraterSpeaker::UKraterSpeaker()
{
	if (HasAnyFlags(RF_ClassDefaultObject))
	{
		for (const FTakes& Takes : KraterSounds)
		{
			for (int32 N = 1; N <= Takes.Count; N++)
			{
				const FString Name = Takes.Count > 1 ? FString::Printf(TEXT("S_%s%d"), Takes.Name, N) : FString::Printf(TEXT("S_%s"), Takes.Name);
				ConstructorHelpers::FObjectFinder<USoundWave> Wave(*FString::Printf(TEXT("/Game/Krater/Sounds/%s.%s"), *Name, *Name));
				Waves.Add(Wave.Object);
			}
		}
	}
}

USoundWave* UKraterSpeaker::Find(EKraterSound Sound, int32 Take)
{
	int32 First = 0;
	for (int32 N = 0; N < int32(Sound); N++)
	{
		First += KraterSounds[N].Count;
	}
	return Take >= 0 && Take < KraterSounds[int32(Sound)].Count ? GetDefault<UKraterSpeaker>()->Waves[First + Take] : nullptr;
}

void UKraterSpeaker::SetReach(float Near, float Far)
{
	NearCm = Near * 100;
	FarCm = Far * 100;
}

USoundAttenuation* UKraterSpeaker::GetWay()
{
	if (!Way)
	{
		Way = NewObject<USoundAttenuation>(this);
		FSoundAttenuationSettings& To = Way->Attenuation;
		const bool bFar = FarCm > 0;
		To.bAttenuate = To.bSpatialize = To.bAttenuateWithLPF = bFar;
		To.AttenuationShape = EAttenuationShape::Sphere;
		To.AttenuationShapeExtents = FVector(NearCm);
		To.FalloffDistance = FarCm - NearCm;
		To.DistanceAlgorithm = EAttenuationDistanceModel::NaturalSound;
		To.dBAttenuationAtMax = -48;
		To.LPFRadiusMin = NearCm;
		To.LPFRadiusMax = FarCm;
		To.LPFFrequencyAtMax = 1500;
		To.bEnableReverbSend = true; // how much of it echoes depends on how deep the player is
		To.ReverbSendMethod = EReverbSendMethod::Manual;
		To.ManualReverbSendLevel = 0.5f;
	}
	return Way;
}

void UKraterSpeaker::Play(EKraterSound Sound, float Volume, float Pitch)
{
	if (FKraterOpening::GetScreen()) { return; }
	const FTakes& Takes = KraterSounds[int32(Sound)];
	LastTake = (LastTake + FMath::RandRange(1, FMath::Max(1, Takes.Count - 1))) % Takes.Count; // never the same one twice in a row
	UGameplayStatics::SpawnSoundAttached(Find(Sound, LastTake), this, NAME_None, FVector::ZeroVector, EAttachLocation::KeepRelativeOffset, false, Takes.Volume * Volume, Pitch * FMath::FRandRange(1 - Takes.Sway, 1 + Takes.Sway), 0, GetWay());
}

void UKraterSpeaker::PlayFlat(EKraterSound Sound, float Volume, float Pitch)
{
	if (FKraterOpening::GetScreen()) { return; }
	UGameplayStatics::PlaySound2D(this, Find(Sound, 0), KraterSounds[int32(Sound)].Volume * Volume, Pitch, 0, nullptr, nullptr, true);
}

void UKraterSpeaker::Sing(EKraterSound Song, bool bOn)
{
	if (Singer)
	{
		Singer->FadeOut(1.5f, 0);
		Singer = nullptr;
	}
	if (bOn)
	{
		Singer = UGameplayStatics::CreateSound2D(this, Find(Song, 0), KraterSounds[int32(Song)].Volume);
		if (Singer) // none without a sound card
		{
			Singer->FadeIn(1.5f);
		}
	}
}

void UKraterSpeaker::Silence()
{
	for (UAudioComponent* Voice : Running)
	{
		if (Voice)
		{
			Voice->Stop();
		}
	}
}

void UKraterSpeaker::Run(EKraterSound Sound, float Volume, float Pitch, float Below)
{
	if (FKraterOpening::GetScreen()) { return; }
	Running.SetNum(int32(EKraterSound::Count));
	TObjectPtr<UAudioComponent>& Voice = Running[int32(Sound)];
	if (Volume < 0.004f)
	{
		if (Voice && Voice->IsPlaying())
		{
			Voice->Stop();
		}
		return;
	}
	if (!Voice)
	{
		Voice = NewObject<UAudioComponent>(GetOwner());
		Voice->SetupAttachment(this);
		Voice->bAutoActivate = false;
		Voice->SetSound(Find(Sound, 0));
		Voice->AttenuationSettings = GetWay();
		Voice->RegisterComponent();
	}
	Voice->SetVolumeMultiplier(KraterSounds[int32(Sound)].Volume * Volume);
	Voice->SetPitchMultiplier(Pitch);
	Voice->SetLowPassFilterEnabled(Below > 0);
	Voice->SetLowPassFilterFrequency(Below > 0 ? Below : MAX_FILTER_FREQUENCY);
	if (!Voice->IsPlaying())
	{
		Voice->Play(FMath::FRand() * Voice->Sound->GetDuration()); // two machines of a kind do not run in step
	}
}
