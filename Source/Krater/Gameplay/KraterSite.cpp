#include "KraterSite.h"
#include "KraterBoreWork.h"
#include "KraterGateWork.h"
#include "KraterHoistWork.h"
#include "KraterShakerWork.h"
#include "KraterTuning.h"

namespace
{
	// How near two machines may stand, in metres. A drill's arm goes all the way round it.
	constexpr double ShakerToShaker = 2.5, ShakerToBucket = 1.7, BoreToShaker = 2.9, BoreToBucket = 2.7, BoreToBore = 3.6, GateToShaker = 2.2, GateToBucket = 2.2, GateToBore = 3.4, GateToGate = 3;
	/** A machine that is looked at this far beside is meant all the same. */
	constexpr double Meant = 1.2;

	bool AnyNear(const TArray<FVector>& Feet, const FVector& Foot, double Metres)
	{
		return Feet.ContainsByPredicate([&](const FVector& Other) { return FVector::Dist2D(Other, Foot) < Metres && FMath::Abs(Other.Z - Foot.Z) < 5; });
	}
}

FKraterPlan FKraterSite::PlaceShaker(const FKraterField& Field, const FVector& Aim, const FVector& Player, int32 Seen) const
{
	const FKraterBulk Bulk = FKraterShakerWork::Bulk();
	FKraterPlan Plan;
	const int32 Under = Seen != INDEX_NONE ? Seen : Bores.IndexOfByPredicate([&](const FVector& Bore) { return FVector::Distance(Bore, Aim) < Meant; });
	if (Under != INDEX_NONE)
	{
		Plan.Stand.Foot = Bores[Under] + FVector(0, 0, FKraterBoreWork::Bulk().Tall);
		Plan.Note = TEXT("Matkabın tepesi: birlikte aşağı iner, altlarını hep gevşek tutar");
	}
	else
	{
		Plan.Stand = FKraterStand::On(Field, Aim, Bulk);
	}
	Plan.Problem = Plan.Stand.Problem(Field, Player, Bulk);
	if (Plan.Problem)
	{
		return Plan;
	}
	if (AnyNear(Shakers, Plan.Stand.Foot, ShakerToShaker))
	{
		Plan.Problem = TEXT("Başka bir sarsıcıya çok yakın");
	}
	else if (AnyNear(Gates, Plan.Stand.Foot, GateToShaker))
	{
		Plan.Problem = TEXT("Geçide çok yakın");
	}
	else if (Under == INDEX_NONE && AnyNear(Bores, Plan.Stand.Foot, BoreToShaker))
	{
		Plan.Problem = TEXT("Matkabın kolu buraya değer: matkaba bak, tepesine kur");
	}
	else if (Buckets.ContainsByPredicate([&](const FVector2D& Bucket) { return Plan.Stand.IsNear(Bucket, ShakerToBucket); }))
	{
		Plan.Problem = TEXT("Vincin kovası buraya iniyor");
	}
	return Plan;
}

FKraterPlan FKraterSite::PlaceBore(const FKraterField& Field, const FVector& Aim, const FVector& Player, int32 Seen) const
{
	FKraterBulk Bulk = FKraterBoreWork::Bulk();
	FKraterPlan Plan;
	FVector At = Aim;
	const int32 Over = Seen != INDEX_NONE ? Seen : Shakers.IndexOfByPredicate([&](const FVector& Shaker) { return FVector::Distance(Shaker, Aim) < Meant; });
	const int32 Bucket = Over != INDEX_NONE ? INDEX_NONE : Buckets.IndexOfByPredicate([&](const FVector2D& Place) { return FVector2D::Distance(Place, FVector2D(Aim)) < BoreToBucket; });
	if (Over != INDEX_NONE)
	{
		At = Shakers[Over];
		Bulk.Room = Bulk.Tall + FKraterShakerWork::Bulk().Room;
		Plan.Note = TEXT("Sarsıcının altı: sarsıcı matkabın tepesine çıkar");
	}
	else if (Bucket != INDEX_NONE)
	{
		At = FVector(Buckets[Bucket], Aim.Z);
		Plan.Note = TEXT("Vincin tam altı: kova matkabın tepesine iner, ne kadar derine inerse insin yükünü alır");
	}
	Plan.Stand = FKraterStand::On(Field, At, Bulk);
	Plan.Stand.Face = FMath::GridSnap(FMath::RadiansToDegrees(FMath::Atan2(Player.Y - At.Y, Player.X - At.X)), 90.0); // the gauge towards the one who builds it
	Plan.Problem = Plan.Stand.Problem(Field, Player, Bulk);
	if (Plan.Problem)
	{
		return Plan;
	}
	const auto Other = [](const auto& All, int32 But)
	{
		auto Rest = All;
		if (But != INDEX_NONE)
		{
			Rest.RemoveAt(But);
		}
		return Rest;
	};
	if (AnyNear(Bores, Plan.Stand.Foot, BoreToBore))
	{
		Plan.Problem = TEXT("Başka bir otomatik matkaba çok yakın");
	}
	else if (AnyNear(Gates, Plan.Stand.Foot, GateToBore))
	{
		Plan.Problem = TEXT("Matkabın kolu geçide değer");
	}
	else if (AnyNear(Other(Shakers, Over), Plan.Stand.Foot, BoreToShaker))
	{
		Plan.Problem = TEXT("Matkabın kolu sarsıcıya değer: sarsıcıya bak, altına kur");
	}
	else if (Other(Buckets, Bucket).ContainsByPredicate([&](const FVector2D& Place) { return Plan.Stand.IsNear(Place, BoreToBucket); }))
	{
		Plan.Problem = TEXT("Matkabın kolu vincin kovasına değer");
	}
	return Plan;
}

