#include "KraterField.h"
#include "KraterTuning.h"

namespace
{
	/** The layers' borders roll gently instead of lying flat. */
	double Wobble(double X, double Y)
	{
		return 0.9 * FMath::Sin(X * 0.23 + 1.3) * FMath::Cos(Y * 0.19) + 0.5 * FMath::Sin((X + Y) * 0.41);
	}

	/** Share of a voxel that is filled. */
	double Fill(double Density)
	{
		return FMath::Clamp(Density / FKraterField::Cell + 0.5, 0.0, 1.0);
	}

	/** What a cleared voxel is set to: safely outside the ground. */
	constexpr float Cleared = -0.2f;
}

void FKraterField::Reset(const UKraterTuning& Tuning)
{
	LayerDepth = Tuning.LayerDepth;
	LayerHardness = Tuning.LayerHardness;
	LayerDepth.SetNum(EKraterLayer::Bedrock - 1);
	LayerHardness.SetNum(EKraterLayer::Bedrock);
	LayerValue = Tuning.LayerValue;
	LayerValue.SetNum(EKraterLayer::Count);
	CrystalValue = Tuning.CrystalValue;
	CrystalValue.SetNum(EKraterCrystal::Count);
	CrystalKg = Tuning.CrystalKg;
	CrystalKg.SetNum(EKraterCrystal::Count);
	KgPerCubicMetre = Tuning.KgPerCubicMetre;
	DepthBonus = Tuning.DepthBonus;
	BiteJag = Tuning.BiteJag;
	TidyWear = Tuning.TidyWear;
	TidyPiece = Tuning.TidyPiece;

	Density.SetNumUninitialized(NXY * NXY * NZ);
	for (int32 J = 0; J < NXY; J++)
	{
		for (int32 I = 0; I < NXY; I++)
		{
			const FVector P = PointAt(I, J, 0);
			const double Flat = FMath::Clamp((Half - 1 - FMath::Max(FMath::Abs(P.X), FMath::Abs(P.Y))) / 4, 0.0, 1.0);
			const double Height = Flat * (0.16 * FMath::Sin(P.X * 0.7 + 0.4) * FMath::Cos(P.Y * 0.55) + 0.08 * FMath::Sin(P.X * 1.9 + P.Y * 1.3));
			for (int32 K = 0; K < NZ; K++)
			{
				Density[Index(I, J, K)] = Height - (Bottom + K * Cell);
			}
		}
	}

	Dirty.Reset();
	for (int32 Chunk = 0; Chunk < NumChunks; Chunk++)
	{
		Dirty.Add(Chunk);
	}
	PlaceCrystals(Tuning);
}

void FKraterField::PlaceCrystals(const UKraterTuning& Tuning)
{
	// Three by the start steer the first strokes
	Crystals = { { FVector(0.5, -18.6, -0.12) }, { FVector(-0.9, -18.1, -0.95) }, { FVector(1.5, -17.7, -1.3) } };
	constexpr double Wide = 44.4, Deep = 59;
	FRandomStream Random(Tuning.Seed);
	const int32 Count = FMath::RoundToInt32(Wide * Wide * Deep * Tuning.CrystalDensity);
	for (int32 N = 0; N < Count; N++)
	{
		const double X = (Random.FRand() - 0.5) * Wide, Y = (Random.FRand() - 0.5) * Wide, Z = -0.7 - Random.FRand() * Deep;
		float Pick = Random.FRand();
		const int32 Layer = FMath::Min<int32>(LayerAt(FVector(X, Y, Z)), EKraterLayer::VoidGlass);
		if (!Tuning.CrystalMix.IsValidIndex(Layer))
		{
			continue;
		}
		const FKraterCrystalMix& Mix = Tuning.CrystalMix[Layer];
		const float Shares[EKraterCrystal::Count] = { Mix.Turquoise, Mix.Gold, Mix.StarGlass, Mix.Iridium, Mix.Nebula };
		int32 Kind = 0;
		while (Kind < EKraterCrystal::Nebula && (Pick -= Shares[Kind]) >= 0)
		{
			Kind++;
		}
		Crystals.Add({ FVector(X, Y, Z), Kind });
	}
}

