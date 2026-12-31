#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "KraterGait.h"
#include "KraterRobot.h"
#include "KraterTestGround.h"
#include "KraterTool.h"
#include "KraterTuning.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "StaticMeshResources.h"
#include "Tests/AutomationCommon.h"

namespace
{
	/** The rest of the first design, as its model has it: the right side in centimetres, and the left one mirrored. */
	FKraterBones MakeRest()
	{
		struct FAt { int32 Bone; FVector Place; };
		FKraterBones Rest;
		const FAt Middle[] = { { EKraterBone::Pelvis, { 2.28, 0, 95.90 } }, { EKraterBone::Waist, { 3.32, 0, 106.24 } }, { EKraterBone::Chest, { 0.52, 0, 141.10 } }, { EKraterBone::Neck, { -1.57, 0, 152.80 } }, { EKraterBone::Head, { 0.66, 0, 162.57 } } };
		const FAt Right[] = { { EKraterBone::Collar, { -1.74, 1.43, 146.30 } }, { EKraterBone::UpperArm, { -2.56, 19.01, 143.58 } }, { EKraterBone::Forearm, { -1.91, 35.01, 120.89 } }, { EKraterBone::Hand, { 15.70, 47.77, 104.47 } }, { EKraterBone::Grip, { 23.57, 49.67, 95.13 } },
			{ EKraterBone::Thigh, { 2.55, 9.97, 93.54 } }, { EKraterBone::Shin, { 2.60, 12.33, 50.27 } }, { EKraterBone::Foot, { -0.99, 14.09, 8.24 } } };
		for (const auto& [Bone, Place] : Middle)
		{
			Rest.Bone[Bone].SetLocation(Place);
		}
		for (const auto& [Bone, Place] : Right)
		{
			Rest.Bone[Bone].SetLocation(Place * FVector(1, -1, 1));
			Rest.Bone[Bone + 1].SetLocation(Place);
		}
		Rest.Bone[EKraterBone::Grip].SetRotation(FQuat(-0.848, 0.368, 0.189, 0.330).GetNormalized());
		Rest.Bone[EKraterBone::Grip + 1].SetRotation(FQuat(-0.330, 0.189, 0.368, 0.848).GetNormalized());
		return Rest;
	}

	/** A robot on some ground, and what was seen of it. */
	struct FWalker
	{
		FKraterBones Rest = MakeRest();
		FKraterMotion Now;
		FKraterGait Gait;
		FKraterBones Shape;
		TFunction<double(const FVector&)> Height = [](const FVector&) { return 0.0; };
		/** The furthest that a standing foot went from one frame to the next, and how far a sole was under the ground. */
		double Slid = 0, Sank = 0;
		/** The furthest that a leg or an arm was from its length, and the deepest that the body went. */
		double Stretched = 0, Deepest = 0;
		/** Frames in which both feet were up, and frames in all. */
		int32 BothUp = 0, Frames = 0;
		FVector Last[2];

		/** The toes in the world, on the sole. */
		FVector Toes(int32 N) const { return World(Shape.Bone[EKraterBone::Foot + N].TransformPosition(FVector(15, 0, -Rest.Bone[EKraterBone::Foot].GetLocation().Z))); }
		FVector World(const FVector& Place) const { return Now.Place + FRotator(0, Now.Yaw, 0).RotateVector(Place); }

