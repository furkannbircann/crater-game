#include "KraterGround.h"
#include "KraterDust.h"
#include "KraterLumps.h"
#include "KraterMoonPlace.h"
#include "KraterShapes.h"
#include "KraterTuning.h"
#include "Krater.h"
#include "Async/ParallelFor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "TextureResource.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr double GrainMetres = 2; // the soil's grain repeats after this far

	/** The colours of each layer and of the bands in it. */
	struct FPaint { FLinearColor Base, Band; double Frequency, Sharpness; };
	constexpr int32 WallPaint = 7;
	const FPaint Paints[] = {
		{ { .47f, .085f, .042f }, { .62f, .155f, .068f }, 2.3, .35 }, // dust
		{ { .66f, .33f, .055f }, { .86f, .50f, .13f }, 1.9, .2 },     // clay
		{ { .10f, .20f, .32f }, { .19f, .33f, .46f }, 1.35, .1 },     // blue rock
		{ { .135f, .045f, .23f }, { .27f, .09f, .40f }, 1.7, .08 },   // basalt
		{ { .022f, .12f, .105f }, { .07f, .30f, .24f }, 1.2, .06 },   // meteor iron
		{ { .17f, .012f, .075f }, { .52f, .05f, .22f }, 1.5, .05 },   // void glass
		{ { .035f, .025f, .045f }, { .056f, .04f, .072f }, 2.3, .35 }, // bedrock
		{ { .50f, .13f, .09f }, { .72f, .30f, .12f }, 1.1, .35 },     // the crater's walls
	};

	/** One for each EKraterCrystal. */
	const TCHAR* const CrystalColours[EKraterCrystal::Count] = { TEXT("0fcdb9"), TEXT("ffbe1f"), TEXT("ff9fe0"), TEXT("dfe9ff"), TEXT("8dff6b") };

	/** Makes a texture with every smaller size of it, or the far walls shimmer. */
	UTexture2D* MakeTexture(TArray<FLinearColor> Texels, int32 Width, int32 Tall, bool bColour)
	{
		UTexture2D* Texture = UTexture2D::CreateTransient(Width, Tall, PF_B8G8R8A8);
		Texture->SRGB = bColour;
		Texture->CompressionSettings = bColour ? TC_Default : TC_Normalmap;
		Texture->NeverStream = true;
		Texture->Filter = TF_Trilinear;
		FTexturePlatformData* Data = Texture->GetPlatformData();
		for (int32 W = Width, H = Tall, Level = 0;; Level++)
		{
			if (Level > 0)
			{
				const int32 HalfW = FMath::Max(1, W / 2), HalfH = FMath::Max(1, H / 2);
				TArray<FLinearColor> Smaller;
				Smaller.SetNumUninitialized(HalfW * HalfH);
				for (int32 Y = 0; Y < HalfH; Y++)
				{
					for (int32 X = 0; X < HalfW; X++)
					{
						const int32 X1 = FMath::Min(W - 1, X * 2 + 1), Y1 = FMath::Min(H - 1, Y * 2 + 1);
						Smaller[Y * HalfW + X] = (Texels[Y * 2 * W + X * 2] + Texels[Y * 2 * W + X1] + Texels[Y1 * W + X * 2] + Texels[Y1 * W + X1]) * 0.25f;
					}
				}
				Texels = MoveTemp(Smaller);
				W = HalfW;
				H = HalfH;
				Data->Mips.Add(new FTexture2DMipMap(W, H));
				Data->Mips[Level].BulkData.Lock(LOCK_READ_WRITE);
				Data->Mips[Level].BulkData.Realloc(W * H * sizeof(FColor));
				Data->Mips[Level].BulkData.Unlock();
			}
			FColor* Out = static_cast<FColor*>(Data->Mips[Level].BulkData.Lock(LOCK_READ_WRITE));
			for (int32 N = 0; N < W * H; N++)
			{
				Out[N] = Texels[N].ToFColor(bColour);
			}
			Data->Mips[Level].BulkData.Unlock();
			if (W == 1 && H == 1)
			{
				break;
			}
		}
		Texture->UpdateResource();
		return Texture;
	}

	/** The soil's grain: lumps and grit in five sizes, as a repeating texture of slopes. */
	UTexture2D* PaintGrain()
	{
		constexpr int32 Size = 512;
		FRandomStream Random(2);
		TArray<double> Height;
		Height.Init(0, Size * Size);
		for (int32 Lumps = 8; Lumps <= 128; Lumps *= 2)
		{
			TArray<double> Knots;
			for (int32 N = 0; N < Lumps * Lumps; N++)
			{
				Knots.Add(Random.FRand());
			}
			for (int32 Y = 0; Y < Size; Y++)
			{
				for (int32 X = 0; X < Size; X++)
				{
					const double U = double(X) * Lumps / Size, V = double(Y) * Lumps / Size;
					const int32 I = int32(U), J = int32(V), I1 = (I + 1) % Lumps, J1 = (J + 1) % Lumps;
					const double A = FMath::SmoothStep(0.0, 1.0, U - I), B = FMath::SmoothStep(0.0, 1.0, V - J);
					Height[Y * Size + X] += FMath::Lerp(FMath::Lerp(Knots[J * Lumps + I], Knots[J * Lumps + I1], A), FMath::Lerp(Knots[J1 * Lumps + I], Knots[J1 * Lumps + I1], A), B) / Lumps;
				}
			}
		}
		TArray<FLinearColor> Texels;
		for (int32 Y = 0; Y < Size; Y++)
		{
			for (int32 X = 0; X < Size; X++)
			{
				const auto At = [&](int32 I, int32 J) { return Height[(Y + J + Size) % Size * Size + (X + I + Size) % Size]; };
				const FVector Slope = FVector(At(-1, 0) - At(1, 0), At(0, -1) - At(0, 1), 2.0 / Size / 0.35).GetSafeNormal();
				Texels.Add(FLinearColor(Slope.X * 0.5 + 0.5, Slope.Y * 0.5 + 0.5, Slope.Z * 0.5 + 0.5));
			}
		}
		return MakeTexture(MoveTemp(Texels), Size, Size, false);
	}

	/** Small stones with dust between them, as a repeating texture: their slopes, and how high they are. */
	UTexture2D* PaintGrit()
	{
		constexpr int32 Size = 512;
		FRandomStream Random(3);
		TArray<float> Height;
		Height.Init(0, Size * Size);
		const auto At = [&Height](int32 X, int32 Y) -> float& { return Height[(Y + Size) % Size * Size + (X + Size) % Size]; };
		for (const int32 Crumbs : { 32, 64, 128 }) // the dust itself, which is crumbly
		{
			TArray<float> Knots;
			for (int32 N = 0; N < Crumbs * Crumbs; N++)
			{
				Knots.Add(Random.FRand());
			}
			for (int32 Y = 0; Y < Size; Y++)
			{
				for (int32 X = 0; X < Size; X++)
				{
					const float U = float(X) * Crumbs / Size, V = float(Y) * Crumbs / Size;
					const int32 I = int32(U), J = int32(V), I1 = (I + 1) % Crumbs, J1 = (J + 1) % Crumbs;
					At(X, Y) += 0.15f * FMath::Lerp(FMath::Lerp(Knots[J * Crumbs + I], Knots[J * Crumbs + I1], U - I), FMath::Lerp(Knots[J1 * Crumbs + I], Knots[J1 * Crumbs + I1], U - I), V - J);
				}
			}
		}
		for (int32 N = 0; N < 620; N++) // many small ones and a few big ones, each a dome that is longer than wide
		{
			const float Wide = 2 + 11 * FMath::Pow(Random.FRand(), 6.f), Long = Wide * Random.FRandRange(1.f, 1.7f), Tall = Random.FRandRange(0.35f, 0.7f) + 0.02f * Wide, Turn = Random.FRandRange(0.f, UE_PI);
			const int32 MidX = Random.RandHelper(Size), MidY = Random.RandHelper(Size), Reach = FMath::CeilToInt32(Long);
			for (int32 Y = -Reach; Y <= Reach; Y++)
			{
				for (int32 X = -Reach; X <= Reach; X++)
				{
					const float Along = (X * FMath::Cos(Turn) + Y * FMath::Sin(Turn)) / Long, Across = (Y * FMath::Cos(Turn) - X * FMath::Sin(Turn)) / Wide, Off = Along * Along + Across * Across;
					if (Off < 1)
					{
						float& Here = At(MidX + X, MidY + Y);
						Here = FMath::Max(Here, FMath::Min(1.f, Tall * FMath::Sqrt(1 - Off) + 0.08f));
					}
				}
			}
		}
		TArray<FLinearColor> Texels;
		for (int32 Y = 0; Y < Size; Y++)
		{
			for (int32 X = 0; X < Size; X++)
			{
				const FVector2f Slope(FMath::Clamp((At(X - 1, Y) - At(X + 1, Y)) * 1.6f, -1.f, 1.f), FMath::Clamp((At(X, Y - 1) - At(X, Y + 1)) * 1.6f, -1.f, 1.f));
				Texels.Add(FLinearColor(Slope.X * 0.5f + 0.5f, Slope.Y * 0.5f + 0.5f, At(X, Y)));
			}
		}
		return MakeTexture(MoveTemp(Texels), Size, Size, true);
	}
}

