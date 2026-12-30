#include "KraterSealWork.h"
#include "KraterCoreWork.h"
#include "KraterField.h"
#include "KraterLight.h"
#include "KraterTuning.h"

FVector FKraterSealWork::ChooseRoom(const FKraterField& Field, TConstArrayView<FVector> Feet, const UKraterTuning& Tuning)
{
	for (const double Depth : { double(Tuning.CoreDepth), 58.0 }) // so deep it was before 2026-12-30: an old dig may have its room there
	{
		for (const FVector2D& Side : { FVector2D(0, 0), FVector2D(1, 0), FVector2D(-1, 0), FVector2D(0, 1), FVector2D(0, -1) }) // the places that FKraterCoreWork::ChooseRoom has
		{
			const FVector Middle(Side * Tuning.CoreAside, -Depth);
			const bool bUnderMachine = Feet.ContainsByPredicate([&](const FVector& Foot) { return FVector::Dist(Foot, Middle) < Tuning.CoreClear; });
			if (Field.Sample(Middle) < 0 && !bUnderMachine)
			{
				return Middle;
			}
		}
	}
	return FKraterCoreWork::ChooseRoom(Feet, Tuning);
}

TArray<FKraterBite> FKraterSealWork::CutRoom(const FKraterField& Field, const UKraterTuning& Tuning) const
{
	constexpr double Apart = 0.7, Round = 1.2;
	constexpr int32 Rings = 3;
	TArray<FKraterBite> Bites = { FKraterCoreWork::CutRoom(Room, Tuning) };
	const double Floor = FMath::Min(Room.Z - Tuning.CoreRoom, Field.TopAt(Room.X, Room.Y, Room.Z));
	const float Hard = Tuning.CoreRoom / Bites[0].Radius; // a bite is smaller the harder the ground is
	for (int32 Ring = 0; Ring <= Rings; Ring++)
	{
		for (int32 N = 0, Count = FMath::Max(1, 6 * Ring); N < Count; N++)
		{
			const double Turn = UE_DOUBLE_TWO_PI * N / Count;
			Bites.Add({ FVector(Room.X + Ring * Apart * FMath::Cos(Turn), Room.Y + Ring * Apart * FMath::Sin(Turn), Floor + Round), float(Round / Hard), EKraterLayer::VoidGlass });
		}
	}
	return Bites;
}

FVector FKraterSealWork::GetPlace(const FKraterField& Field) const
{
	constexpr double Lifts = 0.4;
	const double Middle = Field.TopAt(Room.X, Room.Y, Room.Z);
	double Top = Middle;
	for (int32 N = 0; N < 12; N++) // it lies on the highest ground under its rim: nobody can dig the bedrock flat
	{
		const double Turn = UE_DOUBLE_TWO_PI * N / 12;
		Top = FMath::Max(Top, Field.TopAt(Room.X + Wide * FMath::Cos(Turn), Room.Y + Wide * FMath::Sin(Turn), Room.Z));
	}
	return FVector(Room.X, Room.Y, FMath::Min(Top, Middle + Lifts));
}

bool FKraterSealWork::Wake(const FKraterField& Field, const FKraterLight& Light, double Now)
{
	if (State != Waits)
	{
		return false;
	}
	const FVector Place = GetPlace(Field);
	const FKraterRay* Last = Light.Rays.FindByPredicate([&Place](const FKraterRay& Ray) { return Ray.bGround && FVector::Dist(Ray.To, Place) < Wide; });
	if (!Last)
	{
		return false;
	}
	State = Lit;
	Since = Now;
	Way = { Place };
	while (Last && Last->Source != INDEX_NONE)
	{
		const int32 Mirror = Last->Source;
		Way.Add(Last->From);
		Last = Light.Rays.FindByPredicate([&](const FKraterRay& Ray) { return Ray.Mirror == Mirror && Light.In[Mirror].Equals((Ray.To - Ray.From).GetSafeNormal(), 1e-3); }); // the one that lit it, not one that comes round to it again
		if (Way.Num() > Light.In.Num() + 1)
		{
			break;
		}
	}
	return true;
}

