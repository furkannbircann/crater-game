#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "KraterTuning.generated.h"

class USkeletalMesh;

/** What one line of upgrades costs. */
USTRUCT()
struct FKraterPrice
{
	GENERATED_BODY()

	/** Money for the second level. */
	UPROPERTY(EditAnywhere, Category = "Upgrades", meta = (ClampMin = 1))
	float First = 200;
	/** How many times dearer each level is than the one before. */
	UPROPERTY(EditAnywhere, Category = "Upgrades", meta = (ClampMin = 1))
	float Growth = 3;
	/** The last level. */
	UPROPERTY(EditAnywhere, Category = "Upgrades", meta = (ClampMin = 1))
	int32 Top = 10;
};

/** What a machine costs at the seller. */
USTRUCT()
struct FKraterMachinePrice
{
	GENERATED_BODY()

	/** Money that opens its lock, once. */
	UPROPERTY(EditAnywhere, Category = "Machines", meta = (ClampMin = 0))
	float Open = 100;
	/** Money for the first one. */
	UPROPERTY(EditAnywhere, Category = "Machines", meta = (ClampMin = 1))
	float First = 100;
	/** How many times dearer each is than the one before. */
	UPROPERTY(EditAnywhere, Category = "Machines", meta = (ClampMin = 1))
	float Growth = 2;
	/** How many the crew may own, or 0 for as many as it likes. */
	UPROPERTY(EditAnywhere, Category = "Machines", meta = (ClampMin = 0))
	int32 Top = 6;

	/** Whether one more may be bought when this many are owned. */
	bool Allows(int32 Already) const { return Top <= 0 || Already < Top; }
};

/** What a piece of gear costs. */
USTRUCT()
struct FKraterGearPrice
{
	GENERATED_BODY()

	/** Money for each. */
	UPROPERTY(EditAnywhere, Category = "Gear", meta = (ClampMin = 1))
	float Each = 10;
	/** How many the crew may own. */
	UPROPERTY(EditAnywhere, Category = "Gear", meta = (ClampMin = 1))
	int32 Top = 24;
};

/** How the crystals of one layer are shared out. The shares of a layer add up to 1. */
USTRUCT()
struct FKraterCrystalMix
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Crystals")
	float Turquoise = 0;
	UPROPERTY(EditAnywhere, Category = "Crystals")
	float Gold = 0;
	UPROPERTY(EditAnywhere, Category = "Crystals")
	float StarGlass = 0;
	UPROPERTY(EditAnywhere, Category = "Crystals")
	float Iridium = 0;
	UPROPERTY(EditAnywhere, Category = "Crystals")
	float Nebula = 0;
};

