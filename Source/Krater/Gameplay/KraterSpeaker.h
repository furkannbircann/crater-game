#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "KraterSpeaker.generated.h"

class UAudioComponent;
class USoundAttenuation;
class USoundWave;

/** Every sound of the game, from make_sounds.py, cut_sounds.py and cut_made.py in tools/asset-pipeline. The ones from Drill on run until they are stopped. */
enum class EKraterSound : uint8
{
	Dig, Clank, Step, Land, Crystal, Coin, Buy, Sale, No, Click, Pour, Dump, Shutter, Build, Strike, Flare, Depart, Reserve, PowerDown, Refuel, Scan, LampOn, LampOff, Plug, Switch, LampLow, GateOpen, GatePass, DroneDraw, DroneDrop, StoneFall, StoneCatch, StoneCrush, OrbitAim, GlassStep, MazeTile, MazeSwitch, MazeDoor, MazeSeal, CoreOpen, CoreLift, CoreDown, DustRise, SeedFly, MoonKindle, BridgeStep, MoonStones, MoonFill, VeinLight, HeartCrack, HeartLight, MoonBurst, StarBorn, BlastWave, MachineBreak, MachineMend, MirrorCatch, SealWake, LidOpen, GiantDig, GiantVoice, GiantTurn, CrystalLand, CrystalTake, SmallLand, SmallFire, SmallVoice, Press, Pass, SwarmCheer,
	Drill, GateHum, DroneFly, OrbitBeam, Grind, Bore, Laser, Ion, Gravity, Singularity, Jet, Winch, Belt, Pump, Charge, Mole, Fire, Wind, Deep, Night, MazeAir, MazeHeart, TinyPick, BridgeRoll, Quake, MirrorTurn, SealClimb, MenuSong,
	Count
};

/** How the place sounds at a depth: the wind over the crater, the hum under it, and how much everything echoes. From 0 to 1. */
struct FKraterAir
{
	float Wind = 1, Deep = 0, Echo = 0;

	/** Metres is how far under the crater floor the ears are. */
	static FKraterAir At(float Metres);
};

/** A place that sounds come from: the player's own ears, or a machine that fades away with distance. */
UCLASS()
class UKraterSpeaker : public USceneComponent
{
	GENERATED_BODY()

public:
	UKraterSpeaker();

	/** Puts it out in the world: it is loudest within Near metres and silent beyond Far. Without this it is in the player's ears. */
	void SetReach(float Near, float Far);

	/** Plays a sound once. */
	void Play(EKraterSound Sound, float Volume = 1, float Pitch = 1);

	/** Plays a sound of the screens once. It is heard while the game stands still too. */
	void PlayFlat(EKraterSound Sound, float Volume = 1, float Pitch = 1);

	/** Starts a song of the screens from its beginning, or lets it fade away. It is heard while the game stands still too. */
	void Sing(EKraterSound Song, bool bOn);

	/** Keeps a sound running at this volume. Zero stops it. Below, if it is given, is the highest pitch that comes through, in hertz: ground swallows what is above. */
	void Run(EKraterSound Sound, float Volume, float Pitch = 1, float Below = 0);

	/** Stops all that runs. */
	void Silence();

	/** One take of a sound, or null when there is no such take. */
	static USoundWave* Find(EKraterSound Sound, int32 Take);

private:
	/** How its sounds travel to the ears. */
	USoundAttenuation* GetWay();

	/** All takes of all sounds in order. Only the class's default object has them. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<USoundWave>> Waves;
	/** The sounds that run, each at its own place in the list of sounds. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UAudioComponent>> Running;
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> Singer;
	UPROPERTY(Transient)
	TObjectPtr<USoundAttenuation> Way;

	float NearCm = 0, FarCm = 0;
	int32 LastTake = 0;
};
