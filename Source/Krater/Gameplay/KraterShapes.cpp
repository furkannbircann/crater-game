#include "KraterShapes.h"
#include "KraterField.h"
#include "Components/BoxComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "UObject/ConstructorHelpers.h"

UKraterShapes::UKraterShapes()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Default(TEXT("/InterchangeAssets/gltf/MaterialInstances/MI_Default_Opaque.MI_Default_Opaque"));
	Forms = { Cube.Object, Cylinder.Object };
	Lit = Default.Object;
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Blend(TEXT("/InterchangeAssets/gltf/MaterialInstances/MI_Default_Blend.MI_Default_Blend"));
	SeeThrough = Blend.Object;
}

UMaterialInterface* UKraterShapes::Paint(UObject* Owner, const FColor& Colour, float Glow, float Roughness, float Opacity)
{
	const FLinearColor Linear = FLinearColor::FromSRGBColor(Colour).CopyWithNewOpacity(Opacity);
	UMaterialInstanceDynamic* Paint = UMaterialInstanceDynamic::Create(Opacity < 1 ? GetDefault<UKraterShapes>()->SeeThrough : GetDefault<UKraterShapes>()->Lit, Owner);
	Paint->SetVectorParameterValue(TEXT("BaseColorFactor"), Linear);
	Paint->SetVectorParameterValue(TEXT("EmissiveFactor"), Linear);
	Paint->SetScalarParameterValue(TEXT("EmissiveStrength"), Glow);
	Paint->SetScalarParameterValue(TEXT("RoughnessFactor"), Roughness);
	Paint->SetScalarParameterValue(TEXT("MetallicFactor"), 0.f);
	return Paint;
}

UStaticMeshComponent* UKraterShapes::Add(USceneComponent* Parent, const FKraterShape& Shape)
{
	UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(Parent->GetOwner());
	Part->SetupAttachment(Parent);
	Part->SetStaticMesh(GetForm(Shape.Form));
	Part->SetMaterial(0, Paint(Part, Shape.Colour, Shape.Glow, 0.7f));
	Part->SetRelativeLocationAndRotation(Shape.Place * 100, Shape.Turn);
	Part->SetRelativeScale3D(Shape.Size); // the engine's shapes are one metre across
	Part->RegisterComponent();
	return Part;
}

void UKraterShapes::Fill(UStaticMeshComponent* Mound, double Share, const FVector2D& Bottom, const FVector2D& Brim)
{
	const FVector2D At = FMath::Lerp(Bottom, Brim, FMath::Min(1.0, Share));
	Mound->SetVisibility(Share > 0);
	Mound->SetRelativeScale3D(FVector(At.X, At.X, At.X * 1.1));
	FVector Place = Mound->GetRelativeLocation();
	Place.Z = At.Y * 100;
	Mound->SetRelativeLocation(Place);
}

void UKraterShapes::AddWalls(AActor* Owner, TConstArrayView<FBox> Walls, USceneComponent* Part)
{
	for (int32 N = 0; N < Walls.Num(); N++)
	{
		UBoxComponent* Wall = Owner->CreateDefaultSubobject<UBoxComponent>(*FString::Printf(TEXT("%sWall%d"), Part ? *Part->GetName() : TEXT(""), N));
		Wall->SetupAttachment(Part ? Part : Owner->GetRootComponent());
		Wall->SetRelativeLocation(Walls[N].GetCenter() * 100);
		Wall->SetBoxExtent(Walls[N].GetExtent() * 100);
		Wall->SetCollisionProfileName(TEXT("BlockAll"));
	}
}