double FKraterField::LayerTop(int32 Layer, double X, double Y) const
{
	if (Layer >= EKraterLayer::Bedrock)
	{
		return -BedDepth;
	}
	return Wobble(X, Y) - (Layer > 0 ? LayerDepth[Layer - 1] : 0.f);
}

int32 FKraterField::LayerAt(const FVector& P) const
{
	for (int32 Layer = EKraterLayer::Bedrock; Layer > 0; Layer--)
	{
		if (P.Z < LayerTop(Layer, P.X, P.Y))
		{
			return Layer;
		}
	}
	return EKraterLayer::Dust;
}

double FKraterField::KeepAt(const FVector& P, int32 MaxLayer) const
{
	return FMath::Max(LayerTop(MaxLayer + 1, P.X, P.Y) - P.Z, FMath::Max(FMath::Abs(P.X), FMath::Abs(P.Y)) - Edge);
}

double FKraterField::CraterHeight(double X, double Y)
{
	const double R = FMath::Sqrt(X * X + Y * Y);
	if (R < 42)
	{
		return 0;
	}
	const double T = FMath::Clamp((R - 42) / 46, 0.0, 1.0);
	const double A = FMath::Atan2(Y, X);
	return T * T * (3 - 2 * T) * (21 + 5 * FMath::Sin(A * 3 + 1) + 3 * FMath::Sin(A * 7))
		+ T * (1.6 * FMath::Sin(X * 0.21) * FMath::Cos(Y * 0.17) + 0.8 * FMath::Sin(X * 0.53 + Y * 0.4));
}

double FKraterField::TopAt(double X, double Y) const
{
	constexpr double Step = 0.25;
	double Above = 1, Before = Sample(FVector(X, Y, Above));
	while (Above > Bottom)
	{
		const double Here = Sample(FVector(X, Y, Above - Step));
		if (Here > 0)
		{
			return Above - Step * Before / FMath::Min(Before - Here, -UE_SMALL_NUMBER);
		}
		Above -= Step;
		Before = Here;
	}
	return Bottom;
}

FVector2D FKraterField::PaintUV(const FVector& P)
{
	const double Ragged = 0.15 * FMath::PerlinNoise3D(P * 1.7);
	const double Height = P.Z - Wobble(P.X, P.Y) + Ragged;
	return FVector2D((P.X * 0.8 + P.Y * 0.6) / 8, (PaintTop - Height) / (PaintTop - PaintBottom));
}

double FKraterField::Sample(const FVector& P) const
{
	if (FMath::Max(FMath::Abs(P.X), FMath::Abs(P.Y)) > Half - 0.1)
	{
		return CraterHeight(P.X, P.Y) - P.Z;
	}
	const FVector G((P.X + Half) / Cell, (P.Y + Half) / Cell, (P.Z - Bottom) / Cell);
	if (G.Z >= NZ - 1)
	{
		return -P.Z;
	}
	if (G.Z < 0)
	{
		return -Bottom;
	}
	const int32 I = FMath::FloorToInt32(G.X), J = FMath::FloorToInt32(G.Y), K = FMath::FloorToInt32(G.Z);
	const double U = G.X - I, V = G.Y - J, W = G.Z - K;
	const auto Row = [&](int32 DJ, int32 DK)
	{
		const int32 At = Index(I, J + DJ, K + DK);
		return FMath::Lerp<double>(Density[At], Density[At + 1], U);
	};
	return FMath::Lerp(FMath::Lerp(Row(0, 0), Row(1, 0), V), FMath::Lerp(Row(0, 1), Row(1, 1), V), W);
}

