#include "KraterField.h"
#include "KraterTuning.h"
#include "Async/ParallelFor.h"
#include "Compression/OodleDataCompressionUtil.h"
#include "Hash/xxhash.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

namespace
{
	// Loosening helps stronger tools cut one layer deeper. The starter shovel only takes dust.
	int32 CutLimit(int32 MaxLayer, bool bLoose)
	{
		return MaxLayer + int32(bLoose && MaxLayer > EKraterLayer::Dust);
	}

	/** The layers' borders roll gently instead of lying flat. */
	double Wobble(double X, double Y)
	{
		return 0.9 * FMath::Sin(X * 0.23 + 1.3) * FMath::Cos(Y * 0.19) + 0.5 * FMath::Sin((X + Y) * 0.41);
	}

	/** Share of a voxel that is filled. */
	double FillOf(double Density)
	{
		return FMath::Clamp(Density / FKraterField::Cell + 0.5, 0.0, 1.0);
	}

	/** What a cleared voxel is set to: safely outside the ground. */
	constexpr float Cleared = -0.2f;

	/** The layers of a ball roll too. */
	double BallWobble(const FVector& P)
	{
		return 0.35 * FMath::Sin(P.X * 0.55 + 1.3) * FMath::Cos(P.Y * 0.47) + 0.2 * FMath::Sin((P.X + P.Z) * 0.61);
	}

	double FromMiddle(const FVector& P) { return FVector::Dist(P, FVector(0, 0, FKraterField::BallMiddle)); }

	/** Every side of a ball on one square sheet from 0 to 1, without a seam: the lower half is folded out over the corners. */
	FVector2D SideOf(const FVector& Way)
	{
		const double Sum = FMath::Max(FMath::Abs(Way.X) + FMath::Abs(Way.Y) + FMath::Abs(Way.Z), UE_SMALL_NUMBER);
		FVector2D At(Way.X / Sum, Way.Y / Sum);
		if (Way.Z < 0)
		{
			At = FVector2D((1 - FMath::Abs(At.Y)) * (At.X < 0 ? -1 : 1), (1 - FMath::Abs(At.X)) * (At.Y < 0 ? -1 : 1));
		}
		return At * 0.5 + 0.5;
	}

	/** The way to the side that lies at this place of the sheet. */
	FVector WayOf(const FVector2D& Side)
	{
		const FVector2D At = Side * 2 - 1;
		const double Up = 1 - FMath::Abs(At.X) - FMath::Abs(At.Y);
		return (Up >= 0 ? FVector(At.X, At.Y, Up) : FVector((1 - FMath::Abs(At.Y)) * (At.X < 0 ? -1 : 1), (1 - FMath::Abs(At.X)) * (At.Y < 0 ? -1 : 1), Up)).GetUnsafeNormal();
	}

	/** A field as it is kept. */
	struct FPackedField
	{
		TArray<float> Heights;
		/** The bits of each voxel that are not those of untouched ground. */
		TArray<uint32> Changes;
		TArray<uint8> Loose;
		TArray<FKraterCrystal> Crystals;
		TArray<FKraterShell> Shells;

		friend FArchive& operator<<(FArchive& Ar, FPackedField& Field)
		{
			Ar << Field.Heights << Field.Changes << Field.Loose << Field.Crystals;
			if (Ar.IsLoading() ? !Ar.AtEnd() : !Field.Shells.IsEmpty()) // the pit ends here, as it did before there was a ball
			{
				Ar << Field.Shells;
			}
			return Ar;
		}
	};

	/** The field before 2026-12-30: 6 x 6 x 9 chunks. */
	struct FSmall
	{
		static constexpr int32 NXY = 97, NZ = 145;

