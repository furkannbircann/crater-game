#include "KraterBeam.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

TConstArrayView<FKraterBeamLook> FKraterBeamLook::All()
{
	static const FKraterBeamLook Looks[] = {
		// a hot thread that sprays sparks
		{ .Colour = FColor(0xff, 0x1c, 0x0c), .Heart = FColor(0xff, 0xc8, 0xa8), .Core = 1.3, .Halo = 6, .Sparks = 24, .Lamp = 4 },
		// lightning
		{ .Colour = FColor(0x10, 0xa8, 0xff), .Heart = FColor(0xe6, 0xfb, 0xff), .Core = 1.1, .Halo = 6, .Arcs = 3, .Width = 9, .Sparks = 8, .Lamp = 4 },
		// coils that lift the ground
		{ .Colour = FColor(0x6a, 0x1c, 0xff), .Heart = FColor(0xd8, 0xbc, 0xff), .Core = 0.7, .Halo = 9, .Coils = 3, .Width = 7, .Rings = 4, .Sparks = 14, .Lamp = 8 },
		// a hole that swallows it
		{ .Colour = FColor(0xff, 0x24, 0xb4), .Heart = FColor::Black, .Core = 3, .Halo = 11, .Arcs = 1, .Coils = 2, .Width = 11, .Sparks = 20, .Hole = 13, .Lamp = 9 },
	};
	return Looks;
}

FKraterBeamLook FKraterBeamLook::Orbit()
{
	return { .Colour = FColor(0xff, 0x8c, 0x12), .Heart = FColor(0xff, 0xf3, 0xd0), .Core = 15, .Halo = 60, .Width = 185, .Rings = 9, .Lamp = 90, .Scale = 6, .Pace = 0.13 };
}

/** A number from 0 to 1 that is always the same for the same three. */
static double Chance(int32 A, int32 B, int32 C)
{
	return MurmurFinalize32(HashCombineFast(HashCombineFast(MurmurFinalize32(A + 1), MurmurFinalize32(B + 101)), MurmurFinalize32(C + 10007))) / 4294967296.0;
}

