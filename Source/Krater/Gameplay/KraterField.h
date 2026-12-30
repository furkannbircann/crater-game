#pragma once

#include "CoreMinimal.h"
#include "KraterLoad.h"
#include "KraterMoonWork.h"
#include "KraterField.generated.h"

class UKraterTuning;

/** The kinds of ground, from the surface down. */
namespace EKraterLayer
{
	enum Type : int32 { Dust, Clay, BlueRock, Basalt, MeteorIron, VoidGlass, Bedrock, Count };
}

/** Crystals buried in the ground, cheapest first. The save keeps their numbers: a new one goes to the end. */
namespace EKraterCrystal
{
	enum Type : int32 { Turquoise, Gold, StarGlass, Iridium, Nebula, Count };
}

static_assert(UE_ARRAY_COUNT(FKraterLoad::Ground) == EKraterLayer::Bedrock && UE_ARRAY_COUNT(FKraterLoad::Crystals) == EKraterCrystal::Count);

inline const TCHAR* const KraterLayerNames[EKraterLayer::Count] = { TEXT("Toz"), TEXT("Kil"), TEXT("Mavi kaya"), TEXT("Bazalt"), TEXT("Meteor demiri"), TEXT("Boşluk camı"), TEXT("Ana kaya") };
inline const TCHAR* const KraterCrystalNames[EKraterCrystal::Count] = { TEXT("Turkuaz"), TEXT("Altın"), TEXT("Yıldız camı"), TEXT("İridyum"), TEXT("Nebula taşı") };

struct FKraterCrystal
{
	/** In metres, on the field's own axes. */
	FVector Place = FVector::ZeroVector;
	int32 Kind = EKraterCrystal::Turquoise;
	bool bDug = false;

	/** For the save, where a place needs no more digits than a float has. */
	friend FArchive& operator<<(FArchive& Ar, FKraterCrystal& Crystal)
	{
		FVector3f Place(Crystal.Place);
		uint8 Kind = Crystal.Kind;
		Ar << Place << Kind << Crystal.bDug;
		if (Ar.IsLoading())
		{
			Crystal.Place = FVector(Place);
			Crystal.Kind = Kind;
		}
		return Ar;
	}
};

/** One bite out of the ground. Everything a second player's game needs to cut the same hole. */
USTRUCT()
struct FKraterBite
{
	GENERATED_BODY()

	/** In metres, on the field's own axes. */
	UPROPERTY()
	FVector Center = FVector::ZeroVector;
	UPROPERTY()
	float Radius = 0.f;
	/** Hardest layer the tool breaks. Where the ground is loose it breaks the next one too. */
	UPROPERTY()
	int32 MaxLayer = 0;
};

/** One thing that was done to the ground, as a friend's game is told of it. */
USTRUCT()
struct FKraterChange
{
	GENERATED_BODY()

	UPROPERTY()
	FKraterBite Where;
	/** Whether the ground there was broken up, and not taken away. */
	UPROPERTY()
	bool bLoosens = false;
	/** Whether it was done to the ground of the moon. */
	UPROPERTY()
	bool bOnMoon = false;
};

/** One layer of a ball: what it is made of, and how far from the middle it ends, in metres. */
struct FKraterShell
{
	uint8 Layer = 0;
	double Top = 0;

	friend FArchive& operator<<(FArchive& Ar, FKraterShell& Shell) { return Ar << Shell.Layer << Shell.Top; }
};

/** What a bite did. */
struct FKraterBiteResult
{
	/** Ground taken away, in m3. */
	double Volume = 0.0;
	/** Its weight and worth, crystals included. */
	FKraterLoad Load;
	/** Only the crystals in that. */
	FKraterLoad Gems;
	/** The crystals that came loose, as places in the field's list. */
	TArray<int32> Crystals;
	/** The layer that was too hard for the tool, or INDEX_NONE. */
	int32 BlockedLayer = INDEX_NONE;
	/** The space the bite changed, in metres. Not valid when nothing was cut. */
	FBox Changed = FBox(ForceInit);
};

/** The drawn surface of one chunk. Positions are in centimetres, ready for the engine. */
struct FKraterChunkMesh
{
	TArray<FVector> Vertices;
	TArray<int32> Triangles;
	TArray<FVector> Normals;
	TArray<FVector2D> UVs;
	/** How loose the ground is at each vertex, from 0 to 1. */
	TArray<float> Loose;
	/** Where the grain of the soil lies on each vertex. Empty for the real ground, which is given its grain when it is shown. */
	TArray<FVector2D> Grain;
};

/**
 * The ground as a field of voxels in chunks: 56 x 56 m wide and 78 m deep.
 * Each voxel holds its distance to the surface in metres, above zero inside the ground.
 * Plain data and rules without an actor, so it can be tested and later run on a server.
 * It can also be a ball that hangs free in the same space, with its layers one round the other: the moon.
 * Implements design/game-brief.md, Features: "Chunk'lı voxel zemin", and docs/superpowers/specs/2026-12-27-ending-design.md, scene 4.
 */
