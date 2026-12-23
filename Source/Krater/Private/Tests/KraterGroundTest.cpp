#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "KraterField.h"
#include "KraterTuning.h"

namespace
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	/** Untouched ground with the project's own tuning, nothing waiting to be drawn. */
	FKraterField MakeGround()
	{
		FKraterField Field;
		Field.Reset(*GetDefault<UKraterTuning>());
		Field.TakeDirty();
		return Field;
	}

	/** A fixed walk of bites through the ground: down, sideways, and against the claim's edge. */
	TArray<FKraterBite> MakeBites(int32 Count, int32 MaxLayer)
	{
		TArray<FKraterBite> Bites;
		FRandomStream Random(7);
		FVector At(3, -8, 0);
		for (int32 N = 0; N < Count; N++)
		{
			At += FVector(Random.FRandRange(-0.7f, 0.75f), Random.FRandRange(-0.7f, 0.75f), Random.FRandRange(-0.6f, 0.4f));
			At = FVector(FMath::Clamp(At.X, -23.5, 23.5), FMath::Clamp(At.Y, -23.5, 23.5), FMath::Clamp(At.Z, -61.0, 0.0));
			Bites.Add({ At, float(Random.FRandRange(0.6f, 1.2f)), MaxLayer });
		}
		return Bites;
	}

	FIntVector KeyOf(const FVector& P)
	{
		return FIntVector(FMath::RoundToInt32(P.X * 100), FMath::RoundToInt32(P.Y * 100), FMath::RoundToInt32(P.Z * 100));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGroundChunksTest, "Krater.Ground.OnlyChangedChunksAreRedrawn", Flags)
bool FKraterGroundChunksTest::RunTest(const FString& Parameters)
{
	FKraterField Field = MakeGround();
	const auto BuildAll = [&Field]()
	{
		TArray<FKraterChunkMesh> All;
		All.SetNum(FKraterField::NumChunks);
		for (int32 N = 0; N < All.Num(); N++)
		{
			Field.BuildChunk(N, All[N]);
		}
		return All;
	};
	TArray<FKraterChunkMesh> Before = BuildAll();
	int32 Most = 0;
	for (const FKraterBite& Bite : MakeBites(60, EKraterLayer::VoidGlass))
	{
		Field.Dig(Bite);
		const TArray<int32> Dirty = Field.TakeDirty();
		Most = FMath::Max(Most, Dirty.Num());
		TArray<FKraterChunkMesh> After = BuildAll();
		for (int32 N = 0; N < After.Num(); N++)
		{
			const bool bSame = After[N].Vertices == Before[N].Vertices && After[N].Triangles == Before[N].Triangles && After[N].Normals == Before[N].Normals;
			if (!bSame && !Dirty.Contains(N))
			{
				AddError(FString::Printf(TEXT("chunk %d changed but was not marked"), N));
				return false;
			}
		}
		Before = MoveTemp(After);
	}
	AddInfo(FString::Printf(TEXT("most chunks redrawn for one bite: %d of %d"), Most, FKraterField::NumChunks));
	TestTrue(TEXT("a bite redraws at most 8 chunks"), Most > 0 && Most <= 8);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGroundSeamsTest, "Krater.Ground.SurfaceIsClosedAndFacesOut", Flags)
bool FKraterGroundSeamsTest::RunTest(const FString& Parameters)
{
	FKraterField Field = MakeGround();
	for (const FKraterBite& Bite : MakeBites(400, EKraterLayer::VoidGlass))
	{
		Field.Dig(Bite);
	}
	TMap<TPair<FIntVector, FIntVector>, int32> Edges;
	int32 Triangles = 0, Backwards = 0;
	for (int32 N = 0; N < FKraterField::NumChunks; N++)
	{
		FKraterChunkMesh Mesh;
		Field.BuildChunk(N, Mesh);
		for (int32 T = 0; T < Mesh.Triangles.Num(); T += 3)
		{
			const int32 V[3] = { Mesh.Triangles[T], Mesh.Triangles[T + 1], Mesh.Triangles[T + 2] };
			const FVector Face = FVector::CrossProduct(Mesh.Vertices[V[2]] - Mesh.Vertices[V[0]], Mesh.Vertices[V[1]] - Mesh.Vertices[V[0]]);
			Backwards += FVector::DotProduct(Face, Mesh.Normals[V[0]] + Mesh.Normals[V[1]] + Mesh.Normals[V[2]]) < 0;
			Triangles++;
			for (int32 E = 0; E < 3; E++)
			{
				const FVector A = Mesh.Vertices[V[E]], B = Mesh.Vertices[V[(E + 1) % 3]];
				Edges.FindOrAdd({ KeyOf(A), KeyOf(B) })++;
				Edges.FindOrAdd({ KeyOf(B), KeyOf(A) })--;
			}
		}
	}
	// Each edge must be walked once each way; only the claim's outer border may stay open
	int32 Open = 0;
	for (const auto& Edge : Edges)
	{
		const FIntVector P = Edge.Key.Key;
		Open += Edge.Value != 0 && FMath::Max(FMath::Abs(P.X), FMath::Abs(P.Y)) < 237400;
	}
	AddInfo(FString::Printf(TEXT("%d triangles, %d facing in, %d open edges"), Triangles, Backwards, Open));
	TestEqual(TEXT("open edges inside the claim"), Open, 0);
	TestTrue(TEXT("faces turned the wrong way are rare folds"), Backwards * 100 < Triangles);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGroundShovelTest, "Krater.Ground.ShovelStopsAtBlueRock", Flags)