		/** The same values in the middle of a field of today, with zeros round them and under them. One layer of them, or all. */
		template <typename T>
		static TArray<T> Widen(const TArray<T>& From)
		{
			constexpr int32 Aside = (FKraterField::NXY - NXY) / 2;
			const int32 Tall = From.Num() / (NXY * NXY);
			const bool bAll = Tall == NZ;
			TArray<T> To;
			To.SetNumZeroed(FKraterField::NXY * FKraterField::NXY * (bAll ? FKraterField::NZ : 1));
			for (int32 K = 0; K < Tall; K++)
			{
				for (int32 J = 0; J < NXY; J++)
				{
					FMemory::Memcpy(&To[FKraterField::Index(Aside, J + Aside, bAll ? K + FKraterField::NZ - NZ : K)], &From[NXY * (J + NXY * K)], NXY * sizeof(T));
				}
			}
			return To;
		}

		/** Whether it had crystals here: 44.4 m wide, and from 0.7 m down 59 m deep. */
		static bool HadCrystals(const FVector& P) { return FVector2D(P).GetAbsMax() < 22.2 && P.Z > -59.7; }
	};
}

void FKraterField::Learn(const UKraterTuning& Tuning)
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
	LooseBite = Tuning.LooseBite;
	TidyWear = Tuning.TidyWear;
	TidyPiece = Tuning.TidyPiece;
}

void FKraterField::Fill()
{
	Density.SetNumUninitialized(NXY * NXY * NZ);
	Loose.Init(0, NXY * NXY * NZ);
	ParallelFor(NZ, [this](int32 K)
	{
		for (int32 At = K * NXY * NXY; At < (K + 1) * NXY * NXY; At++)
		{
			Density[At] = Untouched(At);
		}
	});
	MarkAll();
}

void FKraterField::Reset(const UKraterTuning& Tuning)
{
	Learn(Tuning);
	Shells.Empty();
	Heights.SetNumUninitialized(NXY * NXY);
	for (int32 J = 0; J < NXY; J++)
	{
		for (int32 I = 0; I < NXY; I++)
		{
			const FVector P = PointAt(I, J, 0);
			const double Flat = FMath::Clamp((Half - 1 - FMath::Max(FMath::Abs(P.X), FMath::Abs(P.Y))) / 4, 0.0, 1.0);
			Heights[Index(I, J, 0)] = Flat * (0.16 * FMath::Sin(P.X * 0.7 + 0.4) * FMath::Cos(P.Y * 0.55) + 0.08 * FMath::Sin(P.X * 1.9 + P.Y * 1.3));
		}
	}
	Fill();
	PlaceCrystals(Tuning);
}

void FKraterField::ResetBall(const UKraterTuning& Tuning, TConstArrayView<FKraterMoonBand> Bands)
{
	Learn(Tuning);
	Crystals.Empty();
	Shells.Empty();
	double All = 0, Within = 0;
	for (const FKraterMoonBand& Band : Bands)
	{
		All += Band.Kg;
	}
	for (const FKraterMoonBand& Band : Bands)
	{
		Within += Band.Kg;
		Shells.Add({ Band.Layer, Ball * FMath::Pow(Within / FMath::Max(All, UE_SMALL_NUMBER), 1.0 / 3) });
	}
	if (Shells.IsEmpty())
	{
		Shells.Add({ EKraterLayer::Dust, Ball });
	}

	// Shallow craters with a low rim, and none at the ring
	struct FDent { FVector Way; double Wide, Deep; };
	TArray<FDent> Dents;
	FRandomStream Random(Tuning.Seed);
	for (int32 N = 0; N < 70; N++)
	{
		const double Wide = 0.06 + 0.20 * FMath::Pow(Random.FRand(), 2.f);
		Dents.Add({ FVector(Random.VRand()), Wide, 3.6 * Wide * Random.FRandRange(0.6f, 1.f) });
	}
	Heights.SetNumUninitialized(BallSheet * BallSheet);
	for (int32 At = 0; At < Heights.Num(); At++)
	{
		const FVector Way = WayOf(FVector2D(At % BallSheet, At / BallSheet) / (BallSheet - 1));
		double High = 0.07 * FMath::Sin(Way.X * 9 + 1) * FMath::Cos(Way.Y * 11) + 0.05 * FMath::Sin(Way.Z * 17 + Way.X * 6);
		for (const FDent& Dent : Dents)
		{
			const double Far = FMath::Acos(FMath::Clamp(Way | Dent.Way, -1.0, 1.0)) / Dent.Wide;
			High += Far < 1 ? Dent.Deep * (1.25 * FMath::Square(Far) - 1) : 0.25 * Dent.Deep * FMath::Square(FMath::Max(0.0, 1 - (Far - 1) / 0.5));
		}
		const double Foot = FMath::SmoothStep(BallFoot * 1.1, BallFoot * 1.8, FMath::Acos(FMath::Clamp(Way.Z, -1.0, 1.0)) * Ball);
		Heights[At] = FMath::Clamp(High, -1.2, 0.45) * Foot;
	}
	Fill();
}