class FKraterField
{
public:
	static constexpr double Cell = 0.5;
	static constexpr int32 ChunkCells = 16;
	static constexpr int32 ChunksXY = 7;
	static constexpr int32 ChunksZ = 10;
	static constexpr int32 NumChunks = ChunksXY * ChunksXY * ChunksZ;
	static constexpr int32 NXY = ChunksXY * ChunkCells + 1;
	static constexpr int32 NZ = ChunksZ * ChunkCells + 1;
	/** The field runs from -Half to Half on X and Y, and up from Bottom on Z. */
	static constexpr double Half = 28.0;
	static constexpr double Bottom = -78.0;
	/** Digging stops here: the ground past it holds up the crater floor. */
	static constexpr double Edge = 26.9;
	static constexpr double BedDepth = 70.0;
	/** Where the drawn claim ends and the crater floor around it begins. */
	static constexpr double Rim = Half - Cell / 2;
	/** So far from the middle the crater floor is flat, before it rises to its walls. */
	static constexpr double FlatTo = 54;
	/** Heights the ground's texture covers. */
	static constexpr double PaintTop = 32.0;
	static constexpr double PaintBottom = -80.0;

	/** The ball: how far its ground is from its middle, where that is, and the heart in there that no tool opens. */
	static constexpr double Ball = 20;
	static constexpr double BallMiddle = -34;
	static constexpr double Heart = 3;
	/** So far around its highest point nobody digs: the ring stands there. */
	static constexpr double BallFoot = 3.5;
	/** How far from its middle the ball's texture reaches. */
	static constexpr double BallPaint = 22;
	/** Knots on each side of the sheet that says how far the ball stands out. */
	static constexpr int32 BallSheet = 97;

	/** Fills the field with untouched ground and marks every chunk to be drawn. */
	void Reset(const UKraterTuning& Tuning);
	/** Fills it with an untouched ball. The first of these bands lies in the middle and the last one outside, each as big as its share. Every tool breaks all of it: it is loose ground that was dug before. */
	void ResetBall(const UKraterTuning& Tuning, TConstArrayView<FKraterMoonBand> Bands);
	bool IsBall() const { return !Shells.IsEmpty(); }
	/** Whether there is any ground at all. The moon has none until it is made. */
	bool IsMade() const { return !Density.IsEmpty(); }
	/** The layer of a ball at this distance from its middle. */
	int32 ShellAt(double Far) const;

	/**
	 * All of it in few bytes, as it goes into the save: only what differs from untouched ground takes any room. A friend who joins could be sent the same.
	 * It takes some milliseconds: copy the field, which is much faster, and pack the copy in the background.
	 */
	TArray<uint8> Pack() const;
	/** Puts back what Pack gave, to the last bit, and marks every chunk to be drawn. The tuning stays the one of the last Reset. A field from before 2026-12-30, which was 48 x 48 m wide and 62 m deep, comes to lie in the middle of untouched ground. False, and nothing has changed, when these bytes are neither. */
	bool Unpack(const TArray<uint8>& Packed);

	/** Cuts one bite, clears the bumps and loose pieces it leaves, and marks the chunks it changed. */
	FKraterBiteResult Dig(const FKraterBite& Bite);
	/** About what a bite would do, without doing it: what a friend's game shows until the host's has done it. The weight and the worth are left out. */
	FKraterBiteResult Try(const FKraterBite& Bite) const;

	/** Breaks up the firm ground in a ball and leaves it where it is, but for layers harder than this one. Marks the chunks that look different now. */
	void Loosen(const FVector& Center, double Radius, int32 MaxLayer);
	/** How many voxels that would break up. */
	int32 CountFirm(const FVector& Center, double Radius, int32 MaxLayer) const;
	/** Whether the ground at a point is broken up. */
	bool IsLoose(const FVector& P) const;

	/** Does what was done to another field. */
	FKraterBiteResult Follow(const FKraterChange& Change);
	/** A number for all of this ground: two fields with the same one are the same to the last bit. */
	uint64 Hash() const;

	/** Metres to the surface, above zero inside the ground. */
	double Sample(const FVector& P) const;

	/** The way straight out of the ground at a place near its surface. */
	FVector Slope(const FVector& P) const;

	/** Walks a line until it enters the ground. Direction must be a unit vector. */
	bool Ray(const FVector& From, const FVector& Direction, double Reach, FVector& OutHit) const;

	/** How high a layer begins over a place, wherever the ground there has gone. */
	double LayerTop(int32 Layer, double X, double Y) const;

	/** The layer at a point, wherever the ground there has gone. */
	int32 LayerAt(const FVector& P) const;

	/** Height of the crater floor around the claim, rising to its walls. */
	static double CraterHeight(double X, double Y);

	/** Texture position for a point of the ground. */
	static FVector2D PaintUV(const FVector& P);

	/** Works out the surface of one chunk. Only reads, so chunks can be built side by side. */
	void BuildChunk(int32 Chunk, FKraterChunkMesh& Out) const;
	/** The middle of a chunk, in metres. */
	static FVector MiddleOf(int32 Chunk) { return PointAt(Chunk % ChunksXY * ChunkCells, Chunk / ChunksXY % ChunksXY * ChunkCells, Chunk / (ChunksXY * ChunksXY) * ChunkCells) + FVector(ChunkCells * Cell / 2); }

