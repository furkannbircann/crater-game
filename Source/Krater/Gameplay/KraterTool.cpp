#include "KraterTool.h"
#include "KraterBeam.h"
#include "KraterShapes.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/InterpCurve.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const FVector RestPlace(36, 25, -28), RestTurn(20, -15, -6); // the shovel's
	const FVector OnBlade(50, 0, 4);
	const FVector InHands(19, 5, -8); // further ahead for a robot, which has to reach its other end too
	constexpr double Arm = 0.4; // its strokes are shorter: they are drawn for hands that nobody sees
	constexpr float Loaded = 0.09f, Throws = 0.62f; // when the clod is on the blade
}

FKraterPose FKraterPose::Swing(float Phase, bool bBounce)
{
	struct FKey { float When; FVector Place, Turn; float Nod; };
	struct FCurves
	{
		FInterpCurveFloat Place[3], Turn[3], Nod; // one for each number: the engine's clamped curve of vectors spoils the Z
		explicit FCurves(TConstArrayView<FKey> Keys)
		{
			const auto Draw = [Keys](FInterpCurveFloat& Curve, auto Value)
			{
				for (const FKey& Key : Keys)
				{
					Curve.Points[Curve.AddPoint(Key.When, Value(Key))].InterpMode = CIM_CurveAutoClamped;
				}
				Curve.AutoSetTangents(0, false);
			};
			for (int32 Axis = 0; Axis < 3; Axis++)
			{
				Draw(Place[Axis], [Axis](const FKey& Key) { return float(Key.Place[Axis]); });
				Draw(Turn[Axis], [Axis](const FKey& Key) { return float(Key.Turn[Axis]); });
			}
			Draw(Nod, [](const FKey& Key) { return Key.Nod; });
		}
	};
	static const FCurves Dig({
		{ 0.00f, FVector(64, 17, -27), FVector(14, -15, -4), 0 },
		{ 0.09f, FVector(71, 15, -28), FVector(9, -13, -2), -0.9f },  // sunk in
		{ 0.30f, FVector(57, 18, -38), FVector(35, -14, 2), 0.5f },   // the handle goes down, the blade comes up
		{ 0.48f, FVector(41, 21, -27), FVector(43, -9, 8), 0.7f },    // lifted
		{ 0.64f, FVector(31, 30, -22), FVector(37, 14, 58), 0.1f },   // thrown aside
		{ 0.82f, FVector(23, 29, -27), FVector(25, -17, -8), -0.2f }, // drawn back
		{ 0.93f, FVector(35, 25, -27), FVector(19, -17, -6), -0.1f },
		{ 1.00f, FVector(64, 17, -27), FVector(14, -15, -4), 0 } });
	static const FCurves Bounce({
		{ 0.00f, FVector(64, 17, -27), FVector(14, -15, -4), 0 },
		{ 0.10f, FVector(47, 22, -22), FVector(25, -20, -17), 0.8f }, // thrown back
		{ 0.22f, FVector(42, 23, -26), FVector(18, -14, 1), -0.3f },
		{ 0.40f, FVector(35, 25, -28), FVector(20, -15, -6), 0 },
		{ 0.80f, FVector(27, 27, -28), FVector(23, -17, -8), -0.1f },
		{ 0.92f, FVector(37, 25, -27), FVector(19, -17, -6), 0 },
		{ 1.00f, FVector(64, 17, -27), FVector(14, -15, -4), 0 } });
	const FCurves& Now = bBounce ? Bounce : Dig;
	return { FVector(Now.Place[0].Eval(Phase), Now.Place[1].Eval(Phase), Now.Place[2].Eval(Phase)), FVector(Now.Turn[0].Eval(Phase), Now.Turn[1].Eval(Phase), Now.Turn[2].Eval(Phase)), Now.Nod.Eval(Phase) };
}

