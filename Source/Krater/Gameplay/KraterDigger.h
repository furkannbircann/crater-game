#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "KraterDamage.h"
#include "KraterField.h"
#include "KraterFuel.h"
#include "KraterMoleWork.h"
#include "KraterOptions.h"
#include "KraterStationWork.h"
#include "KraterMazeShape.h"
#include "KraterDigger.generated.h"

class AKraterBench;
class AKraterBore;
class AKraterBridge;
class AKraterCatcher;
class AKraterCore;
class AKraterFurnace;
class AKraterGate;
class AKraterGameState;
class AKraterGearShop;
class AKraterGround;
class AKraterHoist;
class AKraterLaser;
class AKraterMachine;
class AKraterMaze;
class UKraterGiantHand;
class AKraterMoonGate;
class AKraterMoonGround;
class AKraterMole;
class AKraterNest;
class AKraterRig;
class AKraterShaker;
class AKraterStage;
class AKraterStation;
class AKraterVendor;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class UKraterBuilder;
class UKraterMovement;
class UKraterRobot;
class UKraterScanner;
class UKraterSpeaker;
class UKraterTool;
class AKraterTablet;
class UReverbEffect;
class USpotLightComponent;
enum class EKraterSound : uint8;
struct FInputActionValue;

/** The screens a player can be at. The last four have no place of their own and open wherever the player is: the cheats, the friends, the start menu, and the one that Escape opens. */
enum class EKraterShop : uint8 { None, Bench, Machines, Gear, Cheats, Friends, Front, Menu };

/** What a player asks of the star labyrinth: in, out, and back to the start of the ring they are in. */
UENUM()
enum class EKraterMazeWish : uint8 { Enter, Leave, Restart };

/** Something broken that a player can mend: a machine, or the crew's belts. */
struct FKraterMirror;
struct FKraterBroken
{
	AKraterMachine* Machine = nullptr;
	bool bBelt = false;

	explicit operator bool() const { return Machine || bBelt; }
};

/** A stroke of a tool into the ground, as the others are shown it. */
USTRUCT()
struct FKraterBlow
{
	GENERATED_BODY()

	/** In the world. */
	UPROPERTY()
	FVector_NetQuantize Place = FVector::ZeroVector;
	/** Whether it took nothing away, and whether that was because the ground is too hard. */
	UPROPERTY()
	bool bBounced = false;
	UPROPERTY()
	bool bClanks = false;
	/** Goes on by one each time, or two alike would be told as one. */
	UPROPERTY()
	uint8 Count = 0;
	UPROPERTY()
	bool bStrained = false;
};

/** How often a friend's tool may bite in the host's game. A bite costs its time. A slow connection holds some up and then brings them at once, so a little may be spent ahead. */
struct FKraterTempo
{
	double Saved = 0, Last = -UE_BIG_NUMBER;

	/** Whether a bite of this many seconds may come now, and if so it counts. */
	bool Allow(double Now, double Seconds, double Slack)
	{
		Saved = FMath::Min(Saved + Now - Last, Seconds + Slack);
		Last = Now;
		if (Saved < Seconds)
		{
			return false;
		}
		Saved -= Seconds;
		return true;
	}
};

/**
 * The first-person player: digs with the tool in hand, carries the bag, and climbs out with the jetpack. Everybody else sees a robot in its place.
 * A friend's hands ask the host's game, which does it, and show at once what will come of it.
 * Implements docs/superpowers/specs/2026-12-25-coop-design.md, "Oyuncular".
 */
UCLASS()
class AKraterDigger : public ACharacter
{
	GENERATED_BODY()

public:
	AKraterDigger(const FObjectInitializer& Initializer);
	/** The engine tells of everything that is marked Replicated by itself, and still wants this. */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override { Super::GetLifetimeReplicatedProps(OutLifetimeProps); }
	virtual void Tick(float DeltaSeconds) override;
	virtual void PawnClientRestart() override;
	virtual void Landed(const FHitResult& Hit) override;
	/** A player never belongs to what they stand on: it has no name that the other games know, so a place relative to it would mean nothing there. */
	virtual void SetBase(FMovementBaseInterfaceData* NewBase, const FName BoneName = NAME_None, bool bNotifyActor = true) override;
	using ACharacter::SetBase;