bool FKraterGroundShovelTest::RunTest(const FString& Parameters)
{
	FKraterField Field = MakeGround();
	FVector Hit(2, 2, 1);
	bool bBlocked = false;
	for (int32 N = 0; N < 120; N++)
	{
		if (!Field.Ray(FVector(2, 2, Hit.Z + 1), FVector::DownVector, 5, Hit))
		{
			break;
		}
		const FKraterBiteResult Result = Field.Dig({ Hit - FVector(0, 0, 0.2), 0.72f, EKraterLayer::Clay });
		bBlocked |= Result.BlockedLayer == EKraterLayer::BlueRock;
	}
	AddInfo(FString::Printf(TEXT("the shovel stopped at %.2f m"), Hit.Z));
	TestTrue(TEXT("the shovel is told the rock is too hard"), bBlocked);
	TestEqual(TEXT("what lies under the hole"), Field.LayerAt(Hit - FVector(0, 0, 0.3)), int32(EKraterLayer::BlueRock));
	const float Depth = GetDefault<UKraterTuning>()->LayerDepth[1];
	TestTrue(TEXT("it stopped where the rock starts"), FMath::Abs(Hit.Z + Depth) < 1.6);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGroundLeftoversTest, "Krater.Ground.NothingIsLeftHanging", Flags)
bool FKraterGroundLeftoversTest::RunTest(const FString& Parameters)
{
	FKraterField Field = MakeGround();
	for (const FKraterBite& Bite : MakeBites(900, EKraterLayer::VoidGlass))
	{
		Field.Dig(Bite);
	}
	// Flood the ground from the bottom: whatever is not reached hangs in the air
	const TArray<float>& Density = Field.GetDensity();
	TArray<bool> Reached;
	Reached.Init(false, Density.Num());
	TArray<int32> Open = { FKraterField::Index(0, 0, 0) };
	Reached[Open[0]] = true;
	while (!Open.IsEmpty())
	{
		const int32 At = Open.Pop();
		const int32 I = At % FKraterField::NXY, J = At / FKraterField::NXY % FKraterField::NXY, K = At / (FKraterField::NXY * FKraterField::NXY);
		const FIntVector Ways[6] = { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 } };
		for (const FIntVector& Way : Ways)
		{
			const FIntVector P(I + Way.X, J + Way.Y, K + Way.Z);
			if (P.X < 0 || P.Y < 0 || P.Z < 0 || P.X >= FKraterField::NXY || P.Y >= FKraterField::NXY || P.Z >= FKraterField::NZ)
			{
				continue;
			}
			const int32 Next = FKraterField::Index(P.X, P.Y, P.Z);
			if (Density[Next] > 0 && !Reached[Next])
			{
				Reached[Next] = true;
				Open.Add(Next);
			}
		}
	}
	int32 Hanging = 0;
	for (int32 N = 0; N < Density.Num(); N++)
	{
		Hanging += Density[N] > 0 && !Reached[N];
	}
	TestEqual(TEXT("voxels joined to nothing"), Hanging, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGroundEdgeTest, "Krater.Ground.ClaimWallsAndBedrockHold", Flags)
bool FKraterGroundEdgeTest::RunTest(const FString& Parameters)
{
	FKraterField Field = MakeGround();
	for (double Z = 0; Z > -66; Z -= 1)
	{
		Field.Dig({ FVector(22.5, 0, Z), 2.f, EKraterLayer::VoidGlass });
	}
	for (double Z = -1; Z > -62; Z -= 0.5)
	{
		TestTrue(TEXT("the wall holds"), Field.Sample(FVector(23.5, 0, Z)) > 0);
	}
	TestTrue(TEXT("the shaft is open"), Field.Sample(FVector(22, 0, -61)) < 0);
	TestTrue(TEXT("bedrock holds"), Field.Sample(FVector(22, 0, -62.6)) > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGroundReplayTest, "Krater.Ground.SameBitesGiveTheSameGround", Flags)
bool FKraterGroundReplayTest::RunTest(const FString& Parameters)
{
	FKraterField First = MakeGround(), Second = MakeGround();
	const TArray<FKraterBite> Bites = MakeBites(500, EKraterLayer::Basalt);
	double Volume = 0;
	const double Start = FPlatformTime::Seconds();
	for (const FKraterBite& Bite : Bites)
	{
		Volume += First.Dig(Bite).Volume;
	}
	AddInfo(FString::Printf(TEXT("one bite takes %.3f ms, %.1f m3 dug in all"), (FPlatformTime::Seconds() - Start) * 1000 / Bites.Num(), Volume));
	for (const FKraterBite& Bite : Bites)
	{
		Second.Dig(Bite);
	}
	TestTrue(TEXT("something was dug"), Volume > 50);
	TestTrue(TEXT("both fields are the same to the last bit"), First.GetDensity() == Second.GetDensity());
	return true;
}

#endif