/** The strata: coloured bands by height, the brief's signature look, painted into a tall texture. Those of a ball lie round its middle. */
UTexture2D* AKraterGround::PaintLayers() const
{
	constexpr int32 Width = 64, Tall = 4096;
	FRandomStream Random(1);
	TArray<FLinearColor> Texels;
	Texels.SetNumUninitialized(Width * Tall);
	for (int32 Y = 0; Y < Tall; Y++)
	{
		const double Share = (Y + 0.5) / Tall, Far = Share * FKraterField::BallPaint;
		const FLinearColor Colour = !Field.IsBall() ? GetStrata(FMath::Lerp(FKraterField::PaintTop, FKraterField::PaintBottom, Share))
			: GetStrata(Far < FKraterField::Heart ? int32(EKraterLayer::Bedrock) : Field.ShellAt(Far), Far, Far > FKraterField::Ball - 1.2 ? 0.25 : 1);
		const double Dent = Field.IsBall() && Far > FKraterField::Ball - 1.3 ? FMath::Lerp(0.42, 1.25, FMath::SmoothStep(FKraterField::Ball - 1.0, FKraterField::Ball + 0.3, Far)) : 1; // dark in the craters and light on their rims, or they are lost on so round a ground
		const FLinearColor Row = Colour * float(Dent) * Random.FRandRange(0.96f, 1.04f);
		for (int32 X = 0; X < Width; X++)
		{
			Texels[Y * Width + X] = Row;
		}
	}
	return MakeTexture(MoveTemp(Texels), Width, Tall, true);
}

