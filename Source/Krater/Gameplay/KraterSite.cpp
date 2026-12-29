#include "KraterSite.h"
#include "KraterBoreWork.h"
#include "KraterGateWork.h"
#include "KraterGiantWork.h"
#include "KraterHoistWork.h"
#include "KraterLaserWork.h"
#include "KraterMoonGateWork.h"
#include "KraterNestWork.h"
#include "KraterShakerWork.h"
#include "KraterTuning.h"

namespace
{
	// How near two machines may stand, in metres. A drill's arm goes all the way round it.
	constexpr double ShakerToShaker = 2.5, ShakerToBucket = 1.7, BoreToShaker = 2.9, BoreToBucket = 2.7, BoreToBore = 3.6, GateToShaker = 2.2, GateToBucket = 2.2, GateToBore = 3.4, GateToGate = 3;
	/** How many metres to every side of its middle a machine needs to be clear of an orbital laser's shaft. */
	constexpr double ShakerWide = 1.3, BoreWide = 2.4, GateWide = 1.4, BucketWide = 1.2;
	/** How many metres to both sides a bridge takes, and how far from its middle another boom or bridge has to stay. */
	constexpr double BridgeWide = 1, BridgeToBoom = 2;
	/** Half of a nest and of an asteroid catcher. */
	constexpr double NestHalf = 2.3, CatcherHalf = 2.6;
	/** A machine that is looked at this far beside is meant all the same. */
	constexpr double Meant = 1.2;

	bool AnyNear(const TArray<FVector>& Feet, const FVector& Foot, double Metres)
	{
		return Feet.ContainsByPredicate([&](const FVector& Other) { return FVector::Dist2D(Other, Foot) < Metres && FMath::Abs(Other.Z - Foot.Z) < 5; });
	}
}

double FKraterBeam::Away(const FVector2D& Place) const
{
	return FMath::PointDistToSegment(FVector(Place, 0), FVector(From, 0), FVector(To, 0));
}

double FKraterBeam::Away(const FKraterBeam& Other) const
{
	FVector Here, There;
	FMath::SegmentDistToSegmentSafe(FVector(From, 0), FVector(To, 0), FVector(Other.From, 0), FVector(Other.To, 0), Here, There);
	return FVector::Distance(Here, There);
}

const TCHAR* FKraterSite::BoomProblem(const FKraterBeam& Boom) const
{
	return Bridges.ContainsByPredicate([&](const FKraterBeam& Bridge) { return Bridge.Away(Boom) < BridgeToBoom; }) ? TEXT("Vincin kolu köprüye çarpar") : nullptr;
}