	/** The chunks changed since the last call, or so many of them: the others wait for the next one. */
	TArray<int32> TakeDirty(int32 Most = MAX_int32);

	/** Height of the first ground below this height at a place, which is under the open sky without one. */
	double TopAt(double X, double Y, double Below = 1) const;

	/** Metres from the crater floor down to the lowest place where the ground is gone, or zero. */
	double GetDeepest() const;

	/** The kilos of each layer that are gone from the ground, without the crystals. */
	FKraterLoad GetGone() const;

	/** Every crystal of this dig, the ones already dug included. */
	const TArray<FKraterCrystal>& GetCrystals() const { return Crystals; }
	/** The layers of a ball, the innermost first. */
	const TArray<FKraterShell>& GetShells() const { return Shells; }

	static int32 Index(int32 I, int32 J, int32 K) { return I + NXY * (J + NXY * K); }
	static FVector PointAt(int32 I, int32 J, int32 K) { return FVector(I * Cell - Half, J * Cell - Half, K * Cell + Bottom); }
	const TArray<float>& GetDensity() const { return Density; }

private:
	/** The lattice points a cut has changed. */
	struct FCut
	{
		FIntVector Low = FIntVector(MAX_int32);
		FIntVector High = FIntVector(-1);
		double Volume = 0.0;
		FKraterLoad Load;

		void Include(int32 I, int32 J, int32 K)
		{
			Low = FIntVector(FMath::Min(Low.X, I), FMath::Min(Low.Y, J), FMath::Min(Low.Z, K));
			High = FIntVector(FMath::Max(High.X, I), FMath::Max(High.Y, J), FMath::Max(High.Z, K));
		}
	};

	/** What the voxel at this place in the list holds while nobody has dug there. */
	float Untouched(int32 At) const { return IsBall() ? BallAt(PointAt(At % NXY, At / NXY % NXY, At / (NXY * NXY))) : Heights[At % (NXY * NXY)] - (Bottom + At / (NXY * NXY) * Cell); }
	/** How deep a place lies in the untouched ball, in metres. */
	double BallAt(const FVector& P) const;
	void Learn(const UKraterTuning& Tuning);
	/** Fills the voxels with what they hold untouched. */
	void Fill();
	/** Whether a tool that breaks this layer finds the ground at a place too hard. */
	bool IsTooHard(const FVector& P, int32 MaxLayer) const { return IsBall() ? FVector::DistSquared(P, FVector(0, 0, BallMiddle)) < Heart * Heart : LayerTop(MaxLayer + 1, P.X, P.Y) > P.Z; }
	void MarkAll();
	/** How deep a voxel lies in ground this tool cannot cut, or past the claim's edge. Zero or less is free. */
	double KeepAt(int32 I, int32 J, int32 K, int32 MaxLayer) const;
	/** The lattice points no further than this from a place, as the first and the last of a box. */
	static void Around(const FVector& Center, double Reach, FIntVector& OutLow, FIntVector& OutHigh);
	/** Visits the solid voxels in a ball that can be broken up and are not yet. */
	void ForFirm(const FVector& Center, double Radius, int32 MaxLayer, TFunctionRef<void(int32, int32, int32)> Visit) const;
	void Lower(int32 I, int32 J, int32 K, float To, FCut& Cut);
	void Tidy(FIntVector Low, FIntVector High, int32 MaxLayer, FCut& Cut);
	void PlaceCrystals(const UKraterTuning& Tuning);
	void LoosenCrystals(const FKraterBite& Bite, FKraterBiteResult& Result);
	/** Visits every voxel that a bite lowers, with its new value, and finds the layer that was too hard for it. */
	void ForCut(const FKraterBite& Bite, int32& OutBlockedLayer, TFunctionRef<void(int32, int32, int32, float)> Visit) const;
	/** Whether a bite gets at a crystal by itself. */
	bool Reaches(const FKraterBite& Bite, const FKraterCrystal& Crystal) const;
	/** How many times its surface price something is worth at this height. */
	double Worth(double Z) const { return 1 + FMath::Max(0.0, -Z) * DepthBonus; }
	void MarkDirty(const FCut& Cut);

	/** How high the untouched ground is over each place. For a ball, how far it stands out to each side: see SideOf. */
	TArray<float> Heights;
	/** The layers of a ball from the inside out. Empty for the pit. */
	TArray<FKraterShell> Shells;
	TArray<float> Density;
	/** 1 where the ground is broken up. */
	TArray<uint8> Loose;
	TSet<int32> Dirty;
	TArray<float> LayerDepth;
	TArray<float> LayerHardness;
	TArray<float> LayerValue;
	TArray<float> CrystalValue;
	TArray<float> CrystalKg;
	TArray<FKraterCrystal> Crystals;
	float KgPerCubicMetre = 0.f;
	float DepthBonus = 0.f;
	float BiteJag = 0.f;
	float LooseBite = 1.f;
	float TidyWear = 0.f;
	int32 TidyPiece = 0;
};