bool FKraterField::Ray(const FVector& From, const FVector& Direction, double Reach, FVector& OutHit) const
{
	constexpr double Step = 0.12;
	for (double T = Step; T < Reach; T += Step)
	{
		if (Sample(From + Direction * T) > 0)
		{
			double Outside = T - Step, Inside = T;
			for (int32 N = 0; N < 5; N++)
			{
				const double Middle = (Outside + Inside) / 2;
				(Sample(From + Direction * Middle) > 0 ? Inside : Outside) = Middle;
			}
			OutHit = From + Direction * Outside;
			return true;
		}
	}
	return false;
}

void FKraterField::Lower(int32 I, int32 J, int32 K, float To, FCut& Cut)
{
	float& Value = Density[Index(I, J, K)];
	const double Volume = FMath::Max(0.0, Fill(Value) - Fill(To)) * Cell * Cell * Cell, Kg = Volume * KgPerCubicMetre;
	const FVector P = PointAt(I, J, K);
	Cut.Volume += Volume;
	const int32 Layer = LayerAt(P);
	Cut.Load.Kg += Kg;
	Cut.Load.Value += Kg * LayerValue[Layer] * Worth(P.Z);
	Cut.Load.Ground[FMath::Min<int32>(Layer, EKraterLayer::VoidGlass)] += Kg;
	Value = To;
	Cut.Low = FIntVector(FMath::Min(Cut.Low.X, I), FMath::Min(Cut.Low.Y, J), FMath::Min(Cut.Low.Z, K));
	Cut.High = FIntVector(FMath::Max(Cut.High.X, I), FMath::Max(Cut.High.Y, J), FMath::Max(Cut.High.Z, K));
}

FKraterBiteResult FKraterField::Dig(const FKraterBite& Bite)
{
	FKraterBiteResult Result;
	FCut Cut;
	const double R = Bite.Radius + Cell * 1.6;
	const FVector From = (Bite.Center - FVector(-Half, -Half, Bottom) - R) / Cell, To = (Bite.Center - FVector(-Half, -Half, Bottom) + R) / Cell;
	const FIntVector Low(FMath::Max(0, FMath::CeilToInt32(From.X)), FMath::Max(0, FMath::CeilToInt32(From.Y)), FMath::Max(0, FMath::CeilToInt32(From.Z)));
	const FIntVector High(FMath::Min(NXY - 1, FMath::FloorToInt32(To.X)), FMath::Min(NXY - 1, FMath::FloorToInt32(To.Y)), FMath::Min(NZ - 1, FMath::FloorToInt32(To.Z)));

	for (int32 K = Low.Z; K <= High.Z; K++)
	{
		for (int32 J = Low.Y; J <= High.Y; J++)
		{
			for (int32 I = Low.X; I <= High.X; I++)
			{
				const FVector P = PointAt(I, J, K);
				const double Distance = FVector::Dist(P, Bite.Center);
				if (Distance > R)
				{
					continue;
				}
				const int32 Layer = LayerAt(P);
				const double Jag = 1 + BiteJag * FMath::Sin(P.X * 5.1 + P.Z * 3.7) * FMath::Cos(P.Y * 4.3);
				const double Ball = Distance - Bite.Radius * LayerHardness[FMath::Min<int32>(Layer, EKraterLayer::VoidGlass)] * Jag;
				const float Now = Density[Index(I, J, K)];
				if (Now > 0 && Ball < 0 && LayerTop(Bite.MaxLayer + 1, P.X, P.Y) > P.Z)
				{
					Result.BlockedLayer = FMath::Max(Layer, Bite.MaxLayer + 1);
				}
				const float Next = FMath::Max(Ball, KeepAt(P, Bite.MaxLayer));
				if (Next < Now)
				{
					Lower(I, J, K, Next, Cut);
				}
			}
		}
	}

	if (Cut.High.X >= 0)
	{
		Tidy(Low, High, Bite.MaxLayer, Cut);
		MarkDirty(Cut);
		Result.Changed = FBox(PointAt(Cut.Low.X, Cut.Low.Y, Cut.Low.Z), PointAt(Cut.High.X, Cut.High.Y, Cut.High.Z));
	}
	Result.Volume = Cut.Volume;
	Result.Load = Cut.Load;
	LoosenCrystals(Bite, Result);
	return Result;
}