const TCHAR* FKraterSite::BridgeProblem(const FKraterBeam& Bridge) const
{
	const auto Meets = [&](const TArray<FKraterBeam>& Others) { return Others.ContainsByPredicate([&](const FKraterBeam& Other) { return Bridge.Away(Other) < BridgeToBoom; }); };
	return Meets(Booms) ? TEXT("Köprü bir vincin koluna çarpar")
		: Meets(Bridges) ? TEXT("Köprü öbür köprüye çarpar")
		: Lasers.ContainsByPredicate([&](const FVector& Post) { return Bridge.Away(FVector2D(Post)) < FKraterLaserWork::Shaft + BridgeWide; }) ? TEXT("Lazerin ışını köprüyü yakar") : nullptr;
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
	if (IsBurnt(FVector2D(Plan.Stand.Foot), ShakerWide))
	{
		Plan.Problem = TEXT("Lazerin ışını buraya iniyor");
	}
	else if (AnyNear(Shakers, Plan.Stand.Foot, ShakerToShaker))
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
	if (IsBurnt(FVector2D(Plan.Stand.Foot), BoreWide))
	{
		Plan.Problem = TEXT("Lazerin ışını buraya iniyor");
	}
	else if (AnyNear(Bores, Plan.Stand.Foot, BoreToBore))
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

FKraterPlan FKraterSite::PlaceHauled(const FKraterField& Field, const FVector& Aim, const FVector& Player, bool bRider) const
{
	FKraterPlan Plan = PlaceBore(Field, Aim, Player);
	const auto IsHere = [&Plan](const auto& Place) { return IsOver(Plan.Stand.Foot, FVector2D(Place)); };
	Plan.Problem = Plan.Problem ? Plan.Problem
		: Shakers.ContainsByPredicate(IsHere) ? TEXT("Dron matkabı bir sarsıcının altına koyamaz")
		: bRider && Buckets.ContainsByPredicate(IsHere) ? TEXT("Vincin kovası sarsıcının üstüne iner")
		: !FKraterNestWork::IsOpen(Field, Plan.Stand.Foot) ? TEXT("Üstü kapalı: dron buraya inemez") : nullptr;
	return Plan;
}

TOptional<FKraterStand> FKraterSite::FindHighest(const FKraterField& Field, const FVector& From, int32 Hardest, TFunctionRef<FKraterPlan(const FVector& Aim)> Plan)
{
	/** Metres from one place that is looked at to the next, metres of height that count as the same, and metres of ground that make a place worth the way. */
	constexpr double Step = 1.1, Same = 2, Worth = 2;
	struct FSpot { FVector Top; int32 Low; double Far; };
	TArray<FSpot> Spots;
	for (double X = -FKraterField::Edge + 1; X < FKraterField::Edge; X += Step)
	{
		for (double Y = -FKraterField::Edge + 1; Y < FKraterField::Edge; Y += Step)
		{
			const FVector Top(X, Y, Field.TopAt(X, Y)), Under = Top - FVector(0, 0, Worth);
			if (Field.LayerAt(Under) <= Hardest && Field.Sample(Under) > 0 && Field.Sample(Top - FVector(0, 0, Worth / 2)) > 0)
			{
				Spots.Add({ Top, FMath::RoundToInt32(-Top.Z / Same), FVector::Dist2D(Top, From) });
			}
		}
	}
	Spots.Sort([](const FSpot& A, const FSpot& B) { return A.Low != B.Low ? A.Low < B.Low : A.Far < B.Far; });
	for (const FSpot& Spot : Spots)
	{
		const FKraterPlan Found = Plan(Spot.Top);
		if (!Found.Problem && FVector::Dist(Found.Stand.Foot, Spot.Top) < 1) // not drawn to a bucket that hangs far below
		{
			return Found.Stand;
		}
	}
	return {};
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
	else if (IsBurnt(FVector2D(Foot), GateWide))
	{
		Plan.Problem = TEXT("Lazerin ışını buraya iniyor");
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

const TCHAR* FKraterSite::CampProblem(const FVector& Camp)
{
	/** Beside the furnace no machine stands on the ring: this far to both sides there is room up to the belts, and between them and the pit. Farther along, the hoists that may come need theirs. In metres. */
	constexpr double Clear = 7, Rises = 40;
	const auto IsIn = [](const FVector2D& Place, double Belts)
	{
		const bool bBeside = FMath::Abs(Place.X) < Clear;
		const bool bEdge = bBeside && Place.Y > -26 && Place.Y < -24.8;
		return bEdge || (FBox2D(FVector2D(-18, -Rises), FVector2D(20, Belts)).IsInside(Place) && Place.Size() < Rises);
	};
	const FVector2D Foot(Camp);
	return !IsIn(Foot, FMath::Abs(Foot.X) < Clear ? -28.4 : -30.2) ? TEXT("Geçidin bu ucu kampa kurulur: dükkânların yanına bak")
		: !IsIn(Foot + FVector2D(FKraterGateWork::Before, 0).GetRotated(Camp.Z), -28.4) ? TEXT("Çıkacağın yer dar: başka yandan bak") : nullptr;
}

FKraterPlan FKraterSite::PlaceCamp(const FVector& Aim, const FVector& Player)
{
	FKraterPlan Plan;
	Plan.Stand.Foot = FVector(Aim.X, Aim.Y, 0);
	Plan.Stand.Face = Aim.Y > -KraterRing::Half ? (Player.X > Aim.X ? 0 : 180) : FMath::RadiansToDegrees(FMath::Atan2(Player.Y - Aim.Y, Player.X - Aim.X));
	Plan.Problem = Player.Z < -1.2 ? TEXT("Önce kamptaki ucun yerini seç: kampa dön")
		: CampProblem(FVector(Aim.X, Aim.Y, Plan.Stand.Face));
	if (!Plan.Problem && Plan.Stand.IsNear(FVector2D(Player), FKraterGateWork::Bulk().Half + 0.6))
	{
		Plan.Problem = TEXT("Biraz geri çekil");
	}
	return Plan;
}

bool FKraterSite::IsBurnt(const FVector2D& Place, double Metres) const
{
	return Lasers.ContainsByPredicate([&](const FVector& Post) { return FVector2D::Distance(FVector2D(Post), Place) < FKraterLaserWork::Shaft + Metres; });
}

const double FKraterSite::NestRound = NestHalf * UE_DOUBLE_SQRT_2, FKraterSite::CatcherRound = CatcherHalf * UE_DOUBLE_SQRT_2;

FKraterPlan FKraterSite::PlaceNest(const FVector& Aim, const FVector& Player) const
{
	return PlaceBehind(Aim, Player, NestHalf);
}

FKraterPlan FKraterSite::PlaceCatcher(const FVector& Aim, const FVector& Player) const
{
	return PlaceBehind(Aim, Player, CatcherHalf);
}

FKraterPlan FKraterSite::PlaceBehind(const FVector& Aim, const FVector& Player, double Half) const
{
	/** How far behind the belts its middle is at least, and where the crater floor begins to rise. In metres. */
	constexpr double Behind = KraterRing::Half + 4.5, Flat = 42;
	/** The camp's side of the pit: the shops, the furnace, the core's altar and the way between them. */
	const FBox2D Camp(FVector2D(-18, -Flat), FVector2D(20, 0));
	const FVector2D At(Aim);
	FKraterPlan Plan;
	Plan.Stand.Foot = FVector(At, 0);
	const FVector2D Out = FMath::Abs(At.X) > FMath::Abs(At.Y) ? FVector2D(At.X, 0) : FVector2D(0, At.Y);
	Plan.Stand.Face = FMath::RadiansToDegrees(FMath::Atan2(-Out.Y, -Out.X));
	Plan.Problem = At.GetAbsMax() < Behind ? TEXT("Çukurun dışına, bandın arkasına kurulur")
		: Camp.IsInside(At) || FVector2D::Distance(At, FKraterMoonGateWork::Foot) < Half + 2.8 ? TEXT("Kampa çok yakın: çukurun başka yanına kur")
		: At.Size() + Half > Flat ? TEXT("Zemin burada çok eğik: çukura yaklaş")
		: Crystal && FVector2D::Distance(FVector2D(*Crystal), At) < Half * UE_DOUBLE_SQRT_2 + FKraterGiantWork::Wide ? TEXT("Burası devin kristalinin yeri: biraz öteye kur")
		: AnyNear(Nests, Plan.Stand.Foot, Half + NestHalf + 0.4) ? TEXT("Dron yuvasına çok yakın")
		: AnyNear(Catchers, Plan.Stand.Foot, Half + CatcherHalf + 0.4) ? TEXT("Asteroit yakalayıcıya çok yakın")
		: Plan.Stand.IsNear(FVector2D(Player), Half + 0.6) ? TEXT("Biraz geri çekil") : nullptr;
	return Plan;
}

FKraterPlan FKraterSite::PlaceLaser(const FKraterField& Field, const FVector& Aim, const FVector& Player) const
{
	const FKraterBulk Bulk = FKraterLaserWork::Bulk();
	FKraterPlan Plan;
	Plan.Stand = FKraterStand::On(Field, Aim, Bulk);
	const FVector2D Post(Plan.Stand.Foot);
	const auto Burns = [&Post](const TArray<FVector>& Feet, double Metres) { return Feet.ContainsByPredicate([&](const FVector& Foot) { return FVector2D::Distance(FVector2D(Foot), Post) < FKraterLaserWork::Shaft + Metres; }); };
	Plan.Problem = Post.GetAbsMax() > FKraterField::Edge - FKraterLaserWork::Shaft ? TEXT("Işın çukurun kenarını yakar: ortaya doğru kur")
		: Burns(Shakers, ShakerWide) ? TEXT("Sarsıcı ışının altında kalır")
		: Burns(Bores, BoreWide) ? TEXT("Otomatik matkap ışının altında kalır")
		: Burns(Gates, GateWide) ? TEXT("Geçit ışının altında kalır")
		: Burns(Lasers, FKraterLaserWork::Shaft + 0.2) ? TEXT("Başka bir lazerin kuyusuna çok yakın")
		: Buckets.ContainsByPredicate([&](const FVector2D& Bucket) { return FVector2D::Distance(Bucket, Post) < FKraterLaserWork::Shaft + BucketWide; }) ? TEXT("Vincin kovası ışının altına iniyor")
		: Bridges.ContainsByPredicate([&](const FKraterBeam& Bridge) { return Bridge.Away(Post) < FKraterLaserWork::Shaft + BridgeWide; }) ? TEXT("Köprü ışının altında kalır")
		: Plan.Stand.Problem(Field, Player, Bulk);
	return Plan;
}

const TCHAR* FKraterSite::BucketProblem(const FVector2D& Bucket) const
{
	if (IsBurnt(Bucket, BucketWide))
	{
		return TEXT("Kova lazerin ışınına iner");
	}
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