AKraterGround* AKraterGround::InCamp(const UObject& Context)
{
	for (TActorIterator<AKraterGround> It(Context.GetWorld()); It; ++It)
	{
		if (!It->bOnMoon)
		{
			return *It;
		}
	}
	return nullptr;
}

AKraterGround::AKraterGround()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Lumps = CreateDefaultSubobject<UKraterLumps>(TEXT("Lumps"));
	Lumps->SetupAttachment(RootComponent);
	Dust = CreateDefaultSubobject<UKraterDust>(TEXT("Dust"));
	Dust->SetupAttachment(RootComponent);
	Dust->IsSolid = [this](const FVector& Place) { return Field.Sample(ToField(Place)) > 0; };
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Lit(TEXT("/Game/Krater/Effects/M_GritSoil.M_GritSoil"));
	BaseMaterial = Lit.Object;
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Mountain(TEXT("/Game/Krater/Effects/M_MountainSoil.M_MountainSoil"));
	MountainMaterial = Mountain.Object;
}

void AKraterGround::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	if (!Field.IsMade() && !bOnMoon) // or a save was put back already
	{
		Field.Reset(*GetDefault<UKraterTuning>());
	}
}

void AKraterGround::BeginPlay()
{
	Super::BeginPlay();
	if (Field.IsMade())
	{
		Renew();
	}
}

