#include "KraterBelt.h"
#include "KraterField.h"
#include "KraterFurnace.h"
#include "KraterGameState.h"
#include "KraterGround.h"
#include "KraterDust.h"
#include "KraterHoist.h"
#include "KraterHoistWork.h"
#include "KraterShapes.h"
#include "KraterSpeaker.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	enum EPart { RunPart, LegPart, TurnPart, ClimbPart, EndPart };

	// Where make_belt.py put things, in metres
	constexpr double ClimbFrom = 5, EndRoller = 1.2, EndLength = 1.3, RollerRadius = 0.058, FrameTop = 0.44, FrameHalf = 0.42;
	constexpr int32 ClodsInPile = 9;
	/** The rubber's pattern repeats after this many metres: as in M_Belt. */
	constexpr double Pattern = 16;

	double CornerNear(double Way)
	{
		return KraterRing::Half + KraterRing::Side * FMath::Max(0.0, FMath::RoundToDouble((Way - KraterRing::Half) / KraterRing::Side));
	}

	/** Draws one of a load's parts, the likelier the more there is of it. Luck is from 0 to 1. */
	int32 Pick(TConstArrayView<float> Shares, float Luck)
	{
		float Sum = 0;
		for (const float Share : Shares)
		{
			Sum += Share;
		}
		Luck *= Sum;
		for (int32 N = 0; N < Shares.Num(); N++)
		{
			Luck -= Shares[N];
			if (Luck < 0)
			{
				return N;
			}
		}
		return 0;
	}
}