double FKraterField::BallAt(const FVector& P) const
{
	const FVector From = P - FVector(0, 0, BallMiddle);
	const FVector2D Side = SideOf(From) * (BallSheet - 1);
	const int32 I = FMath::Clamp(FMath::FloorToInt32(Side.X), 0, BallSheet - 2), J = FMath::Clamp(FMath::FloorToInt32(Side.Y), 0, BallSheet - 2);
	const float* Knot = &Heights[I + BallSheet * J];
	return Ball - From.Size() + FMath::Lerp(FMath::Lerp<double>(Knot[0], Knot[1], Side.X - I), FMath::Lerp<double>(Knot[BallSheet], Knot[BallSheet + 1], Side.X - I), Side.Y - J);
}

int32 FKraterField::ShellAt(double Far) const
{
	for (const FKraterShell& Shell : Shells)
	{
		if (Far < Shell.Top)
		{
			return Shell.Layer;
		}
	}
	return Shells.Last().Layer;
}

void FKraterField::MarkAll()
{
	for (int32 Chunk = 0; Chunk < NumChunks; Chunk++)
	{
		Dirty.Add(Chunk);
	}
}

TArray<uint8> FKraterField::Pack() const
{
	FPackedField Field = { Heights, {}, Loose, Crystals, Shells };
	Field.Changes.SetNumUninitialized(Density.Num());
	for (int32 At = 0; At < Density.Num(); At++)
	{
		Field.Changes[At] = FMath::AsUInt(Density[At]) ^ FMath::AsUInt(Untouched(At));
	}
	TArray<uint8> Bytes, Packed;
	FMemoryWriter Out(Bytes);
	Out << Field;
	FOodleCompressedArray::CompressTArray(Packed, Bytes, FOodleDataCompression::ECompressor::Kraken, FOodleDataCompression::ECompressionLevel::Fast);
	return Packed;
}

FKraterLoad FKraterField::GetGone() const
{
	double Kg[EKraterLayer::VoidGlass + 1] = {}; // a float would lose the small bits of so many
	for (int32 At = 0; At < Density.Num(); At++)
	{
		if (const double Volume = (FillOf(Untouched(At)) - FillOf(Density[At])) * Cell * Cell * Cell; Volume > 0)
		{
			Kg[FMath::Min<int32>(LayerAt(PointAt(At % NXY, At / NXY % NXY, At / (NXY * NXY))), EKraterLayer::VoidGlass)] += Volume * KgPerCubicMetre;
		}
	}
	FKraterLoad Gone;
	for (int32 Layer = 0; Layer < UE_ARRAY_COUNT(Kg); Layer++)
	{
		Gone.Ground[Layer] = Kg[Layer];
		Gone.Kg += Kg[Layer];
	}
	return Gone;
}