void AKraterGround::Renew(bool bSlowly)
{
	if (!HasActorBegunPlay() && !IsActorBeginningPlay())
	{
		return; // that draws it
	}
	const double Start = FPlatformTime::Seconds();
	if (bReady) // it is drawn already, as another ground
	{
		for (const TPair<int32, TObjectPtr<UStaticMeshComponent>>& Crystal : CrystalsShown)
		{
			Crystal.Value->DestroyComponent();
		}
		CrystalsShown.Reset();
		if (Field.IsBall()) // whose layers may be others
		{
			CastChecked<UMaterialInstanceDynamic>(GroundMaterial)->SetTextureParameterValue(TEXT("Layers"), PaintLayers());
		}
		Redraw(true);
		ShowCrystals(FBox(FVector(-FKraterField::Half), FVector(FKraterField::Half)));
		return;
	}
	UTexture2D* const Bands = PaintLayers();
	UTexture* Grain = nullptr, * Grit = nullptr;
	const AKraterGround* Pit = bOnMoon ? InCamp(*this) : nullptr;
	if (!Pit || !Pit->GroundMaterial || !Pit->GroundMaterial->GetTextureParameterValue(TEXT("Grain"), Grain) || !Pit->GroundMaterial->GetTextureParameterValue(TEXT("Grit"), Grit))
	{
		Grain = PaintGrain();
		Grit = PaintGrit();
	}
	const auto Paint = [&](UMaterialInterface* Base)
	{
		Base->EnsureIsComplete(); // or the editor would draw a grey crater, while it still readies the shaders
		UMaterialInstanceDynamic* Painted = UMaterialInstanceDynamic::Create(Base, this);
		Painted->SetTextureParameterValue(TEXT("Layers"), Bands);
		Painted->SetTextureParameterValue(TEXT("Grain"), Grain);
		Painted->SetTextureParameterValue(TEXT("Grit"), Grit);
		Painted->SetScalarParameterValue(TEXT("Fleck"), 0.7f);
		Painted->SetScalarParameterValue(TEXT("Steep"), 1.5f);
		return Painted;
	};
	UMaterialInterface* Base = BaseMaterial;
	if (!Field.IsBall())
	{
		if (auto* Soil = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Krater/Effects/M_StrataSoil.M_StrataSoil"))) { Base = Soil; }
	}
	GroundMaterial = Paint(Base);
	if (!Field.IsBall())
	{
		const auto& Depths = GetDefault<UKraterTuning>()->LayerDepth;
		auto* Soil = CastChecked<UMaterialInstanceDynamic>(GroundMaterial);
		for (int32 I = 0; I < EKraterLayer::Bedrock; ++I)
		{
			const double Depth = I < Depths.Num() ? Depths[I] : FKraterField::BedDepth;
			Soil->SetScalarParameterValue(*FString::Printf(TEXT("Boundary%d"), I),
				(FKraterField::PaintTop + Depth) / (FKraterField::PaintTop - FKraterField::PaintBottom));
		}
	}

	Meshes.SetNum(FKraterField::NumChunks);
	bReady = bSlowly;
	if (!bSlowly)
	{
		Redraw();
	}
	if (!Field.IsBall())
	{
		BuildCrater(Paint(MountainMaterial));
	}
	CrystalMesh = UKraterShapes::MakeCrystal(this);
	for (const TCHAR* Colour : CrystalColours)
	{
		CrystalPaints.Add(UKraterShapes::Paint(this, FColor::FromHex(Colour), 0.45f, 0.2f));
	}
	ShowCrystals(FBox(FVector(-FKraterField::Half), FVector(FKraterField::Half)));
	bReady = true;
	UE_LOG(LogKrater, Display, TEXT("Ground ready in %.0f ms"), (FPlatformTime::Seconds() - Start) * 1000);
}

bool AKraterGround::Restore(const TArray<uint8>& Packed, TConstArrayView<FKraterChange> Since)
{
	Field.Reset(*GetDefault<UKraterTuning>());
	Restored++;
	const bool bWhole = Field.Unpack(Packed) && Field.IsBall() == bOnMoon;
	if (!bWhole && bOnMoon)
	{
		Field = FKraterField();
		return false;
	}
	for (int32 N = 0; bWhole && N < Since.Num(); N++)
	{
		if (Since[N].bOnMoon == bOnMoon)
		{
			Field.Follow(Since[N]);
		}
	}
	Renew();
	return bWhole;
}

FKraterBiteResult AKraterGround::Dig(const FKraterBite& Bite, bool bSolidAtOnce)
{
	const FKraterBiteResult Result = Field.Dig(Bite);
	Redraw(bSolidAtOnce);
	ShowCrystals(Result);
	if (Result.Changed.IsValid || !Result.Crystals.IsEmpty())
	{
		OnChanged.Broadcast({ Bite, false, bOnMoon });
	}
	return Result;
}

void AKraterGround::Follow(TConstArrayView<FKraterChange> Changes)
{
	TArray<FKraterBiteResult> Results;
	for (const FKraterChange& Change : Changes)
	{
		if (Change.bOnMoon != bOnMoon || !Field.IsMade())
		{
			continue;
		}
		const FVector& Place = Change.Where.Center;
		const FVector Out = GetSlope(Place); // before the bite changes it
		const FKraterBiteResult& Result = Results.Add_GetRef(Field.Follow(Change));
		if (Result.Volume > 0.03)
		{
			Scatter(GetActorTransform().TransformPosition(Place * 100), Out, Place, 0.5 * FMath::Min(1.0, Result.Volume * 5));
		}
	}
	Redraw();
	for (const FKraterBiteResult& Result : Results)
	{
		ShowCrystals(Result);
	}
}

void AKraterGround::ShowCrystals(const FKraterBiteResult& Result)
{
	for (const int32 N : Result.Crystals)
	{
		TObjectPtr<UStaticMeshComponent> Crystal;
		if (CrystalsShown.RemoveAndCopyValue(N, Crystal))
		{
			Crystal->DestroyComponent();
		}
	}
	if (Result.Changed.IsValid)
	{
		ShowCrystals(Result.Changed.ExpandBy(1));
	}
}

void AKraterGround::Loosen(const FKraterBite& Where)
{
	Field.Follow({ Where, true });
	Redraw();
	OnChanged.Broadcast({ Where, true, bOnMoon });
}

FLinearColor AKraterGround::GetCrystalColour(int32 Kind)
{
	return FLinearColor::FromSRGBColor(FColor::FromHex(CrystalColours[Kind]));
}

FTransform AKraterGround::GetCrystalPose(int32 Crystal) const
{
	FRandomStream Random(Crystal);
	const float Pitch = Random.FRandRange(-25.f, 25.f), Yaw = Random.FRandRange(0.f, 360.f), Roll = Random.FRandRange(-25.f, 25.f);
	return FTransform(FRotator(Pitch, Yaw, Roll), Field.GetCrystals()[Crystal].Place * 100, FVector(Random.FRandRange(0.85f, 1.45f)));
}

void AKraterGround::ShowCrystals(const FBox& Space)
{
	const TArray<FKraterCrystal>& Crystals = Field.GetCrystals();
	for (int32 N = 0; N < Crystals.Num(); N++)
	{
		const FKraterCrystal& Crystal = Crystals[N];
		if (Crystal.bDug || !Space.IsInside(Crystal.Place) || CrystalsShown.Contains(N) || Field.Sample(Crystal.Place) > 0.8)
		{
			continue;
		}
		UStaticMeshComponent* Mesh = NewObject<UStaticMeshComponent>(this);
		Mesh->SetupAttachment(RootComponent);
		Mesh->SetStaticMesh(CrystalMesh);
		Mesh->SetMaterial(0, CrystalPaints[Crystal.Kind]);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetRelativeTransform(GetCrystalPose(N));
		Mesh->RegisterComponent();
		CrystalsShown.Add(N, Mesh);
	}
}

bool AKraterGround::Aim(const FVector& From, const FVector& Direction, float ReachMetres, FVector& OutHit) const
{
	return Field.Ray(ToField(From), Direction, ReachMetres, OutHit);
}

void AKraterGround::Scatter(const FVector& World, const FVector& Away, const FVector& Place, float Amount)
{
	const int32 Layer = Field.LayerAt(Place);
	Dust->Spray.Burst(World, Away, GetPaint(Layer), Amount, GetPull(Place), bOnMoon ? INDEX_NONE : Layer);
	if (!bOnMoon && Layer == EKraterLayer::MeteorIron && Amount > .1f)
	{
		if (!Sparks)
		{
			Sparks = NewObject<UKraterDust>(this);
			Sparks->bSparks = true;
			Sparks->SetupAttachment(RootComponent);
			Sparks->RegisterComponent();
		}
		for (int32 I = 0; I < 3; ++I)
		{
			Sparks->Spray.Add({ World + Away * 8, Away * 175 + FMath::VRand() * 120, FLinearColor(5, 1.6f, .22f), 2, .6f, 1, .24f });
		}
	}
}

FVector AKraterGround::GetPull(const FVector& Place) const
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	return bOnMoon ? FKraterMoonPlace::Up(GetActorLocation() + Place * 100) * FKraterSpray::Falls * Tune.MoonGravity / Tune.Gravity : FVector(0, 0, FKraterSpray::Falls);
}