UStaticMeshComponent* UKraterShapes::AddShowpiece(AActor* Owner, UStaticMesh* Model, const FVector& Place, const FVector& LampPlace, const FRotator& LampTurn, float Strength, float Reach)
{
	UStaticMeshComponent* Piece = Owner->CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Showpiece"));
	Piece->SetupAttachment(Owner->GetRootComponent());
	Piece->SetStaticMesh(Model);
	Piece->SetRelativeLocation(Place);
	Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	USpotLightComponent* Lamp = Owner->CreateDefaultSubobject<USpotLightComponent>(TEXT("ShowpieceLamp"));
	Lamp->SetupAttachment(Piece);
	Lamp->SetRelativeLocationAndRotation(LampPlace, LampTurn);
	Lamp->SetInnerConeAngle(30.f);
	Lamp->SetOuterConeAngle(62.f);
	Lamp->SetIntensityUnits(ELightUnits::Candelas);
	Lamp->SetIntensity(Strength);
	Lamp->SetLightColor(FLinearColor(1.f, 0.8f, 0.52f));
	Lamp->SetAttenuationRadius(Reach);
	Lamp->SetCastShadows(false);
	return Piece;
}

void FKraterSketch::Show(AActor* Owner, bool bCanStand, const FKraterField& Field, const FVector& Middle, double Radius)
{
	const int32 PostCount = Radius > 0 ? 16 : 0;
	if (Paints.IsEmpty())
	{
		Owner->SetActorEnableCollision(false);
		Paints = { UKraterShapes::Paint(Owner, FColor::FromHex("2ff0a0"), 0.5f, 0.6f, 0.35f), UKraterShapes::Paint(Owner, FColor::FromHex("ff4030"), 0.5f, 0.6f, 0.35f) };
		for (int32 N = 0; N < PostCount; N++)
		{
			UStaticMeshComponent* Post = UKraterShapes::Add(Owner->GetRootComponent(), { FKraterShape::Box, FVector(0.12, 0.12, 0.7) });
			Post->SetUsingAbsoluteLocation(true);
			Post->SetUsingAbsoluteRotation(true);
			Post->SetUsingAbsoluteScale(true);
			Posts.Add(Post);
		}
	}
	Owner->ForEachComponent<UStaticMeshComponent>(false, [this, bCanStand](UStaticMeshComponent* Part)
	{
		Part->SetCastShadow(false);
		for (int32 N = 0; N < Part->GetNumMaterials(); N++)
		{
			Part->SetMaterial(N, Paints[bCanStand ? 0 : 1]);
		}
	});
	for (int32 N = 0; N < PostCount; N++)
	{
		const FVector2D P = FVector2D(Middle) + FVector2D(Radius, 0).GetRotated(N * 360.0 / PostCount);
		Posts[N]->SetWorldLocation(FVector(P, Field.TopAt(P.X, P.Y, Middle.Z + 1) + 0.3) * 100);
	}
}

namespace
{
	/** Makes a mesh of its description, for this run of the game alone. */
	UStaticMesh* MakeMesh(UObject* Owner, const FMeshDescription& Description)
	{
		UStaticMesh* Mesh = NewObject<UStaticMesh>(Owner);
		// Fast runtime builds skip the editor's texture streaming analysis.
		Mesh->GetStaticMaterials().AddDefaulted_GetRef().UVChannelData = FMeshUVChannelInfo(1.f);
		UStaticMesh::FBuildMeshDescriptionsParams Params;
		Params.bFastBuild = true;
		Params.bMarkPackageDirty = false;
		Params.bCommitMeshDescription = false;
		Mesh->BuildFromMeshDescriptions({ &Description }, Params);
		return Mesh;
	}
}