bool FKraterField::Unpack(const TArray<uint8>& Packed)
{
	TArray<uint8> Bytes;
	if (!FOodleCompressedArray::DecompressToTArray(Bytes, Packed))
	{
		return false;
	}
	FPackedField Field;
	FMemoryReader In(Bytes);
	In << Field;
	const bool bSmall = Field.Changes.Num() == FSmall::NXY * FSmall::NXY * FSmall::NZ;
	if (bSmall && !In.IsError() && Field.Loose.Num() == Field.Changes.Num())
	{
		Field.Changes = FSmall::Widen(Field.Changes);
		Field.Loose = FSmall::Widen(Field.Loose);
		if (Field.Shells.IsEmpty() && Field.Heights.Num() == FSmall::NXY * FSmall::NXY)
		{
			Field.Heights = FSmall::Widen(Field.Heights); // level all round, as the crater floor was there: whatever stands on it stays where it is
			for (const FKraterCrystal& Crystal : Crystals) // of the last Reset
			{
				if (!FSmall::HadCrystals(Crystal.Place))
				{
					Field.Crystals.Add(Crystal);
				}
			}
		}
	}
	if (In.IsError() || Field.Heights.Num() != (Field.Shells.IsEmpty() ? NXY * NXY : BallSheet * BallSheet) || Field.Changes.Num() != Density.Num() || Field.Loose.Num() != Loose.Num()
		|| Field.Crystals.ContainsByPredicate([](const FKraterCrystal& Crystal) { return Crystal.Kind >= EKraterCrystal::Count; })
		|| Field.Shells.ContainsByPredicate([](const FKraterShell& Shell) { return Shell.Layer >= EKraterLayer::Bedrock; }))
	{
		return false;
	}
	Heights = MoveTemp(Field.Heights);
	Loose = MoveTemp(Field.Loose);
	Crystals = MoveTemp(Field.Crystals);
	Shells = MoveTemp(Field.Shells);
	for (int32 At = 0; At < Density.Num(); At++)
	{
		Density[At] = FMath::AsFloat(Field.Changes[At] ^ FMath::AsUInt(Untouched(At)));
	}
	for (FKraterCrystal& Crystal : Crystals)
	{
		Crystal.bDug |= Sample(Crystal.Place) < 0; // older saves can hold some that were left in the air
	}
	MarkAll();
	return true;
}