float FKraterSealWork::GetFill(double Now, const UKraterTuning& Tuning) const
{
	return State == Lit ? FMath::Clamp(float(Now - Since) / Tuning.SealFills, 0.f, 1.f) : 0;
}

double FKraterSealWork::GetFront(double Now, const UKraterTuning& Tuning) const
{
	constexpr double Beyond = 15, Land = 142; // the lines take the way over the floor too, and wind on the land
	if (State != Lit)
	{
		return 0;
	}
	const double Climbs = (Now - Since - Tuning.SealFills * 0.7) / Tuning.SealClimbs;
	return FMath::Clamp(Climbs, 0.0, 1.0) * (GetLong() + Beyond) + FMath::Clamp((Climbs - 1) * Tuning.SealClimbs / Tuning.SealScatters, 0.0, 1.0) * Land;
}

float FKraterSealWork::GetRise(double Now, const UKraterTuning& Tuning) const
{
	return State == Lit ? FMath::Clamp(float(GetOpening(Now, Tuning) / Tuning.SealRises) + 1, 0.f, 1.f) : 0;
}

double FKraterSealWork::GetOpening(double Now, const UKraterTuning& Tuning) const
{
	return State == Lit ? Now - Since - Tuning.SealFills * 0.7 - Tuning.SealClimbs - Tuning.SealScatters - Tuning.SealRises : -1e6;
}

double FKraterSealWork::GetLong() const
{
	double Long = 0;
	for (int32 N = 1; N < Way.Num(); N++)
	{
		Long += FVector::Dist(Way[N - 1], Way[N]);
	}
	return Long;
}

FVector FKraterSealWork::GetOnWay(double Along) const
{
	for (int32 N = 1; N < Way.Num(); N++)
	{
		const double Piece = FVector::Dist(Way[N - 1], Way[N]);
		if (Along < Piece)
		{
			return FMath::Lerp(Way[N - 1], Way[N], FMath::Max(0.0, Along) / Piece);
		}
		Along -= Piece;
	}
	return Way.IsEmpty() ? Room : Way.Last();
}

void FKraterSealWork::Follow(const FKraterField& Field, int32 Line, TArray<FKraterSealKnot>& Out) const
{
	constexpr double Step = 0.35, Eye = 1.2, Reach = 14, Gap = 2, Fine = 0.5;
	Out.Reset();
	if (Way.Num() < 2)
	{
		return;
	}
	const auto Add = [&](const FVector& Place, double Along)
	{
		FKraterSealKnot Knot = { Place, Field.Slope(Place), Along, Out.IsEmpty() };
		const double Far = Out.IsEmpty() ? 0 : FVector::Dist(Out.Last().Place, Place);
		Knot.bFirst |= Far > Gap;
		for (int32 N = 1, Pieces = Knot.bFirst ? 1 : FMath::CeilToInt32(Far / Fine); N < Pieces; N++) // on the ground in between, not through it
		{
			const FKraterSealKnot& From = Out.Last();
			const FVector Up = (From.Out + Knot.Out).GetSafeNormal(0.01, Knot.Out), Middle = FMath::Lerp(From.Place, Place, 1.0 / (Pieces - N + 1));
			FVector Hit;
			if (Field.Sample(Middle + Up * 0.9) < 0 && Field.Ray(Middle + Up * 0.9, -Up, 1.8, Hit))
			{
				const double Here = FMath::Lerp(From.Along, Along, 1.0 / (Pieces - N + 1));
				Out.Add({ Hit, Field.Slope(Hit), Here });
			}
		}
		Out.Add(Knot);
	};

	const double Turn = UE_DOUBLE_TWO_PI * Line / Lines;
	const FVector Aside(FMath::Cos(Turn), FMath::Sin(Turn), 0);
	FVector Hit;
	double Gone = Wide - 0.2;
	for (; Gone < Reach; Gone += Step) // over the floor
	{
		const FVector Over = Way[0] + FVector(0, 0, Eye) + Aside.RotateAngleAxis(6 * FMath::Sin(Gone * 1.3 + Line * 2), FVector::UpVector) * Gone;
		if (Field.Sample(Over) > 0 || !Field.Ray(Over, FVector::DownVector, 2 * Eye, Hit))
		{
			break;
		}
		Add(Hit, Gone);
	}
	const double Long = GetLong();
	constexpr double Eases = 5; // or the line jumps where the floor ends
	const double Turned = 6 * FMath::Sin(Gone * 1.3 + Line * 2);
	FVector Side = Aside;
	for (double Along = Eye; Along < Long; Along += Step) // and beside the light, turning with it from mirror to mirror
	{
		constexpr double Bend = 1.5;
		const FVector On = GetOnWay(Along), Ahead = (GetOnWay(Along + Bend) - GetOnWay(Along - Bend)).GetSafeNormal(0.01, FVector::UpVector);
		Side = FVector::VectorPlaneProject(Side, Ahead).GetSafeNormal(0.01, Side);
		const FVector Look = Side.RotateAngleAxis(FMath::Lerp(Turned, 16 * FMath::Sin(Along * 0.32 + Line * 1.7), FMath::SmoothStep(0.0, Eases, Along - Eye)), Ahead);
		if (Field.Ray(On, Look, Reach, Hit))
		{
			Add(Hit, Gone + Along - Eye);
		}
	}
}

