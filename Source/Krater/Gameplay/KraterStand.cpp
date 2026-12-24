#include "KraterStand.h"
#include "KraterField.h"

FKraterStand FKraterStand::On(const FKraterField& Field, const FVector& From, const FKraterBulk& Bulk)
{
	const double Side = Bulk.Half * 0.8, Highest = From.Z + 0.6, Middle = Field.TopAt(From.X, From.Y, Highest);
	bool bWall = false;
	const auto Ground = [&](double X, double Y)
	{
		const double Top = Field.TopAt(From.X + X, From.Y + Y, Highest);
		bWall |= Top >= Highest;
		return Top < Highest ? Top : Middle; // a wall beside it does not hold it up
	};
	const double Ahead = Ground(Side, 0), Behind = Ground(-Side, 0), Right = Ground(0, Side), Left = Ground(0, -Side);
	const double AlongX = FMath::Clamp((Ahead - Behind) / (2 * Side), -Bulk.Steepest, Bulk.Steepest), AlongY = FMath::Clamp((Right - Left) / (2 * Side), -Bulk.Steepest, Bulk.Steepest);
	FKraterStand Stand;
	Stand.Foot = FVector(From.X, From.Y, FMath::Max3(FMath::Max(Ahead - AlongX * Side, Behind + AlongX * Side), FMath::Max(Right - AlongY * Side, Left + AlongY * Side), Middle));
	Stand.Lean = FVector2D(FMath::RadiansToDegrees(FMath::Atan(AlongX)), FMath::RadiansToDegrees(FMath::Atan(AlongY)));
	Stand.Slope = FMath::Max3(Ahead, Behind, FMath::Max(Right, Left)) - FMath::Min3(Ahead, Behind, FMath::Min(Right, Left)) + (bWall ? 2 : 0);
	return Stand;
}

const TCHAR* FKraterStand::Problem(const FKraterField& Field, const FVector& Player, const FKraterBulk& Bulk) const
{
	if (FVector2D(Foot).GetAbsMax() + Bulk.Half > FKraterField::Edge)
	{
		return TEXT("Makine kazı alanının içine kurulur");
	}
	if (Slope > 1)
	{
		return TEXT("Zemin burada çok eğik");
	}
	for (double Up = 0.8; Up <= Bulk.Room; Up += 0.6)
	{
		if (Field.Sample(Foot + FVector(0, 0, Up)) > 0)
		{
			return TEXT("Tavan burada çok alçak");
		}
	}
	if (IsNear(FVector2D(Player), Bulk.Half + 0.6) && FMath::Abs(Player.Z - Foot.Z) < Bulk.Tall)
	{
		return TEXT("Biraz geri çekil");
	}
	return nullptr;
}
