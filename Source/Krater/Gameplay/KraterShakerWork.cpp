#include "KraterShakerWork.h"
#include "KraterField.h"
#include "KraterTuning.h"

FKraterShakerPower FKraterShakerPower::At(int32 Level, const UKraterTuning& Tuning)
{
	const TArray<int32>& Layers = Tuning.ShakerMaxLayer;
	return { Tuning.ShakerRadius + (Level - 1) * Tuning.ShakerRadiusStep, Tuning.ShakerWind * FMath::Pow(double(Tuning.ShakerWindStep), Level - 1), Layers.IsEmpty() ? 0 : Layers[FMath::Clamp(Level, 1, Layers.Num()) - 1] };
}

FKraterShakerStand FKraterShakerStand::On(const FKraterField& Field, const FVector& From)
{
	constexpr double Side = Half * 0.8, Steepest = 0.21; // twelve degrees
	const double Highest = From.Z + 0.6, Middle = Field.TopAt(From.X, From.Y, Highest);
	bool bWall = false;
	const auto Ground = [&](double X, double Y)
	{
		const double Top = Field.TopAt(From.X + X, From.Y + Y, Highest);
		bWall |= Top >= Highest;
		return Top < Highest ? Top : Middle; // a wall beside it does not hold it up
	};
	const double Ahead = Ground(Side, 0), Behind = Ground(-Side, 0), Right = Ground(0, Side), Left = Ground(0, -Side);
	const double AlongX = FMath::Clamp((Ahead - Behind) / (2 * Side), -Steepest, Steepest), AlongY = FMath::Clamp((Right - Left) / (2 * Side), -Steepest, Steepest);
	FKraterShakerStand Stand;
	Stand.Foot = FVector(From.X, From.Y, FMath::Max3(FMath::Max(Ahead - AlongX * Side, Behind + AlongX * Side), FMath::Max(Right - AlongY * Side, Left + AlongY * Side), Middle));
	Stand.Lean = FVector2D(FMath::RadiansToDegrees(FMath::Atan(AlongX)), FMath::RadiansToDegrees(FMath::Atan(AlongY)));
	Stand.Slope = FMath::Max3(Ahead, Behind, FMath::Max(Right, Left)) - FMath::Min3(Ahead, Behind, FMath::Min(Right, Left)) + (bWall ? 2 : 0);
	return Stand;
}

const TCHAR* FKraterShakerStand::Problem(const FKraterField& Field, const FVector& Player, TConstArrayView<FVector> Others, TConstArrayView<FVector2D> Buckets) const
{
	if (FVector2D(Foot).GetAbsMax() + Half > FKraterField::Edge)
	{
		return TEXT("Sarsıcı kazı alanının içine kurulur");
	}
	if (Slope > 1)
	{
		return TEXT("Zemin burada çok eğik");
	}
	for (double Up = 0.8; Up <= Room; Up += 0.6)
	{
		if (Field.Sample(Foot + FVector(0, 0, Up)) > 0)
		{
			return TEXT("Tavan burada çok alçak");
		}
	}
	if (Others.ContainsByPredicate([this](const FVector& Other) { return FVector::Distance(Other, Foot) < 2.5; }))
	{
		return TEXT("Başka bir sarsıcıya çok yakın");
	}
	if (Buckets.ContainsByPredicate([this](const FVector2D& Bucket) { return IsUnder(Bucket); }))
	{
		return TEXT("Vincin kovası buraya iniyor");
	}
	if (FVector2D::Distance(FVector2D(Player), FVector2D(Foot)) < Half + 0.6 && FMath::Abs(Player.Z - Foot.Z) < Tall)
	{
		return TEXT("Biraz geri çekil");
	}
	return nullptr;
}

bool FKraterShakerWork::Run(double Seconds, const FKraterShakerPower& Power, TFunctionRef<bool()> HasWork)
{
	if (bFalls)
	{
		Falling += Seconds;
		Weight = FMath::Max(0.0, 1 - FMath::Square(Falling / Drop));
		bFalls = Weight > 0;
		return !bFalls;
	}
	Weight = FMath::Min(1.0, Weight + Seconds / FMath::Max(0.1, Power.Wind));
	UntilLook -= Seconds;
	if (Weight >= 1 && UntilLook <= 0)
	{
		UntilLook = 0.5;
		Falling = 0;
		bFalls = HasWork();
		bWaits = !bFalls;
	}
	return false;
}