UStaticMesh* UKraterShapes::MakeArc(UObject* Owner, double Inner, double Outer, double Turn, double Low, double High, int32 Steps)
{
	FMeshDescription Description;
	FStaticMeshAttributes Attributes(Description);
	Attributes.Register();
	const FPolygonGroupID Group = Description.CreatePolygonGroup();
	struct FCorner { FVector Place, Out; FVector2f Sheet; };
	const auto Face = [&](const FCorner& A, const FCorner& B, const FCorner& C, const FCorner& D) // four corners that go round it, either way
	{
		const bool bTurned = (FVector::CrossProduct(C.Place - A.Place, B.Place - A.Place) | A.Out) < 0;
		const FCorner* Corners[2][3] = { { &A, bTurned ? &C : &B, bTurned ? &B : &C }, { &A, bTurned ? &D : &C, bTurned ? &C : &D } };
		for (const auto& Half : Corners)
		{
			FVertexInstanceID Made[3];
			for (int32 N = 0; N < 3; N++)
			{
				const FVertexID Vertex = Description.CreateVertex();
				Attributes.GetVertexPositions()[Vertex] = FVector3f(Half[N]->Place * 100);
				Made[N] = Description.CreateVertexInstance(Vertex);
				Attributes.GetVertexInstanceNormals()[Made[N]] = FVector3f(Half[N]->Out);
				Attributes.GetVertexInstanceTangents()[Made[N]] = FVector3f((B.Place - A.Place).GetSafeNormal());
				Attributes.GetVertexInstanceBinormalSigns()[Made[N]] = 1;
				Attributes.GetVertexInstanceUVs().Set(Made[N], 0, Half[N]->Sheet);
			}
			Description.CreateTriangle(Group, Made);
		}
	};
	const auto At = [](double Angle, double Radius, double Height) { return FVector(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, Height); };
	const double Middle = (Inner + Outer) / 2, Wide = Outer - Inner, Tall = High - Low;
	for (int32 N = 0; N < Steps; N++)
	{
		const double A = Turn * N / Steps, B = Turn * (N + 1) / Steps;
		for (const double Side : { 1.0, -1.0 })
		{
			const double R = Side > 0 ? Outer : Inner, Z = Side > 0 ? High : Low;
			Face({ At(A, R, Low), At(A, Side, 0), FVector2f(A * R, 0) }, { At(B, R, Low), At(B, Side, 0), FVector2f(B * R, 0) }, { At(B, R, High), At(B, Side, 0), FVector2f(B * R, Tall) }, { At(A, R, High), At(A, Side, 0), FVector2f(A * R, Tall) });
			const FVector Out(0, 0, Side);
			Face({ At(A, Inner, Z), Out, FVector2f(A * Middle, 0) }, { At(B, Inner, Z), Out, FVector2f(B * Middle, 0) }, { At(B, Outer, Z), Out, FVector2f(B * Middle, Wide) }, { At(A, Outer, Z), Out, FVector2f(A * Middle, Wide) });
		}
	}
	for (const double Side : { -1.0, 1.0 })
	{
		const double Angle = Side < 0 ? 0 : Turn;
		const FVector Out = At(Angle + UE_DOUBLE_HALF_PI, Side, 0);
		Face({ At(Angle, Inner, Low), Out, FVector2f(0, 0) }, { At(Angle, Outer, Low), Out, FVector2f(Wide, 0) }, { At(Angle, Outer, High), Out, FVector2f(Wide, Tall) }, { At(Angle, Inner, High), Out, FVector2f(0, Tall) });
	}
	return MakeMesh(Owner, Description);
}