		void Run(double Seconds, double Frame = 1.0 / 60)
		{
			for (double Time = 0; Time < Seconds - Frame / 2; Time += Frame)
			{
				const FVector Was[2] = { Last[0], Last[1] };
				const bool bStood[2] = { Frames > 0 && !Gait.Feet[0].bUp, Frames > 0 && !Gait.Feet[1].bUp };
				const int32 Stamps = Gait.Stamps;
				Now.Place += Now.Velocity * Frame;
				Gait.Step(Now, Rest, Height, Frame);
				Shape = Gait.GetShape(Now, Rest);
				Frames++;
				BothUp += Gait.Feet[0].bUp && Gait.Feet[1].bUp;
				Deepest = FMath::Max(Deepest, Gait.GetSink());
				for (int32 N = 0; N < 2; N++)
				{
					Last[N] = Toes(N);
					if (bStood[N] && !Gait.Feet[N].bUp && Stamps == Gait.Stamps)
					{
						Slid = FMath::Max(Slid, FVector::Dist(Was[N], Last[N]));
					}
					for (const double Along : { -10.0, 0.0, 15.0 })
					{
						const FVector Sole = World(Shape.Bone[EKraterBone::Foot + N].TransformPosition(FVector(Along, 0, -Rest.Bone[EKraterBone::Foot].GetLocation().Z)));
						Sank = FMath::Max(Sank, Height(Gait.Feet[N].Place) - Sole.Z);
					}
					for (const auto& [From, To] : { TPair<int32, int32>(EKraterBone::Thigh, EKraterBone::Shin), { EKraterBone::Shin, EKraterBone::Foot }, { EKraterBone::UpperArm, EKraterBone::Forearm }, { EKraterBone::Forearm, EKraterBone::Hand } })
					{
						const auto Long = [&](const FKraterBones& Of) { return FVector::Dist(Of.Bone[From + N].GetLocation(), Of.Bone[To + N].GetLocation()); };
						Stretched = FMath::Max(Stretched, FMath::Abs(Long(Shape) - Long(Rest)));
					}
				}
			}
		}
	};

	/** How far the trunk of a robot reaches out from the middle of its bones, by the triangles of its model. */
	struct FTrunk
	{
		static constexpr int32 Bones[] = { EKraterBone::Pelvis, EKraterBone::Waist, EKraterBone::Chest }, Ways = 60;
		/** By the bone, the height over it in steps of two centimetres, and the direction. */
		TMap<FIntVector, double> Reach;

		static FIntVector CellOf(int32 Bone, const FVector& Place)
		{
			return FIntVector(Bone, FMath::RoundToInt32(Place.Z / 2), (FMath::RoundToInt32(FMath::Atan2(Place.Y, Place.X) / UE_TWO_PI * Ways) + Ways) % Ways);
		}

		FTrunk(const USkeletalMesh& Model, const FKraterBones& Rest)
		{
			const FSkeletalMeshLODRenderData& Data = Model.GetResourceForRendering()->LODRenderData[0];
			for (const int32 Bone : Bones)
			{
				const int32 Number = Model.GetRefSkeleton().FindBoneIndex(KraterBoneNames[Bone]);
				for (const FSkelMeshRenderSection& Section : Data.RenderSections)
				{
					for (uint32 First = Section.BaseIndex; First < Section.BaseIndex + Section.NumTriangles * 3; First += 3)
					{
						FVector Corners[3];
						bool bOurs = true;
						for (int32 N = 0; N < 3; N++)
						{
							const uint32 Vertex = Data.MultiSizeIndexContainer.GetIndexBuffer()->Get(First + N);
							bOurs &= Section.BoneMap[Data.SkinWeightVertexBuffer.GetBoneIndex(Vertex, 0)] == Number;
							Corners[N] = FVector(Data.StaticVertexBuffers.PositionVertexBuffer.VertexPosition(Vertex)) - Rest.Bone[Bone].GetLocation();
						}
						const FVector Along = Corners[1] - Corners[0], Across = Corners[2] - Corners[0];
						const int32 Fine = bOurs ? FMath::CeilToInt32(FMath::Max(Along.Size(), Across.Size())) : -1; // a point for every centimetre
						for (int32 A = 0; A <= Fine; A++)
						{
							for (int32 B = 0; A + B <= Fine; B++)
							{
								const FVector Point = Corners[0] + Along * A / Fine + Across * B / Fine;
								double& Far = Reach.FindOrAdd(CellOf(Bone, Point));
								Far = FMath::Max(Far, Point.Size2D());
							}
						}
					}
				}
			}
		}

