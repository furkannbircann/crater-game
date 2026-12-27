#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "KraterTestPit.h"
#include "ProceduralMeshComponent.h"

namespace
{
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGroundHashTest, "Krater.Ground.ItsNumberTellsTwoDigsApart", KraterTest::Kind)
bool FKraterGroundHashTest::RunTest(const FString& Parameters)
{
	// Arrange: the same dig twice, once as the changes that a friend's game is told
	const TArray<FKraterBite> Bites = MakeBites(200, EKraterLayer::VoidGlass);
	FKraterField Field = KraterTest::MakeGround(), Told = KraterTest::MakeGround(), Later = KraterTest::MakeGround();
	const uint64 Untouched = Field.Hash();
	for (int32 N = 0; N < Bites.Num(); N++)
	{
		const bool bLoosens = N % 5 == 4;
		if (bLoosens)
		{
			Field.Loosen(Bites[N].Center, Bites[N].Radius, Bites[N].MaxLayer);
		}
		else
		{
			Field.Dig(Bites[N]);
		}
		Told.Follow({ Bites[N], bLoosens });
	}

	// Act
	const double Start = FPlatformTime::Seconds();
	const uint64 Number = Field.Hash();
	AddInfo(FString::Printf(TEXT("it takes %.2f ms"), (FPlatformTime::Seconds() - Start) * 1000));

	// Assert
	TestTrue(TEXT("a dig has another number than none"), Number != Untouched);
	TestTrue(TEXT("the same changes give the same number"), Told.Hash() == Number);
	TestTrue(TEXT("and so does the packed ground"), Later.Unpack(Field.Pack()) && Later.Hash() == Number);
	Told.Follow({ { FVector(6, 4, -1), 3, EKraterLayer::BlueRock }, true });
	TestTrue(TEXT("ground that is only looser has another one"), Told.Hash() != Number);
	Later.Dig({ FVector(-15, 12, 0), 0.6f, EKraterLayer::VoidGlass });
	TestTrue(TEXT("one bite more gives another one"), Later.Hash() != Number);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGroundChunksTest, "Krater.Ground.OnlyChangedChunksAreRedrawn", KraterTest::Kind)
bool FKraterGroundChunksTest::RunTest(const FString& Parameters)
{
	FKraterField Field = KraterTest::MakeGround();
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGroundSeamsTest, "Krater.Ground.SurfaceIsClosedAndFacesOut", KraterTest::Kind)
bool FKraterGroundSeamsTest::RunTest(const FString& Parameters)
{
	FKraterField Field = KraterTest::MakeGround();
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGroundShovelTest, "Krater.Ground.ShovelStopsAtBlueRock", KraterTest::Kind)
bool FKraterGroundShovelTest::RunTest(const FString& Parameters)
{
	FKraterField Field = KraterTest::MakeGround();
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGroundLeftoversTest, "Krater.Ground.NothingIsLeftHanging", KraterTest::Kind)
bool FKraterGroundLeftoversTest::RunTest(const FString& Parameters)
{
	FKraterField Field = KraterTest::MakeGround();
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGroundEdgeTest, "Krater.Ground.ClaimWallsAndBedrockHold", KraterTest::Kind)
bool FKraterGroundEdgeTest::RunTest(const FString& Parameters)
{
	FKraterField Field = KraterTest::MakeGround();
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGroundTryTest, "Krater.Ground.TryingABiteTellsWhatItWouldDoAndDoesNothing", KraterTest::Kind)
bool FKraterGroundTryTest::RunTest(const FString& Parameters)
{
	// Arrange
	FKraterField Field = KraterTest::MakeGround();
	const FKraterCrystal& Crystal = Field.GetCrystals()[0];
	int32 Found = 0;
	for (const FVector& At : { FVector(5, 5, 0), FVector(5, 5, -0.6), FVector(5, 5, -3), FVector(5, 5, 20), Crystal.Place })
	{
		const FKraterBite Bite = { At, 0.8f, EKraterLayer::VoidGlass };

		// Act
		const uint64 Before = Field.Hash();
		const FKraterBiteResult Tried = Field.Try(Bite);
		const uint64 After = Field.Hash();
		const FKraterBiteResult Done = Field.Dig(Bite);

		// Assert
		TestTrue(TEXT("trying leaves the ground as it is"), Before == After);
		TestTrue(FString::Printf(TEXT("%.2f of %.2f m3, all but the loose pieces"), Tried.Volume, Done.Volume), Tried.Volume <= Done.Volume + 1e-9 && Tried.Volume >= Done.Volume * 0.6);
		TestEqual(TEXT("the same layer in its way"), Tried.BlockedLayer, Done.BlockedLayer);
		TestTrue(TEXT("the same crystals"), Tried.Crystals == Done.Crystals);
		TestTrue(TEXT("trying it once more tells of nothing"), Field.Try(Bite).Crystals.IsEmpty());
		Found += Done.Crystals.Num();
	}
	TestTrue(TEXT("a crystal was among it"), Found > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGroundReplayTest, "Krater.Ground.SameBitesGiveTheSameGround", KraterTest::Kind)
bool FKraterGroundReplayTest::RunTest(const FString& Parameters)
{
	FKraterField First = KraterTest::MakeGround(), Second = KraterTest::MakeGround();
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGroundPatternTest, "Krater.Ground.DiggingBelowLeavesTheSurfacesPatternInPlace", KraterTest::Kind)
bool FKraterGroundPatternTest::RunTest(const FString& Parameters)
{
	KraterTest::FPit Pit;
	// Where the grain lies on each corner of the untouched surface
	const auto Read = [&Pit]
	{
		TMap<FIntVector, FVector2D> Laid;
		TArray<UProceduralMeshComponent*> Meshes;
		Pit.Ground().GetComponents(Meshes);
		for (UProceduralMeshComponent* Mesh : Meshes)
		{
			const FProcMeshSection* Section = Mesh->GetProcMeshSection(0);
			for (int32 N = 0; Section && N < Section->ProcVertexBuffer.Num(); N++)
			{
				const FProcMeshVertex& Corner = Section->ProcVertexBuffer[N];
				const FVector At = Corner.Position / 100;
				if (Corner.Normal.Z > 0.9 && At.Z > -1 && At.X > 0.6 && At.X < 7.4 && At.Y > 0.6 && At.Y < 7.4) // all of it in one chunk
				{
					Laid.Add(KeyOf(At), Corner.UV1);
				}
			}
		}
		return Laid;
	};
	const TMap<FIntVector, FVector2D> Before = Read();
	TestTrue(TEXT("there is a surface"), Before.Num() > 50);
	for (double Along = 1; Along < 7; Along += 0.5) // a mole's tunnel, well under it
	{
		Pit.Ground().Dig({ FVector(Along, 4, -5), 1.3f, EKraterLayer::VoidGlass });
		const TMap<FIntVector, FVector2D> After = Read();
		int32 Moved = 0;
		for (const TPair<FIntVector, FVector2D>& Corner : Before)
		{
			const FVector2D* Now = After.Find(Corner.Key);
			Moved += !Now || !Now->Equals(Corner.Value, 0.001);
		}
		TestEqual(FString::Printf(TEXT("corners of the surface whose pattern has moved, with the tunnel at %.1f m"), Along), Moved, 0);
	}
	return true;
}

#endif
