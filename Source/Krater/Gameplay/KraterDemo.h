#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KraterDemo.generated.h"

class ACameraActor;
class AKraterDigger;

/**
 * Plays a short dig by itself, takes pictures, writes what it measured to the log, then quits.
 * Development builds only: start the game with -KraterDemo -KraterShots=<folder>. Without a folder it takes no pictures, for they stall the game.
 * tools/perf/measure.py plays it to measure every frame: in the engine's CSV profile KraterStep is the step a frame counts for, or 0 when it does not count.
 * -KraterLast=<step> stops it early. -KraterHoist, -KraterBelt, -KraterShaker, -KraterBore and -KraterMole play with that machine instead, and -KraterTools digs with every tool.
 * -KraterCrowd puts up every machine the crew may own, at its last level: what the game costs when it is full. With -KraterDrones the belts of one side are left out, and the drones fly.
 * -KraterKept with -KraterSave=<name> puts up that crowd and leaves. Started again with the same name it touches nothing, and shows what has come back.
 * With -KraterSpan both bridge cranes stand across it.
 * With -KraterCrew three more players stand in its camp, so that four small robots dig in the core.
 * -KraterCoop shows that crowd, and to each player the robot of the other, in two games at once: one is started with /Engine/Maps/Entry?listen, the other with the address 127.0.0.1 some seconds later.
 * -KraterCoop with -KraterCamp lets the friend shop, build, send a mole and take a hoist down in the host's dig, with -ini:Game:[/Script/Krater.KraterTuning]:StartMoney=60000.
 * -KraterCoop with -KraterCore takes both to the core, through a part of the star labyrinth and back, lets the friend carry it to its stand, shows both the small world, the seed that flies into the moon and the dust of what the friend sells: each game says what went wrong.
 * -KraterCoop with -KraterReturn: the host has that crowd, the friend digs, and with -KraterCut their line breaks. Started again without it they come back, and go along to a new dig and to the old one, until the host leaves.
 * The host needs a -KraterSave=<name> that is not there yet, and both need a -GameUserSettingsINI=<file>, the friend the same one both times: it says who they are.
 * -KraterRobot films a player as the others see it: walking, turning, flying, and digging with three tools. -KraterDesign=<number> puts on another design.
 * -KraterTaps opens and closes the workbench with short and long presses of E, and says which went wrong.
 * -KraterCheats with -KraterSave=<name> types the word for the cheats, uses their screen, leaves for the dig before them and for a new one, and says what went wrong.
 * -KraterFuel digs far down on the last of a tank, is warned, fills up at the pump, runs dry, wakes at the pump, and buys a bigger tank: it says what went wrong.
 * -KraterStation sells, fills up and charges with a key that is for what is looked at, walks out of reach, shows the hoses in another robot, lets the head lamp run down, and improves both stations: it says what went wrong.
 * -KraterGear buys lamps, hangs them in a tunnel, takes one off, digs another loose, looks for ore, and buys a better scanner, with StartMoney=30: it says what went wrong.
 * -KraterGate buys the gate, stands it in a hall far down, goes through it and back, finds it empty, films another player who passes, and takes it down, with StartMoney=40000: it says what went wrong.
 * -KraterHaul lets a drill stop with a shaker on top, and a drone bring both to another place: it says what went wrong.
 * -KraterNest buys the drones' nest, builds it behind the belt, follows a drone to a drill and to the furnace, looks at a drill with a roof, sends three drones by day and by night, and takes the nest down with them in the air, with StartMoney=65000: it says what went wrong.
 * -KraterView looks at the camp, the sky and the horizon, and at dug ground with the head lamp and without it, always from the same spots.
 * -KraterBridge buys the bridge crane, builds it across the pit, sends its bucket on and back from the control post, digs in the middle, follows the ground to the rim and the furnace, and walks over it, with StartMoney=8000: it says what went wrong.
 * -KraterSky buys the asteroid catcher and the orbital laser, follows a stone into the claws and into the bin by day and by night, watches the beam burn its shaft, steps into it, and takes the laser down, with StartMoney=2750000: it says what went wrong.
 * -KraterMaze goes into the star labyrinth, has the way shown, walks all six rings to the heart on its own feet, sees the seal break, and comes out where it went in: it says what went wrong.
 * -KraterCore digs to the core far down, goes into the labyrinth there and comes back when the seal is broken, sees it open, carries it, puts it down and takes it to its stand, looks at the small world in it, and films a robot that carries it: it says what went wrong.
 * -KraterMenu goes through the start menu, its settings, the menu of Escape and all other screens, and shows the gauges at the edge, far down, while building and with an empty tank: it says what went wrong.
 * -KraterSound also writes what was heard in each step, as raw 32-bit floats, and tries the volume keys, which changes the volume that is kept.
 */