AKraterBelt::AKraterBelt()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> RunModel(TEXT("/Game/Krater/Machines/SM_BeltRun.SM_BeltRun"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> LegModel(TEXT("/Game/Krater/Machines/SM_BeltLeg.SM_BeltLeg"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> TurnModel(TEXT("/Game/Krater/Machines/SM_BeltTurn.SM_BeltTurn"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ClimbModel(TEXT("/Game/Krater/Machines/SM_BeltClimb.SM_BeltClimb"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> EndModel(TEXT("/Game/Krater/Machines/SM_BeltEnd.SM_BeltEnd"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ClodModel(TEXT("/Game/Krater/Machines/SM_SoilClod.SM_SoilClod"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Rubber(TEXT("/Game/Krater/Effects/M_Belt.M_Belt"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Grit(TEXT("/Game/Krater/Effects/M_Grit.M_Grit"));
	Parts = { RunModel.Object, LegModel.Object, TurnModel.Object, ClimbModel.Object, EndModel.Object }; // as in EPart
	Clod = ClodModel.Object;
	RubberMaterial = Rubber.Object;
	ClodMaterial = Grit.Object;
	for (int32 Side = 0; Side < 2; Side++)
	{
		Models[Side].Speaker = CreateDefaultSubobject<UKraterSpeaker>(Side ? TEXT("Speaker1") : TEXT("Speaker0"));
		Models[Side].Speaker->SetupAttachment(RootComponent);
		Models[Side].Speaker->SetReach(2.5f, 28);
	}
}

void AKraterBelt::BeginPlay()
{
	Super::BeginPlay();
	Ground = AKraterGround::InCamp(*this);
	Furnace = Cast<AKraterFurnace>(UGameplayStatics::GetActorOfClass(this, AKraterFurnace::StaticClass()));
}

UStaticMeshComponent* AKraterBelt::AddPiece(FKraterBeltModel& Model, int32 Piece, const FVector& Place, const FVector& Ahead, bool bMirrored)
{
	UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
	Part->SetupAttachment(RootComponent);
	Part->SetStaticMesh(Parts[Piece]);
	Part->SetRelativeLocationAndRotation(FVector(Place.X, Place.Y, 0) * 100, FRotator(0, FMath::RadiansToDegrees(FMath::Atan2(Ahead.Y, Ahead.X)), 0));
	Part->SetRelativeScale3D(FVector(1, bMirrored ? -1 : 1, 1));
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->RegisterComponent();
	Model.Pieces.Add(Part);
	return Part;
}

void AKraterBelt::Build(int32 Side, double From, double To, TConstArrayView<double> Hoists)
{
	FKraterBeltModel& Model = Models[Side];
	for (UStaticMeshComponent* Piece : Model.Pieces)
	{
		Piece->DestroyComponent();
	}
	for (UBoxComponent* Wall : Model.Walls)
	{
		Wall->DestroyComponent();
	}
	Model.Pieces.Reset();
	Model.Walls.Reset();
	if (Model.Rubber)
	{
		Model.Rubber->ClearAllMeshSections();
	}
	if (To <= From)
	{
		return;
	}
	DrawRubber(Side, From, To);

	FVector Out;
	if (From <= 0)
	{
		const FVector Foot = FKraterBelts::At(Side, ClimbFrom, Out);
		UStaticMeshComponent* Climb = AddPiece(Model, ClimbPart, Foot, -Out, Side == 0); // the motor is on the pit's side of both
		Model.Lamp = Cast<UMaterialInstanceDynamic>(UKraterShapes::Paint(Climb, FColor::FromHex("3dff7a"), 6, 0.5f));
		Climb->SetMaterial(1, Model.Lamp);
	}
	const int32 First = FMath::RoundToInt32(FMath::Max(ClimbFrom, From)), Last = FMath::RoundToInt32(To);
	for (int32 Way = First; Way < Last; Way++)
	{
		const double Corner = CornerNear(Way);
		if (Way == Corner - 1)
		{
			// The piece bends to its left, so on one side it is laid towards the furnace and on the other away from it
			const FVector Place = FKraterBelts::At(Side, Side ? Corner - 1 : Corner + 1, Out);
			AddPiece(Model, TurnPart, Place, Side ? Out : -Out);
		}
		if (Way < Corner - 1 || Way > Corner)
		{
			const bool bBack = Way & 1; // turned and mirrored in four ways, so that the same scratches are not seen in every metre
			const FVector Place = FKraterBelts::At(Side, Way + (bBack ? 1 : 0), Out);
			AddPiece(Model, RunPart, Place, bBack ? -Out : Out, (Way & 2) != 0);
		}
		// A hoist's own skids carry the belt over them
		if (Way % 2 == 0 && Way != Corner && Way > ClimbFrom && !Hoists.ContainsByPredicate([Way](double Hoist) { return FMath::Abs(Hoist - Way) < 1.5; }))
		{
			const FVector Place = FKraterBelts::At(Side, Way, Out);
			AddPiece(Model, LegPart, Place, Out);
		}
	}
	const FVector Tail = FKraterBelts::At(Side, To, Out);
	AddPiece(Model, EndPart, Tail, Out);

	if (bPreview)
	{
		UMaterialInterface* Paint = UKraterShapes::Paint(this, FColor::FromHex("2ff0a0"), 0.5f, 0.6f, 0.35f);
		for (UStaticMeshComponent* Piece : Model.Pieces)
		{
			Piece->SetCastShadow(false);
			for (int32 N = 0; N < Piece->GetNumMaterials(); N++)
			{
				Piece->SetMaterial(N, Paint);
			}
		}
		Model.Rubber->SetMaterial(0, Paint);
		return;
	}
	// Low plain boxes to walk over: nobody has to jump, and nobody catches on a bolt
	const auto AddWall = [&](double A, double B, double Top)
	{
		const FVector Start = FKraterBelts::At(Side, A, Out), Finish = FKraterBelts::At(Side, B, Out);
		const FVector2D Along(Finish - Start);
		UBoxComponent* Wall = NewObject<UBoxComponent>(this);
		Wall->SetupAttachment(RootComponent);
		Wall->SetRelativeLocationAndRotation(FVector(FVector2D(Start + Finish) / 2, Top / 2) * 100, FRotator(0, FMath::RadiansToDegrees(FMath::Atan2(Along.Y, Along.X)), 0));
		Wall->SetBoxExtent(FVector(Along.Size() / 2, FrameHalf, Top / 2) * 100);
		Wall->SetCollisionProfileName(TEXT("BlockAll"));
		Wall->RegisterComponent();
		Model.Walls.Add(Wall);
	};
	AddWall(2.6, 3.5, FrameTop + 0.27);
	AddWall(3.5, 4.2, FrameTop + 0.16);
	double Start = 4.2;
	for (double Corner = KraterRing::Half; Corner + 1 < To; Corner += KraterRing::Side)
	{
		AddWall(Start, Corner - 1, FrameTop);
		AddWall(Corner - 1, Corner, FrameTop);
		AddWall(Corner, Corner + 1, FrameTop);
		Start = Corner + 1;
	}
	AddWall(Start, To + EndLength, FrameTop);
	UBoxComponent* Motor = Model.Walls[0];
	const FVector Drive = FKraterBelts::At(Side, 3.24, Out);
	UBoxComponent* Wall = DuplicateObject(Motor, this);
	Wall->SetupAttachment(RootComponent);
	Wall->SetRelativeLocation(FVector(Drive.X, Drive.Y + 0.64, 0.32) * 100);
	Wall->SetBoxExtent(FVector(34, 14, 32));
	Wall->RegisterComponent();
	Model.Walls.Add(Wall);
}

void AKraterBelt::DrawRubber(int32 Side, double From, double To)
{
	FKraterBeltModel& Model = Models[Side];
	if (!Model.Rubber)
	{
		Model.Rubber = NewObject<UProceduralMeshComponent>(this);
		Model.Rubber->SetupAttachment(RootComponent);
		Model.Rubber->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Model.Rubber->RegisterComponent();
		Model.RubberPaint = UMaterialInstanceDynamic::Create(RubberMaterial, this);
		Model.Rubber->SetMaterial(0, Model.RubberPaint);
	}
	static constexpr double Across[] = { -0.325, -0.2, 0, 0.2, 0.325 }, Lift[] = { 0.016, 0.004, 0, 0.004, 0.016 };
	TArray<FVector> Points, Normals;
	TArray<FVector2D> Sheet;
	TArray<FProcMeshTangent> Tangents;
	TArray<int32> Triangles;
	const auto AddRow = [&](const FVector& Place, const FVector& Ahead, const FVector& Up, double Way, double Hollow)
	{
		const FVector Right = FVector::CrossProduct(Up, Ahead);
		const int32 First = Points.Num();
		for (int32 N = 0; N < UE_ARRAY_COUNT(Across); N++)
		{
			Points.Add((Place + Right * Across[N] + Up * Lift[N] * Hollow) * 100);
			Normals.Add(Up);
			Sheet.Emplace(Way, Across[N]);
			Tangents.Emplace(Ahead, false);
			if (First > 0 && N > 0)
			{
				const int32 B = First + N, A = B - 1, C = A - UE_ARRAY_COUNT(Across), D = B - UE_ARRAY_COUNT(Across);
				Triangles.Append({ C, B, A, C, D, B });
			}
		}
	};
	const auto AddFlat = [&](double Way)
	{
		FVector Out;
		const FVector Place = FKraterBelts::At(Side, Way, Out), Right = FVector::CrossProduct(FVector::UpVector, Out).GetSafeNormal();
		AddRow(Place, Out, FVector::CrossProduct(Out, Right), Way, FMath::Clamp((To + EndRoller - Way) * 2, 0.0, 1.0));
	};
	const double Finish = To + EndRoller;
	for (double Way = From > 0 ? From : 2.5; Way < Finish - 0.01; Way += Way < ClimbFrom - 0.01 || FMath::Abs(Way - CornerNear(Way)) < 1.01 ? 0.1 : 0.5)
	{
		AddFlat(Way);
	}
	FVector Out;
	const FVector Middle = FKraterBelts::At(Side, Finish, Out) - FVector(0, 0, RollerRadius);
	for (int32 N = 0; N <= 8; N++) // round the last roller, and a little way back underneath
	{
		const double Turn = N * UE_DOUBLE_PI / 8, Sin = FMath::Sin(Turn), Cos = FMath::Cos(Turn);
		const FVector Up = Out * Sin + FVector(0, 0, Cos), Ahead = Out * Cos - FVector(0, 0, Sin);
		AddRow(Middle + Up * RollerRadius, Ahead, Up, Finish + Turn * RollerRadius, 0);
	}
	AddRow(Middle - FVector(0, 0, RollerRadius) - Out * 0.16, -Out, -FVector::UpVector, Finish + UE_DOUBLE_PI * RollerRadius + 0.16, 0);
	Model.Rubber->CreateMeshSection(0, Points, Triangles, Normals, Sheet, TArray<FColor>(), Tangents, false);
}

void AKraterBelt::DrawPiles(int32 Side, double Moved)
{
	FKraterBeltModel& Model = Models[Side];
	const AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const FKraterBeltLine& Line = Crew.Belt.Lines[Side];
	const double Most = FKraterBeltPower::At(Crew.Upgrades.Level[EKraterUpgrade::Belt], *GetDefault<UKraterTuning>()).Pile;
	if (!Model.Clods)
	{
		Model.Clods = NewObject<UInstancedStaticMeshComponent>(this);
		Model.Clods->SetupAttachment(RootComponent);
		Model.Clods->SetStaticMesh(Clod);
		Model.Clods->SetMaterial(0, ClodMaterial);
		Model.Clods->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Model.Clods->SetAffectDistanceFieldLighting(false);
		Model.Clods->SetNumCustomDataFloats(3);
		Model.Clods->SetHasPerInstancePrevTransforms(true); // or each clod drags a trail behind it
		Model.Clods->RegisterComponent();
	}
	TArray<FTransform> Places, Before;
	TArray<float> Colours;
	int32 Shown = 0;
	for (const FKraterPile& Pile : Line.Piles)
	{
		FRandomStream Luck(int32(Pile.Slot * 7919 + Side)); // the same clods all the way
		const double Full = FMath::Pow(FMath::Clamp(Pile.Load.Kg / Most, 0.02, 1.0), 1.0 / 3), Way = Line.GetWay(Pile);
		FVector Out;
		const FVector Was = FKraterBelts::At(Side, Way + Moved, Out), Place = FKraterBelts::At(Side, Way, Out), Right = FVector::CrossProduct(FVector::UpVector, Out);
		const auto Lay = [&](double Away, double High, double Size, double Flat)
		{
			double Sin, Cos;
			FMath::SinCos(&Sin, &Cos, double(Luck.FRandRange(0.f, UE_TWO_PI)));
			const FVector Spot = Place + (Out * Cos * 1.25 + Right * Sin) * Away * Full + FVector(0, 0, High * Full);
			return FTransform(FRotator(Luck.FRandRange(-25.f, 25.f), Luck.FRandRange(0.f, 360.f), 0), Spot * 100, FVector(Size, Size, Size * Flat));
		};
		for (int32 N = 0; N < ClodsInPile; N++) // a flat heap, with lumps on it and round it
		{
			const double Away = N == 0 ? 0 : FMath::Sqrt((N - 0.5) / (ClodsInPile - 1)) * 0.17;
			Places.Add(N == 0 ? Lay(0, 0.035, 0.27 * Full, 0.5) : Lay(Away, 0.085 - Away * 0.38, Luck.FRandRange(0.07f, 0.14f) * Full, 0.75));
			const int32 Layer = Pick(Pile.Load.Ground, Luck.FRand());
			if (N) { Places.Last().MultiplyScale3D(FKraterSpray::ChipScale(Layer)); }
			Before.Add(Places.Last());
			Before.Last().AddToTranslation((Was - Place) * 100);
			const FLinearColor Colour = AKraterGround::GetPaint(Layer) * Luck.FRandRange(0.5f, 0.85f); // dug ground is darker
			Colours.Append({ Colour.R, Colour.G, Colour.B });
		}
		float Sum = 0;
		for (const float Count : Pile.Load.Crystals)
		{
			Sum += Count;
		}
		if (Luck.FRand() < Sum) // the ground of one crystal is spread over many piles, and only one of them has it
		{
			if (Shown == Model.Crystals.Num())
			{
				UStaticMeshComponent* New = NewObject<UStaticMeshComponent>(this);
				New->SetupAttachment(RootComponent);
				New->SetStaticMesh(Ground->GetCrystalMesh());
				New->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				New->SetCastShadow(false);
				New->RegisterComponent();
				Model.Crystals.Add(New);
			}
			const FTransform Spot = Lay(0.03, 0.06, 0.42, 1);
			Model.Crystals[Shown]->SetRelativeTransform(Spot);
			Model.Crystals[Shown]->SetMaterial(0, Ground->GetCrystalPaint(Pick(Pile.Load.Crystals, Luck.FRand())));
			Model.Crystals[Shown]->SetVisibility(true);
			Shown++;
		}
	}
	for (; Shown < Model.Crystals.Num(); Shown++)
	{
		Model.Crystals[Shown]->SetVisibility(false);
	}
	Model.Clods->SetVisibility(!Places.IsEmpty());
	if (Places.IsEmpty())
	{
		return;
	}
	const int32 Used = Places.Num(), Have = Model.Clods->GetInstanceCount();
	if (Used > Have)
	{
		Model.Clods->AddInstances(TArray<FTransform>(Places.GetData() + Have, Used - Have), false);
	}
	else if (Have > Used)
	{
		const FTransform Nowhere(FQuat::Identity, Places[0].GetLocation(), FVector::ZeroVector);
		Places.Reserve(Have);
		while (Places.Num() < Have)
		{
			Places.Add(Nowhere);
			Before.Add(Nowhere);
		}
		Colours.SetNumZeroed(Have * 3);
	}
	Model.Clods->SetCustomData(0, Places.Num() - 1, Colours, false);
	Model.Clods->BatchUpdateInstancesTransforms(0, Places, Before, false, false, false); // not marked dirty: a component made anew has no motion
}

void AKraterBelt::Preview(int32 Side, double From, double To)
{
	bPreview = true;
	SetActorTickEnabled(false);
	const TArray<double> Now = { From, To };
	if (Models[Side].Built != Now)
	{
		Build(1 - Side, 0, 0, {});
		Models[1 - Side].Built.Reset();
		Build(Side, From, To, { To });
		Models[Side].Built = Now;
	}
}

void AKraterBelt::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const FKraterBeltPower Power = FKraterBeltPower::At(Crew.Upgrades.Level[EKraterUpgrade::Belt], Tune);
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	const FVector Ears = Player && Player->PlayerCameraManager ? Player->PlayerCameraManager->GetCameraLocation() / 100 : FVector::ZeroVector;
	const bool bBroken = Crew.Belt.Damage.bBroken, bTurns = bBroken != bWasBroken && GetGameTimeSinceCreation() > 1;
	bWasBroken = bBroken;
	for (int32 Side = 0; Side < 2; Side++)
	{
		FKraterBeltLine& Line = Crew.Belt.Lines[Side];
		FKraterBeltModel& Model = Models[Side];
		TArray<double> Now;
		TArray<FKraterBeltLine::FHopper> Hoppers;
		TArray<FKraterLoad> Told;
		bool bLoaded = !Line.Piles.IsEmpty();
		if (!Line.Ends.IsEmpty())
		{
			Now.Add(Line.GetReach());
			const TArray<FKraterRimHopper> All = Crew.GetHoppers();
			Told.Reserve(All.Num());
			for (const FKraterRimHopper& Hopper : All)
			{
				if (FKraterBelts::SideOf(Hopper.Along) == Side && Crew.Belt.Serves(Hopper.Along))
				{
					Now.Add(FKraterBelts::WayOf(Hopper.Along));
					Hoppers.Add({ Now.Last(), Crew.HasAuthority() ? Hopper.Load : &Told.Add_GetRef(*Hopper.Load) }); // a friend's game takes nothing out of the host's
					bLoaded |= Hopper.Load->Kg > 0.01;
				}
			}
		}
		const bool bChanged = Now != Model.Built;
		if (bChanged)
		{
			Build(Side, 0, Line.GetReach(), MakeArrayView(Now).RightChop(1));
			Model.Built = Now;
			if (!Crew.HasAuthority()) // the host's game may have taken a length up, with all that lay on it
			{
				Line.Piles.RemoveAll([&Line](const FKraterPile& Pile) { return !Line.Serves(Line.GetWay(Pile)); });
			}
		}
		if (Now.IsEmpty())
		{
			Model.Pace = 0;
			Model.Speaker->Run(EKraterSound::Belt, 0);
			if (bChanged)
			{
				DrawPiles(Side, 0);
			}
			continue;
		}
		if (bTurns)
		{
			Model.Speaker->Play(bBroken ? EKraterSound::MachineBreak : EKraterSound::MachineMend);
		}
		Model.Pace = bBroken ? 0 : FMath::FInterpConstantTo(Model.Pace, bLoaded ? 1.f : 0.f, DeltaSeconds, 1.f);
		const double Metres = Power.Speed * Model.Pace * FMath::Min(DeltaSeconds, 0.1f);
		const FKraterLoad Fallen = bBroken ? FKraterLoad() : Line.Move(Metres, Power.Pile, Hoppers);
		if (Fallen.Kg > 0 && Furnace)
		{
			Furnace->Burn(Fallen);
		}
		if (Model.Pace > 0 || bChanged)
		{
			Model.RubberPaint->SetScalarParameterValue(TEXT("Run"), FMath::Fmod(Line.Run, Pattern));
			DrawPiles(Side, Metres);
		}
		Model.Lamp->SetVectorParameterValue(TEXT("EmissiveFactor"), FLinearColor::FromSRGBColor(FColor::FromHex(Model.Pace > 0 ? "3dff7a" : "ffa02e")));
		Model.Lamp->SetScalarParameterValue(TEXT("EmissiveStrength"), bBroken ? 0 : Model.Pace > 0 ? 6.f : 1.5f);

		// It is heard from the part of it that is nearest
		const double Along = KraterRing::Nearest(FVector2D(Ears));
		FVector Out, Near = FKraterBelts::At(Side, FKraterBelts::SideOf(Along) == Side ? FMath::Clamp(FKraterBelts::WayOf(Along), 3.0, Line.GetReach()) : 3.0, Out);
		const FVector Far = FKraterBelts::At(Side, Line.GetReach(), Out);
		Near = FVector::DistSquared(Far, Ears) < FVector::DistSquared(Near, Ears) ? Far : Near;
		Model.Speaker->SetRelativeLocation(Near * 100);
		Model.Speaker->Run(EKraterSound::Belt, Model.Pace, (0.75f + 0.25f * Model.Pace) * FMath::Pow(Power.Speed / Tune.BeltSpeed, 0.25));
	}
}