	/** Starts or stops digging where the player looks. */
	void SetDigging(bool bOn);
	void SetRunning(bool bOn);
	/** Starts or stops the jump key: a jump from the ground, the jetpack while it is held in the air. */
	void SetJumping(bool bOn);

	/** A friend's tool bites: from where the eye is, and the way it looks. The host's game does it if it can be so. */
	UFUNCTION(Server, Reliable)
	void ServerBite(FVector_NetQuantize10 Eye, FVector_NetQuantizeNormal Way);

	// What a player's hands ask of the host's game, the host's own hands too. It checks everything again, does what is asked first, and tells whoever comes too late why.
	/** The next level of an EKraterUpgrade. From is the level that they saw. */
	UFUNCTION(Server, Reliable)
	void ServerBuy(int32 Kind, int32 From);
	/** The next step of an EKraterMachine, its lock or one more. Steps is how many they saw paid for. */
	UFUNCTION(Server, Reliable)
	void ServerBuyMachine(int32 Machine, int32 Steps);
	/** One more of an EKraterGear. Owned is how many they saw the crew have. */
	UFUNCTION(Server, Reliable)
	void ServerBuyGear(int32 Gear, int32 Owned);
	/** One of an EKraterGear to be hung where they look. */
	UFUNCTION(Server, Reliable)
	void ServerHang(uint8 Gear, FVector_NetQuantize10 Eye, FVector_NetQuantizeNormal Way);
	/** The lamp that hangs at this place, in the field's metres, to be taken off. */
	UFUNCTION(Server, Reliable)
	void ServerTakeLamp(FVector_NetQuantize100 Place);
	/** The mirror that stands at this place, in the field's metres, to be taken up. */
	UFUNCTION(Server, Reliable)
	void ServerTakeMirror(FVector_NetQuantize100 Place);
	/** That these hands take hold of that mirror, or let go of it with its light going this way. */
	UFUNCTION(Server, Reliable)
	void ServerTurn(FVector_NetQuantize100 Place, bool bOn, FVector_NetQuantizeNormal Way);
	/** The way in which the light of the mirror in these hands goes now. */
	UFUNCTION(Server, Unreliable)
	void ServerPoint(FVector_NetQuantizeNormal Way);
	/** One of an EKraterMachine to be built where they look, with its boom swung to this side. Camp is where a gate has its other end: UKraterBuilder::GetCamp. */
	UFUNCTION(Server, Reliable)
	void ServerBuild(int32 Machine, int32 Side, FVector_NetQuantize10 Eye, FVector_NetQuantizeNormal Way);
	/** That a drone brings a drill that has stopped to where they look. */
	UFUNCTION(Server, Reliable)
	void ServerMoveBore(AKraterBore* Bore, FVector_NetQuantize10 Eye, FVector_NetQuantizeNormal Way);
	/** Whether the drones can move a drill: it has stopped for good and the sky over it is open. */
	bool CanMove(const AKraterBore& Bore) const;
	/** As much of its load as the bag takes. */
	UFUNCTION(Server, Reliable)
	void ServerTakeFrom(AKraterMachine* Machine);
	UFUNCTION(Server, Reliable)
	void ServerTakeDown(AKraterMachine* Machine);
	/** That these hands begin to mend it, or with neither of them that they let go. */
	UFUNCTION(Server, Reliable)
	void ServerMend(AKraterMachine* Machine, bool bBelt);
	/** What is broken here and has the E key for it, the nearest first. */
	FKraterBroken GetBrokenInReach() const;
	/** How it stands with it, or null when it is gone. */
	FKraterDamage* GetDamageOf(const FKraterBroken& Broken) const;
	/** Who can mend at all. For now everybody; the role that does it later is asked for here, and nowhere else. */
	bool CanMend() const { return true; }
	/** That it opens for everybody. */
	UFUNCTION(Server, Reliable)
	void ServerOpen(AKraterGate* Gate);
	/** That the button on its control post is pushed, or the switch turned. */
	UFUNCTION(Server, Reliable)
	void ServerMoveBridge(AKraterBridge* Bridge, bool bTurn);
	/** That a standing hoist swings its boom to the next side. */
	UFUNCTION(Server, Reliable)
	void ServerSwing(AKraterHoist* Hoist);
	/** That it digs to a place in the field's metres. */
	UFUNCTION(Server, Reliable)
	void ServerSend(AKraterMole* Mole, FVector_NetQuantize100 Target);
	UFUNCTION(Server, Reliable)
	void ServerMaze(EKraterMazeWish Wish);
	/** The switch in a cell of a ring of the star labyrinth. */
	UFUNCTION(Server, Reliable)
	void ServerPress(int32 Ring, int32 Cell);
	/** Lets the light of the small world into the ring to the moon. */
	UFUNCTION(Server, Reliable)
	void ServerTakeGift();
	UFUNCTION(Server, Reliable)
	void ServerSwarm(FVector_NetQuantizeNormal Direction);
	UFUNCTION(Server, Reliable)
	void ServerDance(int32 Style);
	bool IsDancing() const { return bDanceView; }
	bool IsChoosingDance() const { return bDanceWheel; }
	FVector2D GetDanceCursor() const { return DanceCursor; }
	virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult) override;
	void SetLobby(bool bOpen);
	void PlayMenuSong();
	void LookInLobby(FVector2D Aim);
	UFUNCTION(Server, Unreliable)
	void ServerLookInLobby(int8 Horizontal, int8 Vertical);
	UFUNCTION(Server, Reliable)
	void ServerLobbyChoice(uint8 Paint, bool bReady);
	UPROPERTY(Replicated)
	FIntPoint LobbyAim = FIntPoint::ZeroValue;
	UPROPERTY(Replicated)
	uint8 LobbyPaint = 0;
	UPROPERTY(Replicated)
	bool bLobbyReady = false;
	UPROPERTY(Replicated)
	bool bChoosingForDig = false;
	UFUNCTION(Server, Reliable)
	void ServerJoinDig(uint8 Paint);
	bool CanLaunch() const;
	/** Gives the giant's crystal on to the small world. */
	UFUNCTION(Server, Reliable)
	void ServerPassOn();
	/** This player has shut the end of the story, or let it go by. */
	UFUNCTION(Server, Reliable)
	void ServerReadTheEnd();
	UFUNCTION(Server, Reliable)
	void ServerLight(); // the ring or the moon's heart, whichever is here
	/** This player has just gone into the star labyrinth or to the moon, or out of it. */
	UFUNCTION(Client, Reliable)
	void ClientDazzle(FLinearColor Colour = FLinearColor(0.10f, 0.75f, 0.62f));
	/** Takes this player into the star labyrinth, from wherever they are. Only for the host's game: a player asks for it at the core. */
	void EnterMaze();
	/** How far this player has walked the labyrinth: the innermost ring they have been in, or as many as there are once they were at the heart. Friends open doors for them, but do not walk for them. */
	int32 GetMazeRing() const { return MazeRing; }
	void ReachRing(int32 Ring) { MazeRing = FMath::Max(MazeRing, Ring); }
	/** That the core be picked up, or put on its stand or down here. */
	UFUNCTION(Server, Reliable)
	void ServerCore(bool bTake);
	/** Why nothing as big as a gate's end can stand at this place in the camp, or null: X and Y in metres, Z the degrees that its front looks. */
	const TCHAR* GetCampProblem(const FVector& Place) const;
	/** Puts the core down here, if this player carries it. Only for the host's game. */
	void LetCoreGo();
	/** Whether both hands are full with the core. */
	bool IsCarrying() const;
	/** What the core hangs on while this player carries it: their eyes, or for the others the robot's shoulders. Null until the robot is there. */
	USceneComponent* GetCoreGrip() const;
	/** The core, when it can be reached from here and is looked at, or when it is carried and its stand can be reached. */
	AKraterCore* GetCoreInSight() const;
	/** Tells the player whose hands these are something, from the host's game. */
	UFUNCTION(Client, Reliable)
	void ClientTell(const FString& Line, bool bBad);
	/** Where the feet are, in the field's metres. */
	FVector GetFeet() const;
	/** Whether this player is in the star labyrinth: nothing burns there, and nothing can be dug or built. */
	bool IsInMaze() const;
	bool IsOnMoon() const;
	/** Turns with the controller, and stands up straight on the moon too. */
	virtual void FaceRotation(FRotator View, float DeltaSeconds) override;
	virtual void PreReplication(IRepChangedPropertyTracker& Changed) override;
	const AKraterMaze* GetMaze() const { return Maze; }
	/** The switch that the E key would press, by its cell. */
	TOptional<FKraterMazeShape::FSpot> GetSwitchInReach() const;
	/** Whether the E key leads out: at the start of a ring, and under the heart. */
	bool IsAtMazeExit() const;
	/** Puts the player at the start of a ring of the star labyrinth, or under the heart. Only for the host's game. */
	void GoToRing(int32 Ring);
	/** Where a dig that is saved now has the player go on: the place they came into the star labyrinth from, while they are in it. Only for the host's game. */
	FTransform GetSpotToKeep() const;
	UKraterMovement& GetLegs() const;
	const UKraterTool& GetTool() const { return *Tool; }
	/** What the others see. It has no model in the game of its own player. */
	const UKraterRobot& GetRobot() const { return *Robot; }
	/** Changes the look of the robot for everybody, to one of the designs in the tuning. Only for the host's game. */
	void SetDesign(int32 NewDesign) { Design = NewDesign; }
	int32 GetDesign() const { return Design; }
	const AKraterStage* GetStage() const { return Stage; }

	/** Metres under the crater floor or the untouched ground of the moon, and the layer the feet stand in. */
	float GetDepth() const;
	int32 GetLayer() const;
	/** Holds the eye this many centimetres over its place in the body. */
	void LiftEye(double Lift);
	FVector GetEye() const;
	const FKraterLoad& GetBag() const { return Bag; }
	/** Gives back what was in it. Only for the host's game. */
	void SetBag(const FKraterLoad& Load) { Bag = Load; }
	const FKraterFuel& GetFuel() const { return Fuel; }
	/** Gives back what was in the tank. Only for the host's game. */
	void SetFuel(const FKraterFuel& Tank) { Fuel = Tank; }
	const FKraterBattery& GetBattery() const { return Battery; }
	/** Gives back what was in the battery. Only for the host's game. */
	void SetBattery(const FKraterBattery& Had) { Battery = Had; }
	/** Turns the head lamp on or off. */
	void SwitchLamp();
	/** Whether the hose or cable of an EKraterStation is plugged in. */
	bool IsFilling(int32 Kind) const { return Filling & 1 << Kind; }
	/** The station of this EKraterStation, when it can be used from here. */
	AKraterStation* GetStationInReach(int32 Kind) const;
	/** Where the plug of an EKraterStation goes in, in the world. It looks along X into the robot. */
	FTransform GetPort(int32 Kind) const;
	/** The share of the tank that the way straight up takes from here, with some to spare, or zero where nothing burns. */
	float GetWayHome() const;
	/** Puts the player somewhere else in the world at once, or right beside it when somebody stands there. No hose and no cable comes along. Only for the host's game. */
	void PutAt(const FVector& Place, const FRotator& Way);
	/** Puts the player in front of the fuel pump, where nobody can dig. Only for the host's game. */
	void GoHome();
	/** The furnace, when the bag can be emptied into it from here. */
	AKraterFurnace* GetFurnaceInReach() const;
	/** Kilos the bag holds. */
	double GetBagCap() const;
	/** The workbench, when it can be used from here. */
	AKraterBench* GetBenchInReach() const;

	/** The seller, when it can be traded with from here. */
	AKraterVendor* GetVendorInReach() const;
	/** The gear shop, when it can be traded with from here. */
	AKraterGearShop* GetGearShopInReach() const;
	/** Nearest reachable camp fixture under the crosshair, or null when the ray misses. */
	AActor* GetPlaceInSight() const;
	/** The gate, when one of its rings is near and looked at. The keys are for it then, whatever else is in reach. */
	AKraterGate* GetGateInSight() const;
	/** The drones' nest that can be taken down from here. */
	AKraterNest* GetNestInReach() const;
	/** The asteroid catcher whose bin can be reached from here, and the orbital laser whose post can be. */
	AKraterCatcher* GetCatcherInReach() const;
	AKraterLaser* GetLaserInReach() const;
	/** Dazzles the player for a moment, as somebody who comes out of a gate. */
	void Dazzle(const FLinearColor& Colour = FLinearColor(0.10f, 0.75f, 0.62f));
	/** The ring to the moon, when it is near and waits for light. */
	AKraterMoonGate* GetRingInReach() const;
	/** Whether the giant's crystal can be taken from here. */
	bool IsAtGift() const;
	/** Whether the player stands before the small world on its stand, looks at it, and has the giant's crystal for it. */
	bool IsAtSmallWorld() const;
	/** Whether this player has shut the end of the story. Only the host's game knows. */
	bool HasReadTheEnd() const;
	/** Whether their hand is over the small world now, with the crystal or on its way back. */
	bool IsGiving() const;
	/** Between the finger tips of a friend who holds it over the small world, in the world. */
	TOptional<FVector> GetGiverTips() const;
	/** Whether the moon's heart can be lit from here. */
	bool IsAtMoonHeart() const;
	const AKraterMoonGate* GetMoonGate() const { return MoonGate; }
	/** Fills the tank and the battery. Only for the host's game. */
	void FillUp();
	/** At the end of every fade of the picture the engine sets the volume to full, unless somebody listens for it: this does, and keeps what the player has set. */
	UFUNCTION()
	void KeepVolume(bool bFadeOut, float Seconds) { SetVolume(Options.Volume, bMuted); }
	/** The hanging lamp that is looked at from near enough to be taken off, by its place in the crew's list, or INDEX_NONE. */
	int32 GetLampInSight() const;
	/** The same of the mirrors. */
	int32 GetMirrorInSight() const;
	/** The mirror that these hands turn, or INDEX_NONE. In the player's own game: the way its light goes, and the mirror on which that has settled, or FKraterLight::OnSeal. */
	int32 GetTurned() const;
	const FVector& GetTurnWay() const { return TurnWay; }
	int32 GetTurnTo() const { return TurnTo; }
	/** The hoist whose hopper can be reached from here. */
	AKraterHoist* GetHopperInReach() const;
	/** The bridge crane whose control post is in reach, or null. */
	AKraterBridge* GetPostInReach() const;
	/** The shaker and the automatic drill that can be reached from here, and the one of them that would be taken down: the nearer one, or the one on top. */
	AKraterShaker* GetShakerInReach() const;
	AKraterBore* GetBoreInReach() const;
	AKraterRig* GetRigInReach() const;
	/** The mole whose station can be reached from here. */
	AKraterMole* GetMoleInReach() const;
	/** Whether a hoist's bucket collects from here. */
	bool IsUnderHoist() const;
	/** The bag, when a hoist may take from it. */
	FKraterLoad* GetBagForHoist() { return Bag.Kg > 0.5 && Selling <= 0 ? &Bag : nullptr; }

	/** The E key: empties the bag into the furnace and plugs in what is there to fill up, all that is in reach, or steps up to a shop or fills the bag from a hopper or an automatic drill. Walking away stops all but the last. */
	void Use();
	/** Lets everything sound as loud as this share of what the player has set. */
	void Hush(float To) { if (Hushed != To) { Hushed = To; SetVolume(Options.Volume, bMuted); } }
	/** Shakes the view for a moment, by a strength of up to 1, or more when the moon breaks. */
	void Jolt(float Strength) { Shaken = FMath::Max(Shaken, FMath::Min(1.7f, Strength)); }
	/** Takes off the lamp that is looked at, or takes down the machine in reach. What is in that is sold. */
	void TakeDown();
	/** Swings the boom of the machine in the hand, or else of the hoist that is in reach. */
	void Swing();
	/** Takes one of an EKraterGear into the hand, or says that there is none. */
	void TakeGear(int32 Gear);
	/** Looks through the ground for ore, if the scanner is ready. */
	void Scan();
	/** Seconds that a stroke of the crew's tool takes. */
	float GetStrokeTime() const;
	const UKraterScanner& GetScanner() const { return *Scanner; }
	/** What the left button does with something in hand: builds the machine, hangs the lamp, or sends the mole. */
	void Build();
	/** Lets the hands go of everything for a screen. The start menu shows the camp meanwhile, and the one of Escape stops the game of a player who is alone in it. */
	void StepUp(EKraterShop To);
	/** The shop the player stands at. Its screen shows while this is so. */
	EKraterShop GetShop() const { return Shop; }
	/** What a shop is run from, or null for the cheats and the friends. */
	AKraterTablet* GetTablet(EKraterShop At) const;
	/** Ends the shopping. A machine just bought goes into the hand. */
	void LeaveShop();
	/** Asks for the next level of an EKraterUpgrade with the crew's money, at the shop that has it. False when it is plain that it cannot be had. */
	bool Buy(int32 Kind);
	/** Asks for the lock of an EKraterMachine to be opened, or for one more of it. False when it is plain that it cannot be had. */
	bool BuyMachine(int32 Machine);
	/** Asks for one more of an EKraterGear. False when it is plain that it cannot be had. */
	bool BuyGear(int32 Gear);
	/** Lets a button that is pressed be heard. */
	void Tap();
	/** Lets it be heard that another button is chosen. */
	void Pass();
	const UKraterBuilder& GetBuilder() const { return *Builder; }
	/** Tells the player something, for this many seconds. */
	void Say(const FString& Line, bool bBad, float Seconds = 2, int32 Crystal = INDEX_NONE);
	/** The last thing the player was told, or an empty line once it is old. */
	int32 GetNoticeCrystal() const { return NoticeCrystal; }
	const FString& GetNotice() const { return Notice; }
	bool IsNoticeBad() const { return bNoticeBad; }
	AKraterGround* GetGround() const { return Ground; }
	const AKraterCore* GetCore() const { return Core; }
	/** The one that this player digs in where they are: that of the pit or of the moon. */
	AKraterGround* GetGroundHere() const;
	/** How loud the whole game is, from 0 to 1, and whether it is silent for now. */
	void SetVolume(float NewVolume, bool bSilent);
	const FKraterOptions& GetOptions() const { return Options; }
	/** Changes what the player has set for themselves, at once and for the next time. */
	void SetOptions(const FKraterOptions& New);

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

