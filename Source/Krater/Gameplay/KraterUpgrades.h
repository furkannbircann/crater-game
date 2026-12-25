#pragma once

#include "CoreMinimal.h"
#include "KraterUpgrades.generated.h"

class UKraterTuning;

/** What can be improved: the first four at the workbench, the machines at their seller. */
namespace EKraterUpgrade
{
	enum Type : int32 { Tool, Bag, Jet, Furnace, Hoist, Belt, Shaker, Bore, Mole, Count };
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
	int32 Level[EKraterUpgrade::Count] = { 1, 1, 1, 1, 1, 1, 1, 1, 1 };

	/** The last level there is of this kind. */
	static int32 Top(int32 Kind, const UKraterTuning& Tuning);

	/** Money for going up from this level, or nothing at the top. */
	static TOptional<double> Price(int32 Kind, int32 From, const UKraterTuning& Tuning);

	/** What a level gives: a bite's radius in metres, the bag's kilos, the jetpack's metres a second, how many times its worth a load is sold for, the kilos a hoist lifts, the kilos a belt takes each second, the metres a shaker breaks up around it, or the kilos an automatic drill or a mole holds. */
	static double Give(int32 Kind, int32 At, const UKraterTuning& Tuning);

	/** Hardest layer a tool breaks. */
	static int32 Breaks(int32 Tool, const UKraterTuning& Tuning);
	/** The first tool that breaks a layer, or 0 when none does. */
	static int32 ToolFor(int32 Layer, const UKraterTuning& Tuning);

	bool CanBuy(int32 Kind, double Money, const UKraterTuning& Tuning) const;
	/** Pays for the next level and takes it. Changes nothing when the money is short. */
	bool Buy(int32 Kind, double& Money, const UKraterTuning& Tuning);
};