FKraterPlan FKraterSite::PlaceGate(const FKraterField& Field, const FVector& Aim, const FVector& Player, const UKraterTuning& Tuning) const
{
	const FKraterBulk Bulk = FKraterGateWork::Bulk();
	FKraterPlan Plan;
	Plan.Stand = FKraterStand::On(Field, Aim, Bulk);
	Plan.Stand.Face = FMath::RadiansToDegrees(FMath::Atan2(Player.Y - Aim.Y, Player.X - Aim.X));
	const FVector& Foot = Plan.Stand.Foot;
	Plan.Problem = Foot.Z > -Tuning.GateDepth ? TEXT("Geçit çukurun içine kurulur: daha derine in") : Plan.Stand.Problem(Field, Player, Bulk);
	if (Plan.Problem)
	{
		return Plan;
	}
	if (!FKraterGateWork::Fits(Field, Foot, Plan.Stand.Face))
	{
		Plan.Problem = TEXT("Geçidin halkası duvara değiyor: çevresini aç");
	}
	else if (AnyNear(Shakers, Foot, GateToShaker))
	{
		Plan.Problem = TEXT("Sarsıcıya çok yakın");
	}
	else if (AnyNear(Bores, Foot, GateToBore))
	{
		Plan.Problem = TEXT("Matkabın kolu geçide değer");
	}
	else if (AnyNear(Gates, Foot, GateToGate))
	{
		Plan.Problem = TEXT("Başka bir geçide çok yakın");
	}
	else if (Buckets.ContainsByPredicate([&](const FVector2D& Bucket) { return Plan.Stand.IsNear(Bucket, GateToBucket); }))
	{
		Plan.Problem = TEXT("Vincin kovası buraya iniyor");
	}
	return Plan;
}

FKraterPlan FKraterSite::PlaceNest(const FVector& Aim, const FVector& Player) const
{
	/** Half of a nest, how far behind the belts its middle is at least, and where the crater floor begins to rise. In metres. */
	constexpr double Half = 2.3, Behind = KraterRing::Half + 4.5, Flat = 42;
	/** The camp's side of the pit: the shops, the furnace and the way between them. */
	const FBox2D Camp(FVector2D(-14, -Flat), FVector2D(20, 0));
	const FVector2D At(Aim);
	FKraterPlan Plan;
	Plan.Stand.Foot = FVector(At, 0);
	const FVector2D Out = FMath::Abs(At.X) > FMath::Abs(At.Y) ? FVector2D(At.X, 0) : FVector2D(0, At.Y);
	Plan.Stand.Face = FMath::RadiansToDegrees(FMath::Atan2(-Out.Y, -Out.X));
	Plan.Problem = At.GetAbsMax() < Behind ? TEXT("Dron yuvası çukurun dışına, bandın arkasına kurulur")
		: Camp.IsInside(At) ? TEXT("Kampa çok yakın: çukurun başka yanına kur")
		: At.Size() + Half > Flat ? TEXT("Zemin burada çok eğik: çukura yaklaş")
		: AnyNear(Nests, Plan.Stand.Foot, Half * 2 + 0.4) ? TEXT("Başka bir dron yuvasına çok yakın")
		: Plan.Stand.IsNear(FVector2D(Player), Half + 0.6) ? TEXT("Biraz geri çekil") : nullptr;
	return Plan;
}

const TCHAR* FKraterSite::BucketProblem(const FVector2D& Bucket) const
{
	if (Shakers.ContainsByPredicate([&](const FVector& Foot) { return FVector2D::Distance(FVector2D(Foot), Bucket) < ShakerToBucket; }))
	{
		return TEXT("Kova sarsıcının üstüne iner");
	}
	if (Bores.ContainsByPredicate([&](const FVector& Foot) { return FVector2D::Distance(FVector2D(Foot), Bucket) < BoreToBucket && !IsOver(Foot, Bucket); }))
	{
		return TEXT("Kova matkabın koluna iner: önce vinci, sonra kovasının altına matkabı kur");
	}
	if (Gates.ContainsByPredicate([&](const FVector& Foot) { return FVector2D::Distance(FVector2D(Foot), Bucket) < GateToBucket; }))
	{
		return TEXT("Kova geçidin üstüne iner");
	}
	return nullptr;
}