void FKraterBeamLook::Trace(const FVector& From, const FVector& To, double Time, TArray<FKraterStroke>& Out) const
{
	Out.Reset();
	const double Long = FVector::Dist(From, To);
	if (Long < 1)
	{
		return;
	}
	const FMatrix Frame = FRotationMatrix::MakeFromX(To - From);
	const FVector Ahead = Frame.GetUnitAxis(EAxis::X), Side = Frame.GetUnitAxis(EAxis::Y), Up = Frame.GetUnitAxis(EAxis::Z);
	const auto Round = [&](double Angle) { return Side * FMath::Cos(Angle) + Up * FMath::Sin(Angle); };
	const auto At = [&](double Along, double Angle, double Far) { return FMath::Lerp(From, To, Along) + Round(Angle) * Far; };
	const auto Open = [](double Along) { return FMath::Sqrt(FMath::Max(0.0, FMath::Sin(Along * UE_DOUBLE_PI))); }; // closed at the lens and in the ground
	const auto Ring = [&](const FVector& Middle, const FVector& X, const FVector& Y, double Far, int32 Sides, double Turn, double Radius)
	{
		for (int32 K = 0; K < Sides; K++)
		{
			const double A = (K + 0.0) / Sides * UE_DOUBLE_TWO_PI + Turn, B = (K + 1.0) / Sides * UE_DOUBLE_TWO_PI + Turn;
			Out.Add({ Middle + (X * FMath::Cos(A) + Y * FMath::Sin(A)) * Far, Middle + (X * FMath::Cos(B) + Y * FMath::Sin(B)) * Far, Radius * (0.35 + 0.65 * K / Sides) }); // thinner towards one end, so that it is seen to turn
		}
	};

	const int32 Flash = FMath::FloorToInt32(FMath::Fmod(Time, 1000.0) * 22); // new lightning so many times a second
	constexpr int32 Knots = 13, Crawls = 5, CrawlKnots = 3, CoilParts = 34;
	for (int32 N = 0; N < Arcs; N++)
	{
		FVector Last = From;
		for (int32 K = 1; K <= Knots; K++)
		{
			const double Along = double(K) / Knots;
			const FVector Next = At(Along, Chance(Flash, N, K) * UE_DOUBLE_TWO_PI, K == Knots ? 0 : Width * (0.35 + 0.65 * Chance(Flash, N, K + 50)) * Open(Along));
			Out.Add({ Last, Next, 0.6 * Scale });
			Last = Next;
		}
	}
	for (int32 N = 0; Arcs > 0 && N < Crawls; N++) // and on over the ground
	{
		FVector Last = To;
		double Angle = (N + Chance(Flash, N, 200)) / Crawls * UE_DOUBLE_TWO_PI;
		for (int32 K = 1; K <= CrawlKnots; K++)
		{
			Angle += (Chance(Flash, N, 210 + K) - 0.5) * 1.8;
			const FVector Next = Last + Round(Angle) * (6 + 9 * Chance(Flash, N, 220 + K)) * Scale - Ahead * 5 * Scale * Chance(Flash, N, 230 + K);
			Out.Add({ Last, Next, (0.65 - 0.13 * K) * Scale });
			Last = Next;
		}
	}
	for (int32 N = 0; N < Coils; N++)
	{
		const auto Strand = [&](double Along) { return At(Along, double(N) / Coils * UE_DOUBLE_TWO_PI + Along * Long / 11 - Time * 13, Width * Open(Along) * (0.86 + 0.14 * FMath::Sin(Time * 9 + Along * 8))); };
		for (int32 K = 0; K < CoilParts; K++)
		{
			Out.Add({ Strand(double(K) / CoilParts), Strand((K + 1.0) / CoilParts), 0.6 });
		}
	}
	for (int32 N = 0; N < Rings; N++)
	{
		const double Along = 1 - FMath::Frac(double(N) / Rings + Time * 1.5 * Pace);
		Ring(FMath::Lerp(From, To, Along), Side, Up, (3 + Width * 1.5) * Open(Along), Scale > 1 ? 30 : 14, Time * 6 * Pace, 0.7 * Scale);
	}
	if (Hole > 0) // the disc leans, and its three rings turn at speeds of their own
	{
		const FVector Lean = (Up * 0.94 - Ahead * 0.34).GetSafeNormal(), Flat = (Ahead * 0.94 + Up * 0.34).GetSafeNormal() * 0.45;
		for (int32 N = 0; N < 3; N++)
		{
			Ring(To, Side, (Lean * 0.30 + Flat).GetSafeNormal(), Hole * (1.35 + 0.28 * N), 18, Time * (11 - 3 * N), 1.0 - 0.2 * N);
		}
	}
	for (int32 N = 0; N < Sparks; N++)
	{
		const double Life = Time * Pace * (Rings > 0 ? 1.4 : 2.9) + double(N) / Sparks, Age = FMath::Frac(Life);
		const int32 Turn = FMath::FloorToInt32(FMath::Fmod(Life, 100000.0));
		const double Angle = Chance(N, Turn, 1) * UE_DOUBLE_TWO_PI, Luck = Chance(N, Turn, 2);
		const auto Place = [&](double When)
		{
			if (Rings > 0) // chips drift up the beam
			{
				return At(1 - When, Angle + When * 5, (3 + Width * (0.8 + Luck)) * Open(1 - When));
			}
			if (Hole > 0) // into the hole
			{
				return To + (Round(Angle + When * 2.4) * (0.75 + 0.25 * Luck) - Ahead * (0.2 + 0.5 * Luck)) * Hole * 4.2 * (1 - When);
			}
			return To + (Round(Angle) * (0.35 + 0.65 * Luck) - Ahead * (0.5 + 0.5 * Chance(N, Turn, 3))) * 48 * When - FVector(0, 0, 38 * When * When);
		};
		const double Tail = Rings > 0 ? 0.015 : Hole > 0 ? 0.13 : 0.16;
		Out.Add({ Place(FMath::Max(0.0, Age - Tail)), Place(Age), Rings > 0 ? (0.9 + 0.8 * Luck) * Scale : 0.85 * (Hole > 0 ? 0.4 + Age : 1.1 - Age) });
	}
	checkSlow(Out.Num() <= MostStrokes);
}