private:
	double NextLobbyLook = 0;
	bool bShowingLobby = false;
	/** When the crystal was given whose end this player has shut. */
	double ReadTheEnd = -2e6;
	/** Lets everybody hear an EKraterSound where these hands are. */
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastPlay(uint8 Sound, float Loudness, float Pitch);
	/** Asks for a mole's tunnels, all but the first steps of them, which this game knows. */
	UFUNCTION(Server, Reliable)
	void ServerAskTunnels(AKraterMole* Mole, int32 Known);
	/** The next steps of a mole's tunnels, from this one on: as many as go into one message. */
	UFUNCTION(Client, Reliable)
	void ClientTunnels(AKraterMole* Mole, int32 From, const TArray<FKraterMoleNode>& Steps);
	/** Whether these hands reach a machine in the host's game. If not, tells why. */
	bool CanReach(const AKraterMachine* Machine);
	/** Ends a deal: tells the player what was wrong with it, if anything was. */
	void Settle(const TCHAR* Problem);
	/** Tells the player's ears whether something can be bought, with this sound if so, and passes that on. From is the step they buy from. A second click before the host's game has answered is still the first one. */
	bool Offer(int32 Thing, int32 From, bool bCan, EKraterSound Yes);
	/** Strikes with the tool where an eye looks. In a friend's game that only shows what the host's will do. False when it reaches nothing, or has no room for it. */
	bool Bite(const FVector& Eye, const FVector& Way);
	/** Moves the tool for a stroke and lets it be heard. */
	void Show(const FKraterBlow& New);
	UFUNCTION()
	void OnRep_Blow();
	/** A friend empties the bag into the furnace. */
	UFUNCTION(Server, Reliable)
	void ServerSell();
	/** The bag runs out into the furnace. */
	void Sell(float DeltaSeconds);
	/** What these hands mend gets better. Only in the host's game. */
	void Mend(float DeltaSeconds);
	/** The mirror in the player's own hands follows the look. */
	void Turn(float DeltaSeconds);
	/** Lets go of a mirror that is out of reach. Only in the host's game. */
	void WatchMirror();
	/** The mirror that stands at a place, or null. */
	FKraterMirror* FindMirrorAt(const FVector& Place) const;
	/** Plugs in the hose or cable of an EKraterStation, when it is in reach and there is something to fill. */
	UFUNCTION(Server, Reliable)
	void ServerPlug(uint8 Kind);
	/** What is plugged in fills up. Full or out of reach, it comes off. Only in the host's game. */
	void Fill(float DeltaSeconds);
	UFUNCTION(Server, Reliable)
	void ServerSetLamp(bool bOn);
	/** What only the player's own game does: the keys, the screens and the machine in hand. */
	void UseHands(float DeltaSeconds);
	/** A friend's robot holds the crystal over the small world, in a hand with fingers that open. */
	void GiveByHand();
	/** Dresses the robot, and moves the lamp, the tool and the sounds from the player's eyes to it. */
	void Embody();
	void MountLamp(bool bOnHead);
	/** Fills the bag out of a machine. */
	void TakeFrom(AKraterMachine& Machine);
	/** Takes the machine that was bought last into the hand, once this game has heard of it. */
	void TakeBought();
	/** Units in a full tank. Whoever carries the core burns more, as if it were smaller. */
	double GetTank() const;
	/** The crew's money and levels. */
	AKraterGameState& Crew() const;
	void OnMove(const FInputActionValue& Value);
	void OnLook(const FInputActionValue& Value);
	/** The volume keys: a step up or down is remembered, no step turns the sound off and on. */
	void ChangeVolume(float Step);
	void ApplyOptions();
	/** Takes the player's eyes to the start menu's place in the camp, or back. */
	void ShowStage(APlayerController& Player, bool bOn);
	/** Runs the sounds of the tool, the jetpack, the boots and the place around. */
	void Sound(float DeltaSeconds);
	/** Lets the tank and the head lamp's battery run down, and takes home who ran dry. Only in the host's game. */
	void Burn(float DeltaSeconds);
	/** What the player's own game makes of the tank: the warning, and hands that do nothing while the robot sleeps. */
	void WatchFuel(float DeltaSeconds);
	/** Tells the player when the head lamp fades, and when its battery is empty. */
	void WatchLamp();

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UCameraComponent> Camera;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USpotLightComponent> Lamp;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterTool> Tool;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterRobot> Robot;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterBuilder> Builder;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterScanner> Scanner;
	/** What sounds in the player's own ears, or from the robot for everybody else. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UKraterSpeaker> Ears;
	UPROPERTY(Transient)
	TObjectPtr<UReverbEffect> Cave;
	/** The camp as the start menu shows it, while it does. */
	UPROPERTY(Transient)
	TObjectPtr<AKraterStage> Stage;

	UPROPERTY(Transient)
	TObjectPtr<AKraterGround> Ground;
	UPROPERTY(Transient)
	TObjectPtr<AKraterMoonGround> Moon;
	UPROPERTY(Transient)
	TObjectPtr<AKraterFurnace> Furnace;
	UPROPERTY(Transient)
	TObjectPtr<AKraterBench> Bench;
	UPROPERTY(Transient)
	TObjectPtr<AKraterVendor> Vendor;
	UPROPERTY(Transient)
	TObjectPtr<AKraterGearShop> GearShop;
	UPROPERTY(Transient)
	TObjectPtr<AKraterMaze> Maze;
	UPROPERTY(Transient)
	TObjectPtr<UKraterGiantHand> GiverHand;
	UPROPERTY(Transient)
	TObjectPtr<AKraterCore> Core;
	UPROPERTY(Transient)
	TObjectPtr<AKraterMoonGate> MoonGate;
	/** By their EKraterStation. */
	UPROPERTY(Transient)
	TObjectPtr<AKraterStation> Stations[EKraterStation::Count];
	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> Keys;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> MoveAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> LookAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> JumpAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> RunAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> DigAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> UseAction;

	UPROPERTY(SaveGame, Replicated)
	FKraterLoad Bag;
	/** The host's game counts it, and the player's own shows it: only that one has the ground and the word of the crew's tank for sure. */
	UPROPERTY(SaveGame, Replicated)
	FKraterFuel Fuel;
	UPROPERTY(SaveGame, Replicated)
	FKraterBattery Battery;
	UPROPERTY(SaveGame, Replicated)
	int32 MazeRing = 0;
	/** A bit for each EKraterStation that is plugged in. */
	UPROPERTY(Replicated)
	uint8 Filling = 0;
	/** Kilos a second going into the furnace, or zero. */
	UPROPERTY(Replicated)
	double Selling = 0;
	bool bSold = false;
	/** What is being mended, in the host's game, and the seconds until the wrench is heard again. */
	TWeakObjectPtr<AKraterMachine> Mended;
	bool bMendsBelt = false;
	float UntilWrench = 0;
	/** Whether the E key is down for that. */
	bool bMending = false;
	/** How the mirror in the own hands is turned, whether they have let go of it, and the seconds until the host hears of it again. */
	FVector TurnWay = FVector::UpVector;
	int32 TurnTo = INDEX_NONE;
	bool bLetsGo = false;
	float UntilWord = 0;
	/** EKraterDoing bits for the others. The legs of the player's own game have them first. */
	UPROPERTY(Replicated)
	uint8 Doing = 0;
	UPROPERTY(Replicated)
	double DanceStart = -1;
	UPROPERTY(Replicated)
	int32 DanceStyle = 0;
	bool bDanceWheel = false;
	FVector2D DanceCursor = FVector2D::ZeroVector;
	FRotator DanceOrbit = FRotator::ZeroRotator;
	FRotator DanceGoal = FRotator::ZeroRotator;
	double DanceDistance = 310;
	bool bDanceView = false;
	UPROPERTY(ReplicatedUsing = OnRep_Blow)
	FKraterBlow Blow;
	FKraterTempo Tempo;
	/** The number of the robot's design, and the one that it wears. */
	UPROPERTY(Replicated)
	uint8 Design = 0;
	int32 Worn = INDEX_NONE;
	/** Where the player looks. For the others it follows evenly. */
	FRotator Sight = FRotator::ZeroRotator;
	/** The crystal that was told of last, by its place in the field's list. */
	int32 LastCrystal = INDEX_NONE;
	int32 LastStamps = 0;

	/** Where the player came into the star labyrinth from, and looked. Only in the host's game. */
	TOptional<FTransform> CameFrom;

	float LumpTime = 0;
	float Shaken = 0;

	EKraterShop Shop = EKraterShop::None;
	/** What was bought last at the seller, to be taken in the hand on the way out, and the seconds that word of it may still take. */
	int32 BoughtMachine = INDEX_NONE;
	float BoughtTime = 0;
	/** What a friend's game asked for last at a shop, and from which step on: until the step has changed, or the host's game has said no. */
	TPair<int32, int32> Asked = { INDEX_NONE, 0 };
	/** Seconds until this game asks again how far the tunnels of the mole in hand go. */
	float TunnelTime = 0;
	/** How far the tool is put away while the hands are at a shop, from 0 to 1. */
	float Away = 0;
	/** Whether the last bite went into the ground, and where. */
	bool bCutting = false;
	FVector CutAt = FVector::ZeroVector;
	/** What it cut, and whether it was too hard. */
	FLinearColor CutColour = FLinearColor::Black;
	bool bBounced = false;
	/** Seconds until the next bite, below zero while there is none, and the seconds that bite takes in all. */
	float Cooldown = 0;
	float ToolHeat = 0;
	float SmokeDelay = 0;
	bool bStraining = false;
	float StrokeTime = 1;
	int32 NoticeCrystal = INDEX_NONE;
	FString Notice;
	float NoticeTime = 0;
	bool bNoticeBad = false;

	/** Seconds until the next warning about the tank, and whether this one has been told in words. */
	float WarnTime = 0;
	bool bWarned = false;
	/** How full the head lamp's battery was a frame ago. */
	float LastCharge = 1;

	FKraterOptions Options;
	bool bMuted = false;
	float Hushed = 1;
	/** How hard the ground being cut is for the tool, and what the ear makes of it. */
	float Hardness = 0;
	float Strain = 0;
	float JetRun = 0;
	/** Metres walked since the last step. */
	float Stride = 0;
	float Echo = 0;
};
