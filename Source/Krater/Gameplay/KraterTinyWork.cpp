#include "KraterTinyWork.h"
#include "KraterField.h"
#include "KraterTuning.h"

namespace
{
	/** Real metres between two places that are read. */
	constexpr double Gap = 2 * FKraterTinyPit::Span / (FKraterTinyPit::Side - 1);
	/** Real metres after which the grain of the soil repeats: finer than the real one's, for its grains are small too. */
	constexpr double TinyGrainMetres = 12;

	/** The real place of one of the places that are read. Those outside the round edge are drawn in to it. */
	FVector2D RealPlace(int32 I, int32 J)
	{
		const FVector2D Place(I * Gap - FKraterTinyPit::Span, J * Gap - FKraterTinyPit::Span);
		const double Far = Place.Size();
		return Far > FKraterTinyPit::Span ? Place * (FKraterTinyPit::Span / Far) : Place;
	}
}

bool FKraterTinyPit::Read(const FKraterField& Field, int32 Rows)
{
	if (!IsReading())
	{
		return false;
	}
	Next.SetNum(Side * Side);
	for (const int32 End = FMath::Min(Side, Row + Rows); Row < End; Row++)
	{
		for (int32 I = 0; I < Side; I++)
		{
			const FVector2D Place = RealPlace(I, Row);
			Next[I + Side * Row] = Field.TopAt(Place.X, Place.Y);
		}
	}
	if (IsReading())
	{
		return false;
	}
	Real = MoveTemp(Next);
	return true;
}

double FKraterTinyPit::RealAt(double X, double Y) const
{
	const double U = FMath::Clamp((X / Across + Span) / Gap, 0.0, Side - 1.001), V = FMath::Clamp((Y / Across + Span) / Gap, 0.0, Side - 1.001);
	const int32 I = int32(U), J = int32(V), At = I + Side * J;
	return IsThere() ? FMath::BiLerp(double(Real[At]), double(Real[At + 1]), double(Real[At + Side]), double(Real[At + Side + 1]), U - I, V - J) : 0;
}

double FKraterTinyPit::HeightAt(double X, double Y) const
{
	const double Shell = -FMath::Sqrt(FMath::Max(0.0, FMath::Square(Inside) - X * X - Y * Y)) + 0.5; // it does not come out under the bowl
	return FMath::Min(Level + 1.0, FMath::Max(Shell, Level + Down * RealAt(X, Y)));
}

FKraterChunkMesh FKraterTinyPit::Draw() const
{
	FKraterChunkMesh Mesh;
	if (!IsThere())
	{
		return Mesh;
	}
	for (int32 J = 0; J < Side; J++)
	{
		for (int32 I = 0; I < Side; I++)
		{
			const FVector2D From = RealPlace(I, J), P = From * Across;
			constexpr double E = Gap * Across;
			Mesh.Vertices.Add(FVector(P, HeightAt(P.X, P.Y)));
			Mesh.Normals.Add(FVector(HeightAt(P.X - E, P.Y) - HeightAt(P.X + E, P.Y), HeightAt(P.X, P.Y - E) - HeightAt(P.X, P.Y + E), 2 * E).GetSafeNormal());
			Mesh.UVs.Add(FKraterField::PaintUV(FVector(From, Real[I + Side * J])));
		}
	}
	const auto IsIn = [](int32 I, int32 J) { return FMath::Square(I * Gap - Span) + FMath::Square(J * Gap - Span) < Span * Span; };
	for (int32 J = 0; J + 1 < Side; J++)
	{
		for (int32 I = 0; I + 1 < Side; I++)
		{
			if (IsIn(I, J) || IsIn(I + 1, J) || IsIn(I, J + 1) || IsIn(I + 1, J + 1))
			{
				const int32 A = I + Side * J;
				Mesh.Triangles.Append({ A, A + Side, A + 1, A + 1, A + Side, A + Side + 1 });
			}
		}
	}
	for (const FVector& P : Mesh.Vertices)
	{
		Mesh.Grain.Add(FVector2D(P) / (Across * TinyGrainMetres));
	}
	return Mesh;
}

void FKraterTinyDigger::Step(const FKraterTinyPit& Pit, const UKraterTuning& Tuning, FRandomStream& Random, float Seconds)
{
	const auto Choose = [&]
	{
		for (int32 Try = 0; Try < 12; Try++) // where the players have dug, if there is such a place
		{
			const double Turn = Random.FRandRange(0.f, UE_TWO_PI), Far = FKraterField::Edge * FKraterTinyPit::Across * FMath::Sqrt(Random.FRand());
			Goal = FVector2D(FMath::Cos(Turn), FMath::Sin(Turn)) * Far;
			if (Pit.RealAt(Goal.X, Goal.Y) < -1.5)
			{
				break;
			}
		}
		Goes = 0;
	};
	if (!bStarted)
	{
		bStarted = true;
		Choose();
		Place = FVector(Goal, Pit.HeightAt(Goal.X, Goal.Y));
		Yaw = Random.FRandRange(-180.f, 180.f);
	}
	const FVector Was = Place;
	const double Size = Tuning.TinySize, Pace = Tuning.TinyPace * 100 * Size * Seconds;
	FVector2D Way = Goal - FVector2D(Place);
	bDigs = Stays > 0;
	if (bDigs)
	{
		Stays -= Seconds;
		Phase = FMath::Frac(Phase + Seconds * Tuning.TinyStrokes);
		if (Stays <= 0)
		{
			Choose();
		}
	}
	else if ((Goes += Seconds) > 6 || Way.Size() <= Pace)
	{
		Stays = Random.FRandRange(0.8f, 2.4f);
		Phase = 0;
	}
	else
	{
		Yaw = FMath::FixedTurn(Yaw, FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X)), 720 * Seconds);
		Way = Way.GetSafeNormal() * Pace;
		const FVector2D Ahead = FVector2D(Place) + Way.GetSafeNormal() * (Pace + 20 * Size);
		if (Pit.HeightAt(Ahead.X, Ahead.Y) < Place.Z + 40 * Size) // up a wall first, then over its edge
		{
			Place += FVector(Way, 0);
		}
		else
		{
			Place.Z += 1.5 * Pace;
			bFlies = true;
		}
	}
	const double Floor = Pit.HeightAt(Place.X, Place.Y);
	const bool bClimbs = Place.Z > Was.Z;
	if (Place.Z <= Floor + 25 * Size && !bClimbs) // it steps down a little
	{
		Place.Z = Floor;
		bFlies = false;
	}
	else if (!bClimbs)
	{
		Place.Z = FMath::Max(Floor, Place.Z - 1.5 * Pace);
		bFlies = Place.Z > Floor;
	}
	Place.Z = FMath::Max(Place.Z, Floor);
	Velocity = Seconds > 0 ? (Place - Was) / Seconds : FVector::ZeroVector;
}

void FKraterTinyDigger::Watch(const FKraterTinyPit& Pit, const UKraterTuning& Tuning, const FVector& At, float Seconds)
{
	const double Floor = Pit.HeightAt(Place.X, Place.Y);
	Place.Z = FMath::Max(Floor, Place.Z - 1.5 * Tuning.TinyPace * 100 * Tuning.TinySize * Seconds);
	bFlies = Place.Z > Floor;
	bDigs = false;
	Phase = 1;
	Velocity = FVector::ZeroVector;
	Yaw = FMath::FixedTurn(Yaw, (At - Place).Rotation().Yaw, 540 * Seconds);
}