/** Takes out the crystals a bite reached, and those whose ground is gone, so none is left floating. */
void FKraterField::LoosenCrystals(const FKraterBite& Bite, FKraterBiteResult& Result)
{
	const FBox Near = Result.Changed.IsValid ? Result.Changed.ExpandBy(Cell) : Result.Changed;
	for (int32 N = 0; N < Crystals.Num(); N++)
	{
		FKraterCrystal& Crystal = Crystals[N];
		const FVector& P = Crystal.Place;
		if (Crystal.bDug)
		{
			continue;
		}
		const bool bReached = FVector::DistSquared(P, Bite.Center) < FMath::Square(Bite.Radius + 0.32) && LayerAt(P) <= Bite.MaxLayer;
		if (bReached || (Near.IsValid && Near.IsInside(P) && Sample(P) < -0.12))
		{
			Crystal.bDug = true;
			Result.Crystals.Add(N);
			Result.Load.Add({ CrystalKg[Crystal.Kind], CrystalValue[Crystal.Kind] * Worth(P.Z) });
			Result.Load.Crystals[Crystal.Kind]++;
		}
	}
}

/** Clears what a cut leaves in and around its box, so nothing small is left to trip on. */
void FKraterField::Tidy(FIntVector Low, FIntVector High, int32 MaxLayer, FCut& Cut)
{
	Low = FIntVector(FMath::Max(1, Low.X - 2), FMath::Max(1, Low.Y - 2), FMath::Max(1, Low.Z - 2));
	High = FIntVector(FMath::Min(NXY - 2, High.X + 2), FMath::Min(NXY - 2, High.Y + 2), FMath::Min(NZ - 2, High.Z + 2));
	constexpr int32 Sides[3] = { 1, NXY, NXY * NXY };
	const auto ForSolid = [&](auto&& Visit)
	{
		for (int32 K = Low.Z; K <= High.Z; K++)
		{
			for (int32 J = Low.Y; J <= High.Y; J++)
			{
				for (int32 I = Low.X; I <= High.X; I++)
				{
					if (Density[Index(I, J, K)] > 0)
					{
						Visit(I, J, K, Index(I, J, K));
					}
				}
			}
		}
	};
	const auto TryLower = [&](int32 I, int32 J, int32 K, double To)
	{
		const float Next = FMath::Max(To, KeepAt(PointAt(I, J, K), MaxLayer));
		if (Next >= Density[Index(I, J, K)])
		{
			return false;
		}
		Lower(I, J, K, Next, Cut);
		return true;
	};
	const auto Near = [this](int32 At) { return FMath::Clamp<double>(Density[At], -Cell, Cell); };

	// Bumps are worn down
	ForSolid([&](int32 I, int32 J, int32 K, int32 At)
	{
		double Mean = 0;
		bool bOpen = false;
		for (const int32 Side : Sides)
		{
			Mean += (Near(At - Side) + Near(At + Side)) / 6;
			bOpen |= Density[At - Side] <= 0 || Density[At + Side] <= 0;
		}
		if (bOpen && Mean < Near(At))
		{
			TryLower(I, J, K, FMath::Lerp(Near(At), Mean, TidyWear));
		}
	});

	// Ridges and pillars one voxel thick fall
	bool bMore = true;
	for (int32 Pass = 0; Pass < 8 && bMore; Pass++)
	{
		bMore = false;
		ForSolid([&](int32 I, int32 J, int32 K, int32 At)
		{
			for (const int32 Side : Sides)
			{
				if (Density[At - Side] <= 0 && Density[At + Side] <= 0)
				{
					bMore |= TryLower(I, J, K, Cleared);
					return;
				}
			}
		});
	}

	// Pieces joined to nothing go whole: a piece that ends before the limit hangs in the air
	TSet<int32> Held;
	ForSolid([&](int32, int32, int32, int32 At)
	{
		bool bSurface = false;
		for (const int32 Side : Sides)
		{
			bSurface |= Density[At - Side] <= 0 || Density[At + Side] <= 0;
		}
		if (!bSurface || Held.Contains(At))
		{
			return;
		}
		TSet<int32> Seen = { At };
		TArray<int32> Piece = { At };
		bool bSafe = false;
		for (int32 N = 0; N < Piece.Num() && !bSafe; N++)
		{
			const int32 I = Piece[N] % NXY, J = Piece[N] / NXY % NXY, K = Piece[N] / (NXY * NXY);
			if (I < 1 || J < 1 || K < 1 || I > NXY - 2 || J > NXY - 2 || K > NZ - 2 || Piece.Num() > TidyPiece)
			{
				bSafe = true;
				break;
			}
			for (const int32 Side : Sides)
			{
				for (const int32 Next : { Piece[N] - Side, Piece[N] + Side })
				{
					bSafe |= Held.Contains(Next);
					if (Density[Next] > 0 && !Seen.Contains(Next))
					{
						Seen.Add(Next);
						Piece.Add(Next);
					}
				}
			}
		}
		if (bSafe)
		{
			Held.Append(Piece);
			return;
		}
		for (const int32 Voxel : Piece)
		{
			Lower(Voxel % NXY, Voxel / NXY % NXY, Voxel / (NXY * NXY), Cleared, Cut);
		}
	});
}

