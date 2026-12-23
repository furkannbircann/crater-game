#include "KraterTool.h"
#include "KraterShapes.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

UKraterTool::UKraterTool()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Worn(TEXT("/Game/Krater/Tools/SM_Shovel.SM_Shovel"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Steel(TEXT("/Game/Krater/Tools/SM_SteelShovel.SM_SteelShovel"));
	Shovels = { Worn.Object, Steel.Object };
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
	Beam = nullptr;

	using S = FKraterShape;
	const auto InHand = [this](UStaticMeshComponent* Part)
	{
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCastShadow(false);
		Part->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
		Parts.Add(Part);
		return Part;
	};
	const auto Add = [InHand](USceneComponent* Parent, const S& Shape) { return InHand(UKraterShapes::Add(Parent, Shape)); };
	const FColor Dark = FColor::FromHex("4a3a44"), Black = FColor::FromHex("2b2027"), Orange = FColor::FromHex("ff8a2b"), Steel = FColor::FromHex("8d97a3");

	if (Level < FirstDrill)
	{
		UStaticMeshComponent* Shovel = NewObject<UStaticMeshComponent>(GetOwner());
		Shovel->SetupAttachment(this);
		Shovel->SetStaticMesh(Shovels[Level - 1]);
		InHand(Shovel)->RegisterComponent();
		return;
	}
	Add(this, { S::Box, { 0.05, 0.045, 0.16 }, Black, { -0.08, 0, -0.12 }, { -12, 0, 0 } }); // the grip
	if (Level < FirstBeam)
	{
		const int32 Step = Level - FirstDrill;
		const double Big = 1 + Step * 0.12;
		const TCHAR* const Points[] = { TEXT("c9d0d8"), TEXT("6fe8dc"), TEXT("c78bea"), TEXT("ff9ad8") };
		const FColor Point = FColor::FromHex(Points[Step]);
		Add(this, { S::Box, { 0.32, 0.15 * Big, 0.16 * Big }, Step > 1 ? FColor::FromHex("5b3a70") : Orange, { 0.04, 0, 0 } });
		Add(this, { S::Box, { 0.23, 0.165 * Big, 0.045 }, Black, { 0.04, 0, 0.09 * Big } });
		Add(this, { S::Cylinder, { 0.19 * Big, 0.19 * Big, 0.09 }, Dark, { 0.24, 0, 0 }, { 90, 0, 0 } });
		Bit->SetRelativeLocation(FVector(28, 0, 0));
		Add(Bit, { S::Cone, { 0.15 * Big, 0.15 * Big, 0.34 * Big }, Point, { 0.17 * Big, 0, 0 }, { -90, 0, 0 }, Step == 3 ? 0.6f : 0.f });
		for (int32 N = 0; N < 4; N++)
		{
			Add(Bit, { S::Box, { 0.03, (0.17 - N * 0.036) * Big, 0.022 }, FColor::FromHex("f2f4f6"), { (0.04 + N * 0.07) * Big, 0, 0 }, { 0, 0, N * 50.0 } });
		}
		return;
	}
	const int32 Step = Level - FirstBeam;
	const TCHAR* const Bodies[] = { TEXT("e8e2ee"), TEXT("d5ecf2"), TEXT("3b3350"), TEXT("2a1c33") };
	const TCHAR* const Beams[] = { TEXT("ff5a4a"), TEXT("5ad8ff"), TEXT("b48aff"), TEXT("ff7af0") };
	const FColor Light = FColor::FromHex(Beams[Step]);
	Add(this, { S::Box, { 0.34, 0.11, 0.105 }, FColor::FromHex(Bodies[Step]), { 0.04, 0, 0 } });
	Add(this, { S::Box, { 0.24, 0.118, 0.03 }, Orange, { 0.04, 0, 0.06 } });
	Add(this, { S::Cylinder, { 0.09, 0.09, 0.28 }, Black, { 0.33, 0, 0 }, { 90, 0, 0 } });
	Add(this, { S::Box, { 0.2, 0.122, 0.03 }, Light, { 0.04, 0, 0.005 }, FRotator::ZeroRotator, 1.5f });
	Add(this, { S::Cone, { 0.07, 0.07, 0.1 }, Light, { 0.51, 0, 0 }, { -90, 0, 0 }, 3.f });
	Bit->SetRelativeLocation(FVector(23, 0, 0));
	for (int32 N = 0; N <= Step; N++) // a collar more with each level, each with its lights
	{
		const double Wide = 0.17 - N * 0.018, Along = 0.03 + N * 0.065;
		Add(Bit, { S::Cylinder, { Wide, Wide, 0.022 }, Steel, { Along, 0, 0 }, { 90, 0, 0 } });
		Add(Bit, { S::Box, { 0.026, Wide + 0.02, 0.03 }, Light, { Along, 0, 0 }, { 0, 0, N * 45.0 }, 2.f });
	}
	Beam = Add(this, { S::Cylinder, { 0.01, 0.01, 1 }, Light, FVector::ZeroVector, FRotator::ZeroRotator, 8.f });
	Beam->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::None);
	Beam->SetUsingAbsoluteLocation(true);
	Beam->SetUsingAbsoluteRotation(true);
	Beam->SetUsingAbsoluteScale(true);
	Beam->SetVisibility(false);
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
	SetRelativeRotation(FRotator(13, -17, 0));
	SetRelativeLocation(FVector(64 + 5 * Run, 33 + Shake * FMath::Sin(Time * 71), -36 + Shake * FMath::Sin(Time * 93)));
	Bit->AddLocalRotation(FRotator(0, 0, FMath::Min(1500 * Run * DeltaSeconds, 170.f)));
	if (Beam)
	{
		Beam->SetVisibility(bCutting);
		const FVector From = GetComponentTransform().TransformPosition(FVector(55, 0, 0)), Way = Target - From;
		const double Wide = 0.018 + 0.006 * (Level - FirstBeam) + 0.006 * FMath::Sin(Time * 60);
		Beam->SetWorldLocationAndRotation(From + Way / 2, FRotationMatrix::MakeFromZ(Way).ToQuat());
		Beam->SetWorldScale3D(FVector(Wide, Wide, Way.Size() / 100));
	}
}
