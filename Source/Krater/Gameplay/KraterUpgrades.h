#pragma once

#include "CoreMinimal.h"
#include "KraterUpgrades.generated.h"

class UKraterTuning;

/** What can be improved: the machines at their seller, the others at the workbench. A save keeps them by their place here, so a new one goes to the end. */
namespace EKraterUpgrade
{
	enum Type : int32 { Tool, Bag, Jet, Furnace, Hoist, Belt, Shaker, Bore, Mole, Tank, Scanner, Pump, Charger, Gate, Nest, Catcher, Laser, Bridge, Count };
}

inline constexpr int32 KraterToolCount = 10;
inline const TCHAR* const KraterToolNames[KraterToolCount] = { TEXT("Küçük kürek"), TEXT("Çelik kürek"), TEXT("Kaya matkabı"), TEXT("Elmas uçlu matkap"), TEXT("Bazalt matkabı"), TEXT("Plazma matkap"), TEXT("Lazer kesici"), TEXT("İyon kesici"), TEXT("Yerçekimi kazıcısı"), TEXT("Tekillik delici") };

/**
 * The levels the crew has bought, what the next one costs and what each one gives.
 * Implements design/game-brief.md, Features: "Fiyatı her alımda artan yükseltmeler".
 */
USTRUCT()
struct FKraterUpgrades
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	int32 Level[EKraterUpgrade::Count] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };

	/** Whether it is a machine's, and sold where those are. */
	static bool IsForMachine(int32 Kind) { return (Kind >= EKraterUpgrade::Hoist && Kind <= EKraterUpgrade::Mole) || (Kind >= EKraterUpgrade::Gate && Kind <= EKraterUpgrade::Bridge); }

	/** The last level there is of this kind. */
	static int32 Top(int32 Kind, const UKraterTuning& Tuning);

	/** Money for going up from this level, or nothing at the top. */
	static TOptional<double> Price(int32 Kind, int32 From, const UKraterTuning& Tuning);

	/** What a level gives: a bite's radius in metres, the bag's kilos, the jetpack's metres a second, how many times its worth a load is sold for, the kilos a hoist lifts, the kilos a belt takes each second, the metres a shaker breaks up around it, the kilos an automatic drill or a mole holds, the units of fuel in a full tank, the metres an ore scanner sees, the units of fuel a pump gives each second, the seconds a head lamp shines with the battery of a charging station, the openings a gate fills up each minute, the kilos that all drones of a nest carry at once, the money before the furnace that a catcher brings in a minute, or the kilos an orbital laser cuts each second. */
	static double Give(int32 Kind, int32 At, const UKraterTuning& Tuning);

	/** The share of a load's worth that is paid to a crew of this many. */
	static double CrewShare(int32 Players, const UKraterTuning& Tuning);

	/** Hardest layer a tool breaks. */
	static int32 Breaks(int32 Tool, const UKraterTuning& Tuning);
	/** The first tool that breaks a layer, or 0 when none does. */
	static int32 ToolFor(int32 Layer, const UKraterTuning& Tuning);

	bool CanBuy(int32 Kind, double Money, const UKraterTuning& Tuning) const;
	/** Pays for the next level and takes it. Changes nothing when the money is short. */
	bool Buy(int32 Kind, double& Money, const UKraterTuning& Tuning);
};