void FKraterField::MarkDirty(const FCut& Cut)
{
	// A chunk also reads the lattice points one past each side, so a cut on a border changes both neighbours
	const auto First = [](int32 V) { return FMath::Max(0, (V - 1) / ChunkCells); };
	const auto Last = [](int32 V, int32 Count) { return FMath::Min(Count - 1, (V + 1) / ChunkCells); };
	for (int32 C = First(Cut.Low.Z); C <= Last(Cut.High.Z, ChunksZ); C++)
	{
		for (int32 B = First(Cut.Low.Y); B <= Last(Cut.High.Y, ChunksXY); B++)
		{
			for (int32 A = First(Cut.Low.X); A <= Last(Cut.High.X, ChunksXY); A++)
			{
				Dirty.Add(A + ChunksXY * (B + ChunksXY * C));
			}
		}
	}
}

TArray<int32> FKraterField::TakeDirty()
{
	TArray<int32> Chunks = Dirty.Array();
	Dirty.Reset();
	return Chunks;
}

/**
 * Naive surface nets. A chunk owns the faces that cross its own lattice edges and works out its
 * neighbours' border corners itself, so redrawing one chunk never opens a seam to the next.
 */
void FKraterField::BuildChunk(int32 Chunk, FKraterChunkMesh& Out) const
{
	constexpr int32 S = ChunkCells, Row = S + 1;
	const FIntVector Origin(Chunk % ChunksXY * S, Chunk / ChunksXY % ChunksXY * S, Chunk / (ChunksXY * ChunksXY) * S);
	const auto At = [&](int32 I, int32 J, int32 K)
	{
		return Density[Index(FMath::Clamp(Origin.X + I, 0, NXY - 1), FMath::Clamp(Origin.Y + J, 0, NXY - 1), FMath::Clamp(Origin.Z + K, 0, NZ - 1))];
	};
	const auto CellAt = [](int32 I, int32 J, int32 K) { return (I + 1) + Row * ((J + 1) + Row * (K + 1)); };
	static constexpr int32 Ends[12][2] = { {0,1}, {2,3}, {4,5}, {6,7}, {0,2}, {1,3}, {4,6}, {5,7}, {0,4}, {1,5}, {2,6}, {3,7} };

	Out = FKraterChunkMesh();
	TArray<int32> VertexOf;
	VertexOf.Init(INDEX_NONE, Row * Row * Row);

	for (int32 K = -1; K < S; K++)
	{
		for (int32 J = -1; J < S; J++)
		{
			for (int32 I = -1; I < S; I++)
			{
				double V[8];
				int32 Inside = 0;
				for (int32 N = 0; N < 8; N++)
				{
					V[N] = At(I + (N & 1), J + (N >> 1 & 1), K + (N >> 2));
					Inside += V[N] > 0;
				}
				if (Inside == 0 || Inside == 8)
				{
					continue;
				}
				FVector Sum = FVector::ZeroVector;
				int32 Crossings = 0;
				for (const int32(&E)[2] : Ends)
				{
					if ((V[E[0]] > 0) != (V[E[1]] > 0))
					{
						const FVector A(E[0] & 1, E[0] >> 1 & 1, E[0] >> 2), B(E[1] & 1, E[1] >> 1 & 1, E[1] >> 2);
						Sum += FMath::Lerp(A, B, V[E[0]] / (V[E[0]] - V[E[1]]));
						Crossings++;
					}
				}
				FVector Normal = FVector::ZeroVector;
				for (int32 N = 0; N < 8; N++)
				{
					const double D = FMath::Clamp(V[N], -0.6, 0.6);
					Normal += FVector(N & 1 ? -D : D, N >> 1 & 1 ? -D : D, N >> 2 ? -D : D);
				}
				const FVector P = (FVector(Origin) + FVector(I, J, K) + Sum / Crossings) * Cell + FVector(-Half, -Half, Bottom);
				VertexOf[CellAt(I, J, K)] = Out.Vertices.Add(P * 100);
				Out.Normals.Add(Normal.GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector));
				Out.UVs.Add(PaintUV(P));
			}
		}
	}

	// The corners run counter-clockwise round the edge's own axis; the engine draws the side they run clockwise on
	const auto Quad = [&](int32 A, int32 B, int32 C, int32 D, bool bSolidFirst)
	{
		if (A == INDEX_NONE || B == INDEX_NONE || C == INDEX_NONE || D == INDEX_NONE)
		{
			return;
		}
		if (bSolidFirst)
		{
			Out.Triangles.Append({ A, C, B, A, D, C });
		}
		else
		{
			Out.Triangles.Append({ A, B, C, A, C, D });
		}
	};
	for (int32 K = 0; K < S; K++)
	{
		for (int32 J = 0; J < S; J++)
		{
			for (int32 I = 0; I < S; I++)
			{
				const bool bSolid = At(I, J, K) > 0;
				const bool bX = Origin.X + I > 0, bY = Origin.Y + J > 0, bZ = Origin.Z + K > 0; // no faces past the field's own sides
				const auto V = [&](int32 DI, int32 DJ, int32 DK) { return VertexOf[CellAt(I + DI, J + DJ, K + DK)]; };
				if (bY && bZ && bSolid != (At(I + 1, J, K) > 0))
				{
					Quad(V(0, -1, -1), V(0, 0, -1), V(0, 0, 0), V(0, -1, 0), bSolid);
				}
				if (bX && bZ && bSolid != (At(I, J + 1, K) > 0))
				{
					Quad(V(-1, 0, -1), V(-1, 0, 0), V(0, 0, 0), V(0, 0, -1), bSolid);
				}
				if (bX && bY && bSolid != (At(I, J, K + 1) > 0))
				{
					Quad(V(-1, -1, 0), V(0, -1, 0), V(0, 0, 0), V(-1, 0, 0), bSolid);
				}
			}
		}
	}
	if (Out.Triangles.IsEmpty())
	{
		Out = FKraterChunkMesh();
	}
}