void FKraterField::PlaceCrystals(const UKraterTuning& Tuning)
{
	// Three by the start steer the first strokes
	Crystals = { { FVector(0.5, -22.6, -0.12) }, { FVector(-0.9, -22.1, -0.95) }, { FVector(1.5, -21.7, -1.3) } };
	constexpr double Wide = 2 * FKraterField::Edge - 1.4, Deep = BedDepth - 3;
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
	for (FKraterCrystal& Crystal : Crystals)
	{
		Crystal.Place = FVector(FVector3f(Crystal.Place)); // as exact as in a save, and in the game of a friend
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
	if (IsBall())
	{
		const double Far = FromMiddle(P);
		return Far < Heart ? int32(EKraterLayer::Bedrock) : ShellAt(Far + BallWobble(P));
	}
	for (int32 Layer = EKraterLayer::Bedrock; Layer > 0; Layer--)
	{
		if (P.Z < LayerTop(Layer, P.X, P.Y))
		{
			return Layer;
		}
	}
	return EKraterLayer::Dust;
}

double FKraterField::KeepAt(int32 I, int32 J, int32 K, int32 MaxLayer) const
{
	const FVector P = PointAt(I, J, K);
	if (IsBall())
	{
		return FMath::Max(Heart - FromMiddle(P), BallFoot - FVector::Dist(P, FVector(0, 0, BallMiddle + Ball)));
	}
	return FMath::Max(LayerTop(CutLimit(MaxLayer, Loose[Index(I, J, K)] != 0) + 1, P.X, P.Y) - P.Z, FMath::Max(FMath::Abs(P.X), FMath::Abs(P.Y)) - Edge);
}

void FKraterField::Around(const FVector& Center, double Reach, FIntVector& OutLow, FIntVector& OutHigh)
{
	const FVector From = (Center - FVector(-Half, -Half, Bottom) - Reach) / Cell, To = (Center - FVector(-Half, -Half, Bottom) + Reach) / Cell;
	OutLow = FIntVector(FMath::Max(0, FMath::CeilToInt32(From.X)), FMath::Max(0, FMath::CeilToInt32(From.Y)), FMath::Max(0, FMath::CeilToInt32(From.Z)));
	OutHigh = FIntVector(FMath::Min(NXY - 1, FMath::FloorToInt32(To.X)), FMath::Min(NXY - 1, FMath::FloorToInt32(To.Y)), FMath::Min(NZ - 1, FMath::FloorToInt32(To.Z)));
}

void FKraterField::ForFirm(const FVector& Center, double Radius, int32 MaxLayer, TFunctionRef<void(int32, int32, int32)> Visit) const
{
	FIntVector Low, High;
	Around(Center, Radius, Low, High);
	for (int32 K = Low.Z; K <= High.Z; K++)
	{
		for (int32 J = Low.Y; J <= High.Y; J++)
		{
			for (int32 I = Low.X; I <= High.X; I++)
			{
				const int32 At = Index(I, J, K);
				const FVector P = PointAt(I, J, K);
				if (Density[At] > 0 && !Loose[At] && FVector::DistSquared(P, Center) < Radius * Radius && FMath::Max(FMath::Abs(P.X), FMath::Abs(P.Y)) < Edge
					&& LayerAt(P) <= FMath::Min<int32>(MaxLayer, EKraterLayer::VoidGlass))
				{
					Visit(I, J, K);
				}
			}
		}
	}
}

int32 FKraterField::CountFirm(const FVector& Center, double Radius, int32 MaxLayer) const
{
	int32 Count = 0;
	ForFirm(Center, Radius, MaxLayer, [&Count](int32, int32, int32) { Count++; });
	return Count;
}

void FKraterField::Loosen(const FVector& Center, double Radius, int32 MaxLayer)
{
	FCut Seen;
	ForFirm(Center, Radius, MaxLayer, [&](int32 I, int32 J, int32 K)
	{
		Loose[Index(I, J, K)] = 1;
		Seen.Include(I, J, K);
	});
	if (Seen.High.X >= 0)
	{
		MarkDirty(Seen);
	}
}

FKraterBiteResult FKraterField::Follow(const FKraterChange& Change)
{
	if (!Change.bLoosens)
	{
		return Dig(Change.Where);
	}
	Loosen(Change.Where.Center, Change.Where.Radius, Change.Where.MaxLayer);
	return {};
}

uint64 FKraterField::Hash() const
{
	FXxHash64Builder All;
	All.Update(Density.GetData(), Density.NumBytes());
	All.Update(Loose.GetData(), Loose.NumBytes());
	for (const FKraterCrystal& Crystal : Crystals)
	{
		All.Update(&Crystal.bDug, sizeof(Crystal.bDug));
	}
	return All.Finalize().Hash;
}

bool FKraterField::IsLoose(const FVector& P) const
{
	const FIntVector At(FMath::RoundToInt32((P.X + Half) / Cell), FMath::RoundToInt32((P.Y + Half) / Cell), FMath::RoundToInt32((P.Z - Bottom) / Cell));
	return At.X >= 0 && At.Y >= 0 && At.Z >= 0 && At.X < NXY && At.Y < NXY && At.Z < NZ && Loose[Index(At.X, At.Y, At.Z)];
}

double FKraterField::CraterHeight(double X, double Y)
{
	const double R = FMath::Sqrt(X * X + Y * Y);
	if (R < FlatTo)
	{
		return 0;
	}
	const double T = FMath::Clamp((R - FlatTo) / 46, 0.0, 1.0);
	const double A = FMath::Atan2(Y, X);
	return T * T * (3 - 2 * T) * (21 + 5 * FMath::Sin(A * 3 + 1) + 3 * FMath::Sin(A * 7))
		+ T * (1.6 * FMath::Sin(X * 0.21) * FMath::Cos(Y * 0.17) + 0.8 * FMath::Sin(X * 0.53 + Y * 0.4));
}

double FKraterField::TopAt(double X, double Y, double Below) const
{
	constexpr double Step = 0.25;
	double Above = Below, Before = Sample(FVector(X, Y, Above));
	if (Before > 0)
	{
		return Below;
	}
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

double FKraterField::GetDeepest() const
{
	const int32 Lowest = Density.IndexOfByPredicate([](float Value) { return Value < 0; });
	return Lowest == INDEX_NONE ? 0 : FMath::Max(0.0, -(Lowest / (NXY * NXY) * Cell + Bottom));
}

FVector2D FKraterField::PaintUV(const FVector& P)
{
	const double Ragged = 0.15 * FMath::PerlinNoise3D(P * 1.7);
	const double Height = P.Z - Wobble(P.X, P.Y) + Ragged;
	return FVector2D((P.X * 0.8 + P.Y * 0.6) / 8, (PaintTop - Height) / (PaintTop - PaintBottom));
}

double FKraterField::Sample(const FVector& P) const
{
	if (IsBall() && (FMath::Max(FMath::Abs(P.X), FMath::Abs(P.Y)) > Half - 0.1 || P.Z >= PointAt(0, 0, NZ - 1).Z || P.Z < Bottom))
	{
		return Ball - FromMiddle(P);
	}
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

FVector FKraterField::Slope(const FVector& P) const
{
	constexpr double E = 0.3;
	const auto At = [&](double X, double Y, double Z) { return Sample(P + FVector(X, Y, Z)); };
	return FVector(At(-E, 0, 0) - At(E, 0, 0), At(0, -E, 0) - At(0, E, 0), At(0, 0, -E) - At(0, 0, E)).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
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
	const double Volume = FMath::Max(0.0, FillOf(Value) - FillOf(To)) * Cell * Cell * Cell, Kg = Volume * KgPerCubicMetre;
	const FVector P = PointAt(I, J, K);
	Cut.Volume += Volume;
	const int32 Layer = LayerAt(P);
	Cut.Load.Kg += Kg;
	Cut.Load.Value += Kg * LayerValue[Layer] * Worth(P.Z);
	Cut.Load.Ground[FMath::Min<int32>(Layer, EKraterLayer::VoidGlass)] += Kg;
	Value = To;
	Cut.Include(I, J, K);
}

void FKraterField::ForCut(const FKraterBite& Bite, int32& OutBlockedLayer, TFunctionRef<void(int32, int32, int32, float)> Visit) const
{
	FIntVector Low, High;
	Around(Bite.Center, Bite.Radius * LooseBite + Cell * 1.6, Low, High);
	for (int32 K = Low.Z; K <= High.Z; K++)
	{
		for (int32 J = Low.Y; J <= High.Y; J++)
		{
			for (int32 I = Low.X; I <= High.X; I++)
			{
				const FVector P = PointAt(I, J, K);
				const double Distance = FVector::Dist(P, Bite.Center);
				const int32 Eased = Loose[Index(I, J, K)]; // loose ground cuts like the layer above it, and further
				const double Radius = Eased ? Bite.Radius * LooseBite : Bite.Radius;
				if (Distance > Radius + Cell * 1.6)
				{
					continue;
				}
				const int32 Layer = LayerAt(P), MaxLayer = CutLimit(Bite.MaxLayer, Eased != 0);
				const double Jag = 1 + BiteJag * FMath::Sin(P.X * 5.1 + P.Z * 3.7) * FMath::Cos(P.Y * 4.3);
				const double Cut = Distance - Radius * (IsBall() ? 1 : LayerHardness[FMath::Clamp<int32>(Layer - Eased, 0, EKraterLayer::VoidGlass)]) * Jag; // the moon is as hard all through, or a shallow bite would miss its harder layers
				const float Now = Density[Index(I, J, K)];
				if (Now > 0 && Cut < 0 && IsTooHard(P, MaxLayer))
				{
					OutBlockedLayer = FMath::Min<int32>(FMath::Max(Layer, MaxLayer + 1), EKraterLayer::Bedrock);
				}
				const float Next = FMath::Max(Cut, KeepAt(I, J, K, Bite.MaxLayer));
				if (Next < Now)
				{
					Visit(I, J, K, Next);
				}
			}
		}
	}
}

FKraterBiteResult FKraterField::Try(const FKraterBite& Bite) const
{
	FKraterBiteResult Result;
	ForCut(Bite, Result.BlockedLayer, [&](int32 I, int32 J, int32 K, float To) { Result.Volume += FMath::Max(0.0, FillOf(Density[Index(I, J, K)]) - FillOf(To)) * Cell * Cell * Cell; });
	for (int32 N = 0; N < Crystals.Num(); N++)
	{
		if (!Crystals[N].bDug && Reaches(Bite, Crystals[N]))
		{
			Result.Crystals.Add(N);
		}
	}
	return Result;
}

FKraterBiteResult FKraterField::Dig(const FKraterBite& Bite)
{
	FKraterBiteResult Result;
	FCut Cut;
	ForCut(Bite, Result.BlockedLayer, [&](int32 I, int32 J, int32 K, float To) { Lower(I, J, K, To, Cut); });
	FIntVector Low, High;
	if (Cut.High.X >= 0)
	{
		Around(Bite.Center, Bite.Radius + Cell * 1.6, Low, High);
		Tidy(Low.ComponentMin(Cut.Low), High.ComponentMax(Cut.High), Bite.MaxLayer, Cut);
		MarkDirty(Cut);
		Result.Changed = FBox(PointAt(Cut.Low.X, Cut.Low.Y, Cut.Low.Z), PointAt(Cut.High.X, Cut.High.Y, Cut.High.Z));
	}
	Result.Volume = Cut.Volume;
	Result.Load = Cut.Load;
	LoosenCrystals(Bite, Result);
	return Result;
}

bool FKraterField::Reaches(const FKraterBite& Bite, const FKraterCrystal& Crystal) const
{
	const bool bEased = IsLoose(Crystal.Place);
	return FVector::DistSquared(Crystal.Place, Bite.Center) < FMath::Square(Bite.Radius * (bEased ? LooseBite : 1) + 0.32) && LayerAt(Crystal.Place) <= CutLimit(Bite.MaxLayer, bEased);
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
		if (Reaches(Bite, Crystal) || (Near.IsValid && Near.IsInside(P) && Sample(P) < 0))
		{
			Crystal.bDug = true;
			Result.Crystals.Add(N);
			Result.Gems.Add({ CrystalKg[Crystal.Kind], CrystalValue[Crystal.Kind] * Worth(P.Z) });
			Result.Gems.Crystals[Crystal.Kind]++;
		}
	}
	Result.Load.Add(Result.Gems);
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
		const float Next = FMath::Max(To, KeepAt(I, J, K, MaxLayer));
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

TArray<int32> FKraterField::TakeDirty(int32 Most)
{
	TArray<int32> Chunks = Dirty.Array();
	if (Chunks.Num() > Most)
	{
		Dirty = TSet<int32>(TArrayView<int32>(Chunks).RightChop(Most));
		Chunks.SetNum(Most);
		return Chunks;
	}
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
	const auto IndexAt = [&](int32 I, int32 J, int32 K)
	{
		return Index(FMath::Clamp(Origin.X + I, 0, NXY - 1), FMath::Clamp(Origin.Y + J, 0, NXY - 1), FMath::Clamp(Origin.Z + K, 0, NZ - 1));
	};
	const auto At = [&](int32 I, int32 J, int32 K) { return Density[IndexAt(I, J, K)]; };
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
				int32 Inside = 0, Broken = 0;
				for (int32 N = 0; N < 8; N++)
				{
					const int32 Corner = IndexAt(I + (N & 1), J + (N >> 1 & 1), K + (N >> 2));
					V[N] = Density[Corner];
					Inside += V[N] > 0;
					Broken += V[N] > 0 && Loose[Corner];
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
				Out.UVs.Add(IsBall() ? FVector2D((P.X * 0.8 + P.Y * 0.6) / 8, (FromMiddle(P) + BallWobble(P) + 0.1 * FMath::PerlinNoise3D(P * 1.7)) / BallPaint) : PaintUV(P));
				Out.Loose.Add(float(Broken) / Inside);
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