FLinearColor AKraterGround::GetPaint(int32 Layer)
{
	return Paints[Layer].Base;
}

FLinearColor AKraterGround::GetStrata(double Height)
{
	const TArray<float>& Depths = GetDefault<UKraterTuning>()->LayerDepth;
	int32 Layer = Height > 3 ? WallPaint : EKraterLayer::Dust;
	for (int32 N = 0; N < Depths.Num() && Height < -Depths[N]; N++)
	{
		Layer = N + 1;
	}
	if (Height < -FKraterField::BedDepth)
	{
		Layer = EKraterLayer::Bedrock;
	}
	return GetStrata(Layer, Height, Height > -1.6 && Height < 3 ? 0.25 : 1); // the open floor stays calm: flat ground would show the bands as wood grain
}

FLinearColor AKraterGround::GetStrata(int32 Layer, double Height, double Calm)
{
	const FPaint& Paint = Paints[Layer];
	const double Turn = Height * Paint.Frequency * 0.5, Band = FMath::Floor(Turn), Within = Turn - Band;
	const double Chance = FMath::Frac(FMath::Abs(FMath::Sin(Band * 12.9898 + Layer * 78.233) * 43758.5453)); // each band its own strength
	const double Strength = FMath::SmoothStep(0.0, Paint.Sharpness, Within) * (1 - FMath::SmoothStep(1 - Paint.Sharpness, 1.0, Within)) * (Chance > 0.3 ? 0.75 : 0.15) * Calm;
	return FMath::Lerp(Paint.Base, Paint.Band, float(Strength));
}