/**
 * Every tuning value of the dig, in metres, seconds and m/s.
 * Change them under Project Settings > Game > Krater; changes are saved to Config/DefaultGame.ini.
 * The starting values are the ones played in prototypes/krater/config.js.
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Krater"))
class UKraterTuning : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** The tool the player starts with; 1 is the small shovel, 10 the last tool. */
	UPROPERTY(Config, EditAnywhere, Category = "Tool", meta = (ClampMin = 1, ClampMax = 10))
	int32 ToolLevel = 1;

	/** Bite radius at level 1, and what each level adds. */
	UPROPERTY(Config, EditAnywhere, Category = "Tool", meta = (ClampMin = 0.4, ClampMax = 2))
	float ToolRadius = 0.55f;

	UPROPERTY(Config, EditAnywhere, Category = "Tool", meta = (ClampMin = 0, ClampMax = 0.4))
	float ToolRadiusStep = 0.07f;

	/** Seconds per bite, one entry for each tool level. */
	UPROPERTY(Config, EditAnywhere, Category = "Tool")
	TArray<float> ToolTime = { 0.6f, 0.52f, 0.36f, 0.32f, 0.28f, 0.245f, 0.215f, 0.19f, 0.172f, 0.156f };

	/** Hardest layer each tool level breaks: 0 dust, 1 clay, 2 blue rock, 3 basalt, 4 meteor iron, 5 void glass. */
	UPROPERTY(Config, EditAnywhere, Category = "Tool")
	TArray<int32> ToolMaxLayer = { 1, 1, 2, 2, 3, 3, 4, 4, 5, 5 };

	/** How far away the ground can be dug. */
	UPROPERTY(Config, EditAnywhere, Category = "Tool", meta = (ClampMin = 2, ClampMax = 8))
	float Reach = 4.4f;

	/** How far into the ground a bite sits, as a share of its radius. */
	UPROPERTY(Config, EditAnywhere, Category = "Tool", meta = (ClampMin = 0, ClampMax = 1))
	float BiteSink = 0.3f;

	/** Share of the bite radius kept in each layer, dust first. */
	UPROPERTY(Config, EditAnywhere, Category = "Ground")
	TArray<float> LayerHardness = { 1.f, 0.92f, 0.8f, 0.72f, 0.66f, 0.6f };

	/** Depth where clay, blue rock, basalt, meteor iron and void glass start. */
	UPROPERTY(Config, EditAnywhere, Category = "Ground")
	TArray<float> LayerDepth = { 7.f, 16.f, 27.f, 41.f, 54.f };

	/** How uneven a bite's edge is. */
	UPROPERTY(Config, EditAnywhere, Category = "Ground", meta = (ClampMin = 0, ClampMax = 0.4))
	float BiteJag = 0.12f;

	/** How many times further a bite reaches where the ground is loose. It also cuts there as if the ground were one layer softer. */
	UPROPERTY(Config, EditAnywhere, Category = "Ground", meta = (ClampMin = 1, ClampMax = 2))
	float LooseBite = 1.5f;

	/** How much of each bump around a bite is worn off. */
	UPROPERTY(Config, EditAnywhere, Category = "Ground", meta = (ClampMin = 0, ClampMax = 1))
	float TidyWear = 0.6f;

	/** A loose piece of up to this many voxels falls whole. */
	UPROPERTY(Config, EditAnywhere, Category = "Ground", meta = (ClampMin = 0, ClampMax = 2000))
	int32 TidyPiece = 500;

	/** Money for a kilo of each layer, dust first. */
	UPROPERTY(Config, EditAnywhere, Category = "Value")
	TArray<float> LayerValue = { 0.25f, 0.45f, 1.2f, 2.6f, 5.4f, 11.f };

	UPROPERTY(Config, EditAnywhere, Category = "Value")
	float KgPerCubicMetre = 6.f;

	/** How much more everything is worth for each metre down, as a share. */
	UPROPERTY(Config, EditAnywhere, Category = "Value")
	float DepthBonus = 0.0354f;

	/** Which dig is laid out: another number puts the crystals elsewhere. */
	UPROPERTY(Config, EditAnywhere, Category = "Crystals")
	int32 Seed = 1;

	/** Crystals in a cubic metre. */
	UPROPERTY(Config, EditAnywhere, Category = "Crystals", meta = (ClampMin = 0, ClampMax = 0.12))
	float CrystalDensity = 0.045f;

	/** Money for each kind: turquoise, gold, star glass, iridium, nebula stone. */
	UPROPERTY(Config, EditAnywhere, Category = "Crystals")
	TArray<float> CrystalValue = { 14.f, 45.f, 150.f, 420.f, 1200.f };

	UPROPERTY(Config, EditAnywhere, Category = "Crystals")
	TArray<float> CrystalKg = { 5.f, 8.f, 10.f, 12.f, 14.f };

	/** Which crystals each layer holds, dust first. */
	UPROPERTY(Config, EditAnywhere, Category = "Crystals")
	TArray<FKraterCrystalMix> CrystalMix = { { 1.f }, { 0.72f, 0.28f }, { 0.25f, 0.68f, 0.07f }, { 0.f, 0.42f, 0.58f }, { 0.f, 0.1f, 0.55f, 0.35f }, { 0.f, 0.f, 0.3f, 0.45f, 0.25f } };

	/** Kilos the bag holds. */
	UPROPERTY(Config, EditAnywhere, Category = "Bag")
	float BagCap = 100.f;

	/** How many times more the bag holds with each level. */
	UPROPERTY(Config, EditAnywhere, Category = "Upgrades", meta = (ClampMin = 1))
	float BagStep = 1.5f;

	/** Metres a second the jetpack gains with each level. */
	UPROPERTY(Config, EditAnywhere, Category = "Upgrades", meta = (ClampMin = 0))
	float JetSpeedStep = 1.f;

	/** What each furnace level adds to the sale price, as a share. */
	UPROPERTY(Config, EditAnywhere, Category = "Upgrades", meta = (ClampMin = 0))
	float SaleStep = 0.2f;

	/** How much longer everything has to be paid for with each friend who is in, as a share: a bigger crew digs more, so the furnace pays less for each load. */
	UPROPERTY(Config, EditAnywhere, Category = "Upgrades", meta = (ClampMin = 0))
	float CrewCost = 0.5f;

	/** How many times more the fuel tank holds with each level. */
	UPROPERTY(Config, EditAnywhere, Category = "Upgrades", meta = (ClampMin = 1))
	float FuelStep = 1.35f;

	/** Prices of the tool, the bag, the jetpack, the furnace, the levels of the hoist, the belt, the shaker, the automatic drill and the mole, of the fuel tank, of the ore scanner, of the fuel pump and the charging station, and of the levels of the gate, the drones' nest, the asteroid catcher, the orbital laser and the bridge crane. */
	UPROPERTY(Config, EditAnywhere, Category = "Upgrades")
	TArray<FKraterPrice> UpgradePrice = { { 300.f, 3.9f, 10 }, { 250.f, 2.7f, 10 }, { 400.f, 3.2f, 7 }, { 1500.f, 2.5f, 12 }, { 900.f, 2.8f, 8 }, { 1000.f, 2.8f, 8 }, { 1200.f, 3.3f, 8 }, { 2500.f, 3.f, 8 }, { 4000.f, 3.2f, 8 }, { 180.f, 3.f, 8 }, { 320.f, 3.5f, 6 }, { 150.f, 3.f, 8 }, { 200.f, 3.2f, 6 }, { 8000.f, 3.f, 6 }, { 20000.f, 2.5f, 6 }, { 150000.f, 2.5f, 6 }, { 400000.f, 2.f, 6 }, { 6000.f, 3.f, 8 } };

	/** How near the workbench has to be. */
	UPROPERTY(Config, EditAnywhere, Category = "Upgrades")
	float BenchReach = 3.f;

	/** Prices of the machines: the bucket hoist, the belt, the shaker, the automatic drill, the mole's station, the gate, the drones' nest, the asteroid catcher, the orbital laser and the bridge crane. There can only be one gate: its other end has one place in the camp. */
	UPROPERTY(Config, EditAnywhere, Category = "Machines")
	TArray<FKraterMachinePrice> MachinePrice = { { 100.f, 200.f, 3.5f, 6 }, { 400.f, 500.f, 2.2f, 0 }, { 700.f, 900.f, 3.f, 4 }, { 1500.f, 2200.f, 2.8f, 8 }, { 2500.f, 3500.f, 3.f, 4 }, { 15000.f, 25000.f, 1.f, 1 }, { 30000.f, 35000.f, 5.f, 3 }, { 200000.f, 250000.f, 2.4f, 3 }, { 1000000.f, 1300000.f, 1.9f, 2 }, { 8000.f, 12000.f, 4.f, 2 } };

	/** Kilos a hoist lifts at level 1, and how many times more with each level. */
	UPROPERTY(Config, EditAnywhere, Category = "Machines")
	float HoistCap = 80.f;

	UPROPERTY(Config, EditAnywhere, Category = "Machines")
	float HoistCapStep = 1.7f;

	/** Metres a second its bucket moves at level 1, and how many times faster with each level. */
	UPROPERTY(Config, EditAnywhere, Category = "Machines")
	float HoistSpeed = 5.f;

	UPROPERTY(Config, EditAnywhere, Category = "Machines")
	float HoistSpeedStep = 1.2f;

	/** Metres around the bucket it collects from at level 1, and what each level adds. */
	UPROPERTY(Config, EditAnywhere, Category = "Machines")
	float HoistCatch = 6.f;

	UPROPERTY(Config, EditAnywhere, Category = "Machines")
	float HoistCatchStep = 0.6f;

	/** Length of the boom, and the degrees it can be built to either side. */
	UPROPERTY(Config, EditAnywhere, Category = "Machines", meta = (ClampMin = 4, ClampMax = 16))
	float HoistBoom = 11.f;

	UPROPERTY(Config, EditAnywhere, Category = "Machines", meta = (ClampMin = 0, ClampMax = 45))
	float HoistTurn = 34.f;

	/** Degrees a second the boom of a standing hoist swings to its next side. */
	UPROPERTY(Config, EditAnywhere, Category = "Machines", meta = (ClampMin = 1))
	float HoistSwing = 20.f;

	/** Share of its bucket a hoist takes out of a bag each second. */
	UPROPERTY(Config, EditAnywhere, Category = "Machines", meta = (ClampMin = 0.1))
	float HoistFill = 1.1f;

	/** Seconds a bucket with something in it waits for more. */
	UPROPERTY(Config, EditAnywhere, Category = "Machines")
	float HoistWait = 2.2f;

	/** The same for a bridge crane: kilos, metres a second, and metres around its bucket. */
	UPROPERTY(Config, EditAnywhere, Category = "Machines")
	float BridgeCap = 500.f;

	UPROPERTY(Config, EditAnywhere, Category = "Machines")
	float BridgeCapStep = 1.6f;

	UPROPERTY(Config, EditAnywhere, Category = "Machines")
	float BridgeSpeed = 8.f;

	UPROPERTY(Config, EditAnywhere, Category = "Machines")
	float BridgeSpeedStep = 1.12f;

	UPROPERTY(Config, EditAnywhere, Category = "Machines")
	float BridgeCatch = 6.f;

	UPROPERTY(Config, EditAnywhere, Category = "Machines")
	float BridgeCatchStep = 0.6f;

	/** Metres its bucket goes on along the bridge with every press at the control post. */
	UPROPERTY(Config, EditAnywhere, Category = "Machines", meta = (ClampMin = 0.5))
	float BridgeStep = 2.f;

	/** Buckets the hopper on the rim holds. */
	UPROPERTY(Config, EditAnywhere, Category = "Machines")
	float HopperTrips = 6.f;

	/** Metres a second a belt runs at level 1, and how many times faster with each level. */
	UPROPERTY(Config, EditAnywhere, Category = "Machines", meta = (ClampMin = 0.1))
	float BeltSpeed = 1.6f;

	UPROPERTY(Config, EditAnywhere, Category = "Machines", meta = (ClampMin = 1))
	float BeltSpeedStep = 1.15f;

	/** The most kilos in each pile on a belt at level 1, and how many times more with each level. */
	UPROPERTY(Config, EditAnywhere, Category = "Machines", meta = (ClampMin = 0.1))
	float BeltPile = 12.f;

	UPROPERTY(Config, EditAnywhere, Category = "Machines", meta = (ClampMin = 1))
	float BeltPileStep = 1.7f;

	/** Metres around its foot that a shaker breaks the ground up at level 1, and what each level adds. */
	UPROPERTY(Config, EditAnywhere, Category = "Machines", meta = (ClampMin = 1, ClampMax = 6))
	float ShakerRadius = 3.f;

	UPROPERTY(Config, EditAnywhere, Category = "Machines", meta = (ClampMin = 0, ClampMax = 1))
	float ShakerRadiusStep = 0.3f;

	/** Seconds it winds its weight up at level 1, and how many times that with each level. */
	UPROPERTY(Config, EditAnywhere, Category = "Machines", meta = (ClampMin = 0.5))
	float ShakerWind = 16.f;

	UPROPERTY(Config, EditAnywhere, Category = "Machines", meta = (ClampMin = 0.5, ClampMax = 1))
	float ShakerWindStep = 0.88f;

	/** Hardest layer it breaks up at each level: always one that the tools of its day cannot dig yet. */
	UPROPERTY(Config, EditAnywhere, Category = "Machines")
	TArray<int32> ShakerMaxLayer = { 2, 2, 3, 3, 4, 4, 5, 5 };
	/** How many times dearer a level is that breaks up a harder layer than the one before, so that nobody gets down with the shaker alone. Less than its growth, or the level after it would be cheaper. */
	UPROPERTY(Config, EditAnywhere, Category = "Machines", meta = (ClampMin = 1))
	float ShakerLeap = 2.5f;

	/** Seconds an automatic drill takes for a bite at level 1, and how many times that with each level. */
	UPROPERTY(Config, EditAnywhere, Category = "Machines", meta = (ClampMin = 0.2))
	float BoreTime = 1.6f;

	UPROPERTY(Config, EditAnywhere, Category = "Machines", meta = (ClampMin = 0.5, ClampMax = 1))
	float BoreTimeStep = 0.9f;

	/** Radius of its bites at level 1, and what each level adds. */
	UPROPERTY(Config, EditAnywhere, Category = "Machines", meta = (ClampMin = 0.5, ClampMax = 1.5))
	float BoreRadius = 0.6f;

	UPROPERTY(Config, EditAnywhere, Category = "Machines", meta = (ClampMin = 0, ClampMax = 0.2))
	float BoreRadiusStep = 0.05f;

	/** Kilos its hold takes at level 1, and how many times more with each level. */
	UPROPERTY(Config, EditAnywhere, Category = "Machines")
	float BoreCap = 120.f;

	UPROPERTY(Config, EditAnywhere, Category = "Machines", meta = (ClampMin = 1))
	float BoreCapStep = 1.7f;

	/** Hardest layer it breaks at each level. Where a shaker has broken the ground up it breaks the next one too. */
	UPROPERTY(Config, EditAnywhere, Category = "Machines")
	TArray<int32> BoreMaxLayer = { 1, 1, 2, 2, 3, 3, 4, 5 };

	/** Whether the mole is in the game. While it is not, nobody can buy it, and a dig that has some gets back what they cost. */
	UPROPERTY(Config, EditAnywhere, Category = "Machines")
	bool bMole = false;

	/** Metres a second a mole gets on through firm ground and through its tunnels at level 1, and how many times faster with each level. */
	UPROPERTY(Config, EditAnywhere, Category = "Machines", meta = (ClampMin = 0.05))
	float MoleDig = 0.25f;

	UPROPERTY(Config, EditAnywhere, Category = "Machines", meta = (ClampMin = 0.5))
	float MoleDrive = 3.5f;

	UPROPERTY(Config, EditAnywhere, Category = "Machines", meta = (ClampMin = 1))
	float MoleSpeedStep = 1.12f;

	/** Kilos it carries at level 1, and how many times more with each level. */
	UPROPERTY(Config, EditAnywhere, Category = "Machines")
	float MoleCap = 110.f;

	UPROPERTY(Config, EditAnywhere, Category = "Machines", meta = (ClampMin = 1))
	float MoleCapStep = 1.7f;

	/** The share of the ground it takes along. It presses the rest into the tunnel's wall, which keeps it from earning more than the drills. */
	UPROPERTY(Config, EditAnywhere, Category = "Machines", meta = (ClampMin = 0, ClampMax = 1))
	float MoleKeep = 0.35f;

	/** The longest way from its station at level 1, and what each level adds, in metres. */
	UPROPERTY(Config, EditAnywhere, Category = "Machines")
	float MoleReach = 40.f;

	UPROPERTY(Config, EditAnywhere, Category = "Machines")
	float MoleReachStep = 12.f;

	/** How far around its mark it smells crystals at level 1, and what each level adds, in metres. */
	UPROPERTY(Config, EditAnywhere, Category = "Machines")
	float MoleScent = 7.f;

	UPROPERTY(Config, EditAnywhere, Category = "Machines")
	float MoleScentStep = 1.f;

	/** Hardest layer it breaks at each level. */
	UPROPERTY(Config, EditAnywhere, Category = "Machines")
	TArray<int32> MoleMaxLayer = { 1, 2, 2, 3, 3, 4, 4, 5 };

	/** How far under the ground that is looked at a mole's mark lies until the player turns the wheel, in metres. */
	UPROPERTY(Config, EditAnywhere, Category = "Machines", meta = (ClampMin = 0))
	float MoleDepth = 6.f;

	/** How near the seller's stand has to be. */
	UPROPERTY(Config, EditAnywhere, Category = "Machines")
	float VendorReach = 3.8f;

	/** Seconds E has to be held for a shop to close when it is let go. A shorter press leaves the shop open. */
	UPROPERTY(Config, EditAnywhere, Category = "Upgrades", meta = (ClampMin = 0))
	float PeekTime = 1.f;

	/** Money a new game starts with: raise it to try the upgrades. */
	UPROPERTY(Config, EditAnywhere, Category = "Upgrades", meta = (ClampMin = 0))
	float StartMoney = 0.f;

	/** Seconds the furnace takes for a full bag. */
	UPROPERTY(Config, EditAnywhere, Category = "Bag")
	float SellTime = 1.3f;

	/** A small load goes in no slower than this many kilos a second. */
	UPROPERTY(Config, EditAnywhere, Category = "Bag")
	float SellSpeed = 70.f;

	/** How near the furnace the bag can be emptied. */
	UPROPERTY(Config, EditAnywhere, Category = "Bag")
	float FurnaceReach = 4.1f;

	/** Units the fuel tank holds at level 1. */
	UPROPERTY(Config, EditAnywhere, Category = "Fuel", meta = (ClampMin = 1))
	float FuelCap = 100.f;

	/** Units that burn in a second right under the crater floor, the share more for each metre down, and what the jetpack burns on top of that. */
	UPROPERTY(Config, EditAnywhere, Category = "Fuel", meta = (ClampMin = 0))
	float FuelUse = 0.5f;

	UPROPERTY(Config, EditAnywhere, Category = "Fuel", meta = (ClampMin = 0))
	float FuelDepth = 0.071f;

	UPROPERTY(Config, EditAnywhere, Category = "Fuel", meta = (ClampMin = 0))
	float FuelJet = 5.f;

	/** Metres under the crater floor where it begins to burn, and the battery of the head lamp to run down. */
	UPROPERTY(Config, EditAnywhere, Category = "Fuel", meta = (ClampMin = 0.5))
	float FuelBelow = 1.f;

	/** Seconds that a robot without fuel sleeps, and the share of its bag that it loses. */
	UPROPERTY(Config, EditAnywhere, Category = "Fuel", meta = (ClampMin = 0.5))
	float FuelSleep = 2.4f;

	UPROPERTY(Config, EditAnywhere, Category = "Fuel", meta = (ClampMin = 0, ClampMax = 1))
	float FuelLost = 0.5f;

	/** The warning comes when there is only this many times what the way straight up takes, and this share of the tank on top. */
	UPROPERTY(Config, EditAnywhere, Category = "Fuel", meta = (ClampMin = 1))
	float FuelSpare = 1.25f;

	UPROPERTY(Config, EditAnywhere, Category = "Fuel", meta = (ClampMin = 0, ClampMax = 0.5))
	float FuelReserve = 0.05f;

	/** Seconds between two warnings, when it is just enough and when there is nothing left. */
	UPROPERTY(Config, EditAnywhere, Category = "Fuel", meta = (ClampMin = 1))
	float FuelPause = 8.f;

	UPROPERTY(Config, EditAnywhere, Category = "Fuel", meta = (ClampMin = 0.6))
	float FuelPauseLast = 1.f;

	/** Above ground the screen asks for a visit to the pump or the charger when there is less than this share in the tank or the head lamp's battery. */
	UPROPERTY(Config, EditAnywhere, Category = "Fuel", meta = (ClampMin = 0, ClampMax = 1))
	float FuelAsk = 0.25f;

	/** How near the fuel pump and the charging station have to be. From between them one reaches both, and the furnace. */
	UPROPERTY(Config, EditAnywhere, Category = "Stations")
	float StationReach = 3.8f;

	/** Units of fuel the pump gives in a second at level 1, and how many times more with each level. */
	UPROPERTY(Config, EditAnywhere, Category = "Stations", meta = (ClampMin = 1))
	float PumpRate = 16.f;

	UPROPERTY(Config, EditAnywhere, Category = "Stations", meta = (ClampMin = 1))
	float PumpStep = 1.45f;

	/** Seconds the head lamp shines with a full battery at level 1 of the charging station, and how many times more with each level. */
	UPROPERTY(Config, EditAnywhere, Category = "Stations", meta = (ClampMin = 1))
	float ChargeCap = 240.f;

	UPROPERTY(Config, EditAnywhere, Category = "Stations", meta = (ClampMin = 1))
	float ChargeCapStep = 1.35f;

	/** Seconds of light that the charging station gives in a second at level 1, and how many times more with each level. */
	UPROPERTY(Config, EditAnywhere, Category = "Stations", meta = (ClampMin = 1))
	float ChargeRate = 30.f;

	UPROPERTY(Config, EditAnywhere, Category = "Stations", meta = (ClampMin = 1))
	float ChargeRateStep = 1.65f;

	/** The share of the battery over which the head lamp fades at the end, and the share of its brightness that stays. */
	UPROPERTY(Config, EditAnywhere, Category = "Stations", meta = (ClampMin = 0.01, ClampMax = 1))
	float ChargeFade = 0.1f;

	UPROPERTY(Config, EditAnywhere, Category = "Stations", meta = (ClampMin = 0, ClampMax = 1))
	float ChargeLast = 0.12f;

	/** Seconds in which a gate fills up one opening at level 1, and how many times that with each level. */
	UPROPERTY(Config, EditAnywhere, Category = "Gate", meta = (ClampMin = 1))
	float GateSeconds = 45.f;

	UPROPERTY(Config, EditAnywhere, Category = "Gate", meta = (ClampMin = 0.1, ClampMax = 1))
	float GateStep = 0.69f;

	/** How many openings a gate stores: two are a way there and back. */
	UPROPERTY(Config, EditAnywhere, Category = "Gate", meta = (ClampMin = 1, ClampMax = 6))
	int32 GateStore = 2;

	/** Seconds that a gate stays open. */
	UPROPERTY(Config, EditAnywhere, Category = "Gate", meta = (ClampMin = 1))
	float GateOpen = 6.f;

	/** How deep in the pit a gate has to stand at least, in metres. */
	UPROPERTY(Config, EditAnywhere, Category = "Gate", meta = (ClampMin = 0))
	float GateDepth = 2.f;

	/** Kilos a drone carries at level 1, and how many times more with each level. */
	UPROPERTY(Config, EditAnywhere, Category = "Nest", meta = (ClampMin = 1))
	float DroneCap = 160.f;

	UPROPERTY(Config, EditAnywhere, Category = "Nest", meta = (ClampMin = 1))
	float DroneCapStep = 1.2f;

	/** Metres a second it flies at level 1, and how many times faster with each level. */
	UPROPERTY(Config, EditAnywhere, Category = "Nest", meta = (ClampMin = 1))
	float DroneSpeed = 9.f;

	UPROPERTY(Config, EditAnywhere, Category = "Nest", meta = (ClampMin = 1))
	float DroneSpeedStep = 1.1f;

	/** How many drones a nest has at each level: three at the most. */
	UPROPERTY(Config, EditAnywhere, Category = "Nest")
	TArray<int32> DroneCount = { 1, 1, 2, 2, 3, 3 };

	/** A drone sets off when it can bring this share of what it carries, or of what the machine holds when that is less. */
	UPROPERTY(Config, EditAnywhere, Category = "Nest", meta = (ClampMin = 0.05, ClampMax = 1))
	float DroneLeast = 0.5f;

	/** Seconds that it hangs over a machine, and in front of the furnace. */
	UPROPERTY(Config, EditAnywhere, Category = "Nest", meta = (ClampMin = 0.2))
	float DroneHold = 2.f;

	/** The share of its speed that a drone keeps while a drill hangs under it. */
	UPROPERTY(Config, EditAnywhere, Category = "Nest", meta = (ClampMin = 0.1, ClampMax = 1))
	float DroneHaul = 0.6f;

	/** How high the first drone flies across, in metres. Each one more flies a little higher. */
	UPROPERTY(Config, EditAnywhere, Category = "Nest", meta = (ClampMin = 8))
	float DroneCruise = 9.f;

	/** Seconds from one stone to the next at level 1 of an asteroid catcher, and how many times that with each level. */
	UPROPERTY(Config, EditAnywhere, Category = "Catcher", meta = (ClampMin = 12))
	float CatchTime = 60.f;

	UPROPERTY(Config, EditAnywhere, Category = "Catcher", meta = (ClampMin = 0.5, ClampMax = 1))
	float CatchTimeStep = 0.95f;

	/** Money the furnace pays for a stone at level 1, before its own levels count, and how many times more with each level. */
	UPROPERTY(Config, EditAnywhere, Category = "Catcher", meta = (ClampMin = 1))
	float CatchValue = 8000.f;

	UPROPERTY(Config, EditAnywhere, Category = "Catcher", meta = (ClampMin = 1))
	float CatchValueStep = 1.6f;

	/** Kilos that are left of a stone, and how many stones the hopper takes. */
	UPROPERTY(Config, EditAnywhere, Category = "Catcher", meta = (ClampMin = 1))
	float CatchKg = 60.f;

	UPROPERTY(Config, EditAnywhere, Category = "Catcher", meta = (ClampMin = 1))
	int32 CatchStones = 3;

	/** Seconds that a stone is seen coming, and that the crusher takes for it. */
	UPROPERTY(Config, EditAnywhere, Category = "Catcher", meta = (ClampMin = 1))
	float CatchFall = 6.f;

	UPROPERTY(Config, EditAnywhere, Category = "Catcher", meta = (ClampMin = 0.5))
	float CatchGrind = 3.f;

	/** Kilos the orbital laser cuts in a second at level 1, and how many times more with each level. */
	UPROPERTY(Config, EditAnywhere, Category = "Laser", meta = (ClampMin = 1))
	float LaserRate = 25.f;

	UPROPERTY(Config, EditAnywhere, Category = "Laser", meta = (ClampMin = 1))
	float LaserRateStep = 1.2f;

	/** Radius of one of its bites, in metres. */
	UPROPERTY(Config, EditAnywhere, Category = "Laser", meta = (ClampMin = 0.8, ClampMax = 2))
	float LaserBite = 1.2f;

	/** Hardest layer it breaks at each level. */
	UPROPERTY(Config, EditAnywhere, Category = "Laser")
	TArray<int32> LaserMaxLayer = { 4, 4, 5, 5, 5, 5 };

	/** Seconds in which the satellite comes, in which it aims, and from one sale to the next. */
	UPROPERTY(Config, EditAnywhere, Category = "Laser", meta = (ClampMin = 0.5))
	float LaserCome = 4.f;

	UPROPERTY(Config, EditAnywhere, Category = "Laser", meta = (ClampMin = 0.2))
	float LaserAim = 1.5f;

	UPROPERTY(Config, EditAnywhere, Category = "Laser", meta = (ClampMin = 0.1))
	float LaserSell = 2.5f;

	/** Prices of the gear: the lamps, and the mirrors that are sold once there is a star. */
	UPROPERTY(Config, EditAnywhere, Category = "Gear")
	TArray<FKraterGearPrice> GearPrice = { { 10.f, 24 }, { 5000.f, 12 } };

	/** How near the gear shop has to be. */
	UPROPERTY(Config, EditAnywhere, Category = "Gear")
	float GearReach = 3.f;

	/** How far away a lamp can be hung or taken off. */
	UPROPERTY(Config, EditAnywhere, Category = "Gear", meta = (ClampMin = 2, ClampMax = 8))
	float LampReach = 5.4f;

	/** Metres from one lamp to the next, at least. */
	UPROPERTY(Config, EditAnywhere, Category = "Gear", meta = (ClampMin = 0))
	float LampApart = 1.f;

	/** How deep the spikes of a lamp go. With no ground there it comes off. */
	UPROPERTY(Config, EditAnywhere, Category = "Gear", meta = (ClampMin = 0.05, ClampMax = 0.5))
	float LampGrip = 0.15f;

	/** How far away a mirror can be turned or taken up, and metres from one to the next, at least. */
	UPROPERTY(Config, EditAnywhere, Category = "Gear", meta = (ClampMin = 2, ClampMax = 8))
	float MirrorReach = 4.f;

	UPROPERTY(Config, EditAnywhere, Category = "Gear", meta = (ClampMin = 1))
	float MirrorApart = 1.5f;

	/** Metres that the star's light goes from one mirror until it has faded. There is no end to it once the sky is open. */
	UPROPERTY(Config, EditAnywhere, Category = "Gear", meta = (ClampMin = 5))
	float LightReach = 30.f;

	/** Seconds in which the light fills the golden seal, and in which its lines then run all the way up. */
	UPROPERTY(Config, EditAnywhere, Category = "Seal", meta = (ClampMin = 0.5))
	float SealFills = 3.5f;

	UPROPERTY(Config, EditAnywhere, Category = "Seal", meta = (ClampMin = 1))
	float SealClimbs = 16;

	/** Seconds in which the lines run from the pit over all of the land, and in which they then run up the sky. */
	UPROPERTY(Config, EditAnywhere, Category = "Seal", meta = (ClampMin = 1))
	float SealScatters = 14;

	UPROPERTY(Config, EditAnywhere, Category = "Seal", meta = (ClampMin = 1))
	float SealRises = 6;

	/** Seconds in which the lid of the sky opens then, and how many degrees. */
	UPROPERTY(Config, EditAnywhere, Category = "Seal", meta = (ClampMin = 4))
	float SkyOpens = 14;

	UPROPERTY(Config, EditAnywhere, Category = "Seal", meta = (ClampMin = 10, ClampMax = 85))
	float SkyWide = 72;

	/** How far from the crater the giant stands, and how tall it is, in metres. */
	UPROPERTY(Config, EditAnywhere, Category = "Seal", meta = (ClampMin = 200, ClampMax = 900))
	float GiantFar = 620;

	UPROPERTY(Config, EditAnywhere, Category = "Seal", meta = (ClampMin = 300, ClampMax = 1500))
	float GiantTall = 1300;

	/** Seconds in which the giant turns round, in which it then bends down to the crater, and in which its crystal falls. */
	UPROPERTY(Config, EditAnywhere, Category = "Seal", meta = (ClampMin = 2))
	float GiantTurns = 9;

	UPROPERTY(Config, EditAnywhere, Category = "Seal", meta = (ClampMin = 2))
	float GiantComes = 6;

	UPROPERTY(Config, EditAnywhere, Category = "Seal", meta = (ClampMin = 1))
	float CrystalFalls = 3.5f;

	/** From how far away the crystal can be taken, in metres from its middle. */
	UPROPERTY(Config, EditAnywhere, Category = "Seal", meta = (ClampMin = 3.5))
	float CrystalReach = 7.5f;

	/** Brightness of a hanging lamp in candelas, and how many metres its light goes. 24 of them were measured with these. */
	UPROPERTY(Config, EditAnywhere, Category = "Gear", meta = (ClampMin = 0))
	float LampGlow = 12.f;

	UPROPERTY(Config, EditAnywhere, Category = "Gear", meta = (ClampMin = 1, ClampMax = 20))
	float LampLight = 12.f;

	/** How far the ore scanner sees at level 1, and what each level adds. */
	UPROPERTY(Config, EditAnywhere, Category = "Scanner", meta = (ClampMin = 1))
	float ScanRange = 9.f;

	UPROPERTY(Config, EditAnywhere, Category = "Scanner", meta = (ClampMin = 0))
	float ScanRangeStep = 3.f;

	/** Seconds from one look to the next at level 1, and how many times as long with each level. */
	UPROPERTY(Config, EditAnywhere, Category = "Scanner", meta = (ClampMin = 1))
	float ScanWait = 25.f;

	UPROPERTY(Config, EditAnywhere, Category = "Scanner", meta = (ClampMin = 0.4, ClampMax = 1))
	float ScanWaitStep = 0.85f;

	/** Seconds the ore shines, and how many of them the light takes to fade at the end. */
	UPROPERTY(Config, EditAnywhere, Category = "Scanner", meta = (ClampMin = 1))
	float ScanShow = 7.f;

	UPROPERTY(Config, EditAnywhere, Category = "Scanner", meta = (ClampMin = 0.1))
	float ScanFade = 1.5f;

	/** Metres a second that the light of the scanner runs out over the ore. */
	UPROPERTY(Config, EditAnywhere, Category = "Scanner", meta = (ClampMin = 1))
	float ScanSpeed = 16.f;

	/** The most crystals that are shown at once. */
	UPROPERTY(Config, EditAnywhere, Category = "Scanner", meta = (ClampMin = 1))
	int32 ScanMost = 120;

	UPROPERTY(Config, EditAnywhere, Category = "Player")
	float Walk = 5.2f;

	UPROPERTY(Config, EditAnywhere, Category = "Player")
	float RunFactor = 1.55f;

	UPROPERTY(Config, EditAnywhere, Category = "Player")
	float Jump = 5.4f;

	UPROPERTY(Config, EditAnywhere, Category = "Player")
	float Gravity = 14.f;

	/** The same two on the moon. Its pull is a sixth of the crater's, as the real moon's is of ours; at the crater's jump one would be up there for almost five seconds. */
	UPROPERTY(Config, EditAnywhere, Category = "Player")
	float MoonJump = 3.2f;

	UPROPERTY(Config, EditAnywhere, Category = "Player")
	float MoonGravity = 2.3f;

	/** Tallest ledge walked over without a jump. */
	UPROPERTY(Config, EditAnywhere, Category = "Player")
	float StepUp = 0.8f;

	/** Steepest ground that can be walked on, in degrees. */
	UPROPERTY(Config, EditAnywhere, Category = "Player")
	float WalkableAngle = 58.f;

	UPROPERTY(Config, EditAnywhere, Category = "Player")
	float BodyRadius = 0.3f;

	/** Climbing speed while jump is held in the air, and how fast it is reached (m/s2). */
	UPROPERTY(Config, EditAnywhere, Category = "Player")
	float JetSpeed = 3.8f;

	UPROPERTY(Config, EditAnywhere, Category = "Player")
	float JetPush = 26.f;

	/** Metres over the camp's ground at which the jetpack lifts no higher. The lowest crest of the crater is 14.5 m high, so from here nobody sees over it. */
	UPROPERTY(Config, EditAnywhere, Category = "Player", meta = (ClampMin = 6, ClampMax = 13))
	float JetCeiling = 11.f;

	/** How far from the middle of the pit anybody gets, in metres: to the foot of the crater's walls. */
	UPROPERTY(Config, EditAnywhere, Category = "Player", meta = (ClampMin = 54, ClampMax = 58))
	float BorderRadius = 56.f;

	/** Degrees turned for each unit of mouse input; the engine already scales the mouse by 0.07. */
	UPROPERTY(Config, EditAnywhere, Category = "Player")
	float LookSpeed = 1.8f;

	/** Minutes from dawn to dusk, and from dusk to dawn. */
	UPROPERTY(Config, EditAnywhere, Category = "Day", meta = (ClampMin = 0.1))
	float DayMinutes = 12.f;

	UPROPERTY(Config, EditAnywhere, Category = "Day", meta = (ClampMin = 0.1))
	float NightMinutes = 5.f;

	/** What the clock shows when a new game starts. The sun rises at 6 and sets at 20. */
	UPROPERTY(Config, EditAnywhere, Category = "Day", meta = (ClampMin = 0, ClampMax = 24))
	float StartHour = 9.f;

	/** Brightness of the head lamp; the sun is 9. The eye adapts to it, so more of it only bleaches what is near. */
	UPROPERTY(Config, EditAnywhere, Category = "Player")
	float LampBrightness = 3.5f;

	/** Seconds from one save to the next. */
	UPROPERTY(Config, EditAnywhere, Category = "Save", meta = (ClampMin = 1))
	float SaveSeconds = 20.f;

	/** Seconds between two checks that a friend's game has the same ground as the host's. */
	UPROPERTY(Config, EditAnywhere, Category = "Co-op", meta = (ClampMin = 1))
	float GroundCheckSeconds = 30.f;

	/** The share of a friend's connection that the ground may take while all of it is on its way. */
	UPROPERTY(Config, EditAnywhere, Category = "Co-op", meta = (ClampMin = 0.05, ClampMax = 0.9))
	float GroundShare = 0.5f;

	/** Metres that a friend may be from where the host's game has them before it takes them back. Their game is always a moment behind, so they are never at the same place. */
	UPROPERTY(Config, EditAnywhere, Category = "Co-op", meta = (ClampMin = 0.2, ClampMax = 10))
	float FriendLeash = 2.f;

	/** Seconds that a friend's bites may come early: a slow connection holds them up and then brings some at once. */
	UPROPERTY(Config, EditAnywhere, Category = "Co-op", meta = (ClampMin = 0, ClampMax = 2))
	float BiteSlack = 0.4f;

	/** The models of the robots that players can be. All of them share the bones of the first one, which everybody starts with. */
	UPROPERTY(Config, EditAnywhere, Category = "Co-op")
	TArray<TSoftObjectPtr<USkeletalMesh>> RobotDesigns = { TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(TEXT("/Game/Krater/Robots/SKM_RobotMiner.SKM_RobotMiner"))) };

	/** The star labyrinth: how many cells each lane of a ring has, from the outermost ring in, and the fewest presses of a switch that the way through it takes. */
	UPROPERTY(Config, EditAnywhere, Category = "Labyrinth")
	TArray<int32> MazeCells = { 24, 20, 16, 14, 10, 8 };

	UPROPERTY(Config, EditAnywhere, Category = "Labyrinth")
	TArray<int32> MazePresses = { 0, 1, 1, 2, 2, 3 };

	/** Which labyrinth it is: another number draws another one. */
	UPROPERTY(Config, EditAnywhere, Category = "Labyrinth")
	int32 MazeSeed = 1;

	/** Metres: how wide a lane is, how far each ring lies under the one round it, and how far the round floor under the heart goes from its middle. */
	UPROPERTY(Config, EditAnywhere, Category = "Labyrinth", meta = (ClampMin = 1.6))
	float MazeLane = 2.2f;

	UPROPERTY(Config, EditAnywhere, Category = "Labyrinth", meta = (ClampMin = 0.5))
	float MazeDrop = 1.6f;

	UPROPERTY(Config, EditAnywhere, Category = "Labyrinth", meta = (ClampMin = 2))
	float MazeCore = 3.4f;

	/** Metres from which a switch can be pressed. */
	UPROPERTY(Config, EditAnywhere, Category = "Labyrinth", meta = (ClampMin = 1))
	float MazeReach = 2.4f;

	/** Seconds that the way to the next switch or door is shown, and until it can be shown again. */
	UPROPERTY(Config, EditAnywhere, Category = "Labyrinth", meta = (ClampMin = 0))
	float MazeShow = 6;

	UPROPERTY(Config, EditAnywhere, Category = "Labyrinth", meta = (ClampMin = 0))
	float MazeWait = 14;

	/** Metres: how deep the core lies, how far its room reaches from its middle, and how far beside the middle of the pit the room is when a machine stands nearer to that than the last number. */
	UPROPERTY(Config, EditAnywhere, Category = "Core", meta = (ClampMin = 10, ClampMax = 67))
	float CoreDepth = 66;

	UPROPERTY(Config, EditAnywhere, Category = "Core", meta = (ClampMin = 2, ClampMax = 5))
	float CoreRoom = 3;

	UPROPERTY(Config, EditAnywhere, Category = "Core", meta = (ClampMin = 0, ClampMax = 15))
	float CoreAside = 8;

	UPROPERTY(Config, EditAnywhere, Category = "Core", meta = (ClampMin = 0))
	float CoreClear = 4.5f;

	/** Metres from the middle of the pit at that depth from which somebody makes the room be there. */
	UPROPERTY(Config, EditAnywhere, Category = "Core", meta = (ClampMin = 6))
	float CoreNear = 16;

	/** Metres from which it can be picked up, entered, and put on its stand. */
	UPROPERTY(Config, EditAnywhere, Category = "Core", meta = (ClampMin = 1))
	float CoreReach = 2.6f;

	/** Metres over the ground from which a hand comes over the small world. */
	UPROPERTY(Config, EditAnywhere, Category = "Core", meta = (ClampMin = 1))
	float CoreHandReach = 1.15f;

	/** What a carrier's speed is multiplied with, and what they burn. */
	UPROPERTY(Config, EditAnywhere, Category = "Core", meta = (ClampMin = 0.2, ClampMax = 1))
	float CoreSpeed = 0.8f;

	UPROPERTY(Config, EditAnywhere, Category = "Core", meta = (ClampMin = 1))
	float CoreFuel = 1.4f;

	/** The small robots in the core: how tall they are to a real one, how fast they run in metres a second for their size, and how often they strike in a second. */
	UPROPERTY(Config, EditAnywhere, Category = "Core", meta = (ClampMin = 0.005, ClampMax = 0.1))
	float TinySize = 0.034f;

	UPROPERTY(Config, EditAnywhere, Category = "Core", meta = (ClampMin = 0.5))
	float TinyPace = 5;

	UPROPERTY(Config, EditAnywhere, Category = "Core", meta = (ClampMin = 0.2))
	float TinyStrokes = 3;

	/** Kilos that have to be sold until the moon has its full size. It grows as a ball does: fast at first. */
	UPROPERTY(Config, EditAnywhere, Category = "Moon", meta = (ClampMin = 1000))
	float MoonFull = 400000;

	/** The share of the moon at its top in which ground of one kind still finds together, so that a mixed bag gives no hair-thin bands. */
	UPROPERTY(Config, EditAnywhere, Category = "Moon", meta = (ClampMin = 0, ClampMax = 0.5))
	float MoonSoft = 0.04f;

	/** Degrees: how wide the full moon is in the sky, how high it stands, and where, from east on. The furnace is at -90. */
	UPROPERTY(Config, EditAnywhere, Category = "Moon", meta = (ClampMin = 1, ClampMax = 40))
	float MoonWide = 12;

	UPROPERTY(Config, EditAnywhere, Category = "Moon", meta = (ClampMin = 5, ClampMax = 85))
	float MoonHigh = 19;

	UPROPERTY(Config, EditAnywhere, Category = "Moon")
	float MoonHeading = -55;

	/** The way to the moon. When the ring comes up, the moon comes down to this height and grows by this much, so that it leans behind the crater's wall. */
	UPROPERTY(Config, EditAnywhere, Category = "Moon", meta = (ClampMin = 5, ClampMax = 85))
	float MoonLow = 14.5f;

	UPROPERTY(Config, EditAnywhere, Category = "Moon", meta = (ClampMin = 1, ClampMax = 3))
	float MoonGrows = 1.7f;

	/** Seconds: of night that go by after the seed has lit the moon, until the ring has come up, and until the light has filled it. */
	UPROPERTY(Config, EditAnywhere, Category = "Moon", meta = (ClampMin = 0))
	float RingWaits = 12;

	UPROPERTY(Config, EditAnywhere, Category = "Moon", meta = (ClampMin = 1))
	float RingRises = 15;

	UPROPERTY(Config, EditAnywhere, Category = "Moon", meta = (ClampMin = 1))
	float RingFills = 4;

	/** Metres from the ring in which one can let the light in. */
	UPROPERTY(Config, EditAnywhere, Category = "Moon", meta = (ClampMin = 2, ClampMax = 10))
	float RingReach = 5;

	/** How many times as long a bite takes on the moon as in the pit. */
	UPROPERTY(Config, EditAnywhere, Category = "Moon", meta = (ClampMin = 1, ClampMax = 6))
	float MoonToil = 2;

	/** The same as BiteSink on the moon: a bite only scrapes it, so that it is dug slowly with a tool that is as wide as ever. */
	UPROPERTY(Config, EditAnywhere, Category = "Moon", meta = (ClampMin = -0.85, ClampMax = 1))
	float MoonSink = -0.75f;

	/** Metres from the moon's ground down to where a vein of light ends. */
	UPROPERTY(Config, EditAnywhere, Category = "Moon", meta = (ClampMin = 2, ClampMax = 12))
	float VeinDeep = 6;

	/** Seconds: until the light of a vein has run down to the heart, until the heart's shell has cracked, and until the heart burns. */
	UPROPERTY(Config, EditAnywhere, Category = "Moon", meta = (ClampMin = 1))
	float VeinFlows = 3.5f;

	UPROPERTY(Config, EditAnywhere, Category = "Moon", meta = (ClampMin = 1))
	float HeartCracks = 4;

	UPROPERTY(Config, EditAnywhere, Category = "Moon", meta = (ClampMin = 1))
	float HeartWakes = 5;

	/** Seconds that everybody has to leave the moon once its heart burns. Whoever is still there then is taken home. */
	UPROPERTY(Config, EditAnywhere, Category = "Moon", meta = (ClampMin = 10))
	float QuakeLasts = 90;

	/** Seconds from when the last one is home until the moon bursts, so that everybody can look up. */
	UPROPERTY(Config, EditAnywhere, Category = "Moon", meta = (ClampMin = 1))
	float BurstWaits = 4;

	/** Seconds after the flash until the wall of dust shows, how many metres from the camp's middle that is, and how many it comes nearer each second. */
	UPROPERTY(Config, EditAnywhere, Category = "Moon", meta = (ClampMin = 0))
	float BlastWaits = 3;

	UPROPERTY(Config, EditAnywhere, Category = "Moon", meta = (ClampMin = 50))
	float BlastFar = 120;

	UPROPERTY(Config, EditAnywhere, Category = "Moon", meta = (ClampMin = 1))
	float BlastSpeed = 28;

	/** Metres a second that it pushes whoever stands in the open. */
	UPROPERTY(Config, EditAnywhere, Category = "Moon", meta = (ClampMin = 0))
	float BlastPush = 3.5f;

	/** Seconds that one player needs to mend a broken machine. */
	UPROPERTY(Config, EditAnywhere, Category = "Machines", meta = (ClampMin = 0.1))
	float MendSeconds = 4;

	/** Seconds after the flash for which the heart and the veins hang there, and until they have joined to a star. */
	UPROPERTY(Config, EditAnywhere, Category = "Moon", meta = (ClampMin = 0))
	float StarWaits = 12;

	UPROPERTY(Config, EditAnywhere, Category = "Moon", meta = (ClampMin = 1))
	float StarJoins = 40;

	/** For trying the game out: type hile while playing. Money that one press gives. */
	UPROPERTY(Config, EditAnywhere, Category = "Cheats", meta = (ClampMin = 1))
	float CheatMoney = 1000000.f;

	/** Kilos of ground that one press adds to the moon. */
	UPROPERTY(Config, EditAnywhere, Category = "Cheats", meta = (ClampMin = 1))
	float CheatMoon = 100000.f;

	/** How many mirrors there are after the moon was burst. */
	UPROPERTY(Config, EditAnywhere, Category = "Cheats", meta = (ClampMin = 0))
	int32 CheatMirrors = 6;

	/** How many times faster the machines run. */
	UPROPERTY(Config, EditAnywhere, Category = "Cheats", meta = (ClampMin = 1, ClampMax = 40))
	int32 CheatSpeed = 10;

	/** Bite radius of the super tool, and the seconds it takes for a bite. */
	UPROPERTY(Config, EditAnywhere, Category = "Cheats", meta = (ClampMin = 0.5, ClampMax = 3))
	float CheatToolRadius = 2.f;

	UPROPERTY(Config, EditAnywhere, Category = "Cheats", meta = (ClampMin = 0.05, ClampMax = 0.5))
	float CheatToolTime = 0.12f;

	/** Hours the clock goes on at one press. */
	UPROPERTY(Config, EditAnywhere, Category = "Cheats", meta = (ClampMin = 1, ClampMax = 23))
	float CheatHours = 6.f;

	/** How far under the top of its layer a jump ends, and the radius of the hollow it opens there. */
	UPROPERTY(Config, EditAnywhere, Category = "Cheats", meta = (ClampMin = 1, ClampMax = 5))
	float CheatDepth = 3.f;

	UPROPERTY(Config, EditAnywhere, Category = "Cheats", meta = (ClampMin = 1.5, ClampMax = 4))
	float CheatHollow = 2.4f;

	/** Degrees that the player sees from left to right until they set it, and the least and the most that they can set. */
	UPROPERTY(Config, EditAnywhere, Category = "View", meta = (ClampMin = 60, ClampMax = 120))
	float ViewAngle = 90.f;
	UPROPERTY(Config, EditAnywhere, Category = "View")
	FVector2D ViewAngles = FVector2D(70, 110);

	/** The least and the most times LookSpeed that the player can set. */
	UPROPERTY(Config, EditAnywhere, Category = "View")
	FVector2D LookShares = FVector2D(0.2, 3);

	/** The smallest and the biggest that the player can make the gauges. Much bigger ones would lie over each other. */
	UPROPERTY(Config, EditAnywhere, Category = "View")
	FVector2D GaugeScales = FVector2D(0.7, 1.25);

	/** How loud the game is until the player changes it with Page Up and Page Down. */
	UPROPERTY(Config, EditAnywhere, Category = "Sound", meta = (ClampMin = 0, ClampMax = 1))
	float Volume = 0.8f;

	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** A number for all of these values. Two games in which it differs would not dig the same pit: docs/superpowers/specs/2026-12-25-coop-design.md. */
	uint32 Sum() const;
};