UKraterBeam::UKraterBeam()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone.Cone"));
	Point = Cone.Object;
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Bright(TEXT("/Game/Krater/Effects/M_BeamSolid.M_BeamSolid"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Soft(TEXT("/Game/Krater/Effects/M_BeamGlow.M_BeamGlow"));
	Rod = Cylinder.Object;
	Ball = Sphere.Object;
	Solid = Bright.Object;
	Glow = Soft.Object;
}

void UKraterBeam::BeginPlay()
{
	Super::BeginPlay();
	Solid->EnsureIsComplete(); // or the editor would draw the first beam grey, while it still readies the shaders
	Glow->EnsureIsComplete();
}

/** Puts a piece in the world by itself: it follows the beam, not the hand. */
template <class T>
static T* Free(T* Piece, USceneComponent* Parent)
{
	Piece->SetupAttachment(Parent);
	Piece->SetUsingAbsoluteLocation(true);
	Piece->SetUsingAbsoluteRotation(true);
	Piece->SetUsingAbsoluteScale(true);
	Piece->SetVisibility(false);
	return Piece;
}

UStaticMeshComponent* UKraterBeam::AddPiece(UStaticMesh* Mesh, UMaterialInterface* Material)
{
	UStaticMeshComponent* Piece = Free(NewObject<UStaticMeshComponent>(GetOwner()), this);
	Piece->SetStaticMesh(Mesh);
	Piece->SetMaterial(0, Material);
	Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Piece->SetCastShadow(false);
	Piece->RegisterComponent();
	return Piece;
}

void UKraterBeam::Widen(UProceduralMeshComponent& Far) const
{
	constexpr int32 Sides = 24;
	TArray<FVector> Corners, Normals;
	TArray<int32> Triangles;
	for (int32 N = 0; N <= Sides; N++)
	{
		const double Turn = UE_DOUBLE_TWO_PI * N / Sides;
		const FVector Out(FMath::Cos(Turn), FMath::Sin(Turn), 0);
		Corners.Append({ Out * 50 * Spread - FVector(0, 0, 50), Out * 50 + FVector(0, 0, 50) });
		Normals.Append({ Out, Out });
		if (N < Sides)
		{
			const int32 A = 2 * N;
			Triangles.Append({ A, A + 1, A + 2, A + 2, A + 1, A + 3 });
		}
	}
	Far.CreateMeshSection(0, Corners, Triangles, Normals, {}, {}, {}, false);
}

void UKraterBeam::Dress(int32 Cutter)
{
	const TConstArrayView<FKraterBeamLook> All = FKraterBeamLook::All();
	Dress(All[FMath::Clamp(Cutter, 0, All.Num() - 1)]);
}

void UKraterBeam::Dress(const FKraterBeamLook& NewLook)
{
	Look = NewLook;
	if (!Core)
	{
		Core = AddPiece(Rod, Solid);
		Hole = AddPiece(Ball, Solid);
		Halo = AddPiece(Rod, Glow);
		CoreTail = AddPiece(Point, Solid);
		HaloTail = AddPiece(Point, Glow);
		Flare = AddPiece(Ball, Glow);
		Muzzle = AddPiece(Ball, Glow);
		Lines = Free(NewObject<UInstancedStaticMeshComponent>(GetOwner()), this);
		Lines->SetStaticMesh(Rod);
		Lines->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Lines->SetCastShadow(false);
		Lines->RegisterComponent();
		Places.Init(FTransform(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector), FKraterBeamLook::MostStrokes);
		Lines->AddInstances(Places, false);
		Lamp = Free(NewObject<UPointLightComponent>(GetOwner()), this);
		Lamp->SetIntensityUnits(ELightUnits::Candelas);
		Lamp->SetCastShadows(false);
		Lamp->RegisterComponent();
	}

	const FLinearColor Colour = FLinearColor::FromSRGBColor(Look.Colour), Heart = FLinearColor::FromSRGBColor(Look.Heart);
	const auto Paint = [this](UMeshComponent* Piece, UMaterialInterface* Base, bool bLong)
	{
		UMaterialInstanceDynamic* Paint = UMaterialInstanceDynamic::Create(Base, this);
		Paint->SetScalarParameterValue(TEXT("Long"), bLong ? 1.f : 0.f);
		Piece->SetMaterial(0, Paint);
		return Paint;
	};
	const auto Shine = [&](UMeshComponent* Piece, bool bLong, const FLinearColor& Middle, float Sharp)
	{
		UMaterialInstanceDynamic* Coat = Paint(Piece, Solid, bLong);
		Coat->SetVectorParameterValue(TEXT("Edge"), Colour * 2.5f);
		Coat->SetVectorParameterValue(TEXT("Middle"), Middle * 4);
		Coat->SetScalarParameterValue(TEXT("Sharp"), Sharp);
	};
	const auto Haze = [&](UMeshComponent* Piece, bool bLong, float Strength, float Soft)
	{
		UMaterialInstanceDynamic* Coat = Paint(Piece, Glow, bLong);
		Coat->SetVectorParameterValue(TEXT("Colour"), Colour * Strength);
		Coat->SetScalarParameterValue(TEXT("Soft"), Soft);
		Coat->SetScalarParameterValue(TEXT("Dim"), 0.45f);
		return Coat;
	};
	const bool bBlack = Look.Hole > 0;
	Shine(Core, true, Heart, bBlack ? 0.35f : 5.f);
	Shine(Hole, false, FLinearColor::Black, 0.35f);
	Shine(Lines, true, FMath::Lerp(Colour, FLinearColor::White, Look.Width > 0 ? 0.16f : 0.75f), 1.4f); // bare sparks are white-hot
	Shine(CoreTail, true, Heart, bBlack ? 0.35f : 5.f);
	HaloPaint = Haze(Halo, true, 1.1f, 2.2f);
	Haze(HaloTail, true, 1.1f, 2.2f);
	if (Look.Near > 0 && !CoreFar)
	{
		CoreFar = Free(NewObject<UProceduralMeshComponent>(GetOwner()), this);
		HaloFar = Free(NewObject<UProceduralMeshComponent>(GetOwner()), this);
		for (UProceduralMeshComponent* Far : { CoreFar.Get(), HaloFar.Get() })
		{
			Far->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Far->SetCastShadow(false);
			Far->RegisterComponent();
		}
	}
	if (CoreFar)
	{
		Shine(CoreFar, true, Heart, bBlack ? 0.35f : 5.f);
		Haze(HaloFar, true, 1.1f, 2.2f);
		Spread = 0;
	}
	HaloPaint->SetScalarParameterValue(TEXT("Speed"), Look.Rings > 0 ? -5.f : 7.f); // towards the lens when it pulls
	Haze(Flare, false, 2.2f, 2.6f);
	Haze(Muzzle, false, 1.6f, 2.6f);
	Lamp->SetLightColor(Colour);
	Lamp->SetAttenuationRadius(650 * Look.Scale);
}

void UKraterBeam::Fire(bool bOn, const FVector& From, const FVector& To, float DeltaSeconds, double Thin)
{
	if (!Core)
	{
		return;
	}
	Time += DeltaSeconds;
	Power = FMath::FInterpTo(Power, bOn ? 1.f : 0.f, DeltaSeconds, bOn ? 24.f : 13.f);
	if (bOn)
	{
		End = To;
	}
	const bool bSeen = Power > 0.04f && FVector::DistSquared(From, End) > 1;
	for (USceneComponent* Piece : { (USceneComponent*)Core, (USceneComponent*)Muzzle, (USceneComponent*)Lines, (USceneComponent*)Lamp })
	{
		Piece->SetVisibility(bSeen);
	}
	const bool bBlack = Look.Hole > 0; // haze in front of it would hide how black it is
	Hole->SetVisibility(bSeen && bBlack);
	Halo->SetVisibility(bSeen && !bBlack);
	Flare->SetVisibility(bSeen && !bBlack && !Look.bFades);
	CoreTail->SetVisibility(bSeen && Look.bFades);
	HaloTail->SetVisibility(bSeen && Look.bFades);
	if (CoreFar)
	{
		CoreFar->SetVisibility(bSeen && Look.Near > 0);
		HaloFar->SetVisibility(bSeen && Look.Near > 0);
	}
	Lines->SetVisibility(bSeen && !Look.IsPlain());
	if (!bSeen)
	{
		return;
	}

	const FVector Way = End - From;
	const FQuat Along = FRotationMatrix::MakeFromZ(Way).ToQuat();
	const double Beat = Power * (Look.IsPlain() ? 1 + 0.04 * FMath::Sin(Time * 2.3) : 1 + 0.10 * FMath::Sin(Time * 57) + 0.06 * FMath::Sin(Time * 91)); // light alone is calm, only what cuts trembles
	constexpr double Fades = 0.45; // the share of a fading beam that thins out
	const FVector Starts = Look.Near > 0 ? End - Way.GetClampedToMaxSize(Look.Near) : From, Stops = Look.bFades ? End - Way * Fades : End;
	const auto Between = [&](USceneComponent* Piece, const FVector& A, const FVector& B, double Radius) { Piece->SetWorldTransform(FTransform(Along, (A + B) / 2, FVector(Radius / 50, Radius / 50, FVector::Dist(A, B) / 100))); }; // the engine's shapes are a metre across
	const auto Lay = [&](USceneComponent* Rod, USceneComponent* Tail, double Radius)
	{
		Between(Rod, Starts, Stops, Radius);
		if (Look.bFades)
		{
			Between(Tail, Stops, End, Radius);
		}
	};
	const auto Set = [&](USceneComponent* Ball, const FVector& Place, double Radius) { Ball->SetWorldTransform(FTransform(Along, Place, FVector(Radius / 50))); };
	Lay(Core, CoreTail, Look.Core * Beat * Thin);
	Lay(Halo, HaloTail, Look.Halo * Beat * Thin);
	if (Look.Near > 0)
	{
		if (const double Now = FMath::Max(1.0, Way.Size() / Look.Near); FMath::Abs(Now - Spread) > 0.05 * Now) // not a cone with its point at the end: one that long, right before the eye, is drawn beside its place
		{
			Spread = Now;
			Widen(*CoreFar);
			Widen(*HaloFar);
		}
		Between(CoreFar, From, Starts, Look.Core * Beat * Thin);
		Between(HaloFar, From, Starts, Look.Halo * Beat * Thin);
	}
	HaloPaint->SetScalarParameterValue(TEXT("Waves"), Way.Size() / (38 * Look.Scale));
	Set(Flare, End, Look.Halo * Look.Flare * Beat);
	Set(Muzzle, From, Look.Halo * 0.9 * Beat);
	Set(Hole, End, FMath::Max(0.1, Look.Hole * Beat));
	Lamp->SetWorldLocation(End - Way.GetClampedToMaxSize(90 * Look.Scale) * 0.8); // off the ground, or it burns a white spot into it
	Lamp->SetIntensity(Look.bFades ? 0 : Look.Lamp * Beat);

	if (Look.IsPlain())
	{
		return;
	}
	Look.Trace(From, End, Time, Strokes);
	for (int32 N = 0; N < Places.Num(); N++)
	{
		if (N < Strokes.Num())
		{
			const FKraterStroke& Stroke = Strokes[N];
			const FVector Line = Stroke.B - Stroke.A;
			Places[N] = FTransform(FRotationMatrix::MakeFromZ(Line).ToQuat(), (Stroke.A + Stroke.B) / 2, FVector(Stroke.Radius * Power / 50, Stroke.Radius * Power / 50, (Line.Size() + Stroke.Radius) / 100));
		}
		else
		{
			Places[N].SetScale3D(FVector::ZeroVector);
		}
	}
	Lines->BatchUpdateInstancesTransforms(0, Places, true, true, true);
}