UProceduralMeshComponent* AKraterGround::AddMesh()
{
	UProceduralMeshComponent* Mesh = NewObject<UProceduralMeshComponent>(this);
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetupAttachment(RootComponent);
	Mesh->SetCollisionProfileName(TEXT("BlockAll"));
	Mesh->SetCanEverAffectNavigation(false);
	// The first ground must be solid before anyone lands on it; later cuts can wait a frame or two for their collision
	Mesh->bUseAsyncCooking = bReady;
	Mesh->SetMaterial(0, GroundMaterial);
	Mesh->RegisterComponent();
	return Mesh;
}

void AKraterGround::Show(UProceduralMeshComponent* Mesh, const FKraterChunkMesh& Surface, const FVector& Middle) const
{
	// Each triangle takes its grain from the side it faces most, so walls do not smear it. Vertices between two sides are doubled.
	FKraterChunkMesh Laid;
	TArray<FVector2D> Grain;
	TArray<FProcMeshTangent> Tangents;
	TArray<FColor> Looseness;
	TArray<int32> Copies;
	Copies.Init(INDEX_NONE, Surface.Vertices.Num() * 3);
	const FVector Near = (Middle / GrainMetres).GridSnap(1); // the mesh keeps few digits of a texture position
	for (int32 T = 0; T < Surface.Triangles.Num(); T += 3)
	{
		const FVector Facing = (Surface.Normals[Surface.Triangles[T]] + Surface.Normals[Surface.Triangles[T + 1]] + Surface.Normals[Surface.Triangles[T + 2]]).GetAbs();
		const int32 Side = Facing.Z >= FMath::Max(Facing.X, Facing.Y) ? 2 : Facing.X > Facing.Y ? 0 : 1;
		for (int32 N = T; N < T + 3; N++)
		{
			const int32 From = Surface.Triangles[N];
			int32& Copy = Copies[From * 3 + Side];
			if (Copy == INDEX_NONE)
			{
				const FVector P = Surface.Vertices[From] / (GrainMetres * 100) - Near, Up = Surface.Normals[From];
				const FVector Along = Side == 0 ? FVector::RightVector : FVector::ForwardVector;
				Copy = Laid.Vertices.Add(Surface.Vertices[From]);
				Laid.Normals.Add(Up);
				Laid.UVs.Add(Surface.UVs[From]);
				Looseness.Add(FColor(Surface.Loose.IsEmpty() ? 0 : uint8(Surface.Loose[From] * 255), 0, 0));
				Grain.Add(Side == 2 ? FVector2D(P.X, P.Y) : FVector2D(Side == 0 ? P.Y : P.X, P.Z));
				Tangents.Add(FProcMeshTangent((Along - Up * (Along | Up)).GetSafeNormal(), false));
			}
			Laid.Triangles.Add(Copy);
		}
	}
	Mesh->CreateMeshSection(0, Laid.Vertices, Laid.Triangles, Laid.Normals, Laid.UVs, Grain, {}, {}, Looseness, Tangents, true);
}