void FKraterSealWork::Scatter(const FKraterField& Field, int32 Line, TConstArrayView<FKraterSealKnot> From, TArray<FKraterSealKnot>& Out) const
{
	constexpr int32 Branches = 3;
	constexpr double Step = 0.6, Crest = FKraterField::FlatTo + 45, Over = 34, Hole = 1.5, Forks[Branches] = { 0, 0.16, 0.34 };
	Out.Reset();
	if (Way.Num() < 2)
	{
		return;
	}
	const bool bUp = !From.IsEmpty() && From.Last().Place.Z > -Hole; // one that ended in the pit comes out beside the mirror
	const FVector2D Begins(bUp ? From.Last().Place : Way.Last());
	const double Begun = bUp ? From.Last().Along : GetLong();
	const auto At = [&](int32 Branch, double Share)
	{
		const double Fork = Forks[Branch], Own = FMath::Clamp((Share - Fork) / (1 - Fork), 0.0, 1.0);
		const auto Goal = [&](int32 Which) { const double Turn = UE_DOUBLE_TWO_PI * (Line + double(Which) / Branches) / Lines; return FVector2D(FMath::Cos(Turn), FMath::Sin(Turn)) * Crest; };
		const FVector2D End = FMath::Lerp(Goal(0), Goal(Branch), FMath::SmoothStep(0.0, 0.7, Own)), Ahead = (End - Begins).GetSafeNormal();
		const double Winds = 3.2 * FMath::Sin(Share * 15 + Line * 2.1) * FMath::Min(1.0, Share * 5) * (1 - Share) + (Branch ? 1.6 * FMath::Sin(Own * 19 + Branch * 2 + Line) * FMath::Min(1.0, Own * 6) : 0);
		return FMath::Lerp(Begins, End, Share) + FVector2D(-Ahead.Y, Ahead.X) * Winds;
	};
	for (int32 Branch = 0; Branch < Branches; Branch++)
	{
		const double Far = FVector2D::Distance(Begins, At(0, 1));
		double Along = Begun;
		FVector2D Last = Begins;
		bool bFirst = true;
		for (double Share = 0; Share <= 1; Share += Step / Far)
		{
			const FVector2D Flat = At(Branch, Share);
			Along += FVector2D::Distance(Last, Flat);
			Last = Flat;
			FVector Hit;
			if (Share < Forks[Branch])
			{
				continue;
			}
			if (!Field.Ray(FVector(Flat, Over), FVector::DownVector, Over + Hole, Hit)) // over a pit it is not seen, and goes on behind it
			{
				bFirst = true;
				continue;
			}
			Out.Add({ Hit, Field.Slope(Hit), Along, bFirst });
			bFirst = false;
		}
	}
}