		/** How far a place is outside of it, in centimetres. */
		double Clear(const FKraterBones& Shape, const FVector& Place) const
		{
			double Least = 1000;
			for (const int32 Bone : Bones)
			{
				const FVector Local = Shape.Bone[Bone].InverseTransformPosition(Place);
				const double* Far = Reach.Find(CellOf(Bone, Local));
				Least = Far ? FMath::Min(Least, Local.Size2D() - *Far) : Least;
			}
			return Least;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterRobotDesignsTest, "Krater.Robot.EveryDesignHasTheBonesAndAnUnknownNumberGivesTheFirst", KraterTest::Kind)
bool FKraterRobotDesignsTest::RunTest(const FString& Parameters)
{
	const int32 Count = GetDefault<UKraterTuning>()->RobotDesigns.Num();
	TestTrue(TEXT("All four lobby choices have a design"),Count >= 4);
	TSet<UMaterialInterface*> Paints;
	for (int32 I = 0; I < 4; ++I)
	{
		const USkeletalMesh* Skin = UKraterRobot::FindDesign(I);
		if (Skin && !Skin->GetMaterials().IsEmpty() && Skin->GetMaterials()[0].MaterialInterface)
		{
			Paints.Add(Skin->GetMaterials()[0].MaterialInterface.Get());
		}
	}
	TestEqual(TEXT("The four bodies have distinct paint in the dig"),Paints.Num(),4);
	for (int32 Design = 0; Design < Count; Design++)
	{
		const USkeletalMesh* Model = UKraterRobot::FindDesign(Design);
		FKraterBones Rest;
		if (TestNotNull(FString::Printf(TEXT("design %d has a model"), Design), Model))
		{
			TestTrue(FString::Printf(TEXT("design %d has every bone"), Design), FKraterBones::Read(Model->GetRefSkeleton(), Rest));
		}
	}
	TestTrue(TEXT("one after the last is the first"), UKraterRobot::FindDesign(Count) == UKraterRobot::FindDesign(0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterRobotLampTest, "Krater.Robot.NothingOfItsHeadIsInFrontOfItsLamp", KraterTest::Kind)
bool FKraterRobotLampTest::RunTest(const FString& Parameters)
{
	for (int32 Design = 0; Design < GetDefault<UKraterTuning>()->RobotDesigns.Num(); Design++)
	{
		const USkeletalMesh* Model = UKraterRobot::FindDesign(Design);
		FKraterBones Rest;
		if (!TestNotNull(TEXT("it has a model"), Model) || !FKraterBones::Read(Model->GetRefSkeleton(), Rest))
		{
			continue;
		}
		const FVector Lens = Rest.Bone[EKraterBone::Head].TransformPosition(UKraterRobot::Lens);
		const FPositionVertexBuffer& Points = Model->GetResourceForRendering()->LODRenderData[0].StaticVertexBuffers.PositionVertexBuffer;
		double Ahead = -100;
		for (uint32 N = 0; N < Points.GetNumVertices(); N++)
		{
			const FVector Point(Points.VertexPosition(N));
			Ahead = Point.Z > Rest.Bone[EKraterBone::Neck].GetLocation().Z ? FMath::Max(Ahead, Point.X - Lens.X) : Ahead;
		}
		AddInfo(FString::Printf(TEXT("design %d: the light is %.1f cm in front of everything on the head"), Design, -Ahead));
		TestTrue(TEXT("or the lamp would shut itself off in its own shadow"), Ahead < -1 && Ahead > -10);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterRobotFlameTest, "Krater.Robot.TheFlamesOfItsJetAreSeenFromEverywhere", KraterTest::Kind)
bool FKraterRobotFlameTest::RunTest(const FString& Parameters)
{
	// Arrange: a robot that flies, alone in a world
	FTestWorldWrapper World;
	World.CreateTestWorld(EWorldType::Game);
	UKraterRobot* Robot = NewObject<UKraterRobot>(World.GetTestWorld()->SpawnActor<AActor>());
	Robot->RegisterComponent();
	Robot->Height = [](const FVector&) { return 0.0; };
	Robot->Wear(0);
	Robot->Motion.bFlies = true;
	Robot->Jet = 1;
	double Least = 1;
	for (double Round = 0; Round < 360; Round += 30)
	{
		for (const double Up : { -88.0, -40.0, 0.0, 40.0 })
		{
			// Act
			Robot->Eye = FVector(0, 0, 90) + FRotator(Up, Round, 0).Vector() * 800;
			Robot->TickComponent(0.02f, LEVELTICK_All, nullptr);

			// Assert: a sheet has fire on its front alone, and thin as it is, it has to show enough of that
			double Shown[2] = {};
			for (const USceneComponent* Part : Robot->GetAttachChildren())
			{
				if (const UStaticMeshComponent* Sheet = Cast<UStaticMeshComponent>(Part); Sheet && Sheet->IsVisible())
				{
					const FVector Edge = Sheet->GetComponentTransform().TransformPosition(FVector(0, -50, 0)); // its upper edge
					double& Best = Shown[Robot->GetComponentTransform().InverseTransformPosition(Edge).Y > 0];
					Best = FMath::Max(Best, Sheet->GetUpVector() | (Robot->Eye - Sheet->GetComponentLocation()).GetSafeNormal());
				}
			}
			for (const double Best : Shown)
			{
				Least = FMath::Min(Least, Best);
				TestTrue(FString::Printf(TEXT("from %.0f degrees round and %.0f up it is there"), Round, Up), Best > 0.5);
			}
		}
	}
	AddInfo(FString::Printf(TEXT("at least %.2f of a flame"), Least));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterRobotFeetTest, "Krater.Robot.AFootThatStandsDoesNotSlide", KraterTest::Kind)
bool FKraterRobotFeetTest::RunTest(const FString& Parameters)
{
	for (const double Speed : { 150.0, 520.0, 806.0 })
	{
		for (const double Way : { 0.0, 90.0, 180.0, -135.0 })
		{
			FWalker Robot;
			Robot.Run(0.2);
			Robot.Now.Velocity = FVector(Speed, 0, 0).RotateAngleAxis(Way, FVector::UpVector);
			Robot.Run(4);
			const FString Going = FString::Printf(TEXT("%.0f cm a second at %.0f degrees: "), Speed, Way);
			AddInfo(FString::Printf(TEXT("%s%d stamps, slid %.2f, sank %.2f, sink %.1f"), *Going, Robot.Gait.Stamps, Robot.Slid, Robot.Sank, Robot.Deepest));
			TestTrue(Going + TEXT("its feet stay where they stand"), Robot.Slid < 0.5);
			TestTrue(Going + TEXT("and on the ground"), Robot.Sank < 1);
			TestTrue(Going + TEXT("its limbs keep their length"), Robot.Stretched < 0.01);
			TestTrue(Going + TEXT("it takes steps of a robot's size"), Robot.Gait.Stamps > Speed * 4 / 260 && Robot.Gait.Stamps < Speed * 4 / 60);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterRobotStampTest, "Krater.Robot.ItLiftsItsFeetAndStampsThemFlat", KraterTest::Kind)
bool FKraterRobotStampTest::RunTest(const FString& Parameters)
{
	FWalker Robot;
	Robot.Now.Velocity = FVector(520, 0, 0);
	Robot.Run(1);
	double Highest = 0, HeelAtStamp = 0, Fastest = 0;
	for (int32 N = 0; N < 120; N++)
	{
		const int32 Stamps = Robot.Gait.Stamps;
		const double Was[2] = { Robot.Toes(0).Z, Robot.Toes(1).Z };
		Robot.Run(1.0 / 60);
		for (int32 Side = 0; Side < 2; Side++)
		{
			Highest = FMath::Max(Highest, Robot.Toes(Side).Z);
			Fastest = FMath::Max(Fastest, (Was[Side] - Robot.Toes(Side).Z) * 60);
			HeelAtStamp = Stamps < Robot.Gait.Stamps && Robot.Gait.Feet[Side].Way >= 1 ? FMath::Max(HeelAtStamp, Robot.Gait.Feet[Side].Heel) : HeelAtStamp;
		}
	}
	AddInfo(FString::Printf(TEXT("up to %.0f cm, down with %.0f cm a second, heel %.1f degrees"), Highest, Fastest, HeelAtStamp));
	TestTrue(TEXT("the feet go up"), Highest > 18);
	TestTrue(TEXT("they come down hard"), Fastest > 250);
	TestTrue(TEXT("and flat"), HeelAtStamp < 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterRobotTurnTest, "Krater.Robot.ItsHipsFollowTheLookInSteps", KraterTest::Kind)
bool FKraterRobotTurnTest::RunTest(const FString& Parameters)
{
	FWalker Robot;
	Robot.Run(0.5);
	Robot.Now.Yaw = 30;
	Robot.Run(1);
	TestEqual(TEXT("a small turn leaves its feet alone"), Robot.Gait.GetHips(), 0.0, 0.1);
	TestEqual(TEXT("without a stamp"), Robot.Gait.Stamps, 0);

	Robot.Now.Yaw = 170;
	Robot.Run(0.25);
	TestTrue(TEXT("its legs come after the look"), Robot.Gait.GetHips() > 20 && Robot.Gait.GetHips() < 150);
	Robot.Now.Yaw = -170; // over the back
	Robot.Run(2);
	TestEqual(TEXT("then they are there"), FMath::FindDeltaAngleDegrees(Robot.Gait.GetHips(), Robot.Now.Yaw), 0.0, 1.0);
	for (int32 N = 0; N < 2; N++)
	{
		TestTrue(TEXT("with both feet"), FMath::Abs(FMath::FindDeltaAngleDegrees(Robot.Gait.Feet[N].Yaw, Robot.Now.Yaw)) < 25);
	}
	TestEqual(TEXT("one foot after the other"), Robot.BothUp, 0);
	TestTrue(TEXT("none slides"), Robot.Slid < 0.5);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterRobotLandTest, "Krater.Robot.ItsKneesTakeALanding", KraterTest::Kind)
bool FKraterRobotLandTest::RunTest(const FString& Parameters)
{
	// Arrange: it stands, and then falls from five metres
	FWalker Robot;
	Robot.Run(1);
	const double Standing = Robot.Gait.GetSink();
	Robot.Now.bFlies = true;
	Robot.Now.Place.Z = 500;
	constexpr double Frame = 1.0 / 25; // it is still far up in the last frame before
	while (Robot.Now.Place.Z + (Robot.Now.Velocity.Z - 1400 * Frame) * Frame > 0)
	{
		Robot.Now.Velocity.Z -= 1400 * Frame;
		Robot.Run(Frame, Frame);
	}
	TestTrue(TEXT("both feet are up while it falls"), Robot.BothUp > 10);

	// Act
	Robot.Now.Place.Z = Robot.Now.Velocity.Z = 0;
	Robot.Now.bFlies = false;
	Robot.Deepest = 0;
	Robot.Run(Frame, Frame);
	const double Over = FMath::Max(Robot.Toes(0).Z, Robot.Toes(1).Z);
	Robot.Run(0.5);

	// Assert
	AddInfo(FString::Printf(TEXT("%.1f cm down when it stands, %.1f after the fall"), Standing, Robot.Deepest));
	TestEqual(TEXT("its feet are on the ground at once"), Over, 0.0, 1.0);
	TestTrue(TEXT("it goes down in the knees"), Robot.Deepest > Standing + 12 && Robot.Deepest < Standing + 40);
	Robot.Run(1.5);
	TestEqual(TEXT("and comes up again"), Robot.Gait.GetSink(), Standing, 0.5);
	TestFalse(TEXT("with both feet on the ground"), Robot.Gait.Feet[0].bUp || Robot.Gait.Feet[1].bUp);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterRobotGroundTest, "Krater.Robot.ItsFeetFindUnevenGround", KraterTest::Kind)
bool FKraterRobotGroundTest::RunTest(const FString& Parameters)
{
	FWalker Robot;
	Robot.Height = [](const FVector& At) { return FMath::Sin(At.X / 70) * 12 + (At.Y > 0 ? 10 : 0); };
	Robot.Run(0.5);
	Robot.Now.Velocity = FVector(300, 0, 0);
	Robot.Run(3);
	Robot.Now.Velocity = FVector::ZeroVector;
	Robot.Run(1.5);
	for (int32 N = 0; N < 2; N++)
	{
		TestEqual(TEXT("its sole is on the ground"), Robot.Toes(N).Z, Robot.Height(Robot.Gait.Feet[N].Place), 1.0);
	}
	TestTrue(TEXT("no foot went into it"), Robot.Sank < 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterRobotHandsTest, "Krater.Robot.ItsHandsStayOnWhatItHolds", KraterTest::Kind)
bool FKraterRobotHandsTest::RunTest(const FString& Parameters)
{
	FWalker Robot;
	Robot.Now.bHolds = true;
	Robot.Now.Handles[0] = FTransform(FRotator(10, 80, 0), FVector(34, -2, 118));
	Robot.Now.Handles[1] = FTransform(FRotator(-10, -80, 0), FVector(10, 26, 116));
	Robot.Now.Velocity = FVector(520, 0, 0);
	Robot.Run(1); // for the hands to get there
	double Off = 0, Turned = 0;
	for (int32 N = 0; N < 120; N++)
	{
		Robot.Run(1.0 / 60);
		for (int32 Side = 0; Side < 2; Side++)
		{
			const FTransform& Now = Robot.Shape.Bone[EKraterBone::Grip + Side];
			Off = FMath::Max(Off, FVector::Dist(Now.GetLocation(), Robot.Now.Handles[Side].GetLocation()));
			Turned = FMath::Max(Turned, FMath::RadiansToDegrees(Now.GetRotation().AngularDistance(Robot.Now.Handles[Side].GetRotation())));
		}
	}
	AddInfo(FString::Printf(TEXT("%.2f cm and %.2f degrees off"), Off, Turned));
	TestTrue(TEXT("they are where the handles are"), Off < 0.5 && Turned < 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterToolHandlesTest, "Krater.Robot.EachHandIsRoundAHandleOfItsTool", KraterTest::Kind)
bool FKraterToolHandlesTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper World;
	World.CreateTestWorld(EWorldType::Game);
	AActor* Owner = World.GetTestWorld()->SpawnActor<AActor>();
	UKraterTool* Tool = NewObject<UKraterTool>(Owner);
	Tool->RegisterComponent();
	for (int32 Level = 1; Level < UKraterTool::FirstBeam + 4; Level++)
	{
		Tool->Hold(Level, true);
		TArray<FVector> Points;
		TInlineComponentArray<UStaticMeshComponent*> Parts(Owner);
		for (const UStaticMeshComponent* Part : Parts)
		{
			const FPositionVertexBuffer& Model = Part->GetStaticMesh()->GetRenderData()->LODResources[0].VertexBuffers.PositionVertexBuffer;
			for (uint32 N = 0; N < Model.GetNumVertices() && Part->IsVisible(); N++)
			{
				Points.Add(Part->GetComponentTransform().TransformPosition(FVector(Model.VertexPosition(N))));
			}
		}
		for (int32 Hand = 0; Hand < 2; Hand++)
		{
			const FTransform Handle = Tool->GetHandle(Hand);
			for (const double Along : { -3.0, 0.0, 3.0 }) // under the index finger, the middle and the little one
			{
				// Points of the model on two opposite sides, no further than a hand closes
				const FVector Middle = Handle.TransformPosition(FVector(0, Along, 0));
				int32 Ahead = 0, Behind = 0;
				for (const FVector& Point : Points)
				{
					const FVector Local = Handle.InverseTransformVectorNoScale(Point - Middle);
					const bool bNear = FMath::Abs(Local.Y) < 1 && FVector2D(Local.X, Local.Z).Size() < 3;
					Ahead += bNear && Local.X > 0;
					Behind += bNear && Local.X < 0;
				}
				TestTrue(FString::Printf(TEXT("tool %d, hand %d, %.0f along: there is a handle in it"), Level, Hand, Along), Ahead > 0 && Behind > 0);
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterRobotArmsTest, "Krater.Robot.ItsArmsReachEveryToolRoundItsBody", KraterTest::Kind)
bool FKraterRobotArmsTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper World;
	World.CreateTestWorld(EWorldType::Game);
	UKraterTool* Tool = NewObject<UKraterTool>(World.GetTestWorld()->SpawnActor<AActor>());
	Tool->RegisterComponent();
	for (int32 Design = 0; Design < GetDefault<UKraterTuning>()->RobotDesigns.Num(); Design++)
	{
		const USkeletalMesh* Model = UKraterRobot::FindDesign(Design);
		FWalker Robot;
		if (!TestTrue(TEXT("it has a model"), Model && FKraterBones::Read(Model->GetRefSkeleton(), Robot.Rest)))
		{
			continue;
		}
		const FTrunk Trunk(*Model, Robot.Rest);
		TestTrue(TEXT("with a trunk"), Trunk.Reach.Num() > 500);
		Robot.Now.bHolds = true;
		for (const int32 Level : { 1, UKraterTool::FirstDrill, UKraterTool::FirstBeam })
		{
			Tool->Hold(Level, true);
			for (const double Pitch : { -85.0, -50.0, -25.0, 0.0, 30.0 })
			{
				// Act: it stands, walks, and works in the last second
				Robot.Now.Pitch = Pitch;
				double Least = 1000, Off = 0, Bent[2] = {};
				constexpr float Frame = 0.05f;
				for (int32 N = 0; N < 80; N++)
				{
					FKraterWork Work;
					Work.bCutting = Work.bGoingOn = N >= 60;
					Work.Phase = FMath::Frac(N * Frame / 0.6);
					Tool->Work(Work, Frame);
					for (int32 Hand = 0; Hand < 2; Hand++)
					{
						Robot.Now.Handles[Hand] = Tool->GetHandle(Hand) * Robot.Gait.GetHolder(Robot.Now);
					}
					Robot.Now.Velocity = FVector(N >= 40 && N < 60 ? 520 : 0, 0, 0);
					Robot.Run(Frame, Frame);
					for (int32 Hand = 0; Hand < 2 && N >= 20; Hand++)
					{
						const auto At = [&](int32 Bone) { return Robot.Shape.Bone[Bone + Hand].GetLocation(); };
						Off = FMath::Max(Off, FVector::Dist(At(EKraterBone::Grip), Robot.Now.Handles[Hand].GetLocation()));
						Bent[Hand] = FMath::Max(Bent[Hand], FMath::RadiansToDegrees(FMath::Acos((At(EKraterBone::Hand) - At(EKraterBone::Forearm)).GetSafeNormal() | Robot.Shape.Bone[EKraterBone::Grip + Hand].GetUnitAxis(EAxis::X))));
						for (int32 Tenth = 0; Tenth <= 10; Tenth++)
						{
							Least = FMath::Min(Least, Trunk.Clear(Robot.Shape, FMath::Lerp(At(EKraterBone::Forearm), At(EKraterBone::Hand), Tenth / 10.0)));
							Least = FMath::Min(Least, Trunk.Clear(Robot.Shape, FMath::Lerp(At(EKraterBone::Forearm), At(EKraterBone::UpperArm), Tenth / 20.0)));
						}
					}
				}

				// Assert: an arm is about 12 centimetres thick
				const FString Looking = FString::Printf(TEXT("design %d with tool %d, looking at %.0f: "), Design, Level, Pitch);
				AddInfo(FString::Printf(TEXT("%sthe middle of its arms is %.1f cm clear, its hands are %.1f cm off, its wrists are bent %.0f and %.0f degrees"), *Looking, Least, Off, Bent[0], Bent[1]));
				TestTrue(Looking + TEXT("its arms are outside of its body"), Least > 3);
				TestTrue(Looking + TEXT("its hands are on the handles"), Off < 2.5);
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterRobotFreeArmsTest, "Krater.Robot.ItsFreeArmsSwingAgainstItsLegsBesideItsBody", KraterTest::Kind)
bool FKraterRobotFreeArmsTest::RunTest(const FString& Parameters)
{
	for (int32 Design = 0; Design < GetDefault<UKraterTuning>()->RobotDesigns.Num(); Design++)
	{
		const USkeletalMesh* Model = UKraterRobot::FindDesign(Design);
		FWalker Robot;
		if (!TestTrue(TEXT("it has a model"), Model && FKraterBones::Read(Model->GetRefSkeleton(), Robot.Rest)))
		{
			continue;
		}
		const FTrunk Trunk(*Model, Robot.Rest);
		for (const double Speed : { 0.0, 520.0, 806.0 })
		{
			// Act: two seconds, and what the hands do in the second one
			Robot.Now.Velocity = FVector(Speed, 0, 0);
			double Least = 1000, Widest = 0, Fastest = 0, First = 1000, Last = -1000, Against = 0;
			for (int32 N = 0; N < 120; N++)
			{
				const FVector Was = Robot.Shape.Bone[EKraterBone::Hand].GetLocation();
				Robot.Run(1.0 / 60);
				for (int32 Hand = 0; Hand < 2 && N >= 60; Hand++)
				{
					const auto At = [&](int32 Bone) { return Robot.Shape.Bone[Bone + Hand].GetLocation(); };
					Widest = FMath::Max(Widest, FMath::Abs(At(EKraterBone::Hand).Y));
					for (int32 Tenth = 0; Tenth <= 10; Tenth++)
					{
						Least = FMath::Min(Least, Trunk.Clear(Robot.Shape, FMath::Lerp(At(EKraterBone::Forearm), At(EKraterBone::Hand), Tenth / 10.0)));
					}
				}
				if (N >= 60)
				{
					const auto Ahead = [&](int32 Bone) { return Robot.Shape.Bone[Bone].GetLocation().X; };
					First = FMath::Min(First, Ahead(EKraterBone::Hand));
					Last = FMath::Max(Last, Ahead(EKraterBone::Hand));
					Fastest = FMath::Max(Fastest, FVector::Dist(Was, Robot.Shape.Bone[EKraterBone::Hand].GetLocation()));
					Against += (Ahead(EKraterBone::Hand) - Ahead(EKraterBone::Hand + 1)) * (Ahead(EKraterBone::Foot + 1) - Ahead(EKraterBone::Foot));
				}
			}

			// Assert: an arm is about 12 centimetres thick
			const FString Going = FString::Printf(TEXT("design %d at %.0f: "), Design, Speed);
			AddInfo(FString::Printf(TEXT("%sits hands go %.0f cm, at most %.1f in a frame, are up to %.0f from its middle and %.1f clear of its body"), *Going, Last - First, Fastest, Widest, Least));
			TestTrue(Going + TEXT("its arms hang beside it, not away from it"), Widest < 40);
			TestTrue(Going + TEXT("and outside of its body"), Least > 5);
			TestTrue(Going + TEXT("they swing when it walks, and only then"), Speed > 0 ? Last - First > 30 && Against > 0 : Last - First < 1);
			TestTrue(Going + TEXT("without a jerk"), Fastest < 9);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterRobotFrameTest, "Krater.Robot.ItWalksTheSameAtAnyFrameRate", KraterTest::Kind)
bool FKraterRobotFrameTest::RunTest(const FString& Parameters)
{
	int32 Stamps[2];
	double Deepest[2];
	for (int32 N = 0; N < 2; N++)
	{
		FWalker Robot;
		Robot.Now.Velocity = FVector(520, 0, 0);
		Robot.Run(1, N ? 1.0 / 144 : 1.0 / 30);
		Robot.Deepest = 0;
		Robot.Run(5, N ? 1.0 / 144 : 1.0 / 30);
		Stamps[N] = Robot.Gait.Stamps;
		Deepest[N] = Robot.Deepest;
	}
	AddInfo(FString::Printf(TEXT("%d and %d stamps, %.1f and %.1f cm down"), Stamps[0], Stamps[1], Deepest[0], Deepest[1]));
	TestTrue(TEXT("as many steps"), FMath::Abs(Stamps[0] - Stamps[1]) <= 1 && Stamps[0] > 10);
	TestEqual(TEXT("and as deep"), Deepest[0], Deepest[1], 2.5);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterRobotServoTest, "Krater.Robot.AServoGoesTooFarAndSettles", KraterTest::Kind)
bool FKraterRobotServoTest::RunTest(const FString& Parameters)
{
	FKraterServo Servo;
	double Most = 0, Fastest = 0;
	for (int32 N = 0; N < 120; N++)
	{
		const double Was = Servo.At;
		Servo.Go(60, 300, 4, 0.45f, 1.f / 60);
		Most = FMath::Max(Most, Servo.At);
		Fastest = FMath::Max(Fastest, (Servo.At - Was) * 60);
	}
	AddInfo(FString::Printf(TEXT("up to %.1f of 60, at %.0f a second"), Most, Fastest));
	TestTrue(TEXT("a little too far"), Most > 61 && Most < 72);
	TestTrue(TEXT("no faster than its motor, but for the swing"), Fastest < 420);
	TestEqual(TEXT("then it is there"), Servo.At, 60.0, 0.1);
	return true;
}

#endif