void AKraterGround::Redraw(bool bSolidAtOnce, int32 Most)
{
	const TArray<int32> Chunks = Field.TakeDirty(Most);
	if (Chunks.IsEmpty())
	{
		return;
	}
	const double Start = FPlatformTime::Seconds();
	TArray<FKraterChunkMesh> Built;
	Built.SetNum(Chunks.Num());
	ParallelFor(Chunks.Num(), [&](int32 N) { Field.BuildChunk(Chunks[N], Built[N]); });

	for (int32 N = 0; N < Chunks.Num(); N++)
	{
		TObjectPtr<UProceduralMeshComponent>& Mesh = Meshes[Chunks[N]];
		if (Built[N].Triangles.IsEmpty())
		{
			if (Mesh)
			{
				Mesh->ClearAllMeshSections();
			}
			continue;
		}
		if (!Mesh)
		{
			Mesh = AddMesh();
		}
		Mesh->bUseAsyncCooking = bReady && !bSolidAtOnce;
		Show(Mesh, Built[N], FKraterField::MiddleOf(Chunks[N]));
	}
	LastRedrawChunks = bReady ? Chunks.Num() : 0;
	LastRedrawMs = bReady ? (FPlatformTime::Seconds() - Start) * 1000 : 0;
}

/** The crater floor and walls around the claim: never dug, so it is drawn once. */
void AKraterGround::BuildCrater(UMaterialInterface* Paint)
{
	TArray<double> Lines;
	for (double X = FKraterField::Rim; X < FKraterField::FlatTo + 98; X += X < FKraterField::FlatTo - 2 ? 4 : X < FKraterField::FlatTo + 54 ? 2 : 6)
	{
		Lines.Add(X);
		Lines.Add(-X);
	}
	for (double X = -24; X <= 24; X += 4)
	{
		Lines.Add(X);
	}
	Lines.Sort();

	FKraterChunkMesh Crater;
	const int32 Count = Lines.Num();
	for (const double Y : Lines)
	{
		for (const double X : Lines)
		{
			const FVector P(X, Y, FKraterField::CraterHeight(X, Y));
			constexpr double E = 0.5;
			Crater.Vertices.Add(P * 100);
			Crater.UVs.Add(FKraterField::PaintUV(P));
			Crater.Normals.Add(FVector(FKraterField::CraterHeight(X - E, Y) - FKraterField::CraterHeight(X + E, Y),
				FKraterField::CraterHeight(X, Y - E) - FKraterField::CraterHeight(X, Y + E), 2 * E).GetSafeNormal());
		}
	}
	for (int32 J = 0; J + 1 < Count; J++)
	{
		for (int32 I = 0; I + 1 < Count; I++)
		{
			const bool bClaim = Lines[I] >= -FKraterField::Rim && Lines[I + 1] <= FKraterField::Rim && Lines[J] >= -FKraterField::Rim && Lines[J + 1] <= FKraterField::Rim;
			if (!bClaim)
			{
				const int32 A = I + Count * J;
				Crater.Triangles.Append({ A, A + Count, A + 1, A + 1, A + Count, A + Count + 1 });
			}
		}
	}
	UProceduralMeshComponent* Mesh = AddMesh();
	Mesh->SetMaterial(0, Paint);
	Show(Mesh, Crater, FVector::ZeroVector);
}
