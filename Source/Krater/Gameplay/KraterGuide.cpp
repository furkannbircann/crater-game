#include "KraterGuide.h"

FKraterGuide::EStep FKraterGuide::GetStep() const
{
	if (bBelt || bFurther)
	{
		return None;
	}
	if (bHoist)
	{
		return bBeltWaits ? BuildBelt : !bBetterTool ? BetterTool : Money >= BeltCost ? BuyBelt : SaveForBelt;
	}
	if (bHoistWaits)
	{
		return BuildHoist;
	}
	return Money >= HoistCost ? BuyHoist : bSold ? SaveForHoist : bFull ? Sell : Dig;
}