UKraterTool::UKraterTool()
{
	struct FModel : ConstructorHelpers::FObjectFinder<UStaticMesh>
	{
		explicit FModel(const TCHAR* Name) : FObjectFinder(*FString::Printf(TEXT("/Game/Krater/Tools/%s.%s"), Name, Name)) {}
	};
	static FModel Shovel(TEXT("SM_Shovel")), SteelShovel(TEXT("SM_SteelShovel")), Drill(TEXT("SM_Drill")), DeepDrill(TEXT("SM_DeepDrill")), Cutter(TEXT("SM_Cutter")), DeepCutter(TEXT("SM_DeepCutter"));
	static FModel Auger(TEXT("SM_DrillBit")), Ring(TEXT("SM_CutterRing"));
	Shovels = { Shovel.Object, SteelShovel.Object };
	Drills = { Drill.Object, DeepDrill.Object };
	Cutters = { Cutter.Object, DeepCutter.Object };
	DrillBit = Auger.Object;
	CutterRing = Ring.Object;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Soil(TEXT("/Game/Krater/Machines/SM_SoilClod.SM_SoilClod"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> SoilPaint(TEXT("/Game/Krater/Effects/M_Grit.M_Grit"));
	ClodModel = Soil.Object;
	Grit = SoilPaint.Object;
}

void UKraterTool::Hold(int32 NewLevel, bool bNewSeen)
{
	if (NewLevel == Level && bNewSeen == bSeen)
	{
		return;
	}
	Level = NewLevel;
	bSeen = bNewSeen;
	for (USceneComponent* Part : Parts)
	{
		Part->DestroyComponent();
	}
	Parts.Reset();
	Bit = NewObject<USceneComponent>(GetOwner());
	Bit->SetupAttachment(this);
	Bit->RegisterComponent();
	Parts.Add(Bit);
	if (!Beam) // from the start, so that it is ready when the first cutter is bought
	{
		Beam = NewObject<UKraterBeam>(GetOwner());
		Beam->SetupAttachment(this);
		Beam->RegisterComponent();
	}

	const auto Add = [this](USceneComponent* Parent, UStaticMesh* Model)
	{
		UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(GetOwner());
		Part->SetupAttachment(Parent);
		Part->SetStaticMesh(Model);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCastShadow(bSeen);
		Part->SetHiddenInGame(bHiddenInGame);
		Part->SetFirstPersonPrimitiveType(bSeen ? EFirstPersonPrimitiveType::None : EFirstPersonPrimitiveType::FirstPerson);
		Part->RegisterComponent();
		Parts.Add(Part);
		return Part;
	};
	const auto Tint = [](UStaticMeshComponent* Part, const FColor& Colour, float Glow) { Part->SetMaterial(1, UKraterShapes::Paint(Part, Colour, Glow, 0.35f)); }; // the second material of a model is for the game to colour

	if (Level < FirstDrill)
	{
		Add(this, Shovels[Level - 1]);
		Clod = Add(this, ClodModel);
		ClodPaint = UMaterialInstanceDynamic::Create(Grit, this);
		Clod->SetMaterial(0, ClodPaint);
		return;
	}
	if (Level < FirstBeam)
	{
		const int32 Step = Level - FirstDrill;
		const TCHAR* const Points[] = { TEXT("c9d0d8"), TEXT("3fd8cc"), TEXT("9a55e0"), TEXT("ff4fb8") };
		Tint(Add(this, Drills[Step / 2]), FColor::FromHex(Step ? Points[Step] : TEXT("ff9a1e")), 1.5f); // the gauge on its back
		Bit->SetRelativeLocation(FVector(28, 0, 0));
		Bit->SetRelativeScale3D(FVector(1 + Step * 0.08)); // a bigger bit with each level
		Tint(Add(Bit, DrillBit), FColor::FromHex(Points[Step]), Step == 3 ? 1.2f : 0.f);
		return;
	}
	const int32 Step = Level - FirstBeam;
	const TCHAR* const Beams[] = { TEXT("ff5a4a"), TEXT("5ad8ff"), TEXT("b48aff"), TEXT("ff7af0") };
	const FColor Light = FColor::FromHex(Beams[Step]);
	Tint(Add(this, Cutters[Step / 2]), Light, 1.5f);
	Bit->SetRelativeLocation(FVector(26, 0, 0));
	for (int32 N = 0; N <= Step; N++) // a ring more with each level
	{
		UStaticMeshComponent* Ring = Add(Bit, CutterRing);
		Ring->SetRelativeLocationAndRotation(FVector(N * 6.5, 0, 0), FRotator(0, 0, N * 28));
		Ring->SetRelativeScale3D(FVector(1 - N * 0.106));
		Tint(Ring, Light, 1.5f);
	}
	Beam->Dress(Step);
}

FTransform UKraterTool::GetHandle(int32 Hand) const
{
	struct FHandle { FVector Place, Ahead, Along; };
	static const FHandle Shovel[2] = { { FVector(4, 0, 0), FVector(0.25, 0.94, -0.22), FVector(-1, 0, 0) }, { FVector(-48.5, 0, 0), FVector(0.63, 0, -0.78), FVector(0, 1, 0) } }; // the shaft, and the bar at its end
	static const FHandle Drill[2] = { { FVector(20.5, -14, 5.5), FVector(0.81, 0.25, 0.54), FVector(0, -0.94, 0.34) }, { FVector(-24.6, 0, -0.5), FVector(0.94, -0.29, -0.16), FVector(0, -0.25, -1) } }; // the bar on its side, and the loop at its back
	static const FHandle Cutter[2] = { { FVector(14.3, 0, -10.8), FVector(0.49, 0.87, 0.1), FVector(0.21, 0, -0.98) }, Drill[1] }; // the bar under it
	const FHandle& Now = (IsShovel(Level) ? Shovel : Level < FirstBeam ? Drill : Cutter)[Hand];
	return FTransform(FRotationMatrix::MakeFromXY(Now.Ahead, Now.Along).ToQuat(), Now.Place) * GetRelativeTransform();
}

FKraterHum UKraterTool::Hum(int32 Level, float Run, float Strain)
{
	if (IsShovel(Level))
	{
		return {};
	}
	if (Level < FirstBeam) // the motor climbs as it picks up speed, and labours in hard rock
	{
		return { EKraterSound::Drill, Run, (0.5f + 0.5f * Run) * (0.88f + 0.07f * (Level - FirstDrill)) * (1 - 0.16f * Strain), Run * (0.35f + 0.65f * Strain) };
	}
	constexpr EKraterSound Beams[] = { EKraterSound::Laser, EKraterSound::Ion, EKraterSound::Gravity, EKraterSound::Singularity };
	return { Beams[FMath::Min(Level - FirstBeam, int32(UE_ARRAY_COUNT(Beams)) - 1)], Run, 0.7f + 0.3f * Run, 0 };
}

void UKraterTool::Work(const FKraterWork& Now, float DeltaSeconds)
{
	Time += DeltaSeconds;
	const bool bAtWork = Now.bCutting && (Now.Phase < 1 || (bSeen && Now.bGoingOn)); // word of the next stroke of somebody else may be a little late
	if (Level < FirstDrill)
	{
		const bool bSwings = bAtWork && (Now.bGoingOn || Now.Phase < (Now.bBounce ? 0.4f : 0.72f)); // the last one ends with the throw
		Busy = FMath::FInterpConstantTo(Busy, bSwings ? 1.f : 0.f, DeltaSeconds, bSwings ? 18.f : 5.f);
		const FKraterPose Pose = FKraterPose::Swing(Now.Phase, Now.bBounce);
		const float Share = FMath::SmoothStep(0.f, 1.f, Busy);
		const FVector Turn = FMath::Lerp(RestTurn, Pose.Turn, Share);
		SetRelativeRotation(FRotator(Turn.X, Turn.Y, Turn.Z));
		SetRelativeLocation(FMath::Lerp(RestPlace, Pose.Place, Share * (bSeen ? Arm : 1)) + (bSeen ? InHands : FVector::ZeroVector));
		Nod = FRotator(Pose.Nod * Share, 0, 0);

		const bool bFull = bAtWork && !Now.bBounce && Now.Phase > Loaded;
		Clod->SetVisibility(bFull);
		if (bFull)
		{
			ClodPaint->SetVectorParameterValue(TEXT("Tint"), Now.Soil);
			const FVector Blade = GetRelativeTransform().TransformPosition(OnBlade);
			if (Now.Phase < Throws)
			{
				Thrown = Blade;
			}
			const float Since = FMath::Max(0.f, Now.Phase - Throws);
			const FVector Place = Thrown + FVector(-30, 170, 45) * Since - FVector(0, 0, 160) * Since * Since; // out of the view, to the side of the bag
			Clod->SetRelativeLocationAndRotation(GetRelativeTransform().InverseTransformPosition(Place), FRotator(Since * 500, 40, Since * 300));
			Clod->SetRelativeScale3D(FVector(0.20, 0.17, 0.11) * FMath::Min(1.f, (Now.Phase - Loaded) / 0.12f));
		}
		return;
	}
	Run = FMath::FInterpTo(Run, bAtWork ? 1.f : 0.f, DeltaSeconds, 9.f);
	const float Kick = bAtWork ? FMath::Exp(-Now.Phase * 5) : 0; // with every bite
	if (Level < FirstBeam) // leans in, grinds round, and is shaken by hard rock
	{
		const float Shake = Run * (0.22f + 0.55f * Now.Strain);
		SetRelativeLocation(FVector(56 + 11 * Run - 4.5f * Kick + Shake * FMath::Sin(Time * 113), 27 - 3 * Run + 1.3f * Run * FMath::Sin(Time * 5.3f) + Shake * FMath::Sin(Time * 71), -27 + 1.5f * Run + Run * FMath::Cos(Time * 4.1f) + Shake * FMath::Sin(Time * 93)));
		SetRelativeRotation(FRotator(11 - 3.5f * Run + 1.6f * Kick, -14 + 2 * Run + 0.8f * Run * FMath::Sin(Time * 5.3f), Run * (3 * FMath::Sin(Time * 3.7f) - 4 * Kick)));
		Nod = FRotator(0.22f * Kick * (0.5f + Now.Strain), 0.05f * Shake * FMath::Sin(Time * 71), 0.12f * Shake * FMath::Sin(Time * 57));
	}
	else // pushed back by its own beam
	{
		SetRelativeLocation(FVector(56 - 2 * Run - 3.5f * Kick, 27 + 0.5f * Run * FMath::Sin(Time * 2.9f), -27 + 0.6f * Kick + 0.4f * Run * FMath::Sin(Time * 3.7f)));
		SetRelativeRotation(FRotator(11 + 1.4f * Kick, -14 + 0.5f * Run * FMath::Sin(Time * 2.3f), 1.5f * Run * FMath::Sin(Time * 2.1f)));
		Nod = FRotator(0.12f * Kick, 0, 0);
	}
	Bit->AddLocalRotation(FRotator(0, 0, FMath::Min(1500 * Run * DeltaSeconds, 170.f)));
	if (Beam)
	{
		Beam->Fire(bAtWork && Level >= FirstBeam, GetComponentTransform().TransformPosition(FVector(55, 0, 0)), Now.Target, DeltaSeconds);
	}
}
