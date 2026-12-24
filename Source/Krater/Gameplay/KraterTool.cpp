#include "KraterTool.h"
#include "KraterBeam.h"
#include "KraterShapes.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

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
}

void UKraterTool::Hold(int32 NewLevel)
{
	if (NewLevel == Level)
	{
		return;
	}
	Level = NewLevel;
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
		Part->SetCastShadow(false);
		Part->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
		Part->RegisterComponent();
		Parts.Add(Part);
		return Part;
	};
	const auto Tint = [](UStaticMeshComponent* Part, const FColor& Colour, float Glow) { Part->SetMaterial(1, UKraterShapes::Paint(Part, Colour, Glow, 0.35f)); }; // the second material of a model is for the game to colour

	if (Level < FirstDrill)
	{
		Add(this, Shovels[Level - 1]);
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

void UKraterTool::Work(float Stroke, bool bCutting, const FVector& Target, float DeltaSeconds)
{
	Time += DeltaSeconds;
	if (Level < FirstDrill) // the shovel drives forward as the bite lands and comes back before the next one
	{
		SetRelativeRotation(FRotator(20 - 30 * Stroke, -15 + 4 * Stroke, -6));
		SetRelativeLocation(FVector(36 + 26 * Stroke, 25 - 6 * Stroke, -28 + 2 * Stroke));
		return;
	}
	Run = FMath::FInterpTo(Run, bCutting ? 1.f : 0.f, DeltaSeconds, 9.f);
	const float Shake = Run * (Level < FirstBeam ? 0.35f : 0.1f);
	SetRelativeRotation(FRotator(11, -14, 0));
	SetRelativeLocation(FVector(56 + 5 * Run, 27 + Shake * FMath::Sin(Time * 71), -27 + Shake * FMath::Sin(Time * 93)));
	Bit->AddLocalRotation(FRotator(0, 0, FMath::Min(1500 * Run * DeltaSeconds, 170.f)));
	if (Beam)
	{
		Beam->Fire(bCutting && Level >= FirstBeam, GetComponentTransform().TransformPosition(FVector(55, 0, 0)), Target, DeltaSeconds);
	}
}