UStaticMesh* UKraterShapes::MakePainted(UObject* Owner, TConstArrayView<FVector> Places, TConstArrayView<FVector2f> Sheet, TConstArrayView<int32> Corners)
{
	FMeshDescription Description;
	FStaticMeshAttributes Attributes(Description);
	Attributes.Register();
	const FPolygonGroupID Group = Description.CreatePolygonGroup();
	Description.ReserveNewVertices(Places.Num());
	Description.ReserveNewVertexInstances(Places.Num());
	Description.ReserveNewTriangles(Corners.Num() / 3);
	for (int32 N = 0; N < Places.Num(); N++)
	{
		const FVertexID Vertex = Description.CreateVertex();
		Attributes.GetVertexPositions()[Vertex] = FVector3f(Places[N]);
		const FVertexInstanceID Made = Description.CreateVertexInstance(Vertex);
		Attributes.GetVertexInstanceNormals()[Made] = FVector3f::UpVector; // no light falls on it
		Attributes.GetVertexInstanceTangents()[Made] = FVector3f::ForwardVector;
		Attributes.GetVertexInstanceBinormalSigns()[Made] = 1;
		Attributes.GetVertexInstanceUVs().Set(Made, 0, Sheet[N]);
	}
	for (int32 N = 0; N + 2 < Corners.Num(); N += 3)
	{
		Description.CreateTriangle(Group, { FVertexInstanceID(Corners[N]), FVertexInstanceID(Corners[N + 1]), FVertexInstanceID(Corners[N + 2]) });
	}
	return MakeMesh(Owner, Description);
}

UStaticMesh* UKraterShapes::MakeCrystal(UObject* Owner)
{
	struct FSpike { FRotator Lean; double Length, Width; };
	static const FSpike Spikes[] = { { { 4, 0, 6 }, 52, 13 }, { { 48, 20, 0 }, 40, 9 }, { { 40, 140, 0 }, 36, 8 }, { { 52, 255, 0 }, 33, 9 }, { { 150, 80, 0 }, 28, 9 }, { { 120, 310, 0 }, 30, 8 } };

	FMeshDescription Description;
	FStaticMeshAttributes Attributes(Description);
	Attributes.Register();
	const FPolygonGroupID Group = Description.CreatePolygonGroup();
	const auto Face = [&](const FVector& Inside, const FVector& A, FVector B, FVector C)
	{
		FVector Normal = FVector::CrossProduct(C - A, B - A).GetSafeNormal();
		if ((Normal | (A - Inside)) < 0)
		{
			Swap(B, C);
			Normal = -Normal;
		}
		FVertexInstanceID Corners[3];
		const FVector Points[3] = { A, B, C };
		for (int32 N = 0; N < 3; N++)
		{
			const FVertexID Vertex = Description.CreateVertex();
			Attributes.GetVertexPositions()[Vertex] = FVector3f(Points[N]);
			Corners[N] = Description.CreateVertexInstance(Vertex);
			Attributes.GetVertexInstanceNormals()[Corners[N]] = FVector3f(Normal);
			Attributes.GetVertexInstanceTangents()[Corners[N]] = FVector3f((B - A).GetSafeNormal());
			Attributes.GetVertexInstanceBinormalSigns()[Corners[N]] = 1;
			Attributes.GetVertexInstanceUVs().Set(Corners[N], 0, FVector2f::ZeroVector);
		}
		Description.CreateTriangle(Group, Corners);
	};
	for (const FSpike& Spike : Spikes)
	{
		const FQuat Lean = (FQuat(FVector::UpVector, FMath::DegreesToRadians(Spike.Lean.Yaw)) * FQuat(FVector::RightVector, FMath::DegreesToRadians(Spike.Lean.Pitch)));
		const auto At = [&](int32 Side, double Share, double Height)
		{
			const double Turn = Side * UE_DOUBLE_PI / 3;
			return Lean.RotateVector(FVector(FMath::Cos(Turn) * Spike.Width * Share, FMath::Sin(Turn) * Spike.Width * Share, Height * Spike.Length));
		};
		const FVector Tip = Lean.RotateVector(FVector(0, 0, Spike.Length)), Middle = Tip * 0.4;
		for (int32 Side = 0; Side < 6; Side++)
		{
			const FVector A = At(Side, 0.75, -0.1), B = At(Side + 1, 0.75, -0.1), C = At(Side, 1, 0.62), D = At(Side + 1, 1, 0.62);
			Face(Middle, A, B, C);
			Face(Middle, B, D, C);
			Face(Middle, C, D, Tip);
		}
	}

	return MakeMesh(Owner, Description);
}