UCLASS()
class AKraterDemo : public AActor
{
	GENERATED_BODY()

public:
	AKraterDemo();
	virtual void Tick(float DeltaSeconds) override;

private:
	/** The step after the last one: the game quits. */
	static constexpr int32 Over = MAX_int32;

	/** Goes on with the tour that the command line asks for. */
	void Play();
	/** Whether this frame counts. Saving a picture stalls the game, and so does the first moment after a jump to another place. */
	bool IsMeasured() const { return StepTime > (Step == 0 ? 3.f : 0.5f) && (ShotTime < 0 || StepTime > ShotTime + 1); }
	/** Ends the game once the profile of its frames is written, if there is one. */
	void Quit() const;
	/** Holds a key down or lets it go, the way the keyboard does. */
	void Hold(const FKey& Key, bool bDown);
	/** Presses keys on whatever has the focus, one every quarter of a second. */
	void Press(const TArray<FKey>& Keys, float From);
	/** Clicks with the mouse as the Nth thing pressed in this step, at this share of the view across and down. */
	void Click(float X, float Y, float From, int32 Nth);
	void MoveMouse(float X, float Y) const;
	void Look(float Yaw, float Pitch) const;
	void Walk(const FVector& To) const;
	/** Takes the step's picture once its time has come. */
	void ShootAt(float Seconds, const TCHAR* Name, bool bUI = true);
	/** Writes the step's measurements and goes to the next one. */
	void Next(const TCHAR* Measured);
	/** Writes what was heard in the step that ends, and listens on. */
	void Record(const FString& Name) const;
	void PlayHoist();
	void PlayBelt();
	void PlayBridge();
	void PlayView();
	void PlayGallery();
	void PlaySwarm();
	void PlayShaker();
	void PlayBore();
	void PlayMole();
	void PlayCrowd();
	void PlayKept();
	void PlayCoop();
	void PlayLocalCrew(int32 Seat, float Delta);
	void PlayCamp();
	void PlayCoreTogether();
	void PlayReturn();
	/** Puts up the crowd piece by piece. */
	void AddToCrowd(int32 Nth) const;
	void PlayTools();
	void PlayTaps();
	void PlayCheats();
	void PlayFuel();
	void PlayGear();
	void PlayStation();
	void PlayGate();
	void PlayNest();
	void PlayHaul();
	void PlaySky();
	void PlayMoon();
	void PlayMoonGate();
	void PlayMaze();
	void PlayMoonDig();
	void PlayStar();
	void PlayMirrors();
	/** The golden seal, how the star's light wakes it, and its lines on their way up. */
	void PlaySeal();
	/** The golden lines over all of the land, the lid of the sky, and the giant behind it. */
	void PlayLid();
	/** Light on the giant's shovel and face, its crystal on the crater floor, and that in the pocket. */
	void PlayGift();
	/** That crystal dropped into the small world, its furnace and its robots, and the giant that looks up. */
	void PlaySmallWorld();
	void PlayBlast();
	void PlayCore();
	void PlayFriends();
	void PlayMenu();
	void PlayWork();
	void PlayRobot();
	/** Takes a picture of every frame from a moment on. Only with -UseFixedTimeStep do they show even steps. */
	void Film(float From, int32 Count, const TCHAR* Name);
	void DigBigPit() const;
	void Put(const FVector& Place) const;

	UPROPERTY(Transient)
	TObjectPtr<AKraterDigger> Digger;
	/** The world's time when a menu stopped it. */
	double LastPause = 0;
	/** The one that is filmed, and what films it. */
	UPROPERTY(Transient)
	TObjectPtr<AKraterDigger> Actor;
	UPROPERTY(Transient)
	TObjectPtr<ACameraActor> Lens;

	FVector Shaft = FVector::ZeroVector;
	FVector StepStart = FVector::ZeroVector;
	int32 Step = 0;
	int32 Pressed = 0;
	/** The highest that the player got in the look round, in centimetres. */
	double Highest = 0;
	float StepTime = 0;
	float ShotTime = -1;
	/** The hopper's kilos a moment ago, and when the bucket was tipped into it. */
	double HopperWas = 0;
	/** The bag's kilos a moment ago. */
	double BagWas = 0;
	float Poured = 0;
	int32 Frames = 0;
	float FrameSeconds = 0;
	float WorstFrame = 0;
	/** When in the step that was. */
	float WorstAt = 0;
	/** The real clock at the last frame: the game's own never shows a frame longer than 0.4 s. */
	double LastClock = 0;
	double WorstRedraw = 0;
	int32 MostChunks = 0;
};
